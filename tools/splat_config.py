#!/usr/bin/env python3
"""Generate a splat config for a module from the relocated ELF in build/<version>/elf (sections -> segments).
usage: VERSION=jp|us|eu splat_config.py MODULE > config/<version>/MODULE.yaml
Target is the relocated static ELF (vram 0x08804000), so splat needs no PRX relocation handling;
rebuilt sections are compared byte-for-byte against the same ELF (tools/compare_sections.py)."""
import glob
import re
import struct
import sys

m = sys.argv[1]
# Every version but US is derived: its src markers are moved to that version's addresses (tools/region_gen.py ->
# config/<version>/ranges.json). A src file that does not qualify contributes no markers, so its range stays asm.
import json, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import version as V
from srcfiles import c_files, file_id
DERIVED = V.VERSION != "us"
ELF = f"{V.ELFDIR}/{m}.elf"
RG = json.load(open(f"{V.CFGDIR}/ranges.json")).get(m, {}) if DERIVED else {}
_MARK = re.compile(r"(//\s*@(?:range|asm|gcc|data|rodata|bss)\s+)0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)") if DERIVED else None


def to_region(cname, src):
    ent = RG.get(cname)
    if not ent or not ent["qualified"]:
        return ""
    return _MARK.sub(lambda x: f"{x.group(1)}0x{ent['map'][format(int(x.group(2), 16), '#x')]:08X}-0x{ent['map'][format(int(x.group(3), 16), '#x')]:08X}", src)


d = open(ELF, "rb").read()
shoff = struct.unpack_from("<I", d, 0x20)[0]
shnum, shstr = struct.unpack_from("<H", d, 0x30)[0], struct.unpack_from("<H", d, 0x32)[0]
secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * 40) for i in range(shnum)]
st = secs[shstr][4]
name = lambda s: d[st + s[0]:d.index(b"\0", st + s[0])].decode()
alloc = [(name(s), s) for s in secs if s[2] & 2 and s[5] and name(s) not in (".MIPS.abiflags",)]
alloc.sort(key=lambda x: x[1][3])
text_off, text_vram = alloc[0][1][4], alloc[0][1][3]
kind = {".text": "asm", ".sceStub.text": "asm", ".data": "data", ".bss": "bss"}
# C files declare the vram range they cover with a header line `// @range 0xSTART-0xEND`; the .text
# segment is split around those ranges so the mwcc object lands exactly where the original code was.
ranges, dranges, branges = [], [], []
for cf in c_files(m):
    src = open(cf, encoding="utf8", errors="replace").read()
    if DERIVED:
        src = to_region(file_id(m, cf), src)
        # `// @rodata-<version> 0xA-0xB`: a .rodata block only that version's object has, in its own addresses
        for md in re.finditer(rf"//\s*@rodata-{V.VERSION}\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src):
            dranges.append((int(md.group(1), 16), int(md.group(2), 16), file_id(m, cf) + "__rodata"))
    mm = re.search(r"//\s*@range\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src)
    if mm:
        a, b, cname = int(mm.group(1), 16), int(mm.group(2), 16), file_id(m, cf)
        # `// @asm 0xA-0xB`: functions inside the range that stay in asm (tools/fix_ld.py interleaves
        # the C object's per-function sections around them)
        asm = sorted((int(x.group(1), 16), int(x.group(2), 16)) for x in re.finditer(r"//\s*@asm\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src))
        # `// @gcc 0xA-0xB NAME`: the functions of this range live in src/<m>/NAME.c (default <this file>_gcc.c),
        # compiled by the SDK's GCC (`// @cc gcc` in its header, no @range of its own; it may have @rodata/@data;
        # docs/build.md, "Trilha GCC")
        asm += [(int(x.group(1), 16), int(x.group(2), 16), x.group(3) or cname + "_gcc") for x in re.finditer(r"//\s*@gcc\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)(?:[ \t]+(\w+))?", src)]
        asm.sort()
        cur = a
        for x, y, *own in asm:
            if x == y and not own:  # an @asm hole that is empty in this region (US-only padding): no piece
                continue
            if x > cur or (cur == a and not own):  # no empty piece before a @gcc hole (fix_ld would hand it the hole's functions)
                ranges.append((cur, x, cname))
            ranges.append((x, y, own[0] if own else f"{cname}_asm_{x:08X}")); cur = y
        if cur < b:  # an @asm range that ends the file leaves no trailing C segment
            ranges.append((cur, b, cname))
    for md in re.finditer(r"//\s*@data\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src):
        if md.group(1) == md.group(2):  # a data block that does not exist in this region (JP): no piece
            continue
        dranges.append((int(md.group(1), 16), int(md.group(2), 16), file_id(m, cf)))
    # `// @rodata 0xA-0xB`: the object's .rodata (jump tables, const arrays). The original linker put all
    # .rodata inputs before all .data inputs inside .data, so it lands far from the file's literals; it is
    # emitted as a `.data` subsegment named <file>__rodata and tools/fix_ld.py rewrites the linker line.
    # `// @rodata 0xA-0xB SECTION...` (GCC objects): only those sections of the object at this address, so its
    # .rodata and its .rodata.cst4 can each have their own range; the k-th such marker is <file>__rodata<k>.
    k = 0
    for md in re.finditer(r"//\s*@rodata\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)([ \t]+\.[\w. \t]*)?$", src, re.M):
        suffix = ""
        if md.group(3) and md.group(3).strip():
            k += 1
            suffix = str(k)
        dranges.append((int(md.group(1), 16), int(md.group(2), 16), file_id(m, cf) + "__rodata" + suffix))
    # `// @bss 0xA-0xB`: the object's own .bss (file/function statics) placed at its original address;
    # the bss is split around it like .data (tools/fix_ld.py drops the auto-listed `obj(.bss)` line)
    for md in re.finditer(r"//\s*@bss\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src):
        branges.append((int(md.group(1), 16), int(md.group(2), 16), file_id(m, cf)))
# BOOT carries a few EHP archives linked in with `ld -r -b binary` (tools/ehp_embed.py): each becomes a `bin` segment,
# assets/<v>/BOOT/<name>.bin, so the Makefile can swap in a repacked blob (build/<v>/ehp/<name>.bin)
EHP_BINS = set()
if m == "BOOT":
    import ehp_embed
    _nm = ehp_embed.names(V.VERSION)
    for va, blob in ehp_embed.scan(ehp_embed.load_image(ELF)):
        n = re.sub(r"^_binary_|_bin$", "", _nm.get(va, f"ehp_{va:08X}"))
        assert not any(a < va + len(blob) and va < b for a, b, _ in dranges), f"embedded EHP {n} overlaps a C @data range"
        dranges.append((va, va + len(blob), n)); EHP_BINS.add(n)
ranges.sort(); dranges.sort(); branges.sort()
subs = []
for n, s in alloc:
    off, vram, size, typ = s[4], s[3], s[5], s[1]
    if typ == 8:  # NOBITS
        # sanity check: @bss ranges inside .bss, ascending, not overlapping
        assert all(vram <= a < b <= vram + size for a, b, _ in branges), f"@bss outside .bss: {branges}"
        assert all(x[1] <= y[0] for x, y in zip(branges, branges[1:])), f"@bss ranges overlap: {branges}"
        cur, i = vram, 0
        for a, b, cname in branges:
            if a > cur:
                subs.append(f"      - {{ start: 0x{off:X}, type: bss, vram: 0x{cur:X}, name: bss_{i} }}"); i += 1
            subs.append(f"      - {{ start: 0x{off:X}, type: .bss, vram: 0x{a:X}, name: {cname} }}")
            cur = b
        if cur < vram + size:
            subs.append(f"      - {{ start: 0x{off:X}, type: bss, vram: 0x{cur:X}, name: {'bss_%d' % i if branges else 'bss'} }}")
        continue
    t = kind.get(n, "bin")
    if n == ".text" and ranges:
        cur, i = vram, 0
        for a, b, cname in ranges:
            if a > cur:
                subs.append(f"      - [0x{off + cur - vram:X}, asm, text_{i}]"); i += 1
            subs.append(f"      - [0x{off + a - vram:X}, {'asm' if '_asm_' in cname else 'c'}, {cname}]")
            cur = b
        if cur < vram + size:
            subs.append(f"      - [0x{off + cur - vram:X}, asm, text_{i}]")
        continue
    if n == ".data" and dranges:
        cur, i = vram, 0
        for a, b, cname in dranges:
            if a > cur:
                subs.append(f"      - [0x{off + cur - vram:X}, data, data_{i}]"); i += 1
            subs.append(f"      - [0x{off + a - vram:X}, {'bin' if cname in EHP_BINS else '.data'}, {cname}]")
            cur = b
        if cur < vram + size:
            subs.append(f"      - [0x{off + cur - vram:X}, data, data_{i}]")
        continue
    subs.append(f"      - [0x{off:X}, {t}, {n.strip('.').replace('.', '_')}]")
end = max(s[4] + (s[5] if s[1] != 8 else 0) for _, s in alloc)
bss_size = sum(s[5] for _, s in alloc if s[1] == 8)
B = V.BUILD
BP = f"\n  build_path: {V.BUILD}"
print(f"""options:
  platform: psp
  compiler: GCC
  basename: {m}
  base_path: ../..
  target_path: {ELF}
  asm_path: {V.ASMDIR}/{m}
  asset_path: assets/{V.VERSION}/{m}
  src_path: src/{m}
  ld_script_path: {B}/{m}.ld
  symbol_addrs_path: {B}/{m}.syms.txt
  undefined_funcs_auto_path: {B}/{m}.undefined_funcs_auto.txt
  undefined_syms_auto_path: {B}/{m}.undefined_syms_auto.txt{BP}
  find_file_boundaries: False
  migrate_rodata_to_functions: False
  section_order: [".text", ".sceStub.text", ".data", ".rodata", ".bss"]
  ld_dependencies: False
  ld_align_section_vram_end: False
  ld_align_segment_start: 0
segments:
  - [0x0, bin, header]
  - name: {m}
    type: code
    start: 0x{text_off:X}
    vram: 0x{text_vram:X}
    bss_size: 0x{bss_size:X}
    subalign: null
    subsegments:
{chr(10).join(subs)}
  - [0x{end:X}]
""")
