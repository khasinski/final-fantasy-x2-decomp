#!/usr/bin/env python3
"""Extract all group 0x11 battle-effect overlays from the FFX-2 PAL ISO into build/overlay-audit/."""
import json
import os
from pathlib import Path
import struct
import sys

BASE = 0x01B00000
MAX_SIZE = 0x02000000 - BASE


def decode(b, limit=None):
    kind = b[0]
    expected = struct.unpack_from("<I", b, 1)[0]
    if kind == 0:
        return b[5:5 + (min(expected, limit) if limit else expected)]
    if kind not in (1, 2):
        raise ValueError(f"Unknown compression kind {kind}")
    out = bytearray()
    p = 5
    while True:
        c = b[p]
        p += 1
        if c == 0:
            break
        if c < 126:
            out.extend(b[p:p + c])
            p += c
        elif c == 126:
            n = b[p] + 4
            v = b[p + 1]
            p += 2
            out.extend(bytes([v]) * n)
        elif c == 127:
            n = struct.unpack_from("<H", b, p)[0]
            v = b[p + 2]
            p += 3
            out.extend(bytes([v]) * n)
        else:
            n = (((c >> 3) & 15) if kind == 1 else ((c >> 4) & 7)) + 3
            dist = ((c & (7 if kind == 1 else 15)) << 8) + b[p] + 1
            p += 1
            for _ in range(n):
                out.append(out[-dist] if len(out) >= dist else 0)
        if limit and len(out) >= limit:
            return bytes(out[:limit])
    assert len(out) == expected, (len(out), expected)
    return bytes(out)


def main():
    iso_path = sys.argv[1] if len(sys.argv) > 1 else "baserom/Final Fantasy X-2 (Europe, Australia).iso"
    out_dir = Path(sys.argv[2] if len(sys.argv) > 2 else "build/overlay-audit")
    out_dir.mkdir(parents=True, exist_ok=True)

    with open(iso_path, "rb") as iso:
        iso.seek(279 * 2048)
        meta = struct.unpack("<12I", iso.read(48))
        if meta[:8] != (1, 2, 279, 50, 280, 131072, 344, 130):
            raise ValueError(f"Unexpected FFX-2 disc table header: {meta[:8]}")
        iso.seek(280 * 2048)
        fat = struct.unpack("<32768I", iso.read(131072))
        iso.seek(344 * 2048)
        groups = struct.unpack("<65h", iso.read(130))

        first = groups[0x11]
        last = min(n for n in groups if n > first)
        catalogue = []
        for idx in range(first, last):
            row = fat[idx]
            if row & 0x800000:
                continue
            start = row & 0x3FFFFF
            size = ((fat[idx + 1] & 0x3FFFFF) - start) * 2048 - (row >> 24) * 8
            if size <= 0:
                continue
            iso.seek(start * 2048)
            raw = iso.read(size)
            if row & 0x400000:
                expected = struct.unpack_from("<I", raw, 1)[0]
                raw = decode(raw, expected + 1)
            if len(raw) < 64:
                continue
            hdr = struct.unpack_from("<16I", raw)
            if sum(BASE + 64 <= v < 0x02000000 and (v & 3) == 0 for v in hdr) < 3:
                continue
            out_path = out_dir / f"overlay-group11-file{idx:05d}.bin"
            out_path.write_bytes(raw)
            code_end = hdr[7] - BASE
            if not (0x100 < code_end <= len(raw)):
                code_end = len(raw) // 4 * 4
            catalogue.append({
                "cid": idx,
                "index": idx - first,
                "size": len(raw),
                "code_end": code_end,
                "path": out_path.as_posix(),
            })

    (out_dir / "catalogue.json").write_text(json.dumps(catalogue, indent=2) + "\n")
    print(f"Extracted {len(catalogue)} group 0x11 overlays into {out_dir}/")


if __name__ == "__main__":
    main()
