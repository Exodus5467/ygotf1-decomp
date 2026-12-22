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
UI of a 5-language release (text placement, language tables). `libduel_mgr` was first taken for mixed (1 of 6 sampled functions
matched with `,s`); tested file by file on 2026-12-03 it is `-O4,s` in all five files (see the last section).

## Consequences for the build (inferred)

- Per-version, per-module (and optional per-file) optimization flags live in `config/<v>/flags.json`, read by `tools/version.py`
  `opt_flags(version, module, file_id)` and shared by the `Makefile` and `tools/`: `config/eu/flags.json` sets `-O4,s` for BOOT,
  `libduel_eng`, `libduel_draw`, `libduel_mgr` and `libdeck_swap`, and leaves the other 17 gmodules at `-O4,p`.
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

## `libduel_mgr` (2026-12-03)

All five files compile as C for EU with `-O4,s` (233/233 files tried so far; `libdeck_swap`, `libduel_eng`, `libduel_draw` and BOOT
are still asm). Functions matching before any edit, by `check_file.py`, `-O4,p` / `-O4,s`: event 24/27 of 31, janken 18/22 of 26,
main 13/17 of 23, partner 30/33 of 38, result 22/32 of 40.

### Code shapes: `,s` against `,p` from one source

- **`,s` shows the loops that `,p` hides.** Most differences were in our C, not in the game: the US source had spelled out what
  `-O4,p` did to a plain loop (unrolling, an extra pointer, an extra counter). Writing the plain form back matches all versions:
  `for (i = 0; i < 3; i++) { c = &card[side][i]; c->cur = c->to; }` instead of three copies (`dmgr_jk_cards_move`, `dmgr_jk_pick`),
  `pos.v[i].x` instead of `p[0]; p += 2`, `t->ids[n++] = i` with one counter instead of two, `while (f() + g())` instead of a
  variable read before and at the end of the loop.
- **One variable for two jobs.** `dmgr_ev_start` and `dmgr_ev_end` use the same local as swap temporary and as loop index;
  `dmgr_answer_time_update` reuses its slot variable as the last loop's index; `dmgr_ev_attack` has one variable for the cut-in
  kind and the pose. With two variables `,p` still matched and `,s` did not (or the reverse).
- A pointer moved along with the index (`e++`) is in the source only where the US code has it; one declared per block and
  one per function give different saved registers (`dmgr_pt_draw_faces`, `dmgr_pt_draw_names`, `dmgr_pt_draw_decks`).
- Three places still need a version switch that is only about code shape: `dmgr_pt_draw_frames` and the mode 10 block of
  `dmgr_pt_draw_names` (pointers for JP/US, indices for EU) and the partner count of `dmgr_result_init`.
- **Float literals.** `,s` loads `1.0f / 30.0f` from `.rodata` where `,p` builds it with `lui/ori`. Our mwcc puts the literal at the
  end of the object's `.rodata`; the original has it right after `dmgr_draw`'s jump table. `extern const float x;` before the function
  and `const float x = ...;` after it gives that order. Why the original is ordered that way is **unknown**.

### Data blocks

- A rodata start can be off by one word and still "map": `dmgr_main`'s starts at 0x08819EA0 (the map gave 0x08819EA4), because the
  jump table's first words repeat. The whole module then shifts by 4 bytes.

### What EU changed

- The start menu reads one pack per language (`start/start_g.ehp`, `_f`, `_i`, `_s`, `_e`) instead of `start_all.ehp`.
- The tutorial's music set is entry 6 of `dmgr_bgm_sets`.
- The result pages count text lines, not entries, for the scroll limit and the scroll bar, since an entry can take several lines.
  The "waiting for the other player" window ignores input.
- `GameState` is 0x750 bytes (four `PlayerSlot`s of 0x18C).

## `libdeck_swap` leftovers (2026-12-03)

All 204 functions of the 20 files match EU per file (`check_file.py`, `-O4,s`) and all 1373 `jal` targets of the EU objects are
the original ones. All 20 files are in the EU link as C (`make VERSION=eu check-all` 23/23); the link needed two hand rows in
`config/eu/eu_syms.txt`: the start of `ds_res`'s `.data` block (`ds_res@0x8819d00^`) and `ds_packs`. A new function
needs the `name()` form there, or `region_gen.py` writes it as data.

- **Check the symbol table first.** `ds_lists_init` had the name `ds_list_build_main` and `ds_draw_attr_bars` had no EU symbol
  (both now in `config/eu/eu_syms.txt`); `check_file.py` skips a function with no symbol without saying so.
- `int i; (unsigned int)i < 2` keeps the `b` to the loop test under `,s`; an `unsigned int i` is entered at the body
  (`ds_packs_free`).
- `while (--i >= 0)` / `while (++i < n)` keep a preceding `i--` apart; the `for` spelling merges the two (`ds_find_group`).
- `unsigned int n = YgSys_wcslen(..); len = n;` with the index reused by the following loop gives the original's saved
  registers (`ds_search_finish`).
- Saved-register swaps went away by moving one local declaration (`ds_draw_grid`, `ds_draw_digits`, `ds_draw_counters`,
  `ds_draw_attr_bars`, `ds_find_text`, `ds_osk_open`).
- EU changes: the layout picker cells are 40x24 with 6 pixels of padding, the action items are drawn to the cursor width, the
  card info screen passes the OCG pack lists of every zone in sale zone 6, the filter OK label is fitted, and the on-screen
  keyboard takes 24 characters (`intext[25]`, so `DsOsk` grows by 4 bytes).

## `libduel_draw` first pass (2026-12-04)

With `-O4,s` and no edits, 1515 of 1604 functions already match EU per file (`build/_eu_f.py`); 70 of 125 files match
whole. 43 files are now in the EU link as C (`make VERSION=eu check-all` 23/23 for us, jp and eu).

- **Float literals.** `,s` loads float constants from `.rodata` where `,p` builds them with `lui/ori`, and 26 files whose code
  matches have such literals but no US `@rodata` block that `region_gen.py` could map to the EU one (`dd_fx_rays`,
  `dd_fx_spiral`, `dd_hand`, `dd_scene`, ...; `dd_fx_times`'s block grows from 0x340 to 0x3EC). They stay asm for EU and are
  listed in `config/eu/eu_todo.txt`. Placing them needs an EU-only data block marker. A quick check: an EU object with
  `.rodata` where the US object has none.
- `dd_cutin_setup` is longer in EU; the map put `dd_cutin_free` and `dd_cutin_load` one function early (fixed in
  `config/eu/eu_syms.txt`).
- **What EU changed in the action menu (`dd_action_menu`, `dd_field_events`):** the action names are fitted into 300 pixels
  by shrinking the font width from 12 down (`DdActMenu.font` at +0x9C, so the struct is 0xA0). The card-or-back window keeps
  its widget in a new global (`dd_cardback_win`, 0x08C56DD4) and lays its items out from the widget's width. One function
  (`func_0882228C`) is left: same shape, different saved registers.
- `func_08820A8C` (quaternion to angles) needs the products in another order under `,s` (`#if`).

### m2c drafts on EU (2026-12-04)

`build/_m2cv.sh` (`V=eu`) runs m2c on the EU split asm. On the small differing functions its drafts all showed the same thing:
`,s` keeps a plain indexed loop (`&tab[i]`, `g->glow[i]`) where the US C walks a pointer, and `(unsigned int)i < n` with an
`int i` gives the `b` to the loop test. Matched that way, with `#if VERSION >= VERSION_EU` where US/JP need the pointer form:
`dd_cobj_done`, `dd_fx_init` and `dd_field_init` (plain loop, all versions), `zone_views_init`, `dd_glow_all_off`,
`dd_mark_all_off`, `dd_chara_term`, `dd_res_release`, `dd_res_free_all`, `dd_info_scroll`, `dd_cobjs_free`, and
`dd_cobjs_busy` (declaration order, all versions). A real change: `hidx_item_h` skips a heading mark (`c ? p + 1 : p`) and no
longer rounds the height up. `dd_card_fx`, `dd_card_fx2`, `dd_cobj2` and `dd_chara` now match in code but carry `,s` literals
or a longer EU `.rodata` block, so they wait with the other float-literal files. 49/125 files in C.

## `libduel_draw` float literals (2026-12-04)

- **Observed:** the EU link keeps one copy of equal float literals across objects (0x0886EAC0 is read by seven effect
  files), and a file's literals are neither contiguous nor in object order. A per-file `.rodata` block cannot place them.
- `// @pool-eu 0xADDR ...` + `tools/pool_lits.py` point each literal (local `@NN` symbol, own 4-byte `.rodata`) at the
  original address and check the value. Addresses come from the `lui`/`lwc1` pairs of the matching functions
  (`build/_ro_eu.py`, `build/_pool_add.py`, local scripts).
- `dd_fx_times` and `dd_chara` needed no pool: their blocks keep the US size and only the end was unmapped (`eu_syms.txt`).
- All 30 files of this group are in the EU link (80/125). One data change: the sprite `{0x46, 0x26, 0x1C, h}` of
  `dd_uv` (`dd_face`) is 7 high in EU, 8 in US/JP.
- `dd_lp_show` was qualified by hand in `ranges.json` only; it now has an `eu_edit.txt` row, so `region_gen.py` keeps it.

## `libduel_draw` register and loop leftovers (2026-12-05)

109/125 files in C; `make VERSION=eu check-all`, `us` and `jp` 23/23.

- **Observed:** most of the large differences were one source idiom. Where US/JP walk a pointer or a second counter beside
  the loop index (`p++`, `x += 64`, `k += 16`), the EU object computes each element from the index (`&p[k]`, `col * 64`,
  `i * 16 + 20`), and some unrolled assignment lists in our US source are loops in EU (the strip indices of `dd_fx_ripple`,
  the four streak angles of `dd_fx_tunnel`: 293 differing words down to 11).
- Saved-register swaps: reusing a different loop variable, often for two loops at once (`dd_fx32`), or reordering
  declarations. `build/_swap.py` (local) searches both.
- Operand order of `==`: naming the element first (`p = &bg->slot[j]; p->id == id`) or assigning inside the condition
  (`(id = ids[i]) != prev`).
- A table that EU reloads after calls but that must stay `const` for the other loads: cast at the use (`PILE_ZONE` in `dd_slot`).
- Left in asm for EU (16 files): `dd_action_menu`, `dd_dice`, `dd_duel_options`, `dd_field`, `dd_fx_burst`, `dd_fx_fusion`,
  `dd_fx_glow`, `dd_fx_lines`, `dd_fx_orb`, `dd_fx_orbs`, `dd_fx_pyre`, `dd_fx_rock`, `dd_fx_swirl`, `dd_fx_trail`,
  `dd_lp_digits`, `dd_wline`. Each has one function that differs (`opt_draw` is the only other one in `dd_duel_options`).

## `libduel_eng` first pass (2026-12-05)

94/196 files in C; `make VERSION=eu MODULE=libduel_eng check` matches. Per file (`build/_eu_f.py`, `-O4,s`) 3184 of 3420
functions match with no source edits; the 102 other files are listed in `config/eu/eu_todo.txt` (50 of them differ in one function).

- **Observed:** `region_map.py` put many `,s` functions at wrong addresses (identical or shifted neighbours). The code itself
  gives them: the functions of one object follow each other, and a matching function's `jal`s name its callees
  (`build/_eng_fix.py`, local). The rows are in `config/eu/eu_syms.txt`; a few were read from prologues by hand.
- `region_gen.py` now also uses a hand-placed function address when it is the boundary of a `@range`, `@asm` or `@gcc`.
- Open idiom: the hand loop `for (i = 0; i < duel.players[(p = a->player) & 1].n_hand; i++)` around `duel_088BFFD8`
  (about ten functions of `act_cond2`, 11 words each: argument load order and one temporary register). Other spellings of
  the index and other prototypes did not help.

## BOOT first pass (2026-12-05)

169/225 files in C; `make VERSION=eu MODULE=BOOT check` matches. No source edits except two `@pool-eu` markers.
Per file (`-O4,s`) 2069 of 2198 compiled functions match.

- 47 files stay asm through `config/eu/force_asm.txt` (new, read by `tools/region_gen.py`; 42 entries): a function
  differs per file, or the file is the `@gcc` parent or companion of one. `region_gen.py` had qualified some of them from the map alone
  (`ehfile`, 8 bytes too long in the link).
- 9 files stay asm for symbols or blocks the map does not give: `eff_outline`, `tgModel`, `libgu`, `libgu_gcc`, `ygsys`,
  `ygsys_Movie`, `ygsys_Snd`, `ygsys_ms`, `ygadh_game_net` (reasons in `config/eu/ranges.json`).
- **A per-file check must take every function the object defines.** `build/_eu_f.py` only takes those annotated with the
  source path in `symbols/us`, so it passed `ehfile` while `lEhFileUMD_Recursive_AnalyzeDirectoryRecord` differed
  (`build/_boot_f.py`, local, takes all).
- `efs_camera` and `ehmath` have a float literal and no `.rodata` block: unplaced, it moved `.data` by 8 bytes.
- Function addresses the map had wrong were read from the code (`build/_boot_fix.py`, local); rows in
  `config/eu/eu_syms.txt`. `lYgFont_ThisCodeSeparate` was set by hand (0x08844DDC).

## `act_cond2` and the hand-loop idiom (2026-12-05)

`act_cond2` is in C (429/429 on EU, US and JP); `libduel_eng` 95/196. The open hand-loop idiom around `duel_088BFFD8` is solved:

- `for (i = 0; i < duel.players[((p = a->player), p & 1)].n_hand; i++)` with `int i` and `(unsigned int)i` as the call
  argument. It also matches US/JP, so it is not guarded.
- Related spellings: `(p = a->player) & 1` with the same argument cast (`duel_088770C0`); assigning `p` inside the loop
  condition or the first `if` operand (`duel_08871674`, `duel_088719DC`). Those that do not match US/JP are `#if` guarded.
- Try these on the other `n_hand` loops of the EU leftovers. A brute-force variant matrix (`build/_var.py`, local) found
  them after `tools/permute.py` (VERSION=eu) gave the first lead.

## Spelling sweep over the `libduel_eng` leftovers (2026-12-05)

A beam search over small respellings (`build/_sweep.py`, local) fully matched 33 functions; `libduel_eng` 107/196.
All match US and JP without `#if`. What worked, mostly:

- `int` vs `unsigned int` on loop counters and player variables, and declaration order.
- Reading `a->player` directly vs through a local, or assigning the local inside the index expression.
- `(unsigned int)` casts on loop indexes passed to calls, and `!(!x)` added or removed.

`effect_mod` is in C too (`libduel_eng` 108/196) once `duel_effects` = 0x08914C58 (duel + 0x276C, read from
`duel_effect_free`) was added to `config/eu/eu_syms.txt`.

## Tier 0 and tier A pass (2026-12-06)

BOOT 174/225, `libduel_eng` 117/196. All edits match US and JP without `#if`.

- Tier 0 BOOT files (`eff_outline`, `ygsys_Movie`, `ygsys_Snd`, `ygadh_game_net`) only lacked EU addresses
  (`postfx_*`, `_binary_sysmsg_bin_end`, the end of the `ygadh_game_net` range), read from the relocations of the
  matching functions (`build/_addr.py`, local) into `config/eu/eu_syms.txt`.
- Respellings that worked: a plain `int i; for (i = 0; i < 2; i++)`; a separate loop variable instead of a reused
  parameter; a different outer counter for the second of two loops; a call result in a local before a call that takes
  it; `1 - p` written in the call instead of a hoisted local; indexed `&p[i * 5]` instead of a walking pointer, with
  the operand order `i * 5 + base`; swapped statement or declaration order.
- `tools/permute.py` with `VERSION=eu` (copy of the work tree) found six of these within minutes. It cannot parse a
  function whose body is split by `#if` (`dd_fx_orb_update`).
- Still open in tier A: `dd_fx_orb_update` (7 words, was 11: argument evaluation order at the `dd_rand_dir` call),
  `func_0882228C`, `duel_zone_usable`, `duel_08832D14` (6 words seen), `duel_08850164`.

## Medium tier pass (2026-12-14)

BOOT 180/225, `libduel_draw` 112/125, `libduel_eng` 138/196: 30 more files in C, the 41-150 word tier of
`exdocs/eu-nonc-by-cost.md` plus `duel_text`, `effects_zh` and `effects_088966D8`. Edits that also match US and JP are
not guarded; the rest are `#if VERSION >= VERSION_EU`.

- **EU added two text helpers to `libduel_eng`.** `duel_wcpy_nocolor` (0x088FB94C, after `duel_wfmt_d`) copies a text
  or a dialog text id and drops the `$C` color codes; `duel_dialog_plain` (0x088498DC, after `duel_0884ACD8`) shows such
  a text through message 0x108. Effect handlers that built `wfmt_s(buf, 0x108, name)` + `duel_0884ACD8` call it instead
  (`effects_x`, `effects_y`, `effects_za`, `effects_zh`, `effects_088966D8`), so their 512-byte buffers go away. Both
  are rows in `config/eu/eu_syms.txt`.
- **The EU replaced `SLPS10000` with `ULES00600`** in both save-data id switches of `ygsys_ms`
  (`YgSys_Ms_GetDirName`, `lMs_UtilitySetTitles`).
- `-O4,s` spellings that worked, besides declaration order:
  - indexed slots and bits instead of walking ones: `1 << (z + b)` with `b = q << 4` fixed, `s->field[i]`, `t[p]`
    per iteration (`effects_0889C150`, `effects_y`, `effects_088C134C`, `field_find`, `duel_checks`);
  - `if (f())` instead of `r = !f(); if (!r)`, and `for`/`while` instead of `if (x) do ... while`;
  - unrolled copies as loops (`lMs_UtilityGetMsg`, `YgFade_Draw`, `duel_08887944`);
  - a global loop counter reloaded at the test: `for (; (z = *(volatile unsigned int *)&g) < 10; g++)`
    (`ai_08844C2C`, `ai_08844024`); declaring the global `volatile` breaks other functions;
  - a hoisted player pointer (`effects_0889A75C`, `effects_088B4560`); `int` counters instead of `unsigned` + cast;
    an assignment inside the index, `(1 - (p = a->player)) & 1`.
- `efs_ptcl_emi` needs `@pool-eu` for its two 4-byte float literals and `@rodata-eu 0x08872BC8-0x08872BD0` for its
  8-byte one: `tools/pool_lits.py` only moves 4-byte literals.
- Parked (a few words of scheduling or register allocation left): `tgMtrlAnim_Evaluate` 15w,
  `lEfScrSys_LoadEfsFile` 39w, `EhGum_LoadContext` 22w, `dd_fx_glow_update` 48w, `duel_0884ADAC` 4w,
  `duel_ai_0881EE58` 4w, `duel_card_desc` 33w, `duel_088A1584` 54w, `duel_088C1B88` 14w, `duel_08807C7C` 44w.
  Greedy declaration search found nothing for `effects_v`, `req_step`, `effects_088B9CC8`.

## Expensive-file pass (2026-12-14)

`libduel_eng` 146/196. Eight more files closed, all edits `#if VERSION >= VERSION_EU` / `EUV`: `effect_live`,
`duel_finish`, `ai_088420F4`, `ai_088451E8`, `ai_08863284`, `effects_0886AAB4`, `duel_start`, `duel_net`. None needed a full
rewrite: the big word counts (500-650) were register naming and loop shape, not different logic. Method: diff the
*structure* first (registers masked: a small script that aligns the two disassemblies), and only then permute declarations.
The new `eu_syms.txt` rows are `duel_deck_stats_cur` and `duel_w_0891A194/98/9C` (what blocked `duel_result`).

Spellings that fixed whole functions (the same rules as the medium tier, now with the cost they saved):

- **Pointer walk -> index.** `for (i = 0, z = 0; ...; i++, z++)` with `field[z]` becomes `for (i = 0; ...; i++)` with
  `field[i]` (`duel_act_e30c0`, 536w -> 0); `p[-d]` with `p++` becomes `p[i - d]` (`duel_titles_check`, 662w -> 0);
  `g = f; ...; g++` becomes `g = &f[q]` per iteration (`duel_0886BCDC`); the Fisher-Yates shuffle walks `u[j]`
  and `u[x]` instead of a decrementing pointer (`duel_deck_build_uids`).
- **Hoist the player pointer, or the other way round.** EU wants `recipe = (int *)(g + slot + ...)` hoisted after
  `slot = ...` (`duel_titles_check`); `bits = q * 16` set in the `for` initializer of the inner loop, not per
  iteration and not in the outer step (`duel_0886B6B8`); but no `link` temporary in `duel_setup_load_text` (it reloads
  the field twice) and no `g` pointer into `f[]` (`f[1 - q]` instead).
- **Index variables are `int`, not `unsigned` with an `(int)` cast.** `for (q = 0; (int)q < 2; q++)` with an
  unsigned `q` compiles to `sltiu` and a guarded loop entry; `int q` compiles to `slti` and enters the loop without the
  zero test (`duel_field_type_ex`: 7w -> 1w -> 0 with the `slti`). Dropping `(int)` on `me` also lets mwcc CSE
  `me * 4012` (`ai_088420F4`, `ai_088451E8`).
- **Loop form.** `do ... while (--k > 0)` with a guard `if (n > 0)` becomes `for (k = n; k > 0; k--)`
  (`duel_08863A64`); a `for (n = f(); n != 0; n = f())` becomes `while ((n = f()) != 0)` (`duel_setup_load_text`);
  `if (*s) do ... while` becomes `while (*s) { ...; if (done) break; }` (`duel_read_line`).
- **Masking.** EU drops a redundant `& 0xFFFF` on a `unsigned short`-valued field read (`duel_0886B4E8`:
  `a->kind` not `a->kind & 0xFFFF`).
- **Binary search.** `duel_char_find` is `while (lo <= hi)`, not do-while.
- **Address of a member used twice.** The JP/US code CSEs `&duel_net_in[i].m.kind` across the two calls; EU does not,
  and `(char *)&duel_net_in[i] + 4` for the second use is what reproduces it (`duel_net_poll`).
- **Declaration order is the lever for saved registers,** and the winning order is rarely the source order:
  `slot; s; i; k; v; t[]` in `duel_titles_check`, `i; *rec; v` in `duel_records_update`, `n; n7; v; e; ef; i; q` in `duel_088CFBA4`. `permd.py` (permute up
  to four declaration lines of one function, compile, score) finds them in seconds; five or more is too slow
  (5040 compiles for seven).
- Edit-script trap: text passed through the shell tool loses one level of backslashes (`'\n'` arrived as a real
  newline inside a character constant). Build such strings with `chr(92)`.

Parked, with the state they were left in:

- `battle_calc` `duel_088482F8`: 4 words, delay slot (`bnez a0; nop` here against `bnezl a0; lw ...` in EU) at the
  `if (ef->kind < 6) continue;` loop. Tried `if (ef->kind >= 6) {}` and `e = ef->next` in the step: no gain.
- `duel_result`: `duel_records_update` 60w and `duel_bonus_calc` 34w, register naming only (the pointer is `cur[i + 0x28]`
  on EU, `b[0x28]` elsewhere); declaration order and the four-way permutations did not close it.
- `leave_field`: `duel_088CFBA4` is solved; `duel_act_apply` 8w (`n` and `p` swap s1/s5) and `duel_088CC8EC` 394w
  (s1/s2/s4/s5 permuted among four flag variables; permuting their declarations changes nothing, so it is use order).
- `field_props`: `duel_field_level` 2 words long, an extra `b L; nop` after the single-case `switch` at the end of the
  `case 10` block. A `default: break;` and a trailing `break;` did not produce it.
- `deck_setup`: `duel_piles_swap` is scheduled differently from the start (lui/addiu pairs for the `duel` base are
  spread differently); same shape, 61 structure words.
- `duel_draws` `duel_088C4864`: EU does not keep `(1 - tp) << 31 & 0x80000000 | 0x1E200000` in a saved register
  across the loops (10 words shorter than ours); needs a rewrite of those call sites as separate temporaries.

## `libduel_draw` effect batch (2026-12-20)

`libduel_draw` 113/125, `dd_fx_fusion` closed (`make VERSION=eu check-all`, `us`, `jp` 23/23).

- `dd_fx_fusion_update` (12w): the permuter (`build/_dd_perm.sh`, 4 min) found 0w, but its winner was mostly cosmetic
  mutations. Delta-debugging by group (`for` -> `while`, casts, declaration order, `state` copy, ...) left one needed
  change: in the mesh loop EU assigns `m` after `ang` (`DdTexVert *m; ang = ...; m = &fx->mesh[...]`). Guarded `>= VERSION_EU`.
  The file then needed an `eu_edit.txt` row (region_gen called it "large") and a 12-literal `@pool-eu` line
  (`build/_pool_add.py` run with the file put back in `eu_todo.txt`).
- Same permuter on `lpc_drum` (19w -> 19w), `dd_dice_draw` (21w -> 18w): no result. `dd_field_update` and
  `dd_fx_orb_update` cannot be permuted (`unbalanced braces`: the function body is split by `#if VERSION`).
- `dd_fx_orb_update` (7w): EU loads the address of `t->dir[j]` before the `30.0f` argument; 8 spellings (pointer
  temporary, length temporary, both, early temporary, `&t->dir[j][0]`, ...) did not change the order.
- The other effect files differ by register naming or scheduling (saved-register swaps in `dd_field`, `lpc_drum`,
  `dd_dice`; `neg.s`/`mul.s` temporaries in `dd_pyre_update`; constant-load order in `dd_fx_swirl_update`), not by one shared idiom.

## `ai_cond*` pass (2026-12-20)

`libduel_eng` 147/196; `ai_cond3` closed, `ai_cond6` 11/12 (`make VERSION=eu|us|jp check-all` 23/23). Idioms, all `>= VERSION_EU`:

- `r = !f(); if (!r) return 1;` -> `if (f()) return 1;` (three sites in `ai_cond6`).
- Zone bit scan: `for (i = 0, b = p << 4; i <= N; i++, b++) if (mask & (1 << b))` -> `1 << (i + b)` with `b` fixed (operand order `i + b`, not `b + i`; 4 functions).
- `duel_088101..`: a raw `*(unsigned int *)(b + z * 20 + 64)` was really `field[z].flags` (field is at +0x30, flags at +0x10); with `q` declared inside the loop it matches (29w -> 0). Worth trying on other raw-offset spellings.
- Declarations with initialisers (`int m = -1; int best = -1;`) -> declared plain, assigned as statements, `i` after them (`duel_08815BD0`, 21w -> 0).
- Parked: `duel_08814EC8` 26w (`id`/`z` swap s4/s5; all 48 declaration orders tried, permuter 5 min), `duel_ai_0881EE58` and `duel_ai_0881AA48` 4w each (EU computes `z * 20` before `1 - player`; `q`, `ZSLOT`, permuter 22k candidates did nothing).
- Tooling: `build/_abl.py` (ablate a list of edits against one function or `ALL`), `build/_eng_perm.sh` (permuter for `libduel_eng`). `wsl` expands `*` in arguments: pass `ALL`, not `*`.

## `ai_cond0` and `ai_cond2` (2026-12-20)

`libduel_eng` 148/196; `ai_cond0` closed, `ai_cond2` 62/63 (`check-all` 23/23 on eu, us, jp). All `>= VERSION_EU`:

- `if (n != 0) do { ... i++; } while (i < n)` -> `for (i = 0; i < n; i++)` (9 loops in `ai_cond0`/`ai_cond2`): EU has no guard and tests at the bottom. Together with `if (f())` for `r = !f(); if (!r)` this fixed 6 functions and cut sizes like 101 -> 83 words (`build/_dw.py`, `build/_gr.py`, `build/_cl.py` do it mechanically).
- A file-local prototype can be the whole difference: `duel_08806730(unsigned int p, ...)` adds `andi a0,a1,0xff` at every call; EU wants `int p` (53w -> 0).
- `unsigned int p` + `for (p = 0; (int)p < 2; ...)` -> `int p`: EU enters the loop from the top instead of jumping to the bottom test (`duel_ai_0881BA44`, 7w -> 0).
- The mapper can leave a US function with no EU address because the EU one differs a lot (`duel_ai_0881DAF0`): add `libduel_eng duel_ai_0881DAF0 0x0881D494` to `eu_syms.txt`, do not rewrite it as a new function.
- Parked: `duel_ai_0881AA48` and `duel_ai_0881EE58` (4w each, `int q`, `ZSLOT`, loop shapes tried), `duel_08814EC8` (26w).

## `ai_cond`, `ai_cond2`, `ai_cond5` (2026-12-20)

`libduel_eng` 151/196 (`check-all` 23/23 on eu, us, jp). Only `ai_cond6` is left of the `ai_cond*` family (`duel_08814EC8`, 26w).

- `duel_08813E74` was only `r = !f(); if (!r)`; its "38/76" size was the span to the next function, which the map had not placed (`eu_syms.txt`: `duel_08813F4C 0x08813CC8`). When a function shows 0w but a size mismatch, look for an unmapped neighbour.
- 4w zone-term order (`duel_ai_0881EE58`, `duel_ai_0881AA48`): drop the local `q = 1 - a->player` and write `(1 - a->player)` at each use, including as the argument of `duel_field_stats`. EU then computes `z * 20` before the player term. (Keeping a `q` declared inside the loop, a `DuelSlot *`, `ZSLOT` or `int q` did nothing.)
- `duel_08814EC8` (id in s4 and z in s5 on EU, the reverse here): no local-variable removal, initialisation, loop form or declaration order helps; 58k permuter candidates (12 min) found nothing.

## `libduel_draw` effect batch, second pass (2026-12-20)

`libduel_draw` 114/125; `dd_fx_burst` closed (`check-all` 23/23 on eu, us, jp).

- `dd_burst2_update` (23w -> 0, permuter 141 candidates): `if (a && b)` as nested `if (a) { if (b) ... }`, and `nx = -ca;` before the `color` store in the flame loop. Needed an `eu_edit.txt` row and an 11-literal `@pool-eu` line.
- `dd_pyre_update` (33w -> 0, permuter 9 min from the 19w start): all 17 kept hunks are individually necessary and are permuter artefacts (pointer and parameter copies `d_pc`/`phase_pc`, `for (;;)` with the increment at the end of the body, declaration moves, a repeated `dv = 0.5f`), so it was not applied. Reproduce: `bash build/_dd_perm.sh dd_fx_pyre:dd_pyre_update`, then `MIN=9 bash build/_perm2.sh dd_fx_pyre:dd_pyre_update` (continues from the best `score_N.c`).
- `dd_fx_swirl_update` 38w -> 16w, `dd_dice_draw` 21w -> 18w with the permuter; `dd_wline_draw`, `lpc_drum`, `func_0882228C`, `dd_field_update`, `dd_fx_orb_update` found nothing (permuter on an EU-flattened copy for the ones with `#if` inside the function: `build/_perm3.sh`).
- New local tools: `build/_hunk.py` (reduce a permuter winner to the hunks that matter), `build/_mv.py` (greedy declaration moves), `build/_inc.py` (move a `for` increment into the body), `build/_flat.py`.

## `ai_088400B0` (2026-12-21)

`libduel_eng` 153/196.

- The "97/11" and "84/172" sizes were a boundary error: the map put `duel_08840854` at 0x0883FC7C, after the first
  branch of `duel_088406C4`. The prologue is at 0x0883FDD8 (`eu_syms.txt` row). Then both sizes agreed (388 and 336 B).
- What was left (63w and 43w) was one idiom: EU keeps `z * 20` in a register and adds the player base at each use.
  Writing the slot tests as `duel.players[q & 1].field[z]` instead of `pl->field[z]` matches. `pl` stays for the
  `CARD_UID` argument.

## `ai_08830E94` (2026-12-21)

`libduel_eng` 154/196. No boundary problem; both functions were longer than the original (423/413, 79/74 words)
for one reason: EU sends names to `duel_dialog_plain(p, name)` where US/JP format them into a stack buffer with
`duel_wfmt_s(msg, 0x108, name)` and then call `duel_0884ACD8(p, msg)`. That is four sites in `duel_08831590` (including
the constant `0x1AC`) and both in `duel_08831C2C`, whose `msg` buffer is gone in EU. The `0x1739` case of
`duel_08831590` also fills `vals[n++]` where US/JP walk `*v++`.

## `duel_dialog`, `duel_result`, part of `duel_draws` (2026-12-21)

`libduel_eng` 156/196. The `duel_dialog_plain` pattern of `ai_08830E94` has no other site among the todo files
(no other `wfmt_s(.., 0x108, ..)` + `duel_0884ACD8`).

- `duel_0884ADAC` (4w): EU takes the loop base from 0x089118DC, 8 bytes below `duel_dlg_cards`. That is the pick list
  `duel_w_0891524C` (`DuelPick` of `duel_pick.c`), whose `cur`/`n`/`c[]` are `duel_dlg_cards`'s `unk0`/`n`/`c[]`.
  Written through the pick list, `-O4,s` addresses `c[i]` as pick + 0x10 + 4i.
- `duel_records_update` (60w): case 9's `a`/`b` declared at function scope right after `i` (27w with them at the top).
  `duel_bonus_calc` (42w): `r = YgSys_GetDuelResultLatestPtr()` directly, without the `t` temporary that US/JP need.
  Declaration orders alone get stuck at 34w.
- `duel_draws` (still open; `duel_088C4864` 78w): the 10 extra words were two loops that spelled `1 - tp`
  differently from the loop before them (`(unsigned int)(1 - tp)` or not), so `-O4,s` could not reuse the hoisted
  `tp << 31 | 0x1E200000`; same spelling as the previous loop in EU (`TP1_0x1720`, `TP1_0x187B`). What is left is `r`
  and `tp` swapping s0/s4: no declaration order or split initialiser moves it, and the permuter got 78 -> 72.
  `duel_088C6A10`: `if (f())` for `r = !f(); if (!r)`. `duel_088C5E78`: the clamp as
  `m = n < (unsigned)n_d ? n : n_d` and `id` declared before `z`.
- `battle_calc` (4w, still open): two inlined copies of `if (ef->kind < 6) continue;` in `duel_battle_keep` give
  `bnezl` + the loop-test load where EU has `bnez` + `nop`. `while`, `if (kind >= 6) {...}`, `goto`, `<= 5`, an `int` `e`
  and a do-while all leave it (or make it worse).
- Local helpers: `build/_cmd2.sh` with `VD=<dir> VF=<file>` runs every variant in `build/<dir>/`;
  `build/_reorder.pl SRC "HEADER" OUTDIR "line|line|..." ...` writes every permutation of groups of declaration lines.

## Small files: `ai_08827618`, `card_find`, `card_desc`, `effects_088B1EAC`, `field_bonus` (2026-12-21)

`libduel_eng` 161/196. `ai_08820618` and `ai_cond6` were blocked by `duel_08821094`, which the map does not have;
it is at 0x088209A4, right after `duel_08820FD0` (`eu_syms.txt` row). After that, `ai_08820618` is 32/40 with
`AI_IF(f())` for its eleven `r = !f(); if (!r)` (EU tests the result directly).

Two `-O4,s` idioms explain most of the one-word differences (EU one word longer):

- **The loop works on a copy, and the copy leaves a block behind.** When EU has an extra `b` to the loop test (or to
  the next instruction), the original loops on a copy that register coalescing later removes, so the jump is never
  threaded: `for (z = lo; z <= hi; z++)` with `lo` set in the `if`/`else` (`duel_088C01F8`, `duel_088C050C`),
  `hi = n; while (lo < hi)` in the binary search of `duel_card_desc`, and `for (...; e != 0; e = next)` with
  `next = ef->next` in the body (`duel_field_base_stats`). Moving the initialiser (`lo = 0` after the switch) is not
  the same: it also moves the register.
- **A `u16` copy of a bit field, set by the loop test**: `for (k = 0; (m = duel_rituals[k].monster) != 0; k++)` and
  then `m ==` (the `andi v1,v0,0xffff` in the delay slot of the loop branch; `effects_088B1EAC`, three loops).

Also: `duel_list_find_id` indexes `duel.list[q + i * 2]` in EU (no walking `j`). `duel_08827A90`: `if (f())`.
Left open: `effects_zd` (`duel_088905D0` 40w -> 4w with `mask |= 1 << (i + z)` and `z` fixed at `p * 16`; what
remains is `z` and the player pointer in s0/s6, no declaration order moves it; not applied), `effects_088C134C`
(`duel_088C1B88` 14w -> 11w with an `int` counter, the second loop pair swaps s3/s4; not applied), `ai_cond6`
(`duel_08814EC8` 26w, `id`/`z` swap; declaration orders, a split initialiser and a ternary for `r` do nothing).

## `ai_08846498`, `field_st`, `attack_check` (2026-12-21)

`libduel_eng` 164/196. `duel_08846498`: the `for (...; e = next)` copy again (the extra `b`). `duel_count_same_name_other`:
`int q` (no cast in the test) and `id` declared last and assigned apart. `duel_attack_check`: `attr` and `level`
declared before `imm` (s7/s8). `ai_08840B5C` 28/29: `duel_0884107C` writes `1 << (z + q * 16)` (no `b` walker);
`duel_088413D0` is left at 17w. Also tried without effect: `duel_08832D14` (4w with `MIN(duel_w_08919654 - 1, ...)`
swapped, the load order is left), `func_0882228C` in `dd_action_menu` (`more`/`n` swap, 120 declaration orders),
`dd_fx_orb_update` (the `30.0f` constant is loaded after the pointer argument in EU; no spelling moves it).

## `ai_0885D4E4`, `effects_088BC9E0` (2026-12-21)

`duel_0885DA60`: `card = field_get_card(p, z)` is initialised before `pl`. `effects_088BC9E0`: the binary search in
`duel_find_candidate_enumerator_index` is a `while (lo < hi)` (EU jumps to the test first; US/JP `do`),
`duel_088BFB48` is a plain `for (i = 0; i < n; i++)` on a block copy `zz = z`, and `duel_088BDE24` compares through
a copy `kk = k`. `duel_088ADF28` (`effects_088A8B94`): `int p` without the `(int)` cast. Left: `duel_088A1584`
(`effects_0889CD38`) goes 54w -> 9w if the hand index drops its `& 1`, but the bit-field reload of `a->player` keeps
an `andi 0xff`; not applied. `effects_zd`: a separate base `b = p * 16` at any declaration position, with or without
the dead `z = 0`, stays at 4w.
`req_088D28F8` (2026-12-21): `duel_req_088D5DEC` declares `z` first and assigns `p` apart. Tried without effect:
`duel_088862DC` (`effects_v`, 62w -> 45w with `CARD_UID(duel.players[p & 1].field[a->zone].card)` for the cast
pointer sum; the hand loop keeps an `andi 0xff` like `duel_088A1584`), `dd_dice_draw` (its EU body does not move with
declarations or with `d->` for `dd_dice.`).

## Shift masks from the loop index: `effects_zd`, `ai_08815E90`, `ai_08839360` (2026-12-21)

Where US/JP walk a second counter for the bit (`for (i = 0, z = p * 16; i < 5; i++, z++) ... 1 << z`), EU computes
the bit from the loop index: `1 << (i + p * 16)`, written inline (a variable `z = p * 16` or `b = p * 16`, at any
declaration position, leaves `z` and the player pointer swapped). With a named base, the base is set in the loop
initialiser: `for (i = 0, pb = p << 4; ...) ... 1 << (i + pb)`. This closes `effects_zd` (`duel_088905D0`), and
fixes `duel_08815E90`, `duel_088163E4`, `duel_08818C34` (all four `switch (id)` loops) in `ai_08815E90` (24/27) and
`duel_0883E63C` in `ai_08839360` (`1 << (zz + ap * 16)`, both cases). `duel_0881616C` stays at 18w (`pb`/`i` in
s0/s1), `duel_0881657C` goes 284w -> 117w with the same first loop but is still two words long (not applied).

## Plain loops where US/JP rotate by hand: `effects_088A67D8`, `ai_08820618` (2026-12-21)

US/JP spell several loops as a guarded `do`/`while` on a local bound (`n = duel_w_089149F8; k = 0; if (n != 0) { head
= ...; do { ... } while (k < n); }`, `i = 0; if (*n != 0) { pl = ...; m = &pl->n_hand; do { ... } while (++i <
*m); }`). EU is the plain loop on the global or the struct: `for (k = 0; k < duel_w_089149F8; k++)` with
`duel_w_089147E4` read in the body, and `for (i = 0; i < duel.players[p & 1].n_hand; i++)` with
`duel.players[p & 1].` for `pl->`. Also `c[i]` for `c++` in `duel_088A6D2C`, and `pl->n_hand` for a cached `*n` in
`duel_08821124`. `effects_088A67D8` 13/14 (left: `duel_088A79F0`, `z` and the player pointer in s0/s1),
`ai_08820618` 33/40 (`duel_08821888` closes with `i` declared first; `duel_08820948` 241w -> 19w and
`duel_08821124` 471w -> 5w are left on the schedule of `q = 1 - p`). For `duel_08820948` and `duel_08821888` the EU
version is the whole function under `#if`, since the loop body moves out one level.
`deck_setup` (2026-12-21): `duel_piles_swap` uses `t.uid`, `duel.players[q].n_hand` (no cast pointer sum), sets
`u = s->uid` after the three counts, and writes each restored card through `DuelCard *c = &...[i]` (whole function
under `#if`). Tried without effect: `duel_08836370` (`ai_08835AEC`, the `next` copy and `t = &duel_ai_tab[i]` give
264/265 at best).
`effects_088A8B94` (2026-12-21): `if (!f(a, p, z))` for US/JP's `if (!f(a, p, z) != 0)` (two sites), `p ^= 1, i++`
in that order in `duel_088ABE60`, and `t->uid` compared without `& 0xFFFF` in `duel_088A9174` (the field is a 9-bit
bit field; US/JP keep the mask).
`effects_08867F54` (2026-12-21, partial): `duel_08868F80` compares `k * 1000 < lp` where US/JP walk `v += 1000`, and
declares `hi, mask, lo` / zeroes `mask, lo, hi` in a different order (3w left); `duel_08868C28` drops the
`(unsigned char)` cast on the bit-field player (11w left).
Small leftovers (2026-12-21): `battle_calc` closes with the `next` copy in the equip-card loop of its inlined
destroy check (both copies of the empty delay slot came from it); `duel_0883D798` (`ai_08839360`) the same in the
attacker-effects loop; `duel_08820D44` (`ai_08820618`) writes `duel.players[p & 1].field[z]` without the `pl`
pointer; `duel_08868F80` (`effects_08867F54`) tests `lp <= k * 1000`. Still open: `duel_088686B0` (EU enters the
loop at its test; `int` counter, `while`, `do`, `!= 4`, `<= 3`, a bound variable, a table pointer tried).
`effects_088C134C` (2026-12-21): `duel_088C1B88` uses `int` counters with no `(int)` casts and a separate
`unsigned int k` declared first for the deck loop (whole function under `#if`). The other 12-20 word files
(`effects_08867F54`, `ai_08840B5C`, `effects_088A67D8`, `dd_field`, `dd_lp_digits`) are register swaps that pointer,
declaration-order and loop-spelling variants do not move; what was tried is in `eu_todo.txt`.
`dd_fx_swirl` (2026-12-21): the grid `u` goes through a local (`u = sceVfpuScalarRound(...) + 1.0f; grid.u = u;`), and
the row's `y` is computed once before the inner loop of the twist pass instead of inside the
`sceVfpuVector3Set` call. Its `-O4,s` object has five float literals in `.rodata` that the `-O4,p` builds keep inline, so the file needs `// @rodata-eu 0x0886F62C-0x0886F640`; without it the module links them at the end and shifts `.data`. `dd_wline` (partial, 31w -> 5w): `edges`, `ep`, `corners`, `cp` set one per statement, and
`j`, `b` computed before `a` in the loop; the stack slots of `cnt` and `corners` are still swapped.
## Tier B pass (2026-12-06)

BOOT 180/225, `libduel_eng` 125/196, `libduel_draw` 112/125; 15 more files in C. All edits match US and JP without `#if`.

- `tools/permute.py` (`VERSION=eu`, one process per function, 12 minutes) matched 13 of 49 tier B functions, including the
  big draw ones (`dd_pyre_update`, `dd_fx_fusion_update`, `dd_burst2_update`). Its output is noisy (`__typeof__` temporaries,
  `do`/`while` loops, redundant casts); a reducer (`build/_min.py`, local) reverts diff hunks one and two at a time while the
  score stays 0, which left one to four small edits per function.
- By hand (variant lists scored in bulk, `build/_try.py`, `build/_try3.py`: six to ten spellings per function, all three
  versions at once): 14 more. Idioms that fixed several: the element addressed by the loop index (`list[q + i * 2]`,
  `nRepStatus[i]`, `ChangeFlag[i]`) instead of a walking pointer or a second counter; a second loop with its own
  variable (`j`) instead of reusing the outer one; a plain `int` loop for a 2-iteration player loop; declaration order
  (`best`/`m`/`z`, `ap`/`pl`); `while (x)` for a `for (k = 0; x != 0; k++)` scan; a copy of a parameter (`int c = k`).
- `(int)` casts that US/JP need can break EU and vice versa; `build/_try3.py` checks all three per variant.
- Data fixes: `ehpad` has a 9-byte table at 0x08872FBC (not 0x08872FC0) and a pi literal pooled at 0x08872FC8
  (`@pool-eu`); `lEhGe_InitParam`, `lEhGe_RecoverFBP`, `lEhGe_RecoverFBW` read from the code into `eu_syms.txt`.
- Still open in tier B: 25 files; the permuter got `duel_08804EDC` to 2 words and `duel_08812DBC` and others to 0.

## Tier B hand-matching pass (2026-12-06)

BOOT 184/225, `libduel_eng` 130/196, `libduel_draw` 113/125; 7 more files in C.

- Unconditional matches (all three versions): `lEhfDraw_DrawPrim` (declaration swap of `c` and `masking`),
  `Efs_Ptcl_Shad_Basic` (declaration swap of `v` and `count`, plus `p = pool->p; p += i;` instead of `&pool->p[i]`),
  `duel_0884DD94` (`ids[n++] = id;` instead of walking pointer `pp`), `dd_fx_lines_update` (compute `pj = &sp->p[j2]`
  at the top of the loop before `RAND15()`).
- `#if VERSION >= VERSION_EU` matches: `lCIP_AllReadReadEnd` (compute `nread` and `i = 0` before `base`),
  `get_minfo_id` (indexed `&minfo[i]` and hoisted `m = p->mac`), `duel_0889C8E0` (`1 << (z + (p << 4))` instead of
  walking `bit++`, plus `int z; int i;` order).
- Float literal pools (`@pool-eu`): `ehflash` (4 literals at `0x08872c00..0x08872c0c`), `dd_fx_lines` (8 literals).
- Observed in `duel_0888A938` (`effects_y`): EU drops `buf[256]` and `duel_wfmt_s` (`sp - 48` vs `sp - 560`) and passes
  `DIALOG_GetNameOfAttr(...)` directly to an EU-only helper at `0x088498dc` (right after `duel_0884ACD8` in `duel_dialog`).
- `dd_fx_swirl` (`libduel_draw` 114/125): `dd_fx_swirl_update` matched under `#if VERSION >= VERSION_EU` with `(int)j` in
  `w->grid[i][(int)j].u` (from `tools/permute.py`) and hoisting `y` to the `ii` loop header, plus 5 `@pool-eu` float literals.

## 2026-12-06: `libduel_eng` 152/196

The EU-only dialog helper `duel_dlg_text` (`0x088498dc`, formats via `duel_text_expand` at `0x088FB94C`, then `duel_host_call(0x31, 0, ...)`) replaces the
US `duel_wfmt_s(buf, 0x108, ...)` + `duel_0884ACD8` pair at many call sites. The EU `DuelDlgCards` has two leading words and is reached through
`duel_w_0891524C`. 17 more files in C after this (dialog callers, `ai_cond1/5`, `duel_text`, `field_find`, `field_count`, `attack_check`, ...).

## 2026-12-06 (round 2): `libduel_eng` 159/196, `BOOT` 188/225, `libduel_draw` 114/125

- Qualified 7 more `libduel_eng` files (152 -> 159/196): `effect_live` (11/11, single counter `i <= 4` in `duel_act_e30c0` case `0x123B`/`0x188C`, unconditional), `duel_start` (11/11, `while` loops in `duel_read_line` and `duel_setup_load_text`, signed `int p`, inline `link`), `act_cond` (51/51, `unsigned int p` and `(p = a->player) & 1` in `for` condition in `duel_0886E590`), `ai_cond4` (39/39, inline `a->player` in `duel_088106D8` and direct `CARD_IsThisReverseMonster` test in `duel_08810D08`), `effects_088B4560` (63/63, `while (k != 0)` in `duel_088B4D54` and `while (j < n) { j++; ... }` with inline `CARD_UID` in `duel_088B5E58`), `req_step` (57/57, indexed `duel_ids_08911D2C[k]` in `duel_req_host_3b_table`), `effects_088BC9E0` (53/53, `for (i = 0; i < n; i++)` with `int zz = z;` after `switch` in `duel_088BFB48`).
- Qualified 1 `BOOT` file (187 -> 188/225): `common/movie/sound` (14/14, `for (i = 0; i < 2; i++)` loop for `snd_out[i]` in `soundbuf_create` under `-O4,s`).
- Partial / near-match findings recorded in `config/eu/eu_todo.txt`:
  - `battle_calc` (`duel_088482F8`): `for (i = 0; i < 2; i++)` loops + `DAMAGE[i]` indexing in `0x151E` and `SPEC_NEXT_REC` reduce the diff from 1923w to 4w (`bnez` vs `bnezl` at `ef->kind < 6`).
  - `deck_setup`: `duel_deck_build_uids` matches with indexed `u[j]`; `duel_piles_swap` drops from 178w to 4w (`v1` vs `a1`) with `duel.players[q].n_hand` and `DuelCard *c = &...`.
  - `duel_result`: `duel_records_update` is 491/491 words (no extra block; indexed `rec[i]`/`cur[i]` drops diff from 443w to 67w `s2`/`s3`/`s4` swap); `duel_bonus_calc` uses `b = &cur[i]` with `s0 = &cur[i + 0x28]` CSE.
  - `duel_finish` (`duel_char_find` matches with `while (lo <= hi)`), `card_desc` (`duel_0884E9E8` matches with direct `if (d->target(a, p, z) != 0)`), `ai_08835AEC` (`duel_088367A8` matches with `duel_ai_tab[i]`), `effects_0889CD38` (`duel_088A0328` matches with `i`/`p` decl swap), `effects_088B9CC8` (`duel_088BAB94` 42w with `locs[n_locs++]`).
- No new EU-only symbols or struct layouts were required in this round.

## 2026-12-06 (round 3): `libduel_draw` 121/125, `BOOT` 189/225, `libduel_eng` 159/196

- Qualified 7 `libduel_draw` files (114 -> 121/125) and 1 `BOOT` file (`src/main/ygsys_recipe`, 188 -> 189/225):
  - `dd_fx_orb` (`dd_fx_orb_update`, 7w -> 0w, unconditional + `@pool-eu` 1 literal): `dd_rand_dir(float *out, float len)` parameter order (pointer before float, same EABI32 registers `$a0`/`$f12`, fixes argument evaluation order); `@pool-eu 0x0886ea3c`.
  - `dd_action_menu` (`func_0882228C`, 11w -> 0w, unconditional): split declaration from initialization (`n` declared before `more`, while `more` is assigned before `n`).
  - `dd_field` (`dd_field_update`, 14w -> 0w, unconditional + `@data` `0x088734b8..0x088734d0` + `@pool-eu` 3 literals): `loop = (dt > 0.0f) ? 1 : 0;` inside `if (m)` (fixes `s1`/`s2` `loop`/`f` swap).
  - `BOOT/src/main/ygsys_recipe` (`YgSys_Recipe_DoUseDuel`, 30w -> 0w, unconditional): signed `int i` (dropping `(int)i` cast) + `int spare;` declared before `unsigned short owned;`.
  - `dd_lp_digits` (`lpc_drum`, 19w -> 0w, `#if VERSION >= VERSION_EU` + `@pool-eu` 3 literals): `cur` before `next` in declarations + `tx = uv[0]; ty = uv[1];` locals before `dd_lp_rect` (loads `uv[0]`/`uv[1]` before `0.5f`).
  - `dd_fx_trail` (`dd_trail_update`, 45w -> 0w, `#if VERSION >= VERSION_EU` + `@pool-eu` 4 literals): signed `int j` in `for (j = 0; j < 8; j++)` + indexed `&d->curve[0][n9]` in `EhMath_Spline_Interp`.
  - `dd_fx_glow` (`dd_fx_glow_update`, 52w -> 0w, `#if VERSION >= VERSION_EU` + `@pool-eu` 6 literals): `void *list = 0;` at top + `int *pb = core_bones;` (removing `FxVec3 *pc = &c;`).
  - `dd_fx_orbs` (`dd_orbs_update`, 66w -> 0w, `#if VERSION >= VERSION_EU` + `@pool-eu` 5 literals): `ang = 0.017453292f * (DD_RAND(r) / 32767.0f);` before `o->phase = 12.566371f * o->idx / 5.0f + ang;` + `xo = (io - 2) * 45;`.
- Patterns that worked:
  - **Splitting declaration from initialization** lets declaration order and live-range start order vary independently (`func_0882228C`).
  - **Pointer-before-float parameter order** when EABI32 puts them in separate register banks (`$a0`/`$f12`) flips argument evaluation order (`dd_rand_dir` in `dd_fx_orb`).
  - **Extracting a sub-expression into a local before a compound expression** fixes both constant-load/scheduling order (`tx, ty` in `lpc_drum`, `ang` in `dd_fx_orbs`) and callee-saved register priority (`void *list = 0`, `int *pb` in `dd_fx_glow`).
  - **Signed loop counter** (`int` instead of `unsigned int`) and **indexed array access** instead of walking pointer (`dd_fx_trail`, `YgSys_Recipe_DoUseDuel`).
- Partial / remaining:
  - `dd_wline` (`dd_wline_draw`): reduced from 31w to 5w with `j`/`b` computed before `a` and split `ep = edges` / `cp = corners` (remaining: `0x40(sp)`/`0x48(sp)` `cnt`/`corners` spill slot swap).
  - `dd_dice` (`dd_dice_draw`, 21w: `s4`/`s5` `x`/`y` swap), `dd_fx_rock` (`dd_fx_rock_update`, 80w: signed `i < 8` + `$f23` for `k = (float)i2 / 16.0f`), `dd_duel_options` (`opt_draw`, 343w, untouched).

## 2026-12-07: `libduel_eng` 163/196, `libduel_draw` 121/125, `BOOT` 189/225

- Qualified 2 `libduel_eng` files (161 -> 163/196):
  - `ai_08846498` (`duel_08846498`, 14w -> 0w, `#if VERSION >= VERSION_EU`): `f = f ? (duel_088D1438(sp, sz, 0, 0), f) : 1;` produces the diamond CFG `b loop_test; nop` at the end of the `while (e != 0)` loop under `-O4,s`. US/JP (`-O4,p`) have no extra branch and keep `if (f != 0) ... else f = 1;`.
  - `deck_setup` (7/7, `#if VERSION >= VERSION_EU`): `duel_deck_build_uids` uses `for (j = r->n_main - 1; j >= 0; j--)` with `u[j]` instead of `*q--`; `duel_piles_swap` uses `duel.players[q].n_hand`, `u = s->uid;` placed after `duel.players[q].n_hand = s->n_hand;`, and `DuelCard *c = &duel.players[q].<pile>[i];` before `unsigned int uid = *u++;`.
- Pattern note (KIND 1): scanning `build/eu/elf/libduel_eng.elf` and `libduel_draw.elf` for `0x10000001` (`b .+8`) before a branch in matched C found `dd_cobj_goto` (`for (...);`) and `duel_0880A2B8`/`duel_0880A400` (`v = MAX(v, st.def)` ternary assignment). Ternary assignment (`x = cond ? (call(), x) : val;`) is the exact idiom for `b loop_test; nop` at the end of a conditional in `-O4,s`.
- Partial progress recorded in `config/eu/eu_todo.txt`:
  - `ai_08835AEC` (`duel_08836370`): 130w -> 9w with `int i; (unsigned int)i < 0x17`, `while (k != 0)`, and `if (n > 0) { big = 0; do { ... } while (big < n); }`.
  - `effects_0889CD38` (`duel_088A1584`): 54w -> 9w with `duel.players[a->player & 1].n_hand` and unmasked `a->player` in `duel_slot_effect_with` and `hand[i]`.
  - `duel_result` (`duel_records_update`): 67w -> 60w with `rec[i]`/`cur[i]` and `int i` declared first.
  - `ai_cond0` (`duel_ai_0881D17C`/`D464`/`D9C8`): 24w/40w/19w with `for` loops and unmasked `a->player`.

## Merge of `eu-tier-b` (2026-12-22)

The two branches had worked the same files in parallel; the sections above mix both, so their running counts do not add up.
After the merge (`check-all` 23/23 in JP, US and EU): BOOT 193/225, `libduel_draw` 121/125, `libduel_eng` 176/196.
Where only the branch had a file in C, its version was merged into ours; otherwise ours was kept. The EU text helpers
keep the names `duel_wcpy_nocolor` / `duel_dialog_plain` (the branch called them `duel_text_expand` / `duel_dlg_text`).
