#!/usr/bin/env python3
"""Report verified decompilation progress for SLES_518.15 (FFX-2 PAL)."""
import collections
import os
import re


def main():
    units = [
        (u, int(lo, 16), int(hi, 16))
        for u, lo, hi in (
            l.split()[:3]
            for l in open("config/units.txt")
            if l.strip() and not l.startswith("#")
        )
    ]
    funcs = [
        (n, int(a, 16), int(s, 16))
        for n, a, s in (l.split() for l in open("config/funcs.txt"))
    ]
    tot_f = len(funcs)
    tot_b = sum(s for _, _, s in funcs)

    full_tus = 0
    partial_tus = 0
    mf = 0
    mb = 0
    by_cat = collections.defaultdict(lambda: [0, 0, 0])

    for u, lo, hi in units:
        if u.startswith("chunks/"):
            continue
        src_path = f"src/{u}.c" if os.path.exists(f"src/{u}.c") else f"src/{u}.S"
        txt = open(src_path).read()
        inc_set = set(re.findall(r'INCLUDE_ASM\("[^"]+",\s*(\w+)\);', txt))
        ufs = [f for f in funcs if lo <= f[1] < hi]
        m_ufs = [f for f in ufs if f[0] not in inc_set]
        if inc_set:
            partial_tus += 1
        else:
            full_tus += 1
        mf += len(m_ufs)
        ub = sum(f[2] for f in m_ufs)
        mb += ub
        cat = "/".join(u.split("/")[:2])
        by_cat[cat][0] += 1
        by_cat[cat][1] += len(m_ufs)
        by_cat[cat][2] += ub

    print(f"SLES_518.15 (FFX-2 PAL) Decompilation Progress")
    print(f"  Real TUs:  {full_tus + partial_tus} ({full_tus} full + {partial_tus} partial)")
    print(f"  Functions: {mf:,} / {tot_f:,} ({mf / tot_f * 100:.2f}%)")
    print(f"  Bytes:     {mb:,} / {tot_b:,} ({mb / tot_b * 100:.2f}%)")
    print()
    for cat, (nt, nf, nb) in sorted(by_cat.items(), key=lambda x: -x[1][2]):
        print(f"  {cat:22s}: {nt:3d} TUs | {nf:4d} funcs | {nb:7,} B ({nb / tot_b * 100:5.2f}%)")


if __name__ == "__main__":
    main()
