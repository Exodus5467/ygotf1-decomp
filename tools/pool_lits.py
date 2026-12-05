#!/usr/bin/env python3
"""Point an object's float literals at the original linker's shared literal pool.

mwccpsp -O4,s loads float constants from .rodata, one 4-byte section per literal (local symbol `@NN`), and the
original EU link merged equal ones across objects, so a file has no block of its own to place. A source header line
`// @pool-<version> 0xADDR ...` gives the address of each literal, in object section order: the symbol becomes
absolute there and its section empty. The literal must equal the original word (nothing else compares it).
Named constants and larger .rodata sections are left alone (`@rodata` places them).
usage: VERSION=jp|us|eu pool_lits.py MODULE SRC.c OBJ.o | --selftest"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import version as V
from mwcc_check import elf_sections

SHT_SYMTAB, SHN_ABS = 2, 0xFFF1


def markers(src, version):
    return [int(a, 16) for line in re.findall(rf"^//\s*@pool-{version}\s+(.*)$", src, re.M) for a in line.split()]


def literals(d):
    """[(symbol file offset, section header file offset, bytes)] of the literals, in section order."""
    _, secs = elf_sections(d)
    shoff = struct.unpack_from("<I", d, 0x20)[0]
    symtab = next(s for s in secs if s[1] == SHT_SYMTAB)
    strtab = secs[symtab[6]]
    out = []
    for at in range(symtab[4], symtab[4] + symtab[5], 16):
        name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, at)
        nm = d[strtab[4] + name:d.index(b"\0", strtab[4] + name)]
        if info != 1 or not re.fullmatch(rb"@\d+", nm) or not 0 < shndx < len(secs):  # 1: local object
            continue
        s = secs[shndx]
        sstr = secs[struct.unpack_from("<H", d, 0x32)[0]]
        if d[sstr[4] + s[0]:d.index(b"\0", sstr[4] + s[0])] == b".rodata" and s[5] == 4 and value == 0:
            out.append((shndx, at, shoff + shndx * 40, bytes(d[s[4]:s[4] + 4])))
    return [x[1:] for x in sorted(out)]


def patch(d, addrs, word_at):
    d = bytearray(d)
    lits = literals(d)
    if len(lits) != len(addrs):
        raise ValueError(f"{len(lits)} literals in the object, {len(addrs)} addresses in the marker")
    for (sym, hdr, value), a in zip(lits, addrs):
        if word_at(a) != value:
            raise ValueError(f"literal {value.hex()} != original {word_at(a).hex()} at {a:#x}")
        struct.pack_into("<I", d, sym + 4, a)
        struct.pack_into("<H", d, sym + 14, SHN_ABS)
        struct.pack_into("<I", d, hdr + 20, 0)  # sh_size
        struct.pack_into("<I", d, hdr + 32, 1)  # sh_addralign
    return bytes(d)


def selftest():
    assert markers("// @pool-eu 0x10 0x20\n// @pool-eu 0x30\n", "eu") == [0x10, 0x20, 0x30]
    assert markers("// @pool-eu 0x10\n", "us") == []
    names = b"\0.rodata\0.symtab\0.strtab\0"
    strs = b"\0@7\0"
    sym = bytes(16) + struct.pack("<IIIBBH", 1, 0, 4, 1, 0, 1)
    body = b"ABCD" + sym + strs + names
    sh = lambda n, t, off, size, link=0: struct.pack("<IIIIIIIIII", n, t, 0, 0, off, size, link, 0, 4, 0)
    shoff = 0x34 + len(body)
    head = bytearray(0x34)
    struct.pack_into("<I", head, 0x20, shoff)
    struct.pack_into("<HH", head, 0x30, 4, 3)
    o = 0x34
    obj = bytes(head) + body + bytes(40) + sh(1, 1, o, 4) + sh(9, 2, o + 4, 32, 3) + sh(17, 3, o + 36, len(strs) + len(names))
    # section 3 holds both string tables: symbol names at 0, section names after them
    obj = bytearray(obj)
    for k, n in ((1, 1), (2, 9), (3, 17)):
        struct.pack_into("<I", obj, shoff + k * 40, len(strs) + n)
    out = patch(obj, [0x08000000], lambda a: b"ABCD")
    assert struct.unpack_from("<I", out, o + 4 + 20)[0] == 0x08000000
    assert struct.unpack_from("<H", out, o + 4 + 30)[0] == SHN_ABS
    assert struct.unpack_from("<I", out, shoff + 40 + 20)[0] == 0
    for bad in (([0x08000000], b"ABCE"), ([], b"ABCD")):
        try:
            patch(obj, bad[0], lambda a: bad[1])
        except ValueError:
            continue
        raise AssertionError(bad)
    print("pool_lits.py selftest ok")


def main():
    if sys.argv[1:] == ["--selftest"]:
        return selftest()
    module, src, obj = sys.argv[1:]
    addrs = markers(open(src, encoding="utf8", errors="replace").read(), V.VERSION)
    if not addrs:
        return
    elf = open(f"{V.ELFDIR}/{module}.elf", "rb").read()
    _, secs = elf_sections(elf)

    def word_at(a):
        s = next((s for s in secs if s[1] == 1 and s[3] <= a < s[3] + s[5]), None)
        return elf[s[4] + a - s[3]:s[4] + a - s[3] + 4] if s else b""

    try:
        out = patch(open(obj, "rb").read(), addrs, word_at)
    except ValueError as e:
        sys.exit(f"{src}: @pool-{V.VERSION}: {e}")
    open(obj, "wb").write(out)


if __name__ == "__main__":
    main()
