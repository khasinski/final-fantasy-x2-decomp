#!/usr/bin/env python3
"""Port matching FFX battle-effect overlay C units into FFX-2 (group 0x11) and verify byte-for-byte.

Round 2 enhancements:
- Supports both ee-gcc2.9-991111-01 and ee-gcc2.96
- Supports local .rodata/.lit4/.data section relocations (verified byte-for-byte)
- Step-4 scanning (catches 4-byte-aligned functions) and trailing zero-pad trimming
- Higher code_end scan cap (0x60000) and 24-byte (6-insn) minimum unit length

Run inside ffx2-decomp Docker with FFX mounted at /ffx:
  docker run --rm --network none -v "$PWD":/work -v /Users/hasik/Projects/final-fantasy-x-decomp:/ffx ffx2-decomp \
    python3 tools/port_ffx_overlays.py
"""
import collections
import concurrent.futures
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import zipfile

FFX = Path("/ffx")
ROOT = Path("/work")
BASE = 0x01B00000
DEFAULT_CC = "tools/cc/ee-gcc2.9-991111-01/bin/ee-gcc"
MASK_SET = {8, 9, 12, 13, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 46, 49, 55, 57, 63}
KEY_LEN = 24


def norm_bytes(blob):
    n = len(blob) // 4
    ws = struct.unpack(f"<{n}I", blob[:n * 4])
    out = [
        (w & 0xFC000000) if (w >> 26) in (2, 3) else
        (w & 0xFFFF0000) if (w >> 26) == 15 else
        (w if ((w >> 21) & 31) in (0, 29) else (w & 0xFFFF0000)) if (w >> 26) in MASK_SET else
        w
        for w in ws
    ]
    return struct.pack(f"<{n}I", *out)


def parse_elf_o(path):
    b = open(path, "rb").read()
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
        if sec[1] == 1 and sec[5] > 0:  # SHT_PROGBITS
            sec_bytes[sname(i)] = b[sec[4]:sec[4] + sec[5]]

    _, sym_sec = by_name[".symtab"]
    _, str_sec = by_name[".strtab"]
    strtab = b[str_sec[4]:str_sec[4] + str_sec[5]]
    syms = []
    for off in range(sym_sec[4], sym_sec[4] + sym_sec[5], 16):
        st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from("<IIIBBH", b, off)
        name = strtab[st_name:strtab.index(0, st_name)].decode() if st_name else ""
        syms.append((name, st_value, st_size, st_info >> 4, st_info & 0xF, st_shndx))

    rels = []
    if ".rel.text" in by_name:
        _, rel_sec = by_name[".rel.text"]
        for off in range(rel_sec[4], rel_sec[4] + rel_sec[5], 8):
            r_off, r_info = struct.unpack_from("<II", b, off)
            rels.append((r_off, r_info >> 8, r_info & 0xFF))
    return text, text_idx, syms, rels, sname, sec_bytes


def extract_syms_for_placement(text, text_idx, syms, rels, sname, sec_bytes, blob, off, eff_len):
    vma = BASE + off
    if off + eff_len > len(blob):
        return None
    # Use full len(text) if trailing pad matches zeros in blob, else eff_len
    use_len = eff_len
    if off + len(text) <= len(blob) and not any(blob[off + eff_len:off + len(text)]):
        use_len = len(text)

    want = blob[off:off + use_len]
    nwords = eff_len // 4
    got_ws = struct.unpack(f"<{nwords}I", text[:eff_len])
    want_ws = struct.unpack(f"<{nwords}I", want[:eff_len])

    rel_by_off = collections.defaultdict(list)
    for r_off, sym_idx, r_type in rels:
        if r_off >= eff_len:
            return None
        rel_by_off[r_off].append((sym_idx, r_type))

    pending_hi = collections.defaultdict(list)
    last_hi = {}
    ext_map = {}
    sec_bases = {}

    for i in range(nwords):
        ioff = i * 4
        gw, ww = got_ws[i], want_ws[i]
        if ioff not in rel_by_off:
            if gw != ww:
                return None
            continue
        for sym_idx, r_type in rel_by_off[ioff]:
            name, st_val, _, st_bind, st_type, st_shndx = syms[sym_idx]
            if r_type == 4:  # R_MIPS_26
                if (gw >> 26) != (ww >> 26):
                    return None
                want_tgt = ((ww & 0x03FFFFFF) << 2) | (vma & 0xF0000000)
                if st_shndx == text_idx:
                    if ((vma + st_val + ((gw & 0x03FFFFFF) << 2)) & 0xFFFFFFFF) != want_tgt:
                        return None
                elif st_shndx == 0:
                    tgt = (want_tgt - ((gw & 0x03FFFFFF) << 2)) & 0xFFFFFFFF
                    if name in ext_map and ext_map[name] != tgt:
                        return None
                    ext_map[name] = tgt
                else:
                    return None
            elif r_type == 5:  # R_MIPS_HI16
                if (gw >> 16) != (ww >> 16):
                    return None
                pair = (ioff, gw & 0xFFFF, ww & 0xFFFF)
                pending_hi[sym_idx].append(pair)
                last_hi[sym_idx] = pair
            elif r_type == 6:  # R_MIPS_LO16
                if (gw >> 16) != (ww >> 16):
                    return None
                glo = gw & 0xFFFF
                if glo >= 0x8000:
                    glo -= 0x10000
                wlo = ww & 0xFFFF
                if wlo >= 0x8000:
                    wlo -= 0x10000
                hi_pairs = pending_hi[sym_idx] if pending_hi[sym_idx] else ([last_hi[sym_idx]] if sym_idx in last_hi else [])
                if not hi_pairs:
                    return None
                for _, ghi, whi in hi_pairs:
                    gval = (ghi << 16) + glo
                    wval = (whi << 16) + wlo
                    if st_shndx == text_idx:
                        if ((vma + st_val + gval) & 0xFFFFFFFF) != (wval & 0xFFFFFFFF):
                            return None
                    elif st_shndx == 0:
                        tgt = (wval - gval) & 0xFFFFFFFF
                        if name in ext_map and ext_map[name] != tgt:
                            return None
                        ext_map[name] = tgt
                    else:
                        sn = sname(st_shndx)
                        if sn not in sec_bytes:
                            return None
                        sbase = (wval - gval - st_val) & 0xFFFFFFFF
                        if sn in sec_bases and sec_bases[sn] != sbase:
                            return None
                        sec_bases[sn] = sbase
                pending_hi[sym_idx].clear()
            else:
                return None

    if any(pending_hi.values()):
        return None

    # Verify any referenced local sections byte-for-byte in the container
    for sn, sbase in sec_bases.items():
        sdata = sec_bytes[sn]
        soff = sbase - BASE
        if soff < 0 or soff + len(sdata) > len(blob):
            return None
        if blob[soff:soff + len(sdata)] != sdata:
            # Allow trailing zero padding mismatch on section end
            trimmed = sdata.rstrip(b"\x00")
            if not trimmed or blob[soff:soff + len(trimmed)] != trimmed:
                return None

    return ext_map, sec_bases, use_len


def process_unit(task):
    src_rel, cflags, cc_bin, hits, ffx2_bins = task
    src_path = FFX / src_rel
    if not src_path.exists():
        return "no_src"
    tmp = Path(tempfile.mkdtemp(prefix="portovl-"))
    try:
        obj = tmp / "u.o"
        cf = [f for f in (cflags or ["-O2"]) if f != "-g"]
        r = subprocess.run(
            [cc_bin, "-c", *cf, "-G0", "-g0", "-Iinclude", f"-I{FFX}/overlays", str(src_path), "-o", str(obj)],
            capture_output=True, text=True,
        )
        if r.returncode != 0:
            return "compile_err"
        text, text_idx, syms, rels, sname, sec_bytes = parse_elf_o(obj)
        if len(text) < KEY_LEN:
            return "short_text"

        eff_len = len(text)
        while eff_len >= 4 and text[eff_len - 4:eff_len] == b"\x00\x00\x00\x00":
            eff_len -= 4
        if eff_len < KEY_LEN:
            return "short_eff"

        layouts = []
        seen_cids = set()
        for cid, off in hits:
            if cid in seen_cids:
                continue
            blob = ffx2_bins[cid]
            res = extract_syms_for_placement(text, text_idx, syms, rels, sname, sec_bytes, blob, off, eff_len)
            if res is not None:
                ext, sec_bases, use_len = res
                seen_cids.add(cid)
                lay = {
                    "cid": cid,
                    "text_start": f"{BASE + off:#010x}",
                    "text_end": f"{BASE + off + use_len:#010x}",
                    "syms": {k: f"{v:#010x}" for k, v in sorted(ext.items())},
                }
                if sec_bases:
                    lay["sections"] = {k: f"{v:#010x}" for k, v in sorted(sec_bases.items())}
                layouts.append(lay)
        if not layouts:
            return "no_layouts"
        out = {
            "src": src_rel,
            "cflags": cf,
            "text_size": eff_len,
            "container_layouts": layouts,
        }
        if cc_bin != DEFAULT_CC:
            out["cc"] = cc_bin
        return out
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def dec(v):
    if isinstance(v, dict): return {k: dec(x) for k, x in v.items()}
    if isinstance(v, list): return [dec(x) for x in v]
    if isinstance(v, str) and re.fullmatch(r"0x[0-9a-fA-F]+", v): return int(v, 16)
    return v


def main():
    # 1. Load FFX overlay binaries (group 0x11 base = 9044)
    ffx_bins = {}
    with zipfile.ZipFile(FFX / "baserom/group11.zip") as zf:
        for nm in zf.namelist():
            m = re.search(r"(\d+)", nm)
            if m:
                num = int(m.group(1))
                data = zf.read(nm)
                ffx_bins[num] = data
                if num < 1000:
                    ffx_bins[9044 + num] = data

    # 2. Index ALL FFX overlay C units (both ee-gcc2.9 and ee-gcc2.96)
    ffx_units = []
    seen_src = set()
    for upath in sorted((FFX / "overlays/group11").glob("*/units.json")):
        for u in dec(json.loads(upath.read_text())):
            cc_bin = u.get("cc", DEFAULT_CC)
            if not (ROOT / cc_bin).exists():
                continue
            src = (upath.parent / u["src"]).resolve().relative_to(FFX).as_posix()
            if src in seen_src:
                continue
            seen_src.add(src)
            lays = u.get("container_layouts") or []
            if lays:
                lay = lays[0]; cid = lay["cid"]; lo = lay["text_start"] - BASE; hi = lay["text_end"] - BASE
            elif "containers" in u and u["containers"]:
                cid = u["containers"][0]; lo = u["text_start"] - BASE; hi = u["text_end"] - BASE
            else:
                continue
            if cid not in ffx_bins or hi - lo < KEY_LEN:
                continue
            raw_slice = ffx_bins[cid][lo:hi]
            if sum(1 for k in range(0, len(raw_slice), 4) if raw_slice[k:k + 4] != b"\x00\x00\x00\x00") < 6:
                continue
            if raw_slice[:4] == b"\x00\x00\x00\x00":
                continue
            sig = norm_bytes(raw_slice).rstrip(b"\x00")
            sig = sig[:len(sig) // 4 * 4]
            if len(sig) < KEY_LEN:
                continue
            ffx_units.append((src, sig, hi - lo, u.get("cflags", ["-O2"]), cc_bin))

    by_k = collections.defaultdict(list)
    for uid, (src, sig, sz, cf, cc_bin) in enumerate(ffx_units):
        by_k[sig[:KEY_LEN]].append(uid)

    # 3. Load all 853 FFX-2 containers and scan with step 4 up to 0x60000
    cat = json.loads((ROOT / "build/overlay-audit/catalogue.json").read_text())
    ffx2_bins = {}
    unit_hits = collections.defaultdict(list)
    for row in cat:
        cid = row["cid"]
        cend = min(row["code_end"], 0x60000)
        b = (ROOT / row["path"]).read_bytes()
        ffx2_bins[cid] = b
        nb = norm_bytes(b[:cend])
        for off in range(0x80, len(nb) - KEY_LEN, 4):
            if b[off:off + 4] == b"\x00\x00\x00\x00":
                continue
            k = nb[off:off + KEY_LEN]
            if k in by_k:
                for uid in by_k[k]:
                    _, sig, sz, _, _ = ffx_units[uid]
                    if nb[off:off + len(sig)] == sig:
                        unit_hits[uid].append((cid, off))

    print(f"Indexed {len(ffx_units)} FFX units -> {len(unit_hits)} candidates matching FFX-2. Compiling & verifying...")

    tasks = []
    for uid, hits in sorted(unit_hits.items(), key=lambda kv: -(len(kv[1]) * ffx_units[kv[0]][2])):
        src, sig, sz, cf, cc_bin = ffx_units[uid]
        tasks.append((src, cf, cc_bin, hits, ffx2_bins))

    ported = []
    reasons = collections.Counter()
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        for res in ex.map(process_unit, tasks):
            if isinstance(res, dict):
                ported.append(res)
            else:
                reasons[res] += 1
    print("Skipped reasons:", dict(reasons))

    # Deduplicate overlapping placements per container (keep largest unit first)
    ported.sort(key=lambda u: -(u["text_size"] * len(u["container_layouts"])))
    used_intervals = collections.defaultdict(list)
    final_units = []
    for u in ported:
        kept_lays = []
        for lay in u["container_layouts"]:
            cid = lay["cid"]
            lo = int(lay["text_start"], 16)
            hi = int(lay["text_end"], 16)
            if any(lo < uhi and hi > ulo for ulo, uhi in used_intervals[cid]):
                continue
            used_intervals[cid].append((lo, hi))
            kept_lays.append(lay)
        if not kept_lays:
            continue
        dst = ROOT / u["src"]
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(FFX / u["src"], dst)
        entry = {
            "src": u["src"],
            "cflags": u["cflags"],
            "container_layouts": kept_lays,
        }
        if "cc" in u:
            entry["cc"] = u["cc"]
        final_units.append(entry)

    (ROOT / "overlays/units.json").write_text(json.dumps(final_units, indent=2) + "\n")
    tot_p = sum(len(u["container_layouts"]) for u in final_units)
    tot_b = sum(sum(int(l["text_end"], 16) - int(l["text_start"], 16) for l in u["container_layouts"]) for u in final_units)
    tot_ub = sum(int(u["container_layouts"][0]["text_end"], 16) - int(u["container_layouts"][0]["text_start"], 16) for u in final_units)
    n296 = sum(1 for u in final_units if "2.96" in u.get("cc", ""))
    nsec = sum(1 for u in final_units if any("sections" in l for l in u["container_layouts"]))
    print(f"\nPorted {len(final_units)} overlay units ({n296} ee-gcc2.96, {nsec} with .rodata/.data): "
          f"{tot_p:,} verified placements across {len(used_intervals)} / 853 containers")
    print(f"Total code bytes: {tot_b:,} B ({tot_b / 1048576:.2f} MB) | Unique unit bytes: {tot_ub:,} B ({tot_ub / 1541860 * 100:.2f}%)")


if __name__ == "__main__":
    main()
