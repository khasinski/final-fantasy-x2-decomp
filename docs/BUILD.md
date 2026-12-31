# Building

Requires Python 3.11 or later (the tools are started with `python3 -P`), Docker and a PAL game ISO (`SLES_518.15`).
Download `ee-gcc2.9-991111-01` from
[decompme/compilers](https://github.com/decompme/compilers/releases) and unpack it into
`tools/cc/ee-gcc2.9-991111-01/`.

Run from the repository root:

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
mkdir -p baserom
.venv/bin/python -P tools/extract_iso.py "/path/to/Final Fantasy X-2 (Europe, Australia).iso"
make image
make build
```

## Checking a change

Replace a function's `INCLUDE_ASM` in `src/` with C.
Check it with `tools/m.sh <function>`, then run `tools/m.sh` for the full executable.
