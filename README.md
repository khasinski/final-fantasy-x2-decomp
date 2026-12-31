# Final Fantasy X-2 decompilation

A C reconstruction of Final Fantasy X-2 for PlayStation 2 (PAL, `SLES_518.15`).

## Progress

| Target | Matched | Total | Coverage |
|---|---|---|---|
| Main ELF (`SLES_518.15`) | 349,724 B (2,205 funcs, 282 TUs) | 2,411,260 B (12,589 funcs) | **14.50%** bytes / **17.52%** funcs |
| Battle-effect overlays (`group 0x11`, unique) | 269,520 B (671 units) | ~1,541,860 B | **17.48%** unique bytes |
| Battle-effect overlays (`group 0x11`, all 853 containers) | 9,359,396 B (20,450 placements in 671/853 containers) | ~31,440,000 B | **29.77%** total bytes |
| **Combined (unique code)** | **619,244 B** | **~3,953,120 B** | **15.66%** |

## Getting started

You need Python 3.11 or later, Docker, the original compilers (`ee-gcc2.9-991111-01`, `ee-gcc2.96`) and your own PAL game ISO (`SLES_518.15`).
See [docs/BUILD.md](docs/BUILD.md) for setup details. After that:

```sh
make image             # build the Docker image, once
make build             # split, compile and compare SLES_518.15 byte-for-byte
make extract-overlays  # extract all 853 group 0x11 battle-effect overlays from ISO
make verify-overlays   # compile and verify all ported overlay units byte-for-byte
```

## Checking a change

Replace a function's `INCLUDE_ASM` in `src/` with C.
Check it with `tools/m.sh <function>`, then run `tools/m.sh` for the full executable.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | C translation units for `SLES_518.15` (`INCLUDE_ASM` stubs and matched C) |
| `overlays/` | Decompiled group `0x11` battle-effect overlay C units, manifest, and verifier |
| `include/` | Shared types and assembly macros |
| `config/` | Splat config, linker script template, function/unit lists, symbol names |
| `tools/` | Build, splitting, comparison and analysis scripts |

## License

The code written for this project is under the [MIT License](LICENSE).
This repository contains no game data, proprietary SDK files or compiler binaries.
Final Fantasy X-2 and related trademarks and copyrights belong to Square Enix.
