#!/usr/bin/env python3
"""Deck recipes (.ydc), format from BOOT YgSys_Recipe_Id2Deck. See docs/formats.md.

Layout:  u8 1, 3 bytes padding, u32 unix time (the game skips these 8 bytes), then three lists
         {u16 count, count x u16 card id}: main (<= 80), fusion (<= 30), side (<= 15).

SOURCE is a .ydc, an EHP with .ydc entries (duelsys/recipe_npc.ehp), or any file embedding such EHPs
(BOOT.elf holds RCP000..RCP350). CARDINFO is duelsys/cardinfo_<lang>.ehp.

usage: ydc.py check SOURCE...                      parse every deck, fail on size or limit errors
       ydc.py show  SOURCE CARDINFO [NAME]         card names of each deck
       ydc.py ydk   SOURCE CARDINFO OUT_DIR        EDOPro .ydk files (card passwords)
"""
import os
import struct
import sys

import ehp

SECTIONS = (("main", 80), ("fusion", 30), ("side", 15))


def parse(b):
    pos, decks = 8, []
    for name, limit in SECTIONS:
        n = struct.unpack_from("<H", b, pos)[0]
        if n > limit:
            raise ValueError(f"{name}: {n} cards, limit {limit}")
        decks.append(list(struct.unpack_from("<%dH" % n, b, pos + 2)))
        pos += 2 + 2 * n
    if pos != len(b):
        raise ValueError(f"{len(b) - pos} bytes left over")
    return decks


def load(path):
    """[(name, bytes)] of every deck in path."""
    d = open(path, "rb").read()
    if path.lower().endswith(".ydc"):
        return [(os.path.basename(path), d)]
    out, o = [], d.find(b"EHP\x03")
    while o >= 0:
        total = struct.unpack_from("<I", d, o + 4)[0]
        if d[o + 8:o + 12] == b"NOT " and 16 <= total <= len(d) - o:
            blob = d[o:o + total]
            out += [(n, blob[a:a + s]) for n, a, s in ehp.parse(blob)
                    if n.lower().endswith(".ydc")]
        o = d.find(b"EHP\x03", o + 4)
    if not out:
        raise SystemExit(f"{path}: no .ydc found")
    return out


class Cards:
    def __init__(self, path):
        d = open(path, "rb").read()
        f = {n.lower(): d[a:a + s] for n, a, s in ehp.parse(d)}
        self.int_id = f["card_intid.bin"]
        self.password = f["card_pass.bin"]
        self.index = next(v for k, v in f.items() if k.startswith("card_indx"))
        self.names = next(v for k, v in f.items() if k.startswith("card_name"))

    def idx(self, card):
        return struct.unpack_from("<H", self.int_id, 2 * (card - 4000))[0]

    def name(self, card):
        o = struct.unpack_from("<I", self.index, 8 * self.idx(card))[0]
        e = o
        while self.names[e:e + 2] != b"\0\0":
            e += 2
        return self.names[o:e].decode("utf-16le")

    def pw(self, card):
        return struct.unpack_from("<I", self.password, 4 * self.idx(card))[0]


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    cmd, src = sys.argv[1], sys.argv[2]
    if cmd == "check":
        for path in sys.argv[2:]:
            decks = load(path)
            for name, b in decks:
                try:
                    parse(b)
                except (ValueError, struct.error) as e:
                    raise SystemExit(f"{path}: {name}: {e}")
            print(f"{path}: {len(decks)} decks OK")
        return
    cards = Cards(sys.argv[3])
    if cmd == "show":
        for name, b in load(src):
            if len(sys.argv) > 4 and name.lower() != sys.argv[4].lower():
                continue
            print(name)
            for (sec, _), ids in zip(SECTIONS, parse(b)):
                print(f"  {sec} ({len(ids)})")
                for c in ids:
                    print(f"    {c} {cards.name(c)}")
    elif cmd == "ydk":
        os.makedirs(sys.argv[4], exist_ok=True)
        decks = load(src)
        for name, b in decks:
            main_, fusion, side = parse(b)
            lines = ["#main", *(str(cards.pw(c)) for c in main_),
                     "#extra", *(str(cards.pw(c)) for c in fusion),
                     "!side", *(str(cards.pw(c)) for c in side)]
            with open(os.path.join(sys.argv[4], os.path.splitext(name)[0] + ".ydk"), "w") as f:
                f.write("\n".join(lines) + "\n")
        print(f"{len(decks)} decks -> {sys.argv[4]}")
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
