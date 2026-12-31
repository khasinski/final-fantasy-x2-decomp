#!/usr/bin/env python3
"""Scan and port 100%-matching FFX TUs into FFX-2 (SLES_518.15).

Run inside the ffx2-decomp Docker container with FFX mounted at /ffx:
  docker run --rm --network none -v "$PWD":/work -v /Users/hasik/Projects/final-fantasy-x-decomp:/ffx ffx2-decomp \
    python3 tools/port_ffx_tus.py [--apply]
"""
import collections
import concurrent.futures
import glob
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

FFX_DIR = "/ffx"
CC = "tools/cc/ee-gcc2.9-991111-01/bin/ee-gcc"
CFLAGS = "-O2 -G0 -g0 -Iinclude -DINCLUDE_ASM_USE_MACRO_INC=0"
GP_FFX2 = 0x4A6FF0


def load_ffx_cflags():
    extra = {}
    for l in open(f"{FFX_DIR}/config/cflags.txt"):
        l = l.strip()
        if not l or l.startswith("#"):
            continue
        k, _, v = l.partition(" ")
        if ":" in k:  # regional override (jp:, opm:, etc.)
            continue
        extra[k] = v
    return extra


def cflags_for(unit, extra):
    return " ".join(v for k, v in extra.items() if k == unit or (k.endswith("/") and unit.startswith(k)))


def norm_words(blob, off, size):
    ws = struct.unpack_from(f"<{size // 4}I", blob, off)
    while ws and ws[-1] == 0:
        ws = ws[:-1]
    out = []
    for w in ws:
        op = w >> 26
        if op in (2, 3):
            out.append(op << 26)
        elif op == 15:
            out.append(w & 0xFFFF0000)
        elif op in (8, 9, 12, 13, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 46, 49, 55, 57, 63):
            rs = (w >> 21) & 31
            out.append(w if rs in (0, 29) else (w & 0xFFFF0000))
        else:
            out.append(w)
    return tuple(out)


def parse_elf_o(path):
    b = open(path, "rb").read()
    shoff = struct.unpack_from("<I", b, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 46)
    secs = [struct.unpack_from("<10I", b, shoff + i * shentsize) for i in range(shnum)]
    shstr = b[secs[shstrndx][4]:secs[shstrndx][4] + secs[shstrndx][5]]

    def sname(i):
        off = secs[i][0]
        return shstr[off:shstr.index(0, off)].decode()

    by_name = {sname(i): (i, secs[i]) for i in range(shnum)}
    text_idx, text_sec = by_name[".text"]
    text = b[text_sec[4]:text_sec[4] + text_sec[5]]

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

    has_other_data = any(
        sname(i) in (".rodata", ".data", ".lit4", ".sdata") and secs[i][5] > 0
        for i in range(shnum)
    )
    return text, text_idx, syms, rels, sname, has_other_data


def verify_tu(task):
    unit, src_rel, lo2, hi2, ffx2_func_list, extra_flags, ffx2_elf = task
    src_path = f"{FFX_DIR}/{src_rel}"
    if not os.path.exists(src_path):
        return None
    # Skip files with INCLUDE_ASM / INCLUDE_HASM / INCLUDE_RODATA or .S with unsupported macros
    src_txt = open(src_path).read()
    if "INCLUDE_ASM" in src_txt or "INCLUDE_HASM" in src_txt or "INCLUDE_RODATA" in src_txt:
        return None

    tmp = tempfile.mkdtemp()
    obj = os.path.join(tmp, "out.o")
    try:
        if unit.startswith("sdk/newlib/"):
            cmd = f"{CC} -c {src_path} -o {obj} -O2 -G0 {extra_flags}"
        else:
            cmd = f"{CC} -c {src_path} -o {obj} {CFLAGS} {extra_flags}"
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
        if r.returncode != 0:
            return ("compile_err", unit, r.stderr.splitlines()[:2])
        text, text_idx, syms, rels, sname, has_other_data = parse_elf_o(obj)
        # Check size match (allow up to 12 bytes trailing zero padding difference)
        exp_len = hi2 - lo2
        if abs(len(text) - exp_len) > 12:
            return ("size_err", unit, f"got {len(text):#x} want {exp_len:#x}")
        # Trim trailing zero words from both for comparison, but keep exact span check
        want = ffx2_elf[lo2 - 0xFF000:lo2 - 0xFF000 + len(text)]
        if len(text) > exp_len:
            # Make sure extra bytes in SLES_518.15 are zero padding
            if any(ffx2_elf[lo2 - 0xFF000 + exp_len:lo2 - 0xFF000 + len(text)]):
                return ("pad_err", unit, f"non-zero past hi2")
        elif len(text) < exp_len:
            if any(ffx2_elf[lo2 - 0xFF000 + len(text):lo2 - 0xFF000 + exp_len]):
                return ("pad_err", unit, f"short text {len(text):#x} < {exp_len:#x}")

        # Group relocations by offset
        rel_by_off = collections.defaultdict(list)
        for r_off, sym_idx, r_type in rels:
            rel_by_off[r_off].append((sym_idx, r_type))

        # Check every word in .text
        nwords = len(text) // 4
        got_ws = struct.unpack(f"<{nwords}I", text)
        want_ws = struct.unpack(f"<{nwords}I", want)

        # Track HI16 pending per sym_idx (also remember last HI16 for shared-HI16 multiple-LO16 MIPS idioms)
        pending_hi = collections.defaultdict(list)
        last_hi = {}
        ext_map = {}  # sym_name -> target_va

        for i in range(nwords):
            off = i * 4
            gw, ww = got_ws[i], want_ws[i]
            if off not in rel_by_off:
                if gw != ww:
                    return ("insn_diff", unit, f"at +{off:#x}: got {gw:#010x} want {ww:#010x}")
                continue

            for sym_idx, r_type in rel_by_off[off]:
                name, st_val, _, st_bind, st_type, st_shndx = syms[sym_idx]
                # Reject relocations to non-.text local sections (rodata/data/lit4)
                if st_shndx != 0 and st_shndx != text_idx:
                    if st_shndx >= 0xFF00:
                        return ("special_shndx", unit, f"shndx {st_shndx:#x} ({name})")
                    return ("local_sec_reloc", unit, f"reloc to {sname(st_shndx)}")
                if r_type == 4:  # R_MIPS_26
                    if (gw >> 26) != (ww >> 26):
                        return ("op_diff", unit, f"R_MIPS_26 at +{off:#x}")
                    want_tgt = ((ww & 0x03FFFFFF) << 2) | (lo2 & 0xF0000000)
                    if st_shndx == text_idx:
                        # Internal jump/call: verify offset matches!
                        got_tgt = lo2 + ((gw & 0x03FFFFFF) << 2)
                        if got_tgt != want_tgt:
                            return ("int_tgt_diff", unit, f"at +{off:#x}")
                    else:
                        addend = (gw & 0x03FFFFFF) << 2
                        tgt = want_tgt - addend
                        if name in ext_map and ext_map[name] != tgt:
                            return ("sym_conflict", unit, f"{name}: {ext_map[name]:#x} vs {tgt:#x}")
                        ext_map[name] = tgt
                elif r_type == 5:  # R_MIPS_HI16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"R_MIPS_HI16 at +{off:#x}")
                    pair = (off, gw & 0xFFFF, ww & 0xFFFF)
                    pending_hi[sym_idx].append(pair)
                    last_hi[sym_idx] = pair
                elif r_type == 6:  # R_MIPS_LO16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"R_MIPS_LO16 at +{off:#x}")
                    glo = gw & 0xFFFF
                    if glo >= 0x8000: glo -= 0x10000
                    wlo = ww & 0xFFFF
                    if wlo >= 0x8000: wlo -= 0x10000
                    hi_pairs = pending_hi[sym_idx] if pending_hi[sym_idx] else ([last_hi[sym_idx]] if sym_idx in last_hi else [])
                    if hi_pairs:
                        for _, ghi, whi in hi_pairs:
                            gval = (ghi << 16) + glo
                            wval = (whi << 16) + wlo
                            if st_shndx == text_idx:
                                if lo2 + gval != wval:
                                    return ("int_hilo_diff", unit, f"at +{off:#x}")
                            else:
                                tgt = wval - gval
                                if name in ext_map and ext_map[name] != tgt:
                                    return ("sym_conflict", unit, f"{name}: {ext_map[name]:#x} vs {tgt:#x}")
                                ext_map[name] = tgt
                        pending_hi[sym_idx].clear()
                    else:
                        return ("unpaired_lo16", unit, f"at +{off:#x}")
                elif r_type == 7:  # R_MIPS_GPREL16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"GPREL16 at +{off:#x}")
                    glo = gw & 0xFFFF
                    if glo >= 0x8000: glo -= 0x10000
                    wlo = ww & 0xFFFF
                    if wlo >= 0x8000: wlo -= 0x10000
                    tgt = GP_FFX2 + wlo - glo
                    if name in ext_map and ext_map[name] != tgt:
                        return ("sym_conflict", unit, f"{name}")
                    ext_map[name] = tgt
                else:
                    return ("unk_reloc", unit, f"type {r_type} at +{off:#x}")

        if any(pending_hi.values()):
            return ("dangling_hi16", unit, "")

        # Collect defined global function symbols in .text
        defs = {}  # sym_name -> va
        for name, st_val, _, st_bind, st_type, st_shndx in syms:
            if st_shndx == text_idx and st_bind == 1 and name:
                defs[name] = lo2 + st_val

        return ("ok", unit, src_rel, lo2, hi2, len(ffx2_func_list), defs, ext_map, extra_flags, ffx2_func_list)
    finally:
        shutil.rmtree(tmp, True)


def main():
    apply_mode = "--apply" in sys.argv
    ffx_elf = open(f"{FFX_DIR}/baserom/SCES_504.90", "rb").read()
    ffx2_elf = open("baserom/SLES_518.15", "rb").read()
    extra = load_ffx_cflags()

    ffx_units = []
    for l in open(f"{FFX_DIR}/config/units.txt"):
        if not l.strip() or l.startswith("#"):
            continue
        p = l.split("\t")
        if len(p) >= 3:
            lo, hi = int(p[1], 16), int(p[2], 16)
            if lo < hi:
                ffx_units.append((p[0], lo, hi))

    unit_funcs = collections.defaultdict(list)
    for l in open(f"{FFX_DIR}/config/funcs.txt"):
        n, a, s = l.split()
        a, s = int(a, 16), int(s, 16)
        for u, lo, hi in ffx_units:
            if lo <= a < hi:
                unit_funcs[u].append((n, a, s))
                break

    ffx2_funcs = [(n, int(a, 16), int(s, 16)) for n, a, s in (l.split() for l in open("config/funcs.txt"))]
    ffx2_sigs = [norm_words(ffx2_elf, a - 0xFF000, s) for _, a, s in ffx2_funcs]
    sig_to_idx2 = collections.defaultdict(list)
    for i, sig in enumerate(ffx2_sigs):
        sig_to_idx2[sig].append(i)

    # Find all 100% exact contiguous FFX TUs
    tasks = []
    for u, lo, hi in ffx_units:
        if u == "sdk/crt0":
            continue
        fs = unit_funcs[u]
        if not fs:
            continue
        # Find source file
        src_rel = None
        for ext in (".c", ".S"):
            if os.path.exists(f"{FFX_DIR}/src/{u}{ext}"):
                src_rel = f"src/{u}{ext}"
                break
        if not src_rel:
            continue
        sigs = [norm_words(ffx_elf, a - 0xFF000, s) for _, a, s in fs]
        anchor_k = max(range(len(sigs)), key=lambda k: len(sigs[k]))
        if len(sigs[anchor_k]) < 4:
            continue
        cands = sig_to_idx2.get(sigs[anchor_k], [])
        best = None
        for idx2 in cands:
            start2 = idx2 - anchor_k
            if start2 < 0 or start2 + len(fs) > len(ffx2_funcs):
                continue
            if all(ffx2_sigs[start2 + k] == sigs[k] for k in range(len(fs))):
                best = start2
                break
        if best is not None:
            f2s = ffx2_funcs[best:best + len(fs)]
            lo2 = f2s[0][1]
            # End is start of next function (or section end 0x352d00)
            hi2 = ffx2_funcs[best + len(fs)][1] if best + len(fs) < len(ffx2_funcs) else 0x352D00
            tasks.append((u, src_rel, lo2, hi2, f2s, cflags_for(u, extra), ffx2_elf))

    print(f"Testing {len(tasks)} exact-contiguous FFX TUs...")
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        for res in ex.map(verify_tu, tasks):
            if res is not None:
                results.append(res)

    ok = [r for r in results if r[0] == "ok"]
    errs = collections.Counter(r[0] for r in results if r[0] != "ok")
    print(f"Passed pre-verification: {len(ok)} TUs | Failures: {dict(errs)}")

    # Sort by lo2 and filter out any overlapping ranges or conflicting global symbols
    ok.sort(key=lambda r: r[3])
    accepted = []
    global_syms = {}  # sym -> va
    last_hi = 0
    conflicts = 0
    for r in ok:
        _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s = r
        if lo2 < last_hi:
            continue
        # Check symbol consistency
        merged = dict(defs)
        bad = False
        for k, v in ext_map.items():
            if k in merged and merged[k] != v:
                bad = True
                break
            merged[k] = v
        if not bad:
            for k, v in merged.items():
                if k in global_syms and global_syms[k] != v:
                    bad = True
                    break
        if bad:
            conflicts += 1
            continue
        global_syms.update(merged)
        accepted.append(r)
        last_hi = hi2

    tot_funcs = sum(r[5] for r in accepted)
    tot_bytes = sum(r[4] - r[3] for r in accepted)
    print(f"Accepted (non-overlapping, symbol-consistent): {len(accepted)} TUs, {tot_funcs:,} funcs, {tot_bytes:,} B ({tot_bytes / 2411260 * 100:.2f}%) | sym conflicts skipped: {conflicts}")

    by_pref = collections.Counter()
    by_pref_n = collections.Counter()
    for r in accepted:
        pref = "/".join(r[1].split("/")[:2])
        by_pref[pref] += r[4] - r[3]
        by_pref_n[pref] += 1
    for pref, b in by_pref.most_common(20):
        print(f"  {pref:25s}: {by_pref_n[pref]:3d} TUs, {b:7,} B")

    if not apply_mode:
        # Print a few sample failure reasons for diagnosis
        for kind in ("compile_err", "local_sec_reloc", "insn_diff", "size_err"):
            samples = [r for r in results if r[0] == kind][:3]
            if samples:
                print(f"Sample {kind}:", [(s[1], s[2]) for s in samples])
        return

    # APPLY MODE:
    # 1. Copy ported TU sources into src/<unit>.<ext>
    # 2. Rebuild config/units.txt, config/SLES_518.15.yaml, src/chunks/*, config/cflags.txt, config/ffx_port_syms.ld
    for _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s in accepted:
        dst = src_rel
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(f"{FFX_DIR}/{src_rel}", dst)

    # Write config/ffx_port_syms.ld
    # Map every splat func_XXXXXXXX defined by an accepted TU -> real symbol, and every external symbol -> VA
    defined_names = set()
    splat_to_real = {}
    for _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s in accepted:
        defined_names.update(defs.keys())
        va_to_real = {va: name for name, va in defs.items()}
        for fn, fa, fs in f2s:
            if fa in va_to_real and fn != va_to_real[fa]:
                splat_to_real[fn] = va_to_real[fa]

    with open("config/ffx_port_syms.ld", "w") as lf:
        lf.write("/* Auto-generated symbol aliases for FFX-ported TUs. */\n")
        for splat_fn, real_fn in sorted(splat_to_real.items()):
            lf.write(f"PROVIDE({splat_fn} = {real_fn});\n")
        for sym, va in sorted(global_syms.items()):
            if sym not in defined_names:
                lf.write(f"PROVIDE({sym} = {va:#010x});\n")

    # Write config/cflags.txt
    cflags_lines = [
        "# Compiler flags per unit or directory prefix (trailing slash):",
        "#   <unit> <flags...>",
        "sdk/newlib/ -fno-builtin -DMALLOC_ALIGNMENT=16 -DMISSING_SYSCALL_NAMES -Isrc/sdk/newlib/compiler -Isrc/sdk/newlib/libc/include -Isrc/sdk/newlib/libm/common",
    ]
    seen_cf = set()
    for _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s in accepted:
        if unit.startswith("sdk/newlib/"):
            # strip the directory-level newlib flags already covered above
            uflag = extra.get(unit, "")
            if uflag and unit not in seen_cf:
                cflags_lines.append(f"{unit} {uflag}")
                seen_cf.add(unit)
        elif extra_flags and unit not in seen_cf:
            cflags_lines.append(f"{unit} {extra_flags}")
            seen_cf.add(unit)
    with open("config/cflags.txt", "w") as cf:
        cf.write("\n".join(cflags_lines) + "\n")

    # Rebuild units: interleave accepted TUs and remaining chunks!
    # Also preserve our manually decompiled C functions from chunks that were NOT replaced by accepted TUs!
    covered_ranges = [(r[3], r[4], r[1]) for r in accepted]
    # Remove old mallocr.c if not in accepted
    accepted_units = {r[1] for r in accepted}
    if "sdk/newlib/libc/stdlib/mallocr" not in accepted_units and os.path.exists("src/sdk/newlib/libc/stdlib/mallocr.c"):
        pass  # configure.py will skip mallocr.c via PORTABLE/NON_UNIT or we keep it as header-only include

    # Save existing manual C code from chunks/chunk_019, 021, 022, 024, 025?
    # Note: atel_callback, atel_snd3d, atel_actor_work, atel_text, atel_break, atel_event_actor are in accepted!
    # Let's check which of our 66 manual funcs are covered by accepted TUs!
    manual_ranges = [
        ("atel_callback", 0x142990, 0x142C88),
        ("atel_snd3d", 0x142C88, 0x1433D0),
        ("atel_actor_work", 0x1477F0, 0x147938),
        ("atel_text", 0x147938, 0x147A98),
        ("atel_break", 0x150E58, 0x151118),
        ("atel_event_actor", 0x155F48, 0x156828),
    ]
    for mname, mlo, mhi in manual_ranges:
        cov = any(lo <= mlo and hi >= mhi for lo, hi, _ in covered_ranges)
        print(f"  Manual {mname}: covered by accepted TU? {cov}")

    # Build new units list covering [0x1000C8, 0x352D00)
    # Every gap between accepted TUs becomes 1 or more chunks (max 100 funcs per chunk),
    # EXCEPT we must respect the 3 special chunks (0x18a1f8, 0x307030, 0x34d1c4) by keeping splat-merged funcs intact.
    new_units = []  # (unit_name, start, end, funcs_or_None)
    chunk_idx = 0

    def add_gap_funcs(gap_funcs, gap_end):
        nonlocal chunk_idx
        if not gap_funcs:
            return
        for i in range(0, len(gap_funcs), 100):
            batch = gap_funcs[i:i + 100]
            st = batch[0][1]
            en = gap_funcs[i + 100][1] if i + 100 < len(gap_funcs) else gap_end
            uname = f"chunks/chunk_{chunk_idx:03d}"
            chunk_idx += 1
            new_units.append((uname, st, en, batch))

    cur_fi = 0
    for lo2, hi2, unit in covered_ranges:
        gap = []
        while cur_fi < len(ffx2_funcs) and ffx2_funcs[cur_fi][1] < lo2:
            gap.append(ffx2_funcs[cur_fi])
            cur_fi += 1
        add_gap_funcs(gap, lo2)
        new_units.append((unit, lo2, hi2, None))
        while cur_fi < len(ffx2_funcs) and ffx2_funcs[cur_fi][1] < hi2:
            cur_fi += 1
    if cur_fi < len(ffx2_funcs):
        add_gap_funcs(ffx2_funcs[cur_fi:], 0x352D00)

    # Clear old src/chunks and write new chunk stubs
    shutil.rmtree("src/chunks", ignore_errors=True)
    os.makedirs("src/chunks", exist_ok=True)
    for uname, st, en, batch in new_units:
        if batch is not None:
            with open(f"src/{uname}.c", "w") as cf:
                cf.write('#include "common.h"\n\n')
                for fn, fa, fs in batch:
                    cf.write(f'INCLUDE_ASM("build/ee_asm/{uname}", {fn});\n')

    # Write config/units.txt
    with open("config/units.txt", "w") as uf:
        uf.write("# unit\tstart\tend\n")
        for uname, st, en, _ in new_units:
            uf.write(f"{uname}\t{st:#010x}\t{en:#010x}\n")

    # Write config/SLES_518.15.yaml
    yaml_lines = [
        "name: Final Fantasy X-2 (PAL) SLES_518.15",
        "sha1: 8dffc8a3dd5eccb67d516574eb3f6717c26419e7",
        "options:",
        "  basename: SLES_518.15",
        "  target_path: baserom/SLES_518.15",
        "  base_path: ..",
        "  platform: ps2",
        "  compiler: EEGCC",
        "  ld_script_path: build/SLES_518.15.ld",
        "  asm_path: asm",
        "  asset_path: assets",
        "  src_path: src",
        "  create_c_files: False",
        "  generate_asm_macros_files: False",
        "  build_path: build",
        "  symbol_addrs_path: config/symbol_addrs.txt",
        "  undefined_funcs_auto_path: config/undefined_funcs_auto.txt",
        "  undefined_syms_auto_path: config/undefined_syms_auto.txt",
        "  find_file_boundaries: True",
        "  use_legacy_include_asm: False",
        "  asm_function_macro: glabel",
        "  asm_jtbl_label_macro: jlabel",
        "  asm_data_macro: dlabel",
        "  gp_value: 0x0",
        '  section_order: [".text", ".data", ".rodata", ".sdata", ".sbss", ".bss"]',
        "segments:",
        "  - name: main",
        "    type: code",
        "    start: 0x1000",
        "    vram: 0x100000",
        "    subsegments:",
        "      - [0x1000, asm, text]",
    ]
    for uname, st, en, _ in new_units:
        yaml_lines.append(f"      - [{st - 0xFF000:#x}, c, {uname}]")
    yaml_lines += [
        "      - [0x253d00, data, data]",
        "      - [0x383680, rodata, rodata]",
        "      - [0x399780, bin, vutext]",
        "      - [0x39ff00, bin, gcc_except_table]",
        "  - [0x39fff8]",
        "  - name: gpdata",
        "    type: code",
        "    start: 0x3a2000",
        "    vram: 0x49f000",
        "    bss_size: 0x12c928",
        "    subsegments:",
        "      - [0x3a2000, data, lit4]",
        "      - [0x3a2580, data, sdata]",
        "      - { start: 0x3a264c, type: bss, vram: 0x49f680 }",
        "  - [0x3a264c]",
    ]
    with open("config/SLES_518.15.yaml", "w") as yf:
        yf.write("\n".join(yaml_lines) + "\n")
    print(f"Applied {len(accepted)} TUs and {chunk_idx} remaining chunks!")


if __name__ == "__main__":
    main()
