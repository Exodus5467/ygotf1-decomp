#!/usr/bin/env python3
"""Post-process a splat linker script so the data layout matches the Metrowerks link:
 1. inside the DATA block, order input sections by their original file offset (from the yaml),
 2. the C objects' .rodata is merged right after their .data (the original modules have no .rodata).
usage: VERSION=jp|us|eu fix_ld.py config/<version>/MODULE.yaml build/<version>/MODULE.ld"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import version as V
_DERIVED = V.VERSION != "us"  # addresses mapped from the US tables (tools/region_gen.py)
SYMDIR, ELFDIR = V.SYMDIR, V.ELFDIR
yaml, ld = sys.argv[1], sys.argv[2]
order = {}  # object basename -> offset
for line in open(yaml):
    m = re.match(r"\s*-\s*\[0x([0-9A-Fa-f]+),\s*(\S+),\s*([\w/]+)\]", line)
    if m:
        order[m.group(3)] = int(m.group(1), 16)
text = open(ld).read()

# --- TEXT block: a C file split by `@asm` ranges appears several times as `obj(.text)`; replace each
# occurrence by that range's functions as `obj(.text.<func>)` (sections renamed by tools/rename_sections.py)
import glob as _glob, os as _os
module = _os.path.basename(yaml)[:-5]
# C objects are build/<v>/src/<module>/<id>.c.o, the id possibly with folders (tools/srcfiles.py)
SRC = "/src/" + re.escape(module) + "/"
subs = []  # (offset, type, name) of the code segment's subsegments
seg_off = seg_vram = None
for line in open(yaml):
    m = re.match(r"\s*start:\s*0x([0-9A-Fa-f]+)", line)
    if m and seg_off is None: seg_off = int(m.group(1), 16)
    m = re.match(r"\s*vram:\s*0x([0-9A-Fa-f]+)", line)
    if m and seg_vram is None: seg_vram = int(m.group(1), 16)
    m = re.match(r"\s*-\s*\[0x([0-9A-Fa-f]+),\s*(\w+),\s*([\w/]+)\]", line)
    if m: subs.append((int(m.group(1), 16), m.group(2), m.group(3)))
subs.sort()
funcs = {}
for line in open(f"{SYMDIR}/{module}.txt"):
    m = re.match(r"(\w+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:func", line)
    if m: funcs[int(m.group(2), 16)] = m.group(1)
c_count = {}
for k, (off, typ, nm) in enumerate(subs):
    if typ != "c": continue
    c_count[nm] = c_count.get(nm, 0) + 1
# a GCC object (`// @cc gcc`) emits its functions in source order, which is not always the address order (libgcc2.c):
# always place it function by function
def is_gcc(nm):
    p = f"src/{module}/{nm}.c"
    return _os.path.exists(p) and any(l.startswith("// @cc gcc") for l in open(p).readlines()[:20])
# ... unless it is built as one section (`-fno-function-sections` on its marker: an object with aligned labels, whose
# alignment counts from the object's start, libc_reent.c): then it is linked whole, as `obj(.text .text.*)`
def is_whole(nm):
    p = f"src/{module}/{nm}.c"
    return is_gcc(nm) and any(l.startswith("// @cc gcc") and "-fno-function-sections" in l for l in open(p).readlines()[:20])
per_func = {n for n, c in c_count.items() if (c > 1 or is_gcc(n)) and not is_whole(n)}
if per_func:
    for k, (off, typ, nm) in enumerate(subs):
        if typ != "c" or nm not in per_func: continue
        lo = seg_vram + off - seg_off
        hi = seg_vram + (subs[k + 1][0] - seg_off) if k + 1 < len(subs) else 1 << 32
        names = [funcs[a] for a in sorted(funcs) if lo <= a < hi]
        pat = re.compile(rf"^(\s*)(\S*/{re.escape(nm)}\.c\.o)\(\.text\);?\s*$", re.M)
        mm = pat.search(text)
        if not mm: raise SystemExit(f"fix_ld: {nm}.c.o(.text) not found for subsegment {k}")
        repl = "\n".join(f"{mm.group(1)}{mm.group(2)}(.text.{f});" for f in names)
        # a subsegment that starts on a 16-byte boundary: the original object there (an SDK library, e.g.
        # sceDeflateDecompress) was 16-aligned; JP pads 8 zero bytes before it where US needs none. No-op when the
        # layout before it is already right.
        if names and lo % 16 == 0 and k:
            repl = f"{mm.group(1)}. = ALIGN(16);\n" + repl
        text = text[:mm.start()] + repl + text[mm.end():]
    print(f"fix_ld: expanded per-function sections for {sorted(per_func)}")
# every other C object: take all its renamed function sections at once
text = re.sub(r"(\S+\.c\.o)\(\.text\);", r"\1(.text .text.*);", text)
# same 16-byte rule as above for an object linked whole (gzip.c after gzip_gcc.c: sceDeflateDecompress)
for k, (off, typ, nm) in enumerate(subs):
    if typ == "c" and k and nm not in per_func and (seg_vram + off - seg_off) % 16 == 0:
        text = re.sub(rf"^(\s*)(\S*/{re.escape(nm)}\.c\.o\(\.text \.text\.\*\);)", r"\1. = ALIGN(16);\n\1\2", text, count=1, flags=re.M)
def block(name):
    s = text.index(f"{name}_START = .;"); e = text.index(f"{name}_END = .;")
    return s, e
mod = re.search(r"(\w+)_TEXT_START = \.;", text).group(1)  # the module's own blocks, not header_DATA
ds, de = block(mod + "_DATA")
data_lines = [l for l in text[ds:de].splitlines()[1:] if l.strip()]
rs, re_ = block(mod + "_RODATA")
ro_lines = [l for l in text[rs:re_].splitlines()[1:] if l.strip()]
def key(l):
    m = re.search(SRC + r"([\w/.]+)\.c\.o\(", l) or re.search(r"/([\w.]+)\.(c|s|bin)\.o\(", l)
    nm = m.group(1)
    nm = nm.replace(".data", "")
    return order.get(nm, 10**9)
merged = []
has_rodata_range = {m.group(1) for m in re.finditer(SRC + r"([\w/]+?)__rodata\d*\.c\.o\(\.data\)", text)}
def rodata_secs(nm, k):
    """sections of the k-th `// @rodata 0xA-0xB SECTION...` marker of src/<module>/<nm>.c"""
    ms = [x for x in re.findall(r"^//\s*@rodata\s+0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([ \t]+\.[\w. \t]*)?$", open(f"src/{module}/{nm}.c").read(), re.M) if x.strip()]
    return " ".join(ms[k - 1].split())
for l in sorted(data_lines, key=key):
    rm = re.search(SRC + r"([\w/]+?)__rodata(\d*)\.c\.o\(\.data\)", l)
    if rm:  # @rodata placeholder -> the real object's .rodata at this position
        # `.rodata.*`: a GCC object (`// @cc gcc`) also has .rodata.cst4/.rodata.str1.4, linked right after its .rodata,
        # unless the marker names the sections (`// @rodata 0xA-0xB .rodata`, `... .rodata.cst4`)
        secs = rodata_secs(rm.group(1), int(rm.group(2))) if rm.group(2) else ".rodata .rodata.*"
        merged.append(l.replace(f"{rm.group(1)}__rodata{rm.group(2)}.c.o(.data)", f"{rm.group(1)}.c.o({secs})"))
        ro_lines = [r for r in ro_lines if f"/{rm.group(1)}.c.o(.rodata)" not in r]
        continue
    merged.append(l)
    m = re.search(SRC + r"([\w/.]+)\.c\.o\(\.data\)", l)
    if m and m.group(1) in has_rodata_range:
        continue
    if m:
        ro = [r for r in ro_lines if f"/{m.group(1)}.c.o(.rodata)" in r]
        merged += ro
        ro_lines = [r for r in ro_lines if r not in ro]
# a GCC object is often a whole upstream source of which only some functions are linked (the others stay in the
# mwcc file): its data sections enter the link only where the file declares them (@rodata/@data/@bss)
def _gcc_decl(nm, tag):
    return any(l.startswith(f"// @{tag} ") for l in open(f"src/{module}/{nm}.c").readlines()[:20])
def _keep(l):
    m = re.search(SRC + r"([\w/]+)\.c\.o\(\.(rodata|data|bss)[ )]", l)
    return not (m and is_gcc(m.group(1)) and not _gcc_decl(m.group(1), m.group(2)))
merged = [l for l in merged if _keep(l)]
ro_lines = [l for l in ro_lines if _keep(l)]
new = text[:ds] + text[ds:de].splitlines()[0] + "\n" + "\n".join(merged) + "\n        " + text[de:rs] + text[rs:re_].splitlines()[0] + "\n" + "\n".join(ro_lines) + ("\n        " if ro_lines else "        ") + text[re_:]
# static C functions still called from asm (an asm-kept function of the same file): the asm needs a
# global name, so define it at the function's address; `type:data alias` names a second C view of a global
# (another struct type for the same object) at the same address
provides = []
for line in open(f"{SYMDIR}/{module}.txt"):
    m = re.match(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+);\s*//\s*type:(?:func static|data alias)", line)
    if m:
        provides.append(f"PROVIDE({m.group(1)} = {m.group(2)});")
if _DERIVED:
    # derived version: data that moved into a C object (or out of one) leaves asm references without a definition. PROVIDE only
    # defines a name nothing else defines, so give every data symbol, and splat's auto names (D_<JP addr>), their address
    have = {p.split("(")[1].split(" ")[0] for p in provides}
    for line in open(f"{SYMDIR}/{module}.txt", encoding="utf8", errors="replace"):
        m = re.match(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+);\s*//\s*type:data", line)
        if m and m.group(1) not in have:
            provides.append(f"PROVIDE({m.group(1)} = {m.group(2)});"); have.add(m.group(1))
    import glob as _g
    for sf in _g.glob(f"{V.ASMDIR}/{module}/**/*.s", recursive=True):
        for dn in re.findall(r"(?<![\w.])D_([0-9A-Fa-f]{8})(?!\w)", open(sf, encoding="utf8", errors="replace").read()):
            if "D_" + dn not in have:
                provides.append(f"PROVIDE(D_{dn} = 0x{dn});"); have.add("D_" + dn)
# the blobs (EHPs, GIM, SHDS) carved as `bin` segments (tools/splat_config.py) no longer have an asm label: every data symbol inside
# one (or at its end) is defined by address, in every version (US relies on the asm labels everywhere else)
if module == "BOOT":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ehp_embed
    _span = [(va, va + len(b)) for _n, va, b, _k in ehp_embed.embedded_from(f"{ELFDIR}/{module}.elf", V.VERSION)]
    _have = {p.split("(")[1].split(" ")[0] for p in provides}
    for line in open(f"{SYMDIR}/{module}.txt", encoding="utf8", errors="replace"):
        m = re.match(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+);\s*//\s*type:data", line)
        if m and m.group(1) not in _have and any(a <= int(m.group(2), 16) <= b for a, b in _span):
            provides.append(f"PROVIDE({m.group(1)} = {m.group(2)});"); _have.add(m.group(1))
# variables imported from BOOT (.sceVstub): the converted ELF keeps their references at 0
if module != "BOOT":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from link_map import var_import_names
    provides += [f"PROVIDE({n} = 0);" for n in var_import_names(ELFDIR, SYMDIR, module)]
if provides:
    new = new.rstrip("\n") + "\n" + "\n".join(provides) + "\n"
new = "\n".join(l for l in new.split("\n") if ".c.o(.bss)" not in l or _keep(l))
open(ld, "w").write(new)
print(f"fix_ld: {len(merged)} data entries ordered, {len(ro_lines)} rodata entries left")
