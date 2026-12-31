#!/usr/bin/env python3
"""Generate build.ninja for SLES_518.15 (FFX-2 PAL).

Pipeline: splat -> asm/*.s (+ src/*.c as functions get matched) -> objects -> ld -> objcopy -> sha1 check.
Compiler: ee-gcc 2.9-991111-01, -O2 -G0.
Run the generated build inside the Docker image: `make build`.
"""
import glob, json, os, re
import ninja_syntax
from tools.ffxsyms import load_applied

CC = "tools/cc/ee-gcc2.9-991111-01/bin/ee-gcc"
CROSS = "mipsel-linux-gnu-"
CFLAGS = "-O2 -G0 -g0 -Iinclude -DINCLUDE_ASM_USE_MACRO_INC=0"
ASFLAGS = "-EL -march=r5900 -mabi=eabi -G0 -no-pad-sections -I include"

TEXT_START = 0x100000
DATA_START, DATA_END = 0x352D00, 0x482680
RODATA_START, RODATA_END = 0x482680, 0x498780
LIT4_START, LIT4_END = 0x49F000, 0x49F53C
BSS_END = 0x5CBFA8
# Loadable image: 0x100000..0x49F64C (includes LOAD 0 + 8-byte gap + LOAD 1 .lit4/.sdata)
ROM_SIZE = 0x39F64C

chunks = [l.split("\t")[0] for l in open("config/units.txt") if l.strip() and not l.startswith("#")]
chunk_set = set(chunks)
SOURCES = [c for c in sorted(glob.glob("src/**/*.[cS]", recursive=True))
           if os.path.relpath(c, "src")[:-2] in chunk_set]
SOURCE = {os.path.relpath(c, "src")[:-2]: c for c in SOURCES}
_srcs = set(SOURCE)
if _srcs != chunk_set:
    raise SystemExit(
        f"configure.py: src/ and config/units.txt disagree: "
        f"only in units {sorted(chunk_set - _srcs)[:5]}"
    )

text_inputs = []
for chunk in chunks:
    text_inputs.append(f"        build/{SOURCE[chunk]}.o(.text)")
    if chunk == "sdk/newlib/libm/math/wf_sqrt":
        # Original archive leaves 8 zero bytes of 16-byte alignment after sqrtf (0x32e920).
        text_inputs.append("        . = 0x32e920 - 0x100000;")
    if chunk == "sdk/newlib/libc/stdlib/reallocr":
        # Original archive leaves 8 zero bytes of 16-byte alignment before libkernl (0x34a500).
        text_inputs.append("        . = 0x34a500 - 0x100000;")
text_objs = "\n".join(text_inputs)

# Whole input sections replace their exact ranges in the PAL split (unit section addr size).
OWNED_SECTIONS = []
if os.path.exists("config/c_sections.tsv"):
    for line in open("config/c_sections.tsv"):
        if not line.strip() or line.startswith("#"):
            continue
        unit, section, addr, size = line.split()[:4]
        OWNED_SECTIONS.append((unit, section, int(addr, 0), int(size, 0)))
OWNED_SECTIONS.sort(key=lambda n: n[2])

# Explicit ownership of compiler-emitted literal blocks, verified by ccwrap.
C_RODATA = json.load(open("config/c_rodata.json")) if os.path.exists("config/c_rodata.json") else {}
C_PIECES = {}
C_SKIP_PIECES = set()
for _unit, _v in C_RODATA.items():
    _plist = _v["piece"] if isinstance(_v["piece"], list) else [_v["piece"]]
    C_PIECES[_plist[0]] = (_unit, _v)
    C_SKIP_PIECES.update(_plist[1:])

# Explicit ownership of compiler-emitted .lit4 blocks (-G4/-G8), verified by ccwrap.
C_LIT4 = json.load(open("config/c_lit4.json")) if os.path.exists("config/c_lit4.json") else {}
LIT4_GAPS = []


def lit4_objs():
    if not C_LIT4:
        return "        build/asm/data/lit4.data.s.o(.data)"
    items = sorted(((v["address"], v["size"], unit) for unit, v in C_LIT4.items()))
    out, cur = [], LIT4_START
    for addr, size, unit in items:
        assert addr >= cur, f"configure.py: overlapping c_lit4 at {addr:#x} for {unit}"
        if addr > cur:
            gap_s = f"build/lit4_gap_{cur:06x}.s"
            os.makedirs("build", exist_ok=True)
            with open(gap_s, "w") as gf:
                gf.write(f'.section .data, "wa"\n.incbin "baserom/SLES_518.15", {cur - 0xFD000:#x}, {addr - cur:#x}\n')
            LIT4_GAPS.append(gap_s)
            out.append(f"        . = {cur:#x} - {LIT4_START:#x};\n        build/{gap_s}.o(.data)")
        out.append(f"        . = {addr:#x} - {LIT4_START:#x};\n        build/src/{unit}.c.o(.lit4)")
        cur = addr + size
    if cur < LIT4_END:
        gap_s = f"build/lit4_gap_{cur:06x}.s"
        os.makedirs("build", exist_ok=True)
        with open(gap_s, "w") as gf:
            gf.write(f'.section .data, "wa"\n.incbin "baserom/SLES_518.15", {cur - 0xFD000:#x}, {LIT4_END - cur:#x}\n')
        LIT4_GAPS.append(gap_s)
        out.append(f"        . = {cur:#x} - {LIT4_START:#x};\n        build/{gap_s}.o(.data)")
    return "\n".join(out)


CUT = {}
ADDR_RX = re.compile(r"/\* [0-9A-F]+ ([0-9A-F]{8})")


def cut(path, base, ranges):
    """Write the parts of a splat data/rodata file that lie in ranges to build/cut/."""
    out = [(lo, f"build/cut/{os.path.basename(path)[:-2]}_{lo:08X}.s") for lo, hi in ranges]
    CUT[path] = [f for _, f in out]
    deps_t = [path, "configure.py"] + (["config/c_sections.tsv"] if os.path.exists("config/c_sections.tsv") else [])
    newest = max(os.path.getmtime(f) for f in deps_t)
    if all(os.path.exists(f) and os.path.getmtime(f) > newest for _, f in out):
        return out
    lines = open(path).read().split("\n")
    first = next(i for i, l in enumerate(lines) if l.startswith((".org", "nonmatching")))
    os.makedirs("build/cut", exist_ok=True)
    cursor = first
    for (lo, hi), (_, name) in zip(ranges, out):
        res, label, open_labels = lines[:first], [], set()
        if lo % 4:
            res.append(".align 0")
        first_address = True
        while cursor < len(lines):
            l = lines[cursor]
            m = ADDR_RX.search(l)
            if m:
                address = int(m[1], 16)
                if address >= hi:
                    break
                if lo <= address:
                    if (first_address and address > lo) or (lo % 8 and any(x.startswith(".align") for x in label)):
                        res.append(f".org {address - lo:#x}")
                        label = [x for x in label if not x.startswith(".align")]
                    first_address = False
                    res += label + [l]
                    open_labels.update(x.split()[1] for x in label if x.startswith("dlabel"))
                label = []
            elif l.startswith((".align", "nonmatching", "dlabel")):
                label.append(l)
            elif l.startswith("enddlabel"):
                if l.split()[1] in open_labels:
                    res.append(l)
            elif l.startswith(".org"):
                offset = int(l.split()[1], 16) + base - lo
                if 0 <= offset < hi - lo:
                    res.append(f".org {offset:#x}")
            cursor += 1
        content = "\n".join(res) + "\n"
        if not os.path.exists(name) or open(name).read() != content:
            open(name, "w").write(content)
    return out


def around(section, lo, hi):
    rest, inside, start = [], [], lo
    for unit, name, address, size in OWNED_SECTIONS:
        if name == section and lo < address + size and address < hi:
            if address >= start:
                inside.append((address, unit))
            if address - lo >= 8:
                rest.append((lo, address))
            lo = address + size
    if lo == start or hi - lo >= 8:
        rest.append((lo if lo == start else (lo + 7) & ~7, hi))
    return rest, inside


def data_objs():
    rest, parts, seen = [], {}, set()
    start = DATA_START
    for unit, section, addr, size in OWNED_SECTIONS:
        if section == ".rodata":
            continue
        if (not re.fullmatch(r"\.data(?:\.\w+)?", section) or (unit, section) in seen
                or addr < start or size <= 0 or addr + size > DATA_END):
            raise ValueError(f"Invalid PAL data placement: {unit} {section} {addr:#x} {size:#x}")
        seen.add((unit, section))
        if start < addr:
            rest.append((start, addr))
        start = addr + size
        parts[addr] = (f"build/{SOURCE[unit]}.o({section})", size)
    if not parts:
        return "        build/asm/data/data.data.s.o(.data)"
    if start < DATA_END:
        rest.append((start, DATA_END))
    for addr, path in cut("asm/data/data.data.s", DATA_START, rest):
        parts[addr] = (f"build/{path}.o(.data)", None)
    lines = []
    for addr, (obj, size) in sorted(parts.items()):
        lines.append(f"        . = {addr:#x} - {DATA_START:#x};")
        lines.append(f"        {obj}")
    return "\n".join(lines)


def rodata_input(address, obj):
    lines = [f"        . = {address:#x} - {RODATA_START:#x};"]
    unit = obj.removeprefix("build/src/").removesuffix(".c.o")
    if unit in C_RODATA:
        literal = C_RODATA[unit]
        assert literal["address"] == address
        for symbol, offset in literal["symbols"].items():
            lines.append(f"        {APPLIED.get(symbol, symbol)} = . + {offset:#x};")
    lines.append(f"        {obj}(.rodata)")
    return "\n".join(lines)


def rodata_objs():
    """.rodata in original order: blob pieces, and each jump table either from its INCLUDE_RODATA
    section (function still asm) or from the chunk's own .rodata (function is C: gcc emitted it)."""
    src = {c: open(SOURCE[c]).read() for c in chunks}
    out, nown = [], {}
    layout = [l.split() for l in open("config/rodata_layout.txt")]
    ends = [int(f[-1], 16) for f in layout[1:]] + [RODATA_END]
    for f, end in zip(layout, ends):
        rest, inside = around(".rodata", int(f[-1], 16), end)
        if inside or rest != [(int(f[-1], 16), end)]:
            parts = [(a, f"build/{SOURCE[u]}.o") for a, u in inside]
            if f[0] == "piece":
                parts += [(a, f"build/{c}.o") for a, c in cut(f"asm/data/rodata/{f[1]}.s", int(f[2], 16), rest)]
            out += [rodata_input(a, o) for a, o in sorted(parts)]
            continue
        if f[0] == "piece":
            if f[1] in C_SKIP_PIECES:
                continue
            if f[1] in C_PIECES:
                unit, literal = C_PIECES[f[1]]
                assert int(f[2], 16) == literal["address"]
                out.append(rodata_input(literal["address"], f"build/src/{unit}.c.o"))
            else:
                out.append(f"        . = {f[2]} - {RODATA_START:#x};\n        build/asm/data/rodata/{f[1]}.s.o(.rodata)")
            continue
        _, tbl, chunk, addr = f
        if re.search(r'\bINCLUDE_RODATA\("[^"\n]+",\s*' + re.escape(tbl) + r'\)', src[chunk]):
            out.append(f"        . = {addr} - {RODATA_START:#x};\n        build/src/{chunk}.c.o(.rodata.{tbl})")
        else:
            k = nown.get(chunk, 0)
            nown[chunk] = k + 1
            out.append(f"        . = {addr} - {RODATA_START:#x};\n        build/src/{chunk}.c.o(.rodata.cjt{k})")
    return "\n".join(out)


names = load_applied()
APPLIED = {row["old"]: row["new"] for row in names}

os.makedirs("build", exist_ok=True)
text_aliases = []
functions = [(name, int(addr, 0), int(size, 0)) for name, addr, size in
             map(str.split, open("config/funcs.txt"))]
with open("build/pal_externals.ld", "w") as external:
    if os.path.exists("config/undefined_syms_auto.txt"):
        for line in open("config/undefined_syms_auto.txt"):
            if not line.strip() or line.startswith("//") or line.startswith("/*"):
                continue
            external.write(line)
    if os.path.exists("config/undefined_funcs_auto.txt"):
        for line in open("config/undefined_funcs_auto.txt"):
            if not line.strip() or line.startswith("//") or line.startswith("/*"):
                continue
            label, _, value = line.split()
            address = int(value.rstrip(";"), 0)
            if TEXT_START <= address < DATA_START:
                owners = [(name, start) for name, start, size in functions if start <= address < start + size]
                if owners:
                    owner = owners[0]
                    text_aliases.append(f"        {label} = {owner[0]} + {address - owner[1]:#x};")
                else:
                    external.write(line)
            else:
                external.write(line)

with open("build/pal_data.ld", "w") as data_symbols:
    for row in names:
        if row["kind"] == "data":
            data_symbols.write(f'PROVIDE({row["new"]} = {row["old"]});\n')

open("config/SLES_518.15.link.ld", "w").write(
    open("config/SLES_518.15.link.ld.in").read()
    .replace("@TEXT_OBJS@", text_objs)
    .replace("@TEXT_ALIASES@", "\n".join(text_aliases))
    .replace("@RODATA_OBJS@", rodata_objs())
    .replace("@DATA_OBJS@", data_objs())
    .replace("@LIT4_OBJS@", lit4_objs())
)

EXTRA = {}
if os.path.exists("config/cflags.txt"):
    for l in open("config/cflags.txt"):
        if l.strip() and not l.startswith("#"):
            k, _, v = l.strip().partition(" ")
            EXTRA[k] = v


def extra(unit):
    return " ".join(v for k, v in EXTRA.items() if k == unit or (k.endswith("/") and unit.startswith(k)))


n = ninja_syntax.Writer(open("build.ninja", "w"))
n.variable("ld_script", "config/SLES_518.15.link.ld")
n.rule("as", command=f"{CROSS}as {ASFLAGS} $in -o $out", description="as $in")
# the period as writes a symtab modern ld rejects; objcopy rewrites it
n.rule("cc", command=f"python3 tools/ccwrap.py $cc $in $out {CFLAGS} $extra && {CROSS}objcopy $strip $out $out", description="cc $in")
n.rule("newlib", command=f"{CC} -c $in -o $out -O2 -G0 $extra && {CROSS}objcopy $strip $out $out", description="newlib $in")
port_ld = "-T config/ffx_port_syms.ld " if os.path.exists("config/ffx_port_syms.ld") else ""
n.rule("ld", command=f"{CROSS}ld -EL -T $ld_script -T build/pal_data.ld {port_ld}-Map $map --no-check-sections -o $out",
       description="ld $out")
n.rule("rom", command=f"{CROSS}objcopy -O binary $in $out && truncate -s {ROM_SIZE} $out",
       description="rom $out")
n.rule("check", command="python3 tools/check.py $in", description="sha1 check")

objs = []
for s in sorted(glob.glob("asm/**/*.s", recursive=True)):
    if s in {f"asm/data/rodata/{piece}.s" for piece in (set(C_PIECES) | C_SKIP_PIECES)}:
        continue
    if C_LIT4 and s == "asm/data/lit4.data.s":
        continue
    if s.startswith(("asm/nonmatchings/", "asm/matchings/")):
        continue
    if s in CUT:
        continue
    o = f"build/{s}.o"
    n.build(o, "as", s)
    objs.append(o)

for s in sorted(f for fs in CUT.values() for f in fs):
    o = f"build/{s}.o"
    n.build(o, "as", s)
    objs.append(o)

for gap_s in LIT4_GAPS:
    o = f"build/{gap_s}.o"
    n.build(o, "as", gap_s, implicit=["baserom/SLES_518.15"])
    objs.append(o)

DATA_OWNERS = {u for u, sec, _, _ in OWNED_SECTIONS if sec != ".rodata"}
NEWLIB_DEPS = sorted(glob.glob("src/sdk/newlib/**/*.h", recursive=True)) + (
    ["src/sdk/newlib/libc/stdlib/mallocr.c"] if os.path.exists("src/sdk/newlib/libc/stdlib/mallocr.c") else []
)
for stem, c in sorted(SOURCE.items()):
    o = f"build/{c}.o"
    strip_flags = "" if stem in DATA_OWNERS else "-R .data -R .data.*"
    if stem.startswith("sdk/newlib/"):
        n.build(
            o,
            "newlib",
            c,
            implicit=[d for d in NEWLIB_DEPS if d != c] + ["config/cflags.txt"],
            variables={"extra": extra(stem), "strip": strip_flags},
        )
        objs.append(o)
        continue
    deps = ["include/ee_labels.inc"] + glob.glob("include/*.h") + glob.glob("include/ffx/*.h") + glob.glob("include/ffx2/*.h")
    deps += glob.glob(os.path.join(os.path.dirname(c), "*.h"))
    source = open(c).read()
    folders = set(re.findall(r'INCLUDE_(?:ASM|RODATA)\("([^"]+)"', source))
    folders.update("build/ee_hasm/" + name for name in re.findall(r'INCLUDE_HASM\("([^"]+)"', source))
    for folder in folders:
        deps += glob.glob(f"{folder}/**/*.s", recursive=True)
    if "-Btools/cc/ee-as-delay/" in extra(stem):
        deps.append("tools/cc/ee-as-delay/as")
    if "-Btools/cc/ee-as-delay-r5900/" in extra(stem):
        deps.append("tools/cc/ee-as-delay-r5900/as")
    n.build(
        o,
        "cc",
        c,
        implicit=deps + ["config/cflags.txt", "tools/ccwrap.py"] + (["config/c_rodata.json"] if C_RODATA else []),
        variables={"extra": extra(stem), "cc": CC, "strip": strip_flags},
    )
    objs.append(o)

for b in sorted(glob.glob("assets/*.bin")):
    wrap = f"build/{b}.s"
    os.makedirs(os.path.dirname(wrap), exist_ok=True)
    with open(wrap, "w") as f:
        f.write(f'.section .data\n.incbin "{b}"\n')
    o = f"build/{b}.o"
    n.build(o, "as", wrap, implicit=[b])
    objs.append(o)

n.build(
    "build/SLES_518.15.elf",
    "ld",
    objs,
    implicit=["config/SLES_518.15.link.ld", "build/pal_data.ld", "build/pal_externals.ld"]
    + (["config/ffx_port_syms.ld"] if os.path.exists("config/ffx_port_syms.ld") else []),
    variables={"map": "build/SLES_518.15.map"},
)
n.build("build/SLES_518.15.rom", "rom", "build/SLES_518.15.elf")
n.build("check", "check", "build/SLES_518.15.rom", implicit_outputs=[])
n.default("check")
