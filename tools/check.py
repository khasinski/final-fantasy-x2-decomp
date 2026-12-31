#!/usr/bin/env python3
"""Compare the rebuilt loadable image with the original ELF's LOAD segments."""
import hashlib, struct, sys

orig = open("baserom/SLES_518.15", "rb").read()
# SLES_518.15 has two non-empty LOAD segments:
#   LOAD 0: file 0x001000..0x39fff8 -> vram 0x00100000..0x0049eff8 (.text/.data/.rodata/.vutext/.gcc_except_table)
#   gap:    8 zero bytes            -> vram 0x0049eff8..0x0049f000
#   LOAD 1: file 0x3a2000..0x3a264c -> vram 0x0049f000..0x0049f64c (.lit4/.sdata)
want = orig[0x001000:0x39fff8] + b"\x00" * 8 + orig[0x3a2000:0x3a264c]
got = open(sys.argv[1], "rb").read()
if got == want:
    print(f"OK  {hashlib.sha1(got).hexdigest()}  ({len(got):#x} bytes)")
    sys.exit(0)
print(f"MISMATCH: built {len(got):#x} bytes, expected {len(want):#x}")
for i in range(min(len(got), len(want))):
    if got[i] != want[i]:
        print(f"first diff at rom+{i:#x} (vram {0x100000 + i:#x}): got {got[i]:02x} want {want[i]:02x}")
        break
sys.exit(1)
