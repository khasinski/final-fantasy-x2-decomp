#!/usr/bin/env python3
"""Round 2 FFX -> FFX-2 mass porter:
  1. Whole 100%-exact TUs (including .rodata, .data/.data.*, .lit4, and jump tables)
  2. Partial TUs (matched C functions + INCLUDE_ASM for unmatched functions in the same TU)

Run inside ffx2-decomp Docker with FFX mounted at /ffx:
  docker run --rm --network none -v "$PWD":/work -v /Users/hasik/Projects/final-fantasy-x-decomp:/ffx ffx2-decomp \
    python3 tools/port_ffx_round2.py [--apply]
"""
import collections
import concurrent.futures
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
DATA_START, DATA_END = 0x352D00, 0x482680
RODATA_START, RODATA_END = 0x482680, 0x498780
LIT4_START, LIT4_END = 0x49F000, 0x49F53C

# Ranges where spimdisasm merges functions (keep inside chunks, don't split across them)
SKIP_RANGES = [(0x18AE00, 0x19BC30), (0x307030, 0x308D00), (0x34D1C0, 0x34D1C8)]


def in_skip_range(lo, hi):
    return any(lo < shi and hi > slo for slo, shi in SKIP_RANGES)


def load_ffx_cflags():
    extra = {}
    for l in open(f"{FFX_DIR}/config/cflags.txt"):
        l = l.strip()
        if not l or l.startswith("#"):
            continue
        k, _, v = l.partition(" ")
        if ":" in k:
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


def vaddr_to_file_off(va):
    if 0x100000 <= va < 0x49EFF8:
        return va - 0xFF000
    if 0x49F000 <= va < 0x49F64C:
        return va - 0xFD000
    return None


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

    sec_bytes = {}
    sec_has_rel = set()
    for i in range(shnum):
        sn = sname(i)
        if sn.startswith(".rel."):
            sec_has_rel.add(sn[4:])
        elif secs[i][1] == 1 and secs[i][5] > 0:  # SHT_PROGBITS
            sec_bytes[i] = (sn, b[secs[i][4]:secs[i][4] + secs[i][5]])

    return text, text_idx, syms, rels, sname, sec_bytes, sec_has_rel


def verify_whole_tu(task):
    unit, src_rel, lo2, hi2, ffx2_func_list, extra_flags, ffx2_elf = task
    src_path = f"{FFX_DIR}/{src_rel}"
    if not os.path.exists(src_path) or in_skip_range(lo2, hi2):
        return None
    src_txt = open(src_path).read()
    if "INCLUDE_ASM" in src_txt or "INCLUDE_HASM" in src_txt or "INCLUDE_RODATA" in src_txt:
        return None

    tmp = tempfile.mkdtemp()
    obj = os.path.join(tmp, "out.o")
    try:
        if unit.startswith("sdk/newlib/"):
            cmd = f"{CC} -c {src_path} -o {obj} -O2 -G0 {extra_flags}"
        else:
            cmd = f"python3 tools/ccwrap.py {CC} {src_path} {obj} {CFLAGS} {extra_flags} --target-literals"
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
        if r.returncode != 0:
            return ("compile_err", unit, r.stderr.splitlines()[:2])

        text, text_idx, syms, rels, sname, sec_bytes, sec_has_rel = parse_elf_o(obj)
        exp_len = hi2 - lo2
        if abs(len(text) - exp_len) > 12:
            return ("size_err", unit, f"got {len(text):#x} want {exp_len:#x}")
        want = ffx2_elf[lo2 - 0xFF000:lo2 - 0xFF000 + len(text)]
        if len(text) > exp_len and any(ffx2_elf[lo2 - 0xFF000 + exp_len:lo2 - 0xFF000 + len(text)]):
            return ("pad_err", unit, "non-zero past hi2")
        if len(text) < exp_len and any(ffx2_elf[lo2 - 0xFF000 + len(text):lo2 - 0xFF000 + exp_len]):
            return ("pad_err", unit, "short text")

        rel_by_off = collections.defaultdict(list)
        for r_off, sym_idx, r_type in rels:
            rel_by_off[r_off].append((sym_idx, r_type))

        nwords = len(text) // 4
        got_ws = struct.unpack(f"<{nwords}I", text)
        want_ws = struct.unpack(f"<{nwords}I", want)

        pending_hi = collections.defaultdict(list)
        last_hi = {}
        ext_map = {}
        sec_va_map = {}  # sec_idx -> base_va

        for i in range(nwords):
            off = i * 4
            gw, ww = got_ws[i], want_ws[i]
            if off not in rel_by_off:
                if gw != ww:
                    return ("insn_diff", unit, f"at +{off:#x}")
                continue

            for sym_idx, r_type in rel_by_off[off]:
                name, st_val, _, st_bind, st_type, st_shndx = syms[sym_idx]
                if st_shndx >= 0xFF00:
                    return ("special_shndx", unit, f"{st_shndx:#x}")

                is_local_sec = (st_shndx != 0 and st_shndx != text_idx)
                if r_type == 4:  # R_MIPS_26
                    if (gw >> 26) != (ww >> 26) or is_local_sec:
                        return ("op_diff", unit, f"R_MIPS_26 at +{off:#x}")
                    want_tgt = ((ww & 0x03FFFFFF) << 2) | (lo2 & 0xF0000000)
                    if st_shndx == text_idx:
                        got_tgt = lo2 + ((gw & 0x03FFFFFF) << 2)
                        if got_tgt != want_tgt:
                            return ("int_tgt_diff", unit, f"at +{off:#x}")
                    else:
                        tgt = want_tgt - ((gw & 0x03FFFFFF) << 2)
                        if name in ext_map and ext_map[name] != tgt:
                            return ("sym_conflict", unit, name)
                        ext_map[name] = tgt
                elif r_type == 5:  # R_MIPS_HI16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"HI16 at +{off:#x}")
                    pair = (off, gw & 0xFFFF, ww & 0xFFFF)
                    pending_hi[sym_idx].append(pair)
                    last_hi[sym_idx] = pair
                elif r_type == 6:  # R_MIPS_LO16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"LO16 at +{off:#x}")
                    glo = gw & 0xFFFF
                    if glo >= 0x8000: glo -= 0x10000
                    wlo = ww & 0xFFFF
                    if wlo >= 0x8000: wlo -= 0x10000
                    hi_pairs = pending_hi[sym_idx] if pending_hi[sym_idx] else ([last_hi[sym_idx]] if sym_idx in last_hi else [])
                    if not hi_pairs:
                        return ("unpaired_lo16", unit, f"at +{off:#x}")
                    for _, ghi, whi in hi_pairs:
                        gval = (ghi << 16) + glo
                        wval = (whi << 16) + wlo
                        if st_shndx == text_idx:
                            if lo2 + gval != wval:
                                return ("int_hilo_diff", unit, f"at +{off:#x}")
                        elif is_local_sec:
                            sbase = wval - (st_val + gval)
                            if st_shndx in sec_va_map and sec_va_map[st_shndx] != sbase:
                                return ("sec_conflict", unit, sname(st_shndx))
                            sec_va_map[st_shndx] = sbase
                        else:
                            tgt = wval - gval
                            if name in ext_map and ext_map[name] != tgt:
                                return ("sym_conflict", unit, name)
                            ext_map[name] = tgt
                    pending_hi[sym_idx].clear()
                elif r_type == 7:  # R_MIPS_GPREL16
                    if (gw >> 16) != (ww >> 16):
                        return ("op_diff", unit, f"GPREL16 at +{off:#x}")
                    glo = gw & 0xFFFF
                    if glo >= 0x8000: glo -= 0x10000
                    wlo = ww & 0xFFFF
                    if wlo >= 0x8000: wlo -= 0x10000
                    if is_local_sec:
                        sbase = GP_FFX2 + wlo - (st_val + glo)
                        if st_shndx in sec_va_map and sec_va_map[st_shndx] != sbase:
                            return ("sec_conflict", unit, sname(st_shndx))
                        sec_va_map[st_shndx] = sbase
                    else:
                        tgt = GP_FFX2 + wlo - glo
                        if name in ext_map and ext_map[name] != tgt:
                            return ("sym_conflict", unit, name)
                        ext_map[name] = tgt
                else:
                    return ("unk_reloc", unit, f"type {r_type}")

        if any(pending_hi.values()):
            return ("dangling_hi16", unit, "")

        # Verify all referenced local sections!
        owned_secs = []  # (sec_name, va, size)
        cjt_vas = []     # jump table VAs emitted by gcc
        for sidx, sva in sec_va_map.items():
            if sidx not in sec_bytes:
                return ("nobits_sec", unit, sname(sidx))
            sn, sb = sec_bytes[sidx]
            if sn.startswith(".rodata.cjt"):
                if not (RODATA_START <= sva < RODATA_END):
                    return ("bad_cjt", unit, f"{sn}@{sva:#x}")
                cjt_vas.append(sva)
                continue
            if sn in sec_has_rel:
                return ("reloc_data_sec", unit, sn)
            foff = vaddr_to_file_off(sva)
            if foff is None:
                return ("bad_sec_va", unit, f"{sn}@{sva:#x}")
            orig_sb = ffx2_elf[foff:foff + len(sb)]
            if orig_sb != sb:
                return ("sec_bytes_diff", unit, f"{sn}@{sva:#x} ({len(sb):#x}B)")
            if sn == ".rodata":
                if not (RODATA_START <= sva and sva + len(sb) <= RODATA_END):
                    return ("sec_oob", unit, sn)
                # Ensure 8-byte aligned start or clean cut
                owned_secs.append((sn, sva, len(sb)))
            elif sn == ".lit4":
                if not (LIT4_START <= sva and sva + len(sb) <= LIT4_END):
                    return ("sec_oob", unit, sn)
                owned_secs.append((sn, sva, len(sb)))
            elif re.fullmatch(r"\.data(?:\.\w+)?", sn):
                if not (DATA_START <= sva and sva + len(sb) <= DATA_END):
                    return ("sec_oob", unit, sn)
                owned_secs.append((sn, sva, len(sb)))
            else:
                return ("unsupported_sec", unit, sn)

        defs = {}
        for name, st_val, _, st_bind, st_type, st_shndx in syms:
            if st_shndx == text_idx and st_bind == 1 and name:
                defs[name] = lo2 + st_val

        return ("ok", unit, src_rel, lo2, hi2, len(ffx2_func_list), defs, ext_map, extra_flags, ffx2_func_list, owned_secs, sorted(cjt_vas))
    finally:
        shutil.rmtree(tmp, True)


def extract_c_functions(src_text):
    """Split a C file into (preamble, [(func_name, start_pos, end_pos, text)]).
    Handles comments, strings, and nested braces accurately."""
    n = len(src_text)
    i = 0
    depth = 0
    funcs = []
    # Find all top-level { ... } blocks
    blocks = []
    in_str = None
    in_line_cmt = False
    in_blk_cmt = False
    blk_start = None
    while i < n:
        c = src_text[i]
        nxt = src_text[i + 1] if i + 1 < n else ""
        if in_line_cmt:
            if c == "\n":
                in_line_cmt = False
            i += 1
            continue
        if in_blk_cmt:
            if c == "*" and nxt == "/":
                in_blk_cmt = False
                i += 2
            else:
                i += 1
            continue
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
            i += 1
            continue
        if c == "/" and nxt == "/":
            in_line_cmt = True
            i += 2
            continue
        if c == "/" and nxt == "*":
            in_blk_cmt = True
            i += 2
            continue
        if c in ('"', "'"):
            in_str = c
            i += 1
            continue
        if c == "{":
            if depth == 0:
                blk_start = i
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and blk_start is not None:
                blocks.append((blk_start, i + 1))
                blk_start = None
        i += 1

    # Identify which top-level { ... } blocks are function definitions (not struct/union/enum/initializer)
    prev_end = 0
    first_func_pos = None
    for bstart, bend in blocks:
        # Check if followed by ';' -> struct/enum/array initializer, not a function!
        after = src_text[bend:bend + 40].lstrip()
        if after.startswith(";") or after.startswith(","):
            prev_end = bend
            continue
        # Look backwards from bstart to find the function signature start
        sig_region = src_text[prev_end:bstart]
        # Skip if '=' appears right before '{' (array/struct initializer)
        if sig_region.rstrip().endswith("="):
            prev_end = bend
            continue
        # Must end with ')' (parameter list)
        sstrip = sig_region.rstrip()
        if not sstrip.endswith(")"):
            prev_end = bend
            continue
        # Find the function name right before the matching '(' of parameter list
        pdepth = 0
        ppos = len(sstrip) - 1
        while ppos >= 0:
            if sstrip[ppos] == ")":
                pdepth += 1
            elif sstrip[ppos] == "(":
                pdepth -= 1
                if pdepth == 0:
                    break
            ppos -= 1
        if ppos <= 0:
            prev_end = bend
            continue
        before_paren = sstrip[:ppos].rstrip()
        m = re.search(r"([A-Za-z_]\w*)\s*$", before_paren)
        if not m:
            prev_end = bend
            continue
        fname = m.group(1)
        if fname in ("if", "for", "while", "switch", "sizeof", "__attribute__"):
            prev_end = bend
            continue
        # Walk back to start of declaration (after previous ';', '}', or '#...' line)
        decl_start = prev_end
        # Find the last ';' or '}' or preprocessor line before the function signature
        lines_before = src_text[prev_end:bstart]
        # Keep only from after the last ';' or preprocessor directive at top level
        cut_pos = 0
        for dm in re.finditer(r"(?:;|\n#[^\n]*)\s*\n", lines_before):
            cut_pos = dm.end()
        fstart = prev_end + cut_pos
        # Check if static inline (belongs in preamble, not a separate .text func)
        sig_head = src_text[fstart:bstart]
        if re.search(r"\binline\b", sig_head):
            prev_end = bend
            continue
        if first_func_pos is None:
            first_func_pos = fstart
        funcs.append((fname, fstart, bend, src_text[fstart:bend]))
        prev_end = bend

    preamble = src_text[:first_func_pos] if first_func_pos is not None else src_text
    return preamble, funcs


def verify_partial_tu(task):
    unit, src_rel, lo2, hi2, ffx2_func_list, matched_pairs, extra_flags, ffx2_elf = task
    # matched_pairs: list of (ffx_name, ffx2_name, va2, sz2)
    src_path = f"{FFX_DIR}/{src_rel}"
    if not os.path.exists(src_path) or not src_rel.endswith(".c") or in_skip_range(lo2, hi2):
        return None
    src_txt = open(src_path).read()
    if "INCLUDE_ASM" in src_txt or "INCLUDE_RODATA" in src_txt:
        return None
    # Strip any INCLUDE_HASM(...) lines from FFX source so pure C functions in the same TU can compile!
    if "INCLUDE_HASM" in src_txt:
        src_txt = re.sub(r'^\s*INCLUDE_HASM\([^\n]+\);\s*$', '', src_txt, flags=re.M)
    preamble, c_funcs = extract_c_functions(src_txt)
    c_func_map = {fn: txt for fn, _, _, txt in c_funcs}

    tmp = tempfile.mkdtemp()
    obj = os.path.join(tmp, "out.o")
    try:
        orig_c = os.path.join(tmp, "orig.c")
        open(orig_c, "w").write(src_txt)
        inc_local = f"-I{os.path.dirname(src_path)}"
        if unit.startswith("sdk/newlib/"):
            cmd = f"{CC} -c {orig_c} -o {obj} -O2 -G0 {extra_flags} {inc_local}"
        else:
            cmd = f"python3 tools/ccwrap.py {CC} {orig_c} {obj} {CFLAGS} {extra_flags} {inc_local} --target-literals"
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
        if r.returncode != 0:
            return None

        text, text_idx, syms, rels, sname, sec_bytes, sec_has_rel = parse_elf_o(obj)
        # Map global function symbol name -> (st_value, st_size) and st_value -> global name
        sym_funcs = {}
        off_to_global = {}
        for name, st_val, st_size, st_bind, st_type, st_shndx in syms:
            if st_shndx == text_idx and st_bind == 1 and name:
                if st_size > 0:
                    sym_funcs[name] = (st_val, st_size)
                off_to_global[st_val] = name

        rel_by_off = collections.defaultdict(list)
        for r_off, sym_idx, r_type in rels:
            rel_by_off[r_off].append((sym_idx, r_type))

        verified_funcs = {}  # va2 -> (ffx_name, ffx2_name, sz2, c_body, func_ext_map, func_cjt_vas)
        for ffx_name, ffx2_name, va2, sz2 in matched_pairs:
            if ffx_name not in sym_funcs or ffx_name not in c_func_map:
                continue
            f_off, f_sz = sym_funcs[ffx_name]
            if abs(f_sz - sz2) > 4:
                continue
            nwords = min(f_sz, sz2) // 4
            got_ws = struct.unpack_from(f"<{nwords}I", text, f_off)
            want_ws = struct.unpack_from(f"<{nwords}I", ffx2_elf, va2 - 0xFF000)

            pending_hi = collections.defaultdict(list)
            last_hi = {}
            f_ext = {}
            f_cjts = set()
            ok_f = True
            for i in range(nwords):
                off = f_off + i * 4
                gw, ww = got_ws[i], want_ws[i]
                if off not in rel_by_off:
                    if gw != ww:
                        ok_f = False
                        break
                    continue
                for sym_idx, r_type in rel_by_off[off]:
                    name, st_val, _, st_bind, st_type, st_shndx = syms[sym_idx]
                    is_cjt = (st_shndx != 0 and st_shndx != text_idx and st_shndx < 0xFF00
                              and sname(st_shndx).startswith(".rodata.cjt"))
                    if st_shndx != 0 and st_shndx != text_idx and not is_cjt:
                        ok_f = False
                        break
                    if st_shndx == text_idx:
                        if r_type == 4:
                            if (gw >> 26) != (ww >> 26):
                                ok_f = False; break
                            g_tgt_off = (gw & 0x03FFFFFF) << 2
                            want_tgt = ((ww & 0x03FFFFFF) << 2) | (va2 & 0xF0000000)
                            if f_off <= g_tgt_off < f_off + f_sz:
                                if va2 + (g_tgt_off - f_off) != want_tgt:
                                    ok_f = False; break
                            elif g_tgt_off in off_to_global:
                                callee = off_to_global[g_tgt_off]
                                if callee in f_ext and f_ext[callee] != want_tgt:
                                    ok_f = False; break
                                f_ext[callee] = want_tgt
                            else:
                                ok_f = False; break
                        else:
                            ok_f = False; break
                    elif r_type == 4:
                        if (gw >> 26) != (ww >> 26) or is_cjt:
                            ok_f = False; break
                        want_tgt = ((ww & 0x03FFFFFF) << 2) | (va2 & 0xF0000000)
                        tgt = want_tgt - ((gw & 0x03FFFFFF) << 2)
                        if name in f_ext and f_ext[name] != tgt:
                            ok_f = False; break
                        f_ext[name] = tgt
                    elif r_type == 5:
                        if (gw >> 16) != (ww >> 16):
                            ok_f = False; break
                        pair = (off, gw & 0xFFFF, ww & 0xFFFF)
                        pending_hi[sym_idx].append(pair)
                        last_hi[sym_idx] = pair
                    elif r_type == 6:
                        if (gw >> 16) != (ww >> 16):
                            ok_f = False; break
                        glo = gw & 0xFFFF
                        if glo >= 0x8000: glo -= 0x10000
                        wlo = ww & 0xFFFF
                        if wlo >= 0x8000: wlo -= 0x10000
                        hi_pairs = pending_hi[sym_idx] if pending_hi[sym_idx] else ([last_hi[sym_idx]] if sym_idx in last_hi else [])
                        if not hi_pairs:
                            ok_f = False; break
                        for _, ghi, whi in hi_pairs:
                            gval = (ghi << 16) + glo
                            wval = (whi << 16) + wlo
                            if is_cjt:
                                cjt_va = wval - (st_val + gval)
                                if not (RODATA_START <= cjt_va < RODATA_END):
                                    ok_f = False; break
                                f_cjts.add(cjt_va)
                            else:
                                tgt = wval - gval
                                if name in f_ext and f_ext[name] != tgt:
                                    ok_f = False; break
                                f_ext[name] = tgt
                        pending_hi[sym_idx].clear()
                    elif r_type == 7:
                        if (gw >> 16) != (ww >> 16) or is_cjt:
                            ok_f = False; break
                        glo = gw & 0xFFFF
                        if glo >= 0x8000: glo -= 0x10000
                        wlo = ww & 0xFFFF
                        if wlo >= 0x8000: wlo -= 0x10000
                        tgt = GP_FFX2 + wlo - glo
                        if name in f_ext and f_ext[name] != tgt:
                            ok_f = False; break
                        f_ext[name] = tgt
                    else:
                        ok_f = False; break
                if not ok_f:
                    break
            if ok_f and not any(pending_hi.values()):
                verified_funcs[va2] = (ffx_name, ffx2_name, sz2, c_func_map[ffx_name], f_ext, sorted(f_cjts))

        if not verified_funcs:
            return None
        tot_b = sum(v[2] for v in verified_funcs.values())
        if len(verified_funcs) < 2 and tot_b < 512:
            return None

        # Verify matched functions appear in the same relative order in FFX C source as in FFX-2
        c_pos = {fn_c: idx for idx, (fn_c, _, _, _) in enumerate(c_funcs)}
        ordered_matched = [verified_funcs[fa2][0] for _, fa2, _ in ffx2_func_list if fa2 in verified_funcs]
        # Keep longest strictly increasing subsequence in c_pos if any function is out of order
        prev_p = -1
        for _, fa2, _ in ffx2_func_list:
            if fa2 in verified_funcs:
                p = c_pos[verified_funcs[fa2][0]]
                if p <= prev_p:
                    del verified_funcs[fa2]
                else:
                    prev_p = p

        def make_sig_decl(c_txt):
            sig = c_txt[:c_txt.index("{")].strip()
            sl = [l for l in sig.splitlines() if not l.lstrip().startswith(("#", "/*", "*", "//"))]
            sc = " ".join(sl).strip()
            if sc and not re.search(r"\bstatic\b", sc) and not sc.startswith("extern"):
                return sc + ";"
            return ""

        def build_inplace(keep_names, include_asms=False):
            """Keep all non-function code (typedefs/structs/enums/inlines) in place;
            replace unmatched FFX functions with forward decls; optionally interleave INCLUDE_ASM."""
            # Map each kept FFX func -> list of INCLUDE_ASM lines to place right before it, plus trailing list
            before_map = collections.defaultdict(list)
            trailing = []
            if include_asms:
                pending = []
                for fn2, fa2, fs2 in ffx2_func_list:
                    if fa2 in verified_funcs and verified_funcs[fa2][0] in keep_names:
                        before_map[verified_funcs[fa2][0]] = pending
                        pending = []
                    else:
                        pending.append(f'INCLUDE_ASM("build/ee_asm/{unit}", {fn2});')
                trailing = pending

            parts = []
            cur = 0
            for fn_c, fstart, bend, c_txt in c_funcs:
                parts.append(src_txt[cur:fstart])
                if fn_c in keep_names:
                    if before_map[fn_c]:
                        parts.append("\n".join(before_map[fn_c]) + "\n\n")
                    parts.append(c_txt)
                else:
                    sd = make_sig_decl(c_txt)
                    if sd:
                        parts.append(sd + "\n")
                cur = bend
            parts.append(src_txt[cur:])
            if trailing:
                parts.append("\n" + "\n".join(trailing) + "\n")
            return "".join(parts)

        src_dir = os.path.dirname(src_path)
        inc_local = f"-I{src_dir}"
        test_c = os.path.join(tmp, "test.c")
        test_o = os.path.join(tmp, "test.o")

        for _attempt in range(2):
            if not verified_funcs:
                return None
            keep_names = {v[0] for v in verified_funcs.values()}
            open(test_c, "w").write(build_inplace(keep_names, include_asms=False))
            if unit.startswith("sdk/newlib/"):
                tcmd = f"{CC} -c {test_c} -o {test_o} -O2 -G0 {extra_flags} {inc_local}"
            else:
                tcmd = f"python3 tools/ccwrap.py {CC} {test_c} {test_o} {CFLAGS} {extra_flags} {inc_local}"
            tr = subprocess.run(tcmd, shell=True, capture_output=True, text=True)
            if tr.returncode != 0:
                return None

            t_text, t_tidx, t_syms, t_rels, _, _, _ = parse_elf_o(test_o)
            t_sym_funcs = {name: (st_val, st_size) for name, st_val, st_size, st_bind, _, st_shndx in t_syms
                           if st_shndx == t_tidx and st_bind == 1 and name and st_size > 0}
            t_rel_by_off = collections.defaultdict(list)
            for r_off, sym_idx, r_type in t_rels:
                t_rel_by_off[r_off].append((sym_idx, r_type))
            # Make sure no unexpected extra global functions were emitted into .text
            if set(t_sym_funcs.keys()) - keep_names:
                return None

            bad_vas = []
            defs = {}
            ext_map = {}
            cjt_vas = []
            for fa2, (ffx_name, ffx2_name, sz2, _, f_ext, f_cjts) in list(verified_funcs.items()):
                if ffx_name not in t_sym_funcs:
                    bad_vas.append(fa2); continue
                f_off, f_sz = t_sym_funcs[ffx_name]
                if abs(f_sz - sz2) > 4:
                    bad_vas.append(fa2); continue
                nwords = min(f_sz, sz2) // 4
                got_ws = struct.unpack_from(f"<{nwords}I", t_text, f_off)
                want_ws = struct.unpack_from(f"<{nwords}I", ffx2_elf, fa2 - 0xFF000)
                if any((f_off + i * 4) not in t_rel_by_off and got_ws[i] != want_ws[i] for i in range(nwords)):
                    bad_vas.append(fa2); continue
                if any(k in ext_map and ext_map[k] != v for k, v in f_ext.items()):
                    bad_vas.append(fa2); continue
                defs[ffx_name] = fa2
                ext_map.update(f_ext)
                cjt_vas.extend(f_cjts)
            if not bad_vas:
                break
            for va in bad_vas:
                del verified_funcs[va]
        else:
            return None

        tot_b = sum(v[2] for v in verified_funcs.values())
        if not verified_funcs or (len(verified_funcs) < 2 and tot_b < 512):
            return None

        keep_names = {v[0] for v in verified_funcs.values()}
        hybrid_src = build_inplace(keep_names, include_asms=True)
        return ("partial_ok", unit, f"src/{unit}.c", lo2, hi2, len(verified_funcs), tot_b, defs, ext_map, extra_flags, ffx2_func_list, hybrid_src, sorted(set(cjt_vas)))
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
        if len(p) >= 3 and int(p[1], 16) < int(p[2], 16):
            ffx_units.append((p[0], int(p[1], 16), int(p[2], 16)))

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

    # Index all FFX functions by unique signature (>= 6 insns) for partial TU discovery
    ffx_sig_idx = collections.defaultdict(list)
    for u, lo, hi in ffx_units:
        for n, a, s in unit_funcs[u]:
            sig = norm_words(ffx_elf, a - 0xFF000, s)
            if len(sig) >= 6:
                ffx_sig_idx[sig].append((u, n, a, s))
    ffx_uniq = {sig: v[0] for sig, v in ffx_sig_idx.items() if len(v) == 1}

    # Phase 1: Whole 100%-exact contiguous TUs
    whole_tasks = []
    whole_units_tried = set()
    for u, lo, hi in ffx_units:
        if u == "sdk/crt0":
            continue
        fs = unit_funcs[u]
        if not fs:
            continue
        src_rel = next((f"src/{u}{e}" for e in (".c", ".S") if os.path.exists(f"{FFX_DIR}/src/{u}{e}")), None)
        if not src_rel:
            continue
        sigs = [norm_words(ffx_elf, a - 0xFF000, s) for _, a, s in fs]
        ak = max(range(len(sigs)), key=lambda k: len(sigs[k]))
        if len(sigs[ak]) < 4:
            continue
        for idx2 in sig_to_idx2.get(sigs[ak], []):
            st2 = idx2 - ak
            if 0 <= st2 and st2 + len(fs) <= len(ffx2_funcs) and all(ffx2_sigs[st2 + k] == sigs[k] for k in range(len(fs))):
                f2s = ffx2_funcs[st2:st2 + len(fs)]
                lo2 = f2s[0][1]
                hi2 = ffx2_funcs[st2 + len(fs)][1] if st2 + len(fs) < len(ffx2_funcs) else 0x352D00
                whole_tasks.append((u, src_rel, lo2, hi2, f2s, cflags_for(u, extra), ffx2_elf))
                whole_units_tried.add(u)
                break

    print(f"Phase 1: Testing {len(whole_tasks)} whole exact TUs...")
    whole_res = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        for r in ex.map(verify_whole_tu, whole_tasks):
            if r is not None:
                whole_res.append(r)

    whole_ok = [r for r in whole_res if r[0] == "ok"]
    whole_errs = collections.Counter(r[0] for r in whole_res if r[0] != "ok")
    print(f"  Whole TUs passed: {len(whole_ok)} | Failures: {dict(whole_errs)}")

    # Accept non-overlapping, symbol-consistent, section-non-overlapping whole TUs
    whole_ok.sort(key=lambda r: r[3])
    accepted_whole = []
    global_syms = {}
    used_text_ranges = []
    used_data_ranges = []  # (sec_kind, lo, hi)
    for r in whole_ok:
        _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s, owned_secs, cjt_vas = r
        if any(lo2 < uhi and hi2 > ulo for ulo, uhi in used_text_ranges):
            continue
        # Check section overlaps
        sec_ok = True
        for sn, sva, ssz in owned_secs:
            kind = ".rodata" if sn == ".rodata" else (".lit4" if sn == ".lit4" else ".data")
            if any(k == kind and sva < ohi and sva + ssz > olo for k, olo, ohi in used_data_ranges):
                sec_ok = False
                break
        if not sec_ok:
            continue
        merged = dict(defs)
        bad = False
        for k, v in ext_map.items():
            if k in merged and merged[k] != v:
                bad = True; break
            merged[k] = v
        if not bad:
            for k, v in merged.items():
                if k in global_syms and global_syms[k] != v:
                    bad = True; break
        if bad:
            continue
        global_syms.update(merged)
        used_text_ranges.append((lo2, hi2))
        for sn, sva, ssz in owned_secs:
            kind = ".rodata" if sn == ".rodata" else (".lit4" if sn == ".lit4" else ".data")
            used_data_ranges.append((kind, sva, sva + ssz))
        accepted_whole.append(r)

    wf = sum(r[5] for r in accepted_whole)
    wb = sum(sum(f[2] for f in r[9]) for r in accepted_whole)
    print(f"  Accepted Whole TUs: {len(accepted_whole)} TUs, {wf:,} funcs, {wb:,} B ({wb/2411260*100:.2f}%)")

    # Phase 2: Partial TUs (function-level matching for remaining FFX TUs)
    accepted_whole_units = {r[1] for r in accepted_whole}
    unit_cand_matches = collections.defaultdict(list)
    for idx2, (n2, a2, s2) in enumerate(ffx2_funcs):
        if any(lo <= a2 < hi for lo, hi in used_text_ranges):
            continue
        sig = ffx2_sigs[idx2]
        if sig in ffx_uniq:
            u, n1, a1, s1 = ffx_uniq[sig]
            if u not in accepted_whole_units:
                unit_cand_matches[u].append((idx2, n1, n2, a2, s2))

    partial_tasks = []
    for u, ms in unit_cand_matches.items():
        if len(ms) < 2:
            continue
        src_rel = f"src/{u}.c"
        if not os.path.exists(f"{FFX_DIR}/{src_rel}"):
            continue
        ms.sort(key=lambda x: x[0])
        # Pick tightest cluster (median idx +/- 200)
        med = ms[len(ms) // 2][0]
        cl = [m for m in ms if abs(m[0] - med) <= 200]
        if len(cl) < 2:
            continue
        lo_idx, hi_idx = cl[0][0], cl[-1][0]
        if hi_idx - lo_idx > 300:
            continue
        f2s = ffx2_funcs[lo_idx:hi_idx + 1]
        lo2 = f2s[0][1]
        hi2 = ffx2_funcs[hi_idx + 1][1] if hi_idx + 1 < len(ffx2_funcs) else 0x352D00
        if any(lo2 < uhi and hi2 > ulo for ulo, uhi in used_text_ranges):
            continue
        pairs = [(n1, n2, a2, s2) for _, n1, n2, a2, s2 in cl]
        partial_tasks.append((u, src_rel, lo2, hi2, f2s, pairs, cflags_for(u, extra), ffx2_elf))

    print(f"Phase 2: Testing {len(partial_tasks)} partial-TU candidates...")
    partial_res = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        for r in ex.map(verify_partial_tu, partial_tasks):
            if r is not None:
                partial_res.append(r)

    partial_res.sort(key=lambda r: -r[6])  # greedily take largest matched-byte partial TUs first
    accepted_partial = []
    for r in partial_res:
        _, unit, src_rel, lo2, hi2, nf, nb, defs, ext_map, extra_flags, f2s, hybrid_src, cjt_vas = r
        if any(lo2 < uhi and hi2 > ulo for ulo, uhi in used_text_ranges):
            continue
        merged = dict(defs)
        bad = False
        for k, v in ext_map.items():
            if k in merged and merged[k] != v:
                bad = True; break
            merged[k] = v
        if not bad:
            for k, v in merged.items():
                if k in global_syms and global_syms[k] != v:
                    bad = True; break
        if bad:
            continue
        global_syms.update(merged)
        used_text_ranges.append((lo2, hi2))
        accepted_partial.append(r)

    pf = sum(r[5] for r in accepted_partial)
    pb = sum(r[6] for r in accepted_partial)
    print(f"  Accepted Partial TUs: {len(accepted_partial)} TUs, {pf:,} funcs, {pb:,} B ({pb/2411260*100:.2f}%)")
    print(f"\n=== TOTAL ROUND 2 VERIFIED ===")
    print(f"  TUs:       {len(accepted_whole) + len(accepted_partial)} ({len(accepted_whole)} full + {len(accepted_partial)} partial)")
    print(f"  Functions: {wf + pf:,} / {len(ffx2_funcs):,} ({(wf + pf)/len(ffx2_funcs)*100:.2f}%)")
    print(f"  Bytes:     {wb + pb:,} / 2,411,260 ({(wb + pb)/2411260*100:.2f}%)")

    if not apply_mode:
        print("\nTop 15 newly unlocked Whole TUs (with owned sections):")
        with_sec = [r for r in accepted_whole if r[10]]
        for r in sorted(with_sec, key=lambda x: -(x[4] - x[3]))[:15]:
            print(f"  {r[1]:38s}: {r[5]:3d} funcs | {r[4]-r[3]:6,} B | secs={[(s, hex(a), hex(sz)) for s, a, sz in r[10]]}")
        print("\nTop 15 Partial TUs:")
        for r in accepted_partial[:15]:
            print(f"  {r[1]:38s}: {r[5]:3d}/{len(r[10]):3d} funcs | {r[6]:6,} B | {r[3]:#010x}..{r[4]:#010x}")
        return

    # === APPLY MODE ===
    # Clean previously ported src/game and src/sdk (keeping src/sdk/newlib headers & mallocr.c)
    for d in ("src/game", "src/chunks"):
        if os.path.exists(d):
            # Preserve .h files under src/game
            for root, _, files in os.walk(d):
                for f in files:
                    if f.endswith((".c", ".S")):
                        os.remove(os.path.join(root, f))
    for root, _, files in os.walk("src/sdk"):
        for f in files:
            if f.endswith((".c", ".S")) and os.path.join(root, f) != "src/sdk/newlib/libc/stdlib/mallocr.c":
                os.remove(os.path.join(root, f))

    all_accepted = []  # (lo2, hi2, unit, src_rel, defs, extra_flags, f2s, owned_secs, cjt_vas)
    for r in accepted_whole:
        _, unit, src_rel, lo2, hi2, nfuncs, defs, ext_map, extra_flags, f2s, owned_secs, cjt_vas = r
        os.makedirs(os.path.dirname(src_rel), exist_ok=True)
        shutil.copy2(f"{FFX_DIR}/{src_rel}", src_rel)
        all_accepted.append((lo2, hi2, unit, src_rel, defs, extra_flags, f2s, owned_secs, cjt_vas))

    for r in accepted_partial:
        _, unit, src_rel, lo2, hi2, nf, nb, defs, ext_map, extra_flags, f2s, hybrid_src, cjt_vas = r
        os.makedirs(os.path.dirname(src_rel), exist_ok=True)
        open(src_rel, "w").write(hybrid_src)
        all_accepted.append((lo2, hi2, unit, src_rel, defs, extra_flags, f2s, [], cjt_vas))

    all_accepted.sort(key=lambda x: x[0])

    # Seed config/rodata_layout.txt with all C-owned jump tables so split_rodata.py assigns them cleanly
    cjt_seed = []
    for lo2, hi2, unit, src_rel, defs, extra_flags, f2s, owned_secs, cjt_vas in all_accepted:
        for va in cjt_vas:
            cjt_seed.append(f"jtbl jtbl_{va:08X} {unit} {va:#x}")
    open("config/rodata_layout.txt", "w").write("\n".join(cjt_seed) + ("\n" if cjt_seed else ""))

    # Write config/c_sections.tsv and config/c_lit4.json
    c_sec_lines = ["# unit\tsection\taddr\tsize"]
    c_lit4 = {}
    for lo2, hi2, unit, src_rel, defs, extra_flags, f2s, owned_secs, cjt_vas in all_accepted:
        for sn, sva, ssz in owned_secs:
            if sn == ".lit4":
                c_lit4[unit] = {"address": sva, "size": ssz}
            else:
                c_sec_lines.append(f"{unit}\t{sn}\t{sva:#010x}\t{ssz:#x}")
    open("config/c_sections.tsv", "w").write("\n".join(c_sec_lines) + "\n")
    if c_lit4:
        json.dump(c_lit4, open("config/c_lit4.json", "w"), indent=2)
    elif os.path.exists("config/c_lit4.json"):
        os.remove("config/c_lit4.json")

    # Write config/ffx_port_syms.ld
    defined_names = set()
    splat_to_real = {}
    for lo2, hi2, unit, src_rel, defs, extra_flags, f2s, _, _ in all_accepted:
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
    for lo2, hi2, unit, src_rel, defs, extra_flags, f2s, owned_secs, _ in all_accepted:
        if unit.startswith("sdk/newlib/"):
            uflag = extra.get(unit, "")
            if uflag and unit not in seen_cf:
                cflags_lines.append(f"{unit} {uflag}")
                seen_cf.add(unit)
        else:
            flags_parts = [extra_flags] if extra_flags else []
            if any(sn == ".rodata" for sn, _, _ in owned_secs):
                flags_parts.append("--target-literals")
            fstr = " ".join(flags_parts).strip()
            if fstr and unit not in seen_cf:
                cflags_lines.append(f"{unit} {fstr}")
                seen_cf.add(unit)
    open("config/cflags.txt", "w").write("\n".join(cflags_lines) + "\n")

    # Rebuild config/units.txt, src/chunks/*, config/SLES_518.15.yaml
    new_units = []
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
    for lo2, hi2, unit, *_ in all_accepted:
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

    os.makedirs("src/chunks", exist_ok=True)
    for uname, st, en, batch in new_units:
        if batch is not None:
            with open(f"src/{uname}.c", "w") as cf:
                cf.write('#include "common.h"\n\n')
                for fn, fa, fs in batch:
                    cf.write(f'INCLUDE_ASM("build/ee_asm/{uname}", {fn});\n')

    with open("config/units.txt", "w") as uf:
        uf.write("# unit\tstart\tend\n")
        for uname, st, en, _ in new_units:
            uf.write(f"{uname}\t{st:#010x}\t{en:#010x}\n")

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
    open("config/SLES_518.15.yaml", "w").write("\n".join(yaml_lines) + "\n")
    print(f"Applied {len(all_accepted)} TUs and {chunk_idx} remaining chunks!")


if __name__ == "__main__":
    main()
