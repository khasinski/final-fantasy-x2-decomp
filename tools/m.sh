#!/bin/sh
# Rebuild and diff function(s):   tools/m.sh func_00100118 [func_...]
# Run from the repo root on the host; builds happen inside the docker image.
# With no args it just builds and runs the whole-image check.
cd "$(dirname "$0")/.." || exit 1
docker run --rm --network none -v "$PWD":/work ffx2-decomp sh -c '
  python3 tools/eeasm.py asm/nonmatchings build/ee_asm &&
  python3 configure.py &&
  ninja -k 0 -j4 build/SLES_518.15.rom 2>&1 | grep -v "Warning:\|Assembler messages\|bfd assertion\|^\[" ;
  '"$([ $# -gt 0 ] && echo "python3 tools/fdiff.py $*" || echo "ninja 2>&1 | tail -2")"
