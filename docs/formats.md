# Data formats (phase 2)

> English translation of [original/formats.md](original/formats.md) (pt-BR). The Portuguese file is the reference; if they differ, it wins.

Legend: **[obs]** read from the BOOT code, **[val]** validated by a tool against the files on the disc, **[inf]** inferred, **[?]** open.

## EHP — file package [obs][val]

See `docs/architecture.md` §10 and `tools/ehp.py` (lists/extracts; 303 files validated).

## GIM — PSP texture (`MIG.00.1PSP`) [val]

Sony's standard format; `tools/gim.py` decodes to PNG with the stdlib. Validated visually (`card_frame_all.gim`) and structurally on 250 textures from the extracted EHPs.

```
+0   "MIG.00.1PSP\0" + 4 zero bytes
chained blocks: { u16 id, u16 _, u32 size, u32 next, u32 data_off=0x10 }
  id 2 root, 3 picture (containers: only advance 16 bytes), 4 image, 5 palette, 0xFF file info
image/palette header at block+0x10:
  u16 hdr_size(0x30) u16 _ u16 format u16 order u16 w u16 h u16 bpp u16 pitch_align u16 height_align u16 _
  u32 _ u32 level_table_off u32 data_off ...  pixels at block+0x10+data_off
format: 0 RGBA5650 1 RGBA5551 2 RGBA4444 3 RGBA8888 4 INDEX4 5 INDEX8 6 INDEX16 7 INDEX32
order 1 = PSP swizzle (blocks of 16 bytes × 8 lines)
```

Use in the game: 161 INDEX8 swizzled textures, 83 INDEX4 swizzled, 5 linear, 1 of format 8 [?]. The engine reads the header in `EhGimPckt_SetTextureSimple` (`0x08835704`) and emits TMODE/TPSM/TSIZE/TBP.

## Card database — `duelsys/cardinfo_<language>.ehp` [obs][val]

Loaded by `DuelCard_IsReady` (`0x0884d4f8`) into a global struct (`PTR_DAT_088eee88`): `+4 Name, +0xc Indx, +0x14 Desc, +0x18 Sort, +0x1c DLG_Indx, +0x20 DLG_Text, +0x24 Genre, +0x28 Top, +0x2c SamePict, +0x30 Prop, +0x34 Pass, +0x38 IntID`. The language suffix (`_E`, `_J`...) comes from `YgSys_GetLang`.

Card IDs start at 4000. `_GetInternalID(id)` (`0x0884d794`) = `CARD_IntID.bin[id − 4000]` (u16, 2958 entries: ids 4000..6957). Index 0 is null; 2480 cards.

| File | Record | Content |
|---|---|---|
| `CARD_Prop.bin` | 8 bytes × 2480 | see below |
| `CARD_Pass.bin` | u32 × 2480 | 8-digit password (`CARD_GetPassword`) |
| `CARD_Sort_E.bin` | u16 × 2480 | alphabetical order (`CARD_GetNameSort`) |
| `CARD_Genre.bin` | 6 bytes × 2480 | 48 genre flags (`CARD_IsCardThisGenre(id, bit)`) |
| `CARD_Indx_E.bin` | {u32 name_off, u32 desc_off} × 2481 | offsets into Name/Desc |
| `CARD_Name_E.bin`, `CARD_Desc_E.bin` | UTF-16LE, NUL-terminated | name and text |
| `CARD_Top_E.bin` | {u16 index, u16 letter} | first index per initial (navigation) |
| `CARD_SamePict_E.bin` | {u16 index, u16 n} | cards that share artwork (`CARD_GetCardPictNum`) |
| `CARD_IntID.bin` | u16 × 2958 | id → index |

`CARD_Prop.bin`, per card (accessors at `0x0884d8xx..0x0884dcxx`, all via `card_prop_cur`):

```
u32 @0: bits 0-12 id (4007 for Blue-Eyes), bits 13-21 ATK/10 (0x1ff = "?"), bits 22-30 DEF/10, bit 31 flag (CARD_GetCardExistFlag)
byte @4: low nibble [?], high nibble [?]
u32 @4: bits 15-19 monster type (CARD_GetType; Dragon=1, Spellcaster=18 [inf])
byte @5: low nibble = level (CARD_GetLevel), bits 4-6 [?]
byte @6: bits 4-6 [?]  (Blue-Eyes 4, Mystical Elf 0: not the attribute)
```

Verified: Blue-Eyes (index 1) → `0xbea58fa7 0x00408810` = id 4007, ATK 3000, DEF 2500, level 8. Mystical Elf → 800/2000, level 4.

## CIP / CPM — card images (`card/cardh_e.cip`, `card/cardm_e.cip`) [obs partial]

Opened by `YgSysCIP_CreateHandle` / `YgSysCIP_CreateMiddleHandle` (`0x08853d1c` / `0x08853dd4`), name per language (`card/cardh_<l>.cip`). Read asynchronously by ehfile in blocks of 0x800. Header (0x30 bytes): magic `CIP\x1a` (h) or `CPM\x1a` (m), u32 size, 0, 0, u32 size of the table (0x5f18), u32 first id (4007), u32 last id (6957), u32 0x30, u32 chunks per slot (h=2, m=1). Table `{u32 chunk, u32 0}` (bit 31 = no image, 75 cases; 501 zeroed) and, from `(0x30 + table + 0x7ff) & ~0x7ff` = 0x6000, fixed slots of `chunks × 0x800` bytes (`FUN_08854708(ctx, index)` reads `index × chunks × 0x800`). **Slot N = card index** (validated: slot 1 = Blue-Eyes White Dragon in both files).

- `cardh` (4 KB/slot): a GIM of format 8 = **PSP DXT1** (4×4 block: u32 indices first, then u16 color0, u16 color1), 128×64, data at slot+0xc0. The 64×128 card is stored as two halves side by side (left = top, right = base); the last 12 lines of the texture fall into the header of the next slot (the card's black border).
- `cardm` (2 KB/slot): raw 64×64 DXT1, no header.

`tools/cip.py FILE.cip INDEX OUT.png` extracts and reassembles. The role of the chunk table is still open [?] (the values do not match `index × chunks`).

## YDC — deck recipes (`*.ydc`) [obs][val]

Read by `YgSys_Recipe_Id2Deck` (`src/BOOT/src/main/ygsys_recipe.c`); `tools/ydc.py` checks, lists and converts them to `.ydk`.

```
+0  u8 1, 3 bytes of padding (uninitialized: mostly CC CC CC)
+4  u32 unix time, presumably when the deck was saved [inf]
+8  u16 n, n x u16 card id   main deck, n <= 80
    u16 n, n x u16 card id   fusion deck, n <= 30
    u16 n, n x u16 card id   side deck, n <= 15
end of file
```

The game skips the first 8 bytes. Card ids are those of `CARD_IntID.bin` (4000 and up).

Where they are, identical counts in JP, US and EU:

- `RCP000.ydc`..`RCP350.ydc` (351 decks) in an EHP linked into `BOOT.BIN` (`_binary_interface_bin_end`), together with `recipe_name_<l>.bin`.
- `duelsys/recipe_npc.ehp`: 25 decks with descriptive names (`CYBER.ydc`, ...).

Validated: all of them parse to their exact size, and every card of the second list has card kind 2 or 3 (fusion).

In the code this is `RecipeData` (`include/game.h`): `main_ids`, `fusion_ids`, `side_ids`. In memory the side deck array comes before the fusion deck array, unlike in the file.

Reference: [SyrusKyury/Yu-Gi-Oh-Tag-Force-Deck-Converter](https://github.com/SyrusKyury/Yu-Gi-Oh-Tag-Force-Deck-Converter) reads the same layout.

## Tutorial/puzzle scripts [obs][val]

See `docs/architecture.md` §11 (`NN_field_set.txt` in `tutorial/tutorial_<l>.ehp`).

## Pending

- `.ehf` (`loading.ehf`), `psp_snddat.bin` (SAS/Atrac3+ audio), `script/*.ehp` (story), `.efs`, `.cip` pixels.
