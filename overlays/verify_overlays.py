#!/usr/bin/env python3
"""Compile decompiled EE battle-effect overlays with ee-gcc (2.9-991111-01 or 2.96)
and verify byte-identical .text (and local .rodata/.data) reconstruction against
build/overlay-audit/overlay-group11-fileXXXXX.bin.

Can be run either on the host (automatically invokes Docker ffx2-decomp) or inside
the ffx2-decomp container.
"""
import argparse
import atexit
import collections
import concurrent.futures
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent.parent
BASE = 0x01B00000
_BIN_CACHE = {}


def _get_container_bytes(cid):
    data = _BIN_CACHE.get(cid)
    if data is None:
        data = (ROOT / f"build/overlay-audit/overlay-group11-file{cid:05d}.bin").read_bytes()
        _BIN_CACHE[cid] = data
    return data


def _decode_addresses(value):
    if isinstance(value, dict):
        return {key: _decode_addresses(item) for key, item in value.items()}
    if isinstance(value, list):
        return [_decode_addresses(item) for item in value]
    if isinstance(value, str) and re.fullmatch(r"0x[0-9a-fA-F]+", value):
        return int(value, 16)
    return value


def _parse_obj_text_relocs(obj_path):
    b = obj_path.read_bytes()
    shoff = struct.unpack_from("<I", b, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 46)
    secs = [struct.unpack_from("<10I", b, shoff + i * shentsize) for i in range(shnum)]
    shstr = b[secs[shstrndx][4]:secs[shstrndx][4] + secs[shstrndx][5]]

    def sname(i):
        if i >= len(secs):
            return ""
        off = secs[i][0]
        return shstr[off:shstr.index(0, off)].decode()

    by_name = {sname(i): (i, secs[i]) for i in range(shnum)}
    text_idx, text_sec = by_name[".text"]
    text = b[text_sec[4]:text_sec[4] + text_sec[5]]

    sec_bytes = {}
    for i, sec in enumerate(secs):
        if sec[1] == 1 and sec[5] > 0:
            sec_bytes[sname(i)] = b[sec[4]:sec[4] + sec[5]]

    _, sym_sec = by_name[".symtab"]
    _, str_sec = by_name[".strtab"]
    strtab = b[str_sec[4]:str_sec[4] + str_sec[5]]
    syms = []
    for off in range(sym_sec[4], sym_sec[4] + sym_sec[5], 16):
        st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from("<IIIBBH", b, off)
        name = strtab[st_name:strtab.index(0, st_name)].decode() if st_name else ""
        syms.append((name, st_value, st_shndx, sname(st_shndx)))

    rels = []
    if ".rel.text" in by_name:
        _, rel_sec = by_name[".rel.text"]
        for off in range(rel_sec[4], rel_sec[4] + rel_sec[5], 8):
            r_off, r_info = struct.unpack_from("<II", b, off)
            rels.append((r_off, r_info >> 8, r_info & 0xFF))
    return text, text_idx, syms, rels, sec_bytes


def _relocate_text(text, text_idx, syms, rels, vma, sym_map, sec_bases):
    words = list(struct.unpack(f"<{len(text) // 4}I", text))
    pending_hi = collections.defaultdict(list)
    last_hi = {}

    for r_off, sym_idx, r_type in rels:
        name, st_val, st_shndx, sec_nm = syms[sym_idx]
        if st_shndx == text_idx:
            s_val = vma + st_val
        elif st_shndx == 0:
            if name not in sym_map:
                return None
            s_val = sym_map[name]
        elif sec_nm in sec_bases:
            s_val = sec_bases[sec_nm] + st_val
        else:
            return None

        idx = r_off // 4
        w = words[idx]
        if r_type == 4:  # R_MIPS_26
            addend = (w & 0x03FFFFFF) << 2
            tgt = (s_val + addend) & 0xFFFFFFFF
            words[idx] = (w & 0xFC000000) | ((tgt >> 2) & 0x03FFFFFF)
        elif r_type == 5:  # R_MIPS_HI16
            pending_hi[sym_idx].append((idx, w & 0xFFFF))
            last_hi[sym_idx] = (idx, w & 0xFFFF)
        elif r_type == 6:  # R_MIPS_LO16
            lo_add = w & 0xFFFF
            if lo_add >= 0x8000:
                lo_add -= 0x10000
            hi_list = pending_hi[sym_idx] if pending_hi[sym_idx] else ([last_hi[sym_idx]] if sym_idx in last_hi else [])
            if not hi_list:
                return None
            for hi_idx, hi_add in hi_list:
                full = (s_val + (hi_add << 16) + lo_add) & 0xFFFFFFFF
                lo16 = full & 0xFFFF
                hi16 = ((full - (lo16 - 0x10000 if lo16 >= 0x8000 else lo16)) >> 16) & 0xFFFF
                words[hi_idx] = (words[hi_idx] & 0xFFFF0000) | hi16
            full = (s_val + (hi_list[-1][1] << 16) + lo_add) & 0xFFFFFFFF
            words[idx] = (w & 0xFFFF0000) | (full & 0xFFFF)
            pending_hi[sym_idx].clear()
        else:
            return None

    return struct.pack(f"<{len(words)}I", *words)


def load_registry():
    resident = _decode_addresses(json.loads((ROOT / "overlays/resident_symbols.json").read_text()))
    units = []
    manifest = ROOT / "overlays/units.json"
    if manifest.exists():
        for unit in _decode_addresses(json.loads(manifest.read_text())):
            units.append(unit)
    for path in sorted((ROOT / "overlays/group11").glob("*/units.json")):
        for unit in _decode_addresses(json.loads(path.read_text())):
            source = (path.parent / unit["src"]).resolve()
            source.relative_to(ROOT / "overlays")
            unit["src"] = source.relative_to(ROOT).as_posix()
            units.append(unit)
    return resident, units


def verify_one_unit(args):
    unit, out_root, resident_syms, filter_cids, strict_ld = args
    cc = unit.get("cc", "tools/cc/ee-gcc2.9-991111-01/bin/ee-gcc")
    src = ROOT / unit["src"]
    tmp = Path(tempfile.mkdtemp(prefix="ovl-", dir=out_root))
    try:
        obj = tmp / "u.o"
        ld = tmp / "u.ld"
        elf = tmp / "u.elf"
        text_bin = tmp / "u.bin"
        r = subprocess.run(
            [cc, "-c", *unit.get("cflags", ["-O2"]), "-G0", "-g0", "-Iinclude", "-Ioverlays", str(src), "-o", str(obj)],
            capture_output=True, text=True,
        )
        if r.returncode != 0:
            return (False, unit["src"], f"compile failed: {r.stderr.splitlines()[:2]}", 0, 0, set())

        parsed = _parse_obj_text_relocs(obj)
        text, text_idx, obj_syms, rels, sec_bytes = parsed
        subprocess.run(["mipsel-linux-gnu-objcopy", str(obj), str(obj)], check=True)

        layouts = unit.get("container_layouts") or []
        if filter_cids:
            layouts = [l for l in layouts if l["cid"] in filter_cids]
        ok_cnt = 0
        ok_bytes = 0
        cids = set()
        for idx_lay, lay in enumerate(layouts):
            cid = lay["cid"]
            tstart = lay["text_start"]
            tend = lay["text_end"]
            syms = dict(resident_syms)
            syms.update(lay.get("syms", {}))
            sec_bases = lay.get("sections", {})

            use_ld = strict_ld or idx_lay == 0
            if use_ld:
                ld_lines = [f"PROVIDE({k} = {v:#010x});" for k, v in sorted(syms.items())]
                ld_lines += [
                    "SECTIONS {",
                    f"  . = {tstart:#010x};",
                    f"  .text : {{ {obj.as_posix()}(.text) }}",
                ]
                for sn, sbase in sorted(sec_bases.items(), key=lambda kv: kv[1]):
                    ld_lines.append(f"  . = {sbase:#010x};")
                    ld_lines.append(f"  {sn} : {{ {obj.as_posix()}({sn}) }}")
                ld_lines += [
                    "  /DISCARD/ : { *(*) }",
                    "}",
                ]
                ld.write_text("\n".join(ld_lines) + "\n")
                lr = subprocess.run(
                    ["mipsel-linux-gnu-ld", "-EL", "-T", str(ld), "--no-check-sections", "-o", str(elf)],
                    capture_output=True, text=True,
                )
                if lr.returncode != 0:
                    return (False, unit["src"], f"cid {cid} link failed: {lr.stderr.splitlines()[:2]}", ok_cnt, ok_bytes, cids)
                subprocess.run(["mipsel-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(elf), str(text_bin)], check=True)
                got = text_bin.read_bytes()
            else:
                got = _relocate_text(text, text_idx, obj_syms, rels, tstart, syms, sec_bases)
                if got is None:
                    return (False, unit["src"], f"cid {cid} reloc failed", ok_cnt, ok_bytes, cids)

            blob = _get_container_bytes(cid)
            want = blob[tstart - BASE:tend - BASE]
            if got != want:
                if len(got) >= len(want) and got[:len(want)] == want and not any(got[len(want):]):
                    pass
                else:
                    return (False, unit["src"], f"cid {cid} MISMATCH at {tstart:#x}..{tend:#x} (got {len(got):#x} want {len(want):#x})", ok_cnt, ok_bytes, cids)

            for sn, sbase in sec_bases.items():
                sdata = sec_bytes[sn]
                soff = sbase - BASE
                if blob[soff:soff + len(sdata)] != sdata:
                    trimmed = sdata.rstrip(b"\x00")
                    if not trimmed or blob[soff:soff + len(trimmed)] != trimmed:
                        return (False, unit["src"], f"cid {cid} {sn} MISMATCH at {sbase:#x}", ok_cnt, ok_bytes, cids)

            ok_cnt += 1
            ok_bytes += tend - tstart
            cids.add(cid)
        return (True, unit["src"], "", ok_cnt, ok_bytes, cids)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main(argv=None):
    os.chdir(ROOT)
    argv = sys.argv[1:] if argv is None else argv
    ap = argparse.ArgumentParser(description="Verify FFX-2 group 0x11 overlay units byte-for-byte.")
    ap.add_argument("--unit", action="append", default=[])
    ap.add_argument("--container", action="append", type=int, default=[])
    ap.add_argument("--strict-ld", action="store_true", help="invoke GNU ld for every placement instead of fast reloc after first")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args(argv)

    resident, units = load_registry()
    if args.list:
        for u in units:
            lays = u.get("container_layouts", [])
            span = lays[0]["text_end"] - lays[0]["text_start"] if lays else 0
            print(f"{u['src']:55s}  {len(lays):4d} containers  {span:5d} B")
        return 0

    if sys.platform != "linux":
        cmd = ["docker", "run", "--rm", "--network", "none", "-v", f"{ROOT}:/work", "ffx2-decomp",
               "python3", "overlays/verify_overlays.py", *argv]
        return subprocess.run(cmd).returncode

    if args.unit:
        units = [u for u in units if any(q in u["src"] for q in args.unit)]
    filter_cids = set(args.container)
    if filter_cids:
        units = [u for u in units if any(l["cid"] in filter_cids for l in u.get("container_layouts", []))]

    out_root = ROOT / "build/overlays"
    out_root.mkdir(parents=True, exist_ok=True)
    run_dir = Path(tempfile.mkdtemp(prefix="run-", dir=out_root))
    atexit.register(shutil.rmtree, run_dir, True)

    tot_units = 0
    tot_placements = 0
    tot_bytes = 0
    tot_unique_bytes = 0
    all_cids = set()
    failures = []

    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        for ok, src, err, cnt, b, cids in ex.map(
            verify_one_unit,
            [(u, run_dir, resident, filter_cids, args.strict_ld) for u in units],
        ):
            if not ok:
                failures.append((src, err))
                print(f"FAIL {src}: {err}")
            else:
                tot_units += 1
                tot_placements += cnt
                tot_bytes += b
                all_cids |= cids
                if cnt:
                    tot_unique_bytes += b // cnt

    print(f"\nVerified {tot_units}/{len(units)} overlay units: {tot_placements:,} placements across {len(all_cids)} containers, "
          f"{tot_bytes:,} B total ({tot_bytes / 1048576:.2f} MB), {tot_unique_bytes:,} B unique")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
