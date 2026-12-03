# EU (ULES-00600): first map against US

Date: 2026-12-01. Labels: **observed** = measured, **inferred** = reasoning, **unknown** = not checked.
Disc: `Yu-Gi-Oh! GX - Tag Force (Europe) (En,Fr,De,Es,It).iso`, extracted to `build/eu/extracted`, ELFs in `build/eu/elf`
(`tools/prx2elf.py`, 23 modules, the same module set and `USRDIR` layout as US/JP).

## Function map (observed)

`tools/region_map.py --us build/us/extracted --jp build/eu/extracted --out build/region/eu` (the `--jp` argument is just
"the other version"). Masked comparison: relocated words ignored.

| Module | funcs | identical | close | small | medium | large | missing | exact funcs | exact words |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BOOT | 2195 | 1868 | 52 | 47 | 158 | 65 | 5 | 85.1% | 66.3% |
| libduel_eng | 3429 | 2500 | 19 | 121 | 480 | 257 | 52 | 72.9% | 50.6% |
| libduel_draw | 1609 | 1350 | 6 | 43 | 165 | 44 | 0 | 84.0% | 44.5% |
| libduel_mgr | 158 | 97 | 4 | 21 | 29 | 7 | 0 | 61.4% | 37.5% |
| libdeck_swap | 204 | 128 | 8 | 13 | 34 | 20 | 1 | 62.7% | 54.0% |
| libtitle | 434 | 328 | 46 | 35 | 25 | 0 | 0 | 75.6% | 62.5% |
| other 17 gmodules | | | | | | | | 85-100% | 84-100% |
| **total** | 11026 | 9132 | 198 | 312 | 926 | 399 | 58 | | |

For comparison, US -> JP: 10433 identical, 53 large, 11 missing. EU looks far from US, but most of the distance is the
compiler flag, not the code (next section).

## Compiler flags (observed)

Same `.comment` (`MW MIPS C Compiler (2.4.1.01)`) in all three versions. `duel_count_monsters` (`src/libduel_eng/field_count.c`,
EU 0x088E6354): `-O4,p` 11 words differ, **`-O4,s` 0** (also `-O3,s`). The EU loop recomputes `base + i*20` each iteration
(`sll`/`addu`) where US/JP increment a pointer: the `,s` (size) strategy described in `docs/build.md`.

Sample of up to 6 differing (small/medium/large) functions with US C per module, each tried with `-O4,p` and `-O4,s` against EU
(`build/_euflags.py`):

| Module | tested | match `-O4,p` | match `-O4,s` | neither |
|---|---:|---:|---:|---:|
| BOOT | 6 | 0 | 6 | 0 |
| libduel_eng | 6 | 0 | 4 | 2 |
| libduel_draw | 6 | 0 | 3 | 3 |
| libdeck_swap | 6 | 0 | 4 | 2 |
| libduel_mgr | 6 | 0 | 1 | 5 |
| libdeck, libdeck_tutorial, libselect_card, libshop, libtitle, libfield, libstory, ... | 1-6 each | 0 | 0 | all |

**Inferred:** BOOT, `libduel_eng`, `libduel_draw` and `libdeck_swap` were rebuilt with `-O4,s` for EU; the remaining
gmodules keep `-O4,p` (their identical functions are identical under the `,p` codegen) and differ by real code changes, mostly the
UI of a 5-language release (text placement, language tables). `libduel_mgr` is mixed (1 of 6 sampled functions matched with `,s`),
so it stays at `-O4,p` at the module level and will use per-file overrides where needed.

## Consequences for the build (inferred)

- Per-version, per-module (and optional per-file) optimization flags live in `config/<v>/flags.json`, read by `tools/version.py`
  `opt_flags(version, module, file_id)` and shared by the `Makefile` and `tools/`: `config/eu/flags.json` sets `-O4,s` for BOOT,
  `libduel_eng`, `libduel_draw`, and `libdeck_swap`, and leaves `libduel_mgr` (mixed) and the other 17 gmodules at `-O4,p`.
- The EU symbol table can be generated like JP's (`tools/region_gen.py` from `symbols/us`), but `region_map.py` will under-count
  identical functions for the `,s` modules: it compares code, and the same C gives different code. A better map for those
  modules compiles the US C with `-O4,s` first and compares that against EU.
- EU is downstream of US (shares the US edits against JP, e.g. `FXID`, struct sizes): **unknown** until checked function by
  function; the `#if VERSION >= VERSION_US` form assumes it.

## Reproduce

```sh
# WSL (wsl), from the repo
python3 tools/extract_iso.py "ISO/Yu-Gi-Oh! GX - Tag Force (Europe) (En,Fr,De,Es,It).iso" build/eu/extracted
python3 tools/prx2elf.py build/eu/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/eu/elf/BOOT.elf   # and every gmodule/*.prx
python3 tools/region_map.py --us build/us/extracted --jp build/eu/extracted --out build/region/eu
VERSION=eu python3 tools/mwcc_check.py src/libduel_eng/field_count.c duel_count_monsters libduel_eng 0x088e6354
```

EU tables (all-asm baseline, 2026-12-01): `python3 tools/region_gen.py --us build/us/extracted --jp build/eu/extracted --map build/region/eu --out symbols/eu --ranges config/eu/ranges.json --asm-only`, then `VERSION=eu tools/splat_config.py <m> > config/eu/<m>.yaml` per module. `--asm-only` writes no C files into `ranges.json` and drops symbols whose fuzzy mapping lands on an address already taken (splat rejects duplicates). `make VERSION=eu check-all` is 23/23.

`// @rodata-eu 0xA-0xB` in a source header declares a `.rodata` block that only the EU object has (a jump table of an EU-only
`switch`), in EU addresses; `tools/splat_config.py` places it. Functions EU added that the map does not know are
`module name() 0xADDR` rows of `config/eu/eu_syms.txt`.

## Quirks found matching the leftover files (2026-12-02)

204 -> 220 of 233 files compile as C for EU (225 with the heavy menu and title files merged afterwards); `make check-all` is 23/23 for eu, us and jp. Left over: `config/eu/eu_todo.txt`.

### Checking

- **A per-function check masks `jal` targets** (as `tools/mwcc_check.py` does), so calling the wrong function passes it.
  `dk_help_topics_draw_title` looked like a one-constant change (`0x6400` -> `0x62C0`); EU also calls
  `YgFont_PrintLineFit64` instead of `YgFont_PrintLine64`. Only the module link showed it (one `jal` word).
- **A check of an incremental build tree is not the gate.** Run the clean check of all three versions afterwards.
- Functions that EU added sit inside the map's range of the previous function, and show up as `0w 98/277`
  (no differing word, but far shorter than the space): `tlang_marker` is followed by the new scene state 40.

### Rodata and data blocks (`config/eu/eu_syms.txt`)

- A jump table that grows by one entry (title state 40, the new title screen sub) makes the file's block
  "not mappable", or maps it a few words off into the neighbour. Give both ends by hand (`file@US_start^`,
  `file@US_end`) and compare the words of `.data` in the original and rebuilt ELF: duplicated table entries in the
  rebuilt one mean that a block starts or ends in the wrong place.
- `t_state`'s block holds two tables (`title_set_state`, then `title_load_update`'s six entries).
- A new string literal (the French opening movie) lands in `.data`, and the map put the block start on the second string.

### Code shapes (mwccpsp 3.0.1 219, `-O4,p`)

- `x = c ? p + 1 : p;` leaves the branch delay slot empty (`beqz; nop`); `if (c) p++;` and every `if`/`switch`
  spelling tried fills it with a branch-likely (`dk_help_pages_row_height`).
- With `unsigned char lv = e->hi;` (a bitfield), `if (!lv) a else b` emits `andi 0xff` before the test and again
  before the use; `if (lv == 0)` emits neither the same way and is two words short (`tfd_sprite_draw`).
- `switch (x) { case 1: default: A; case 0: B; }` tests only for 0 under US; the EU code of `fclk_time_draw` needed
  `case 1:` removed, otherwise a compare with 1 is emitted.
- Two calls under `if`/`else` with both string addresses in locals set before the condition's call
  (`title_movie_play`); a single call with a ternary argument is shorter than the original.
- Swapping the declaration order of two pointer locals swaps their `s0`/`s1` (`sc_input_mark`), once EU code made the
  second one live after a call.

### What EU changed

- The deck-style menus are one change copied across `libselect_card`, `libdeck_tutorial`, `libdeck` and `libshop`:
  the button-with-label draw takes a max width (sort key items 0x88, filter kinds 0xA4, direction items the
  menu's `item_w`), the sort direction window is clamped to x 464, the OK label shrinks to fit (font width 10..,
  `YgFont_GetFontSizeFit64(0xF00, label)`), and the word window height follows its text (`+30` in card select,
  `+34` in the deck and tutorial deck editors).
- `libtitle` has a new scene state 40, entered at boot, so the "leave the loop" value is 41; `Title` is 4 bytes longer
  (a `short` at +0x34C4 that state 40 reads while drawing). The title screen has a second save-load sub-state (6),
  shifting later sub ids (`TSCR`).
- The hour picker shows 24-hour time; AM/PM is still looked up and not printed.
