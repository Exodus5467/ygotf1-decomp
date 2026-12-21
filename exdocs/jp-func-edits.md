# JP build: editing the shared C so it reproduces the JP bytes

Date: 2026-11-30. State: `make REGION=jp check-all` and `make check-all` -> 23/23 MATCH; **668 of 783** src files are C in the JP build (664 before the batch-2 edits; 610 before the small edits below; 591 before the tool fixes; 552 before the C edits).

## Mechanism (observed)

- `make REGION=jp` adds `-DREGION_JP` to the mwcc flags (`Makefile`). The C stays shared: JP differences are `#ifdef REGION_JP`
  (or macros in `include/region.h`, `DK_*` in `libdeck.h`, `DS_*`, `DT_*`, `SC_*`, `TT_*`, `PW_*`, `DECK_NAME_LEN` in `game.h`...).
- `config/jp/jp_edit.txt` (`module/file  note`): files edited for JP. `tools/region_gen.py` skips the "function is close/small/..."
  and call/data-reference checks for them; the real byte compare of the build decides, and `tools/region_loop.py` still demotes
  a failing file to `auto_asm.txt`. `config/jp/jp_todo.txt` lists files tried whose functions do not all match yet.
- `tools/check_file.py` and `tools/mwcc_check.py` honour `REGION=jp` (JP ELF, JP function addresses, `-DREGION_JP`):
  `REGION=jp python3 tools/check_file.py <m> src/<m>/<f>.c` -> masked per-function result in seconds (no link).
  Masked compare hides LO16 offsets and layout shifts, so the build (`region_loop.py`) is still the judge.
- `tools/jp_diff.py <m> [file ...]` (after a failed `make REGION=jp MODULE=<m> check`): differing words grouped by file/function.
- `tools/region_gen.py`: `close` functions also vote for data anchors (fewer "no JP address" symbols).

## What differs in JP (observed, from the bytes)

- Text buffers are shorter: deck names and search words 24 characters (US 32; `SysSave.deck_name`, `PlayerSlot.deck_name`, `SaveRec.name`,
  `DkDeck.name`, the 8 search words of the deck screens, title `TDeckRec/TExtList/TFdDeck` names), save blob 0x100 (US 0x200), `libpassword`
  card name buffers 0x3D (US 0x45), title `msg_buf` 0x100 (US 0x200); `SysSave` is 0x430 smaller (+0x20 gap), `GameState` 0x40.
- Name input limit 9 (US 16); sort menu item width 0x60 (US 0x88); overlay hint x 26/266/232 (US 14/254/208).
- `FontCtx`: no `font2`, scratch 0x28000 (US 0x30000), alt character 0x3299; `wc_break_class` has no `,` / `"` classes (`> 0` tests);
  no `region_get` switch in `font_init`.
- `region_get()` returns 0; `newgame_init` calls `lang_apply()`, version 0x10001.
- Counts one lower/higher in several places (title menu/language counts, effect/animation ids): constants per function (see "Small edits" below).

## Next (not done)

- `config/jp/jp_todo.txt`: font_layout_text/wtext (large), cardlist/cardinfo (`card_draw_stats` has no `fade` argument in JP), libtitle
  (~20 functions with one constant), libfield/libshop/libcharalist/libselect_card `calls another function` (callee differs), `dd_fx_*` id shift,
  the `*_draw_word_bar` progress bar (`progress * 0xA2 / 1000`, min 4), ds/dt/sc `*_draw_info/row/help` geometry.
- Files whose `.data` differs (`dk_draw` `dk_title_x` table is absent in JP, `dd_chr_models*`, `shop_main`) need data variants, not only code.
- Reproduce (WSL, tree on ext4, CRLF -> LF done by the sync): `bash build/_loop2.sh [--max-iter N] [module...]` (see `build/_*.sh` in the main checkout).

## Tool fixes (2026-11-30): 591 -> 610, no C change

- **Start of a changed function** (`tools/region_map.py`, `func_start`): the JP start of a non-identical function was its first equal
  word minus that word's US offset, wrong by the words JP inserted/removed before it (prologue, argument moves). Now: the end of
  the previous function when that one is identical (US functions are contiguous by construction); else the word after the nearest
  `jr ra` + delay slot (within 8 words, only when the US function also follows one). 35 starts moved, among them
  `pda_draw_options`, `fclk_list_setup`, `shop_draw_list`, `sc_layout_scroll`, `ds_layout_scroll`: the `jal` targets that put
  f_cal, f_clock, shop_clerk, sc_lists, sc_move, ds_lists/mode/move/state/res in `auto_asm.txt` (+10). The BOOT import names of
  the gmodules follow (`gu_draw_buffer_cur`).
  Real call changes, in `jp_todo.txt`: f_choice/f_dlg/f_hud call `YgSys_GetSaleZone` where US calls `YgSys_GetLang`; cl_draw
  calls `YgFont_PrintLine64` where US calls `YgFont_PrintLineFit64`.
- **GCC-track files** (`tools/check_file.py`): a `// @cc gcc` file has no `@range`; its functions are the `// @gcc lo-hi [name]`
  ranges of the files that name it (the `AttributeError` in `jp_todo.txt`). A parent's `@gcc` ranges are now holes too (they
  were counted against the mwcc object: `BOOT/crt0 0/28`). `check_file.py --selftest` checks the lookup.
- **Padding is not code** (`region_map.py`): trailing zero words (alignment before a 64-aligned `exit`: 5 words in US, none in
  JP) no longer make `__errno` "medium"; `region_gen.py` maps a hole that starts inside a function from that function, and
  `splat_config.py` drops an `@asm` hole that is empty in JP. libc_stdlib + libc_stdlib_gcc + nl_bsearch/callocr/dtoa/errno/exit (+7).
- **16-aligned subsegment** (`tools/fix_ld.py`): `. = ALIGN(16)` before a C subsegment whose start is 16-aligned (no-op when the
  layout before it is right): JP pads 8 bytes before `sceDeflateDecompress`, US none. gzip + gzip_gcc (+2).
- Still asm, with the real JP result in `jp_todo.txt`: crt0_gcc (`_start`), libgu_gcc / libgu_ctx_gcc / libgu_state_gcc
  (7/4/7 functions differ), vfpu_mem (`vfpu_memmove` does not exist in JP; vfpu_mem_gcc 9/9 matches but follows its parent).
- Reproduce: after a `region_map.py` change, regenerate `build/region/jp` (`region_map.py --us build/rin/us --jp build/rin/jp`)
  before `region_loop.py`. A stale `tools/ext/psp_gcc_insand.so` (older than `tools/psp_gcc_insand.c`) makes cc1 hang on the
  libgu files: rebuild it as `tools/setup_toolchain.sh` does.

## Small edits (2026-11-30): 610 -> 664

Edits under `REGION_JP` (or a macro) in 54 files; `make check-all` and `make REGION=jp check-all` 23/23. Recurring JP differences
(observed in the bytes):

- **Ruby/Japanese tests ask the sale zone**: `YgSys_GetLang() == 0` becomes `YgSys_GetSaleZone() == 0` in the field menus
  (`RUBY_LANG()` in `region.h`: f_choice, f_dlg, f_hud, f_talk). Elsewhere the language test is simply gone in JP (always the
  Japanese branch): tlist_draw/tut_window line pitch, sndapi voice volume, title logo fade, dd_cutin text (one `PrintLine64`),
  cl_list voice mark, password `SetLinePitch`; dd_chr_voice returns early when the language is not Japanese.
- **Animation/effect ids**: JP has one more id at 0x81; every id >= 0x81 is +1 (`FXID()` in `region.h`; the `dd_mon_anim_ranges`
  table proves the threshold). Used by dd_fx_aura/cardse/glow/slot/times and dd_mon_anim (tables included).
- **24-character deck names** reach more structs: `PlayerSlot` is 0x178 (US 0x188), recipe at +0x70 (`SLOT_RECIPE_OFF`), `GameState`
  0x700: use `sizeof(PlayerSlot)`/`sizeof(GameState)` instead of 0x188/0x740 (dmgr_janken, dd_scene, duel_net, s_duel, tut_script,
  t_scene). title `TFdTail` is at `title.duel` +0x10F0 and its decks at +0xFE0 (US +0x1180/+0xFF0).
- **Narrower UI**: limit list items 200 (US 300), shop help box 0xBC (US 0xD4, buttons 0x41), tutorial box w/h 0xF0/0x50 instead of
  `max_w/max_h`, `text_head` width 0x100; title text mode 0 instead of 2 (t_duel, t_ext).
- **Title**: state 14 sub-screens are numbered one lower (`TSUB()` in `libtitle.h`); `YgSys_Ms_UtilityInit` modes one lower
  (name save 4, load 3); no `YgSys_SetLoading` around `DuelCard_Init`; `title_lang_load(0)` calls `YgSys_SetDefaultLang`.
- **Help without `hl_allowed`**: the duel menus test `!dd_is_tag_duel() && !YgSys_IsNetActive()` (dd_card_popup/select, dd_lp).
- **Card logic**: card 0x143B moves between AI switches, duel_desc tables have other counts (`DESC_N_*`), a few rule tweaks
  (req_effect counter message, chain_prompt picked card, duel_result record 39). `SceUtilityHtmlViewerParam` is 0x98 (older SDK).

Tool change: `tools/region_gen.py` lets the build judge the data bytes and data size of files in `jp_edit.txt`, and looks for names
with no JP address only in their JP branches (`jp_text`: drops `#ifndef REGION_JP` bodies and the `#else` of `#ifdef REGION_JP`;
selftest). A prototype of a US-only function must sit under `#ifndef REGION_JP` too.

Left as asm (in `jp_todo.txt`): act_cond2 (JP has an extra function at 0x0887DB3C), t_update (`title_update` calls the real JP
`tlang_update`, the map puts it elsewhere: t_lang is large), card_desc / f_digits (a data name with no JP address), menu_widget
(label table data), f_hud3 (clock drawn differently), crt0_gcc. Helpers used (scratch, not in the repo): a US/JP disassembly diff
of one function with relocations masked, and the same against the `check_file.py` object.

## Batch 2 (2026-11-30): 664 -> 668

- **t_update**: `title_update` called the real JP `tlang_update` (0x0880EA44); `region_map.py` put it at 0x0880E970, inside
  `tlang_enter`, because its first equal word lies 53 words before its start (beyond `SNAP`). `func_start` now also takes the next
  `jr ra` + delay slot within the function's US length when nothing is found within `SNAP`. Effect on the whole map: 3 starts move,
  `tlang_update` and `sceGuCopyImage` (now right after the identical `sceGuDrawSprite`) are right; `fegg_make_list` goes from one
  wrong start to another (JP 0x0882953C; f_egg is asm). The JP opening movie is `movie/opening.pmf` (US `opening_a.pmf`).
- **act_cond2**: the JP-only handler `func_0887DB3C` (card 0x1AAD, 4th word of its handler-table entry) is in the C under
  `REGION_JP`: a field card (kind 5) whose flags have neither bit 22 nor bit 23 set.
- **Data with no anchor** (`tools/region_gen.py`): a data symbol in `symbols/<m>.txt` may carry `jpaddr:0x...`, read by hand from
  the JP code (lui/addiu pairs), used when no anchor maps it. card_desc (`duel_desc_2/3`) and f_digits (`field_hudbox_cells/pos/icons`).
- Still asm, reasons in `jp_todo.txt`: f_hud3 (`fld_hud_clock_draw_b` rewritten in JP), menu_widget (label table data), crt0_gcc.
  The `N-1/N` entries already C were removed from `jp_todo.txt`.

## Update 2026-12-01: 680/783 (without the region_loop)

Done without `tools/region_loop.py` (see `exdocs/jp-loop-unsafe.md`): C edits, `qualified` only on the affected entries of
`config/jp/ranges.json`, `splat_config.py` only on the affected modules, gate `build/_check.sh` + `_checkall.sh` (23/23 in both regions).

- Files that already matched and were only waiting for a JP address: `gfx` (`sceGuSwapBuffers`), `dk_main` (`dk_heap_mem` 0x08823F90,
  `dk_scene_data` 0x08823F7C, read from the JP `lui/addiu`), `dt_filter` (false positive: `dt_profile` only appears in a comment).
- Functions that do not exist in JP: `fld_bgm_volume` (`f_item`) and `vfpu_memmove` (`vfpu_mem`, whose mwcc part is empty in JP;
  `vfpu_mem_gcc` needed its own `qualified`, which said "parent vfpu_mem is asm").
- Constants: `dd_card_declare` (width 200, like `ll_menu`), `ai_cond6` (`duel_ai_cards` has 0x100 entries, JP 0x08905C90),
  `t_fdlobby` (`TSUB()` in the sub-screen numbers), `ds_sortmenu`/`sc_sort` (`ds/sc_draw_button` without the color argument in JP).
- `symbols/jp/BOOT.txt` corrected from the JP BOOT `.symtab`: `sceGuSwapBuffers` at 0x08805AB4 (region_map had put
  `gu_draw_buffer_cur` there), `gu_DrawBuffer` (= `sceGuDrawBuffer`) 0x0880526C -> 0x08805274, `sceGuDebugFlush` 0x0880836C -> 0x0880835C.
  The JP `.symtab` is the reliable source for the BOOT names/addresses; a redone `region_gen` undoes these function corrections
  (only data has `jpaddr:`).

## Update 2026-12-01 (2): 691/783, the deck screen families

The four deck screens (`dk_` editor, `ds_` swap, `dt_` tutorial, `sc_` card selection) are almost copies; the same
JP difference repeats in each one. Same flow without the region_loop.

- `*_draw_help` (`dk/ds/sc_parts`): the 0xBC help box that `dt_parts` already had.
- `*_draw_word_bar` (`dk/ds/dt/sc_word`): JP fills `progress * 0xA2 / 1000` with a minimum of 4 (US `progress * 0x9A / 1000 + 8`);
  `dk/dt_draw_word_win` cursor of height 0xE; `DkWordWin` of 0x44 bytes in JP (`sizeof` instead of the literal 0x54).
- `*_draw_info` (`ds_draw`, `sc_info`; also `dk_cards`, `dt_edraw`, which stay in asm because of other functions): JP does not turn on the
  matrix font for the name and prints the type right after it, with `YgFont_PrintLine64` (no `+ 0x40`, no Fit).
- `ds/sc_draw_button` without the color argument in JP (`t.color` stays 0): `ds_icons`, `sc_info` and the callers
  (`*_action`, `*_fmenu`, `*_sort*`; `ds/sc_draw_action_item` in JP does not gray out).
- `sc_draw_title`: `YgFont_PrintLine64` instead of `PrintLineFit64`, width 0x3D80. `check_file` masks `jal` targets;
  only the link showed the import swap.
- Still in asm in these families, with differences of 100 to 280 words: `*_draw_row(_small)`, `*_fmenu_open/draw_values`,
  `*_action_step2`, `*_action_mark_open`, `*_layout_scroll`, `dk/dt_move`, `dk_help`, `dt_lesson`, `sc_input_mark`.

## Update 2026-12-01 (3): 706/783, different data and constants (without the region_loop)

Same flow without the loop (`_qual.py`, `_regen2.sh`, gate `_check.sh` + `_checkall.sh`; scripts in `build/`, gitignored).
New helper (scratch, `build/_jpf.sh MODULE FILE FUNC [ctx]`): unified diff of the JP original against the `-DREGION_JP` compilation of
a function, with the relocated operands masked and the original's call list by name.

- **Different data (8 files)**: `dk_draw` (JP has no `dk_title_x`; empty `@data` maps equal a<b, `splat_config.py` skips
  the empty `@data`), `rv_menu` (`rv_menu_items[1]`), `ca_index` (26-letter alphabet), `modmgr` (`SYSTEM_MODULES` 5 and 6 with 0,0),
  `shop_main` (`shop/all.ehp`), `dd_chr_models2/3` (rest poses of chr19/chr40), `menu_widget` (a single language: 4 texts, no
  `YgFont_GetFontSizeFit64`). The anchor-based data map was wrong in `dk_draw` and `menu_widget` (start of the block in JP found
  from the bytes); in `dmgr_partner` and `t_partner` the start of `@data` moves up because the file-name table has 32 entries in JP
  (38 in US): a local or global `names[38][0x40]` becomes `[32]` and the `d_menu_partner_*` block disappears.
- **Constants**: `JPV(us, jp)` in `region.h`. `Ms_UtilityInit` mode 5/6 -> 4/5 (JP reuses the `4` of the `switch`), step of the options
  menu 3 -> 2 (`first`, `tcfg_create`, `opt_init`), `fbm_update`, arrow spacing 68 -> 48 (`tcfg_arrows`).
  `SLOT_RECIPE_OFF`/`sizeof(PlayerSlot)` in `duel_finish` (and `duel_deck_stats_cur` got `jpaddr:0x0891A330`); `DMGR_GS_SIZE` 0x700 in
  `dmgr_main` (already 22/23; `dmgr_voices_load` is missing); `name[DECK_NAME_LEN]` buffers in the `*_draw_deck`.
- **Structure**: `dd_ev_36()` is not called at the end of `dd_ev_03/49`; `tcfg_update` without the special case of step 3 (JP decrements and
  only then tests the language); `YgAdh_Init` without zeroing `net_umd_count/net_pad_count`; `t_menu` with `x/w` of the "non-Japanese" branch 180/160
  and the main menu branch `x=160 w=160 y=50 h=26`.
- **Message windows** (`t_msg`, `f_msg`, `shop_msgwin`, `tut_text`: same functions, same word counts): in JP `gap` is
  always 1 (no `switch (YgSys_GetSaleZone())`) and the sum is `i * 1`; order of the `flags` locals after `i, y, extra` in shop. Still missing
  `*_draw` (189 words) and `*_paginate`/`measure` (74): rewrites, the same in four files.
- **Unexplained**: `t_fddraw` matches 8/8 in `check_file`, but once qualified the JP link shifts `.data` by 0x170 (the rodatas and `@data`
  have the same size as US). Stays in `jp_todo.txt`.
- **Rewrites (stay in asm)**: `net_main` (`YgAdh_Update`: another state machine), `dd_help_window`/`dd_help_launch`/`dd_help_index`
  (help window), `t_lang` (`tlang_update`), `cardinfo`/`cardlist`/`font`, `dmgr_result`, `drec_draw`, `f_egg`, `f_pdamenu`,
  `dd_duel_options`/`t_cfgdraw` (`draw`/`row`/`text`).

## Update 2026-12-01 (4): 707/783 (tier 4)

- **t_fdvscpu** in C: the sub-screen numbers of `title.sub` and of the `next_sub` are one lower from 4 on (`TSUB`); the entry screen
  (`case 0` of `tfd_draw`) draws nothing; `TFdDeckFlags` is 16 bytes earlier (`JPV(0xA8C, 0xA7C)`); `tfd_rule_item` draws the
  number at `x + 5` and the order of the locals is `n, tx, ty, id, t, name, lit, f`. The rodata map starts 4 bytes later (the first word
  belongs to the `t_fdnet` table, which is one entry larger in JP).
- **f_bag** 27/28 (`BAG_LANG()` = 0 in JP: only the Japanese branch; `fbag_tab_draw_off` draws two `fld_draw_cell1` strips; `fbag_item0_draw`
  computes `(y + 1) * 64` once; `fbag_item1_draw` uses `cursor_w - 0x21` straight from `field_bag`; `fbag_help` without the `sel >= 0` test;
  `fbag_update` without the 0x8000 button on tab 2; `fbag_draw` uses `fbag_tabs_jp` instead). `fbag_open` is missing: the shape matches (title
  centered after the create with `240.0f - 0.5f * w`, tab without a language `switch`), but mwcc keeps the `-1` of the colors in an extra
  saved register (s0 free after the `st`) and the original does not; permuting locals/pragmas did not solve it (best: 110 words).
- **dd_duel_options** 17/19: `opt_update` (`first = JPV(3, 2)`, the up branch without the `== 3` case and with the language test), `opt_text`
  (without the centering). `opt_draw` (713 words) and `opt_row` (239) are missing: rewrites.

## Update 2026-12-01 (5): 712/783 (tier 1: data only)

- Five files already had identical text and only `@data` moved place/size: mapping the data block in `ranges.json` was enough
  (`build/_finddata.py MODULE US_START US_END` finds the JP address from the bytes at the start and end; `build/_mapdata.py` writes the keys).
  `f_chr` (JP starts at 0x8839A98, the alignment padding before `field_chr_flat_ofs` is 8 bytes), `f_face`, `ehf_cmd`
  (0x28 in JP), `html_url` (JP has 2 URLs: `dl/` and `konami.co.jp`; `case 1..6` and `default` use the second) and `cip`
  (JP only has the `_j` and `_e` files; `lg_apchCIPName`/`mName` = `{j, e, j, j, j, j}`).
- `dk_mode`: mapping the block (0x1C8 at 0x882271C) is not enough, `dk_set_mode` is a rewrite (small); reverted.
- `f_date`: JP has no `fdate_text_us` (0x14 data block, without the suffix table), and `fdate_draw` is a small rewrite.

## Update 2026-12-01 (6): 716/783, message windows (tier 2)

`t_msg`, `f_msg`, `shop_msgwin` and `tut_text` in C (same four functions, same recipe; gate 23/23 in both regions).

- **paginate/measure**: JP does not skip the space after the break (no `YgSys_wcslen`, no `count++`); order of the locals `pos, i, flags`
  (`c, i, flags` in shop) so the registers come out `flags=s2, i=s3, pos=s4`.
- **layout/place (relayout)**: mixed style of the original: the start uses `tmsg.x` directly (global), the loop uses `m->line[i]`. Shape that matches:
  `i = 0; if (G.nlines > 0) { do { ...; i++; } while (i < m->nlines); }` with `int i` declared before `flags`, and `y += i` (no `gap`).
  `shop_msg_layout/place` already matched with only `gap = 1`.
- **draw (190 words)**: JP has no `switch (YgSys_GetSaleZone())` in the loop; it uses `l->y`/`l->h` directly (no `y`/`h` locals),
  `off = (int)(page * ((1.0f + fh) * nlines))` and, when `off > 0`, `adj = -((unsigned short)YgFont_GetStrBoxSize(w<<6, (off+2)<<6, text) >> 6)`
  (`YgFont_GetStrBoxSize` is a libehsys import, declared in the file itself). Scissor condition: `l->y + l->h + 1 < 0x110 ? l->h + 1 : 0x110 - l->y`.
- Scratch (gitignored): `build/_msgjp.py`, `build/_wrapjp.py FILE FUNC NEWFILE` (wraps the function in `#ifdef REGION_JP ... #else ... #endif`).

## Update 2026-12-01 (7): 720/783, duel help window (tier 2)

`dd_help_launch`, `dd_help_window`, `dd_help_index` and `dd_help_scene` in C. The JP help does not branch on language:
- `hl_allowed` does not exist in JP: the body (mode 5/6/8, network, tag duel, cutin) is inline in `hl_open`, without the `DuelSetting`
  check or `YgSys_xDuel_IsBusy`; `hl_update` does not call `dd_mode_set_flag(0)`.
- fonts (`help_font_flags`, `hidx_font`, `hscene_top_font`, `hguide_font`): `SetRubyCharFlg(1/0)` directly, without the `if (GetSaleZone()==0)`
  (in `hidx_font` the test stays at the end, after `SetDefaultColor`).
- `hidx_*`: widths without the `+ 1` (`JPV(1, 0)`); `help_draw` and `help_draw_item` with a fixed y of 6; `hscene_draw_top` and `hguide_draw` use
  `YgFont_PrintLine64` (no Fit) with fixed positions (`hguide_draw` without the `switch (YgSys_GetLang())`).
- `dd_help_scene`: `@rodata` loses the `switch` table (0xD8 -> 0xC0), new rodata map in `ranges.json`.
- `dd_pad_guide`: `guide_caption` uses `YgFont_PrintLine64(px, py, 480 - px)`; `guide_draw` still does not match (118 diff lines: JP
  computes `mw = max(w)`, `tw = 2*mw`, `th = max(h)` without storing into the arrays, and the registers come out in another order).
- `t_lang`: `tlang_enter` matches (JP: `hilite_idx = cfg_lang = lang`, no `-1` and no `cursor`); `tlang_update` is another state machine (no
  `blink` block, `cfg_lang = r` without `+ 1`, and `sub` does not go to 3), still in asm. `shop_list_header`/`shop_list_row`: rewrites with fixed positions (~190 words).

## Update 2026-12-01 (8): 740/783, deck screens (tier 3)

The four deck screens (`dk`, `ds`, `dt`, `sc`) are clones: the same edit serves all four. In C now: `*_action`, `*_fmenu`, `*_cards`/`dt_edraw`/`sc_panes`, `dk_mode`/`dt_mode`,
`dk_move`/`dt_move`, `dk_help`, `dt_lesson`, `dt_text`, `sc_input`.
- **`*_action_step2`**: JP has no `done` (cases 2/3 do not close the menu with `ReqestCloseAnim`; the end is always `step = 0; cancelled = accepted = 0`).
  **`*_action_mark_open`**: without `def.max_w = 0xF4` (`item_w = 0xF4` stays).
- **`*_fmenu_open_values`**: case 7 with `def->w = 0xA3` (US 0xB7) and without `pad_l/pad_r += 10`. **`*_draw_fmenu_values`**: without the re-centering of `bx`;
  `bw = m->def.w - 0xD` is computed inside the `if (gim != 0)`; the label uses `PrintLine64((bx+4)<<6, (y-0xF)<<6, (480-(bx+4))<<6)`.
  `ScWordWin` (sc_fmenu) shrinks by 0x10 with `WORD_LEN`: `pad[0x48 - (32 - WORD_LEN) * 2]` and `sizeof` in `EhHeap_Alloc/memset`.
- **`*_flight_*`**: destination window with width `0xAE` (US 0xE0) and `tab` limit `0x57` (US 0x70); in `*_flight_undo` JP does not test `dst[0] < 2`
  (`DK_FLIGHT_SRC2_OK`). `dt_cmd_hint`: width `0x6B` (US 0x93). `dt_win_open`: without `max_w/max_h`; **JP calls `YgSys_GetLang`, not `GetSaleZone`**
  (`check_file` masks the `jal`s, only the full link catches the swap).
- **`dk_help`**: header with `PrintLine64(0x580, 0x280, 29312, ...)`; `dk_help_header_font` without the `if (GetSaleZone()==0)`.
- **`*_set_mode`**: JP calls `select_tab(0, 0, 2)` after the `if (tab >= 0)`, not before. `*_modes` tables: JP has 8 bytes (dk) / 4 bytes (dt) of
  zeros after the table (alignment of the following `*_tabs`); in dk it became a zeroed 9th row, in dt a `struct { DtMode m[8]; short pad[2]; }`.
- **card rows** (`*_draw_row`, `*_draw_row_small`): JP only has `if (GetLang()!=0) MatrixFontFlg(1)` before and `MatrixFontFlg(0)` (no `if`) after the name;
  no `WordSeparateFlg` inside the pair (the one in `row_small` outside the pair stays). `dt_draw_title`: counter x fixed at 0x19D, `dt_count_x` does not exist in JP
  (the data block shrinks by 12 bytes, adjusted in the map).
- **`dt_text`**: the `draw/layout/relayout/paginate/font_begin` functions are copies of those in `tut_text`; the port was mechanical (`build/_port_text.py`).
- **`sc_input`**: a single language in the tab tables (`SC_TAB_LANGS`, `SC_TABS()`); `sc_tab_pos/rect` does not call `YgSys_GetLang`.
- Open: `ds_layout_scroll`/`sc_layout_scroll` (JP masks `total` before `view`; no variation of types/order of locals reproduced the 109 words),
  `dk_help_ui` (large `dk_help_bar_draw`).

## Update 2026-12-01 (9): 758/799, ad hoc network and free-duel entry (tier 1)

- **Already identical** (qualified without C edits; their only blocker was declaring `net_finish`, which JP lacks): `utility`,
  `load_modules`, `matching`, `matching_handler`, `net_multi_player`, `snd_seq`. Their `.data` maps were missing endpoints;
  in this stretch US -> JP is a constant `.data` shift of 0xF8A0 and `.rodata` 0xF704 (checked: equal bytes apart from
  relocated code pointers).
- **`ygadh_game_net`**: the send queue holds 16 packets in JP (mask 0xF, `memset` 0x8C, heap 0x200) against 32 in US
  (`NETQ_LEN`, `NETQ_HEAP`); a full queue opens the error dialog in JP (`goto fail`) where US drops the packet. New JP symbols:
  `netsync_q` 0x08E1D5E0, `netsync_heap_mem` 0x08E1D3B0 (between `s_gameDataBuf_Send` + 0x100 and `netsync_mac`).
- **`net` / `ygadh`**: the US quit path (hold the first pad button 90 frames or open the UMD 900 frames -> state 0x24 ->
  0x25 -> `net_finish` -> 0x26) does not exist in JP: no `EhPad_Get` in `YgAdh_Update`, no cases 0x24-0x26 in
  `net_update`/`net_disconnect`/`check_adhocctl_disconnect_completed`/`check_error_dialog_closed`, no `net_finish`.
  `net_wait` is at 0x08E08058 in JP (no `net_umd_count`/`net_pad_count` before it).
- **`t_fddraw`** (the 0x170 `.data` shift): `tfd_entry_update` and `tfd_entry_draw` are US-only (0x130 + 0x3C of code past the
  JP range, which `check_file` never compared because they have no JP address). Under `#if VERSION >= VERSION_US`;
  `t_freeduel` (asm in JP) is their only caller there.
- Not bookkeeping after all: `crt0`, `libgu`, `libgu_state` and `libgu_ctx` are asm because their `_gcc` halves are not
  identical (`_start` 45 words; libgu functions 4-156 words), not the other way round; `libgu_ctx`'s two mwcc functions
  differ only in FP register allocation.

## Update 2026-12-03 (10): 769/799, nine low-cost files

- `s_ending`, `f_date`, `f_hour`, `t_freeduel`, `t_fdnet`, `dd_cache`, `dd_chara06`, `labo_menu` and `voicetest` are C in JP
  (`make check-all` 23/23 for JP, US and EU).
- `f_hour`: JP asks the sale zone, not the language (`RUBY_LANG`); only the full link or the call list shows it.
  `fclk_title_setup` needs `RUBY_LANG() == 0 ? 1 : 0` to keep the struct base in a register.
- `dd_chara06`: the camera tables are 16-byte aligned (8 bytes of padding before `dd_c6a_cams` in JP).
- `labo_menu`: the JP menu has its own Japanese texts and fixed button masks.

## Update 2026-12-03 (11): 775/799, six almost-matching files

- `dmgr_result`, `dmgr_main`, `dd_chr_models`, `drec_draw`, `f_bmap` and `ygsys_CardDetail` are C in JP.
- `dd_chr_models`: 42 bone rest-pose floats differ (`VER`), and kinds 7 and 8 share the bone id map of kind 9 in JP.
- `ygsys_CardDetail`: `lYgSys_CardDetail_DrawCurrentStatus` has no `scroll` parameter in JP (no scrolling card name).
- `drec_draw_header` draws at fixed positions in JP; `dmgr_res_draw_footer` prints without fitting.
- `f_bmap`: `fbm_cmd_open`, `fbm_sub_item` and the list setup ask the sale zone (`RUBY_LANG`).

## Update 2026-12-03 (12): 778/799, the ygsys_Snd / ygsys_Movie / ygsys_ms block

- `ygsys_Snd` and `ygsys_Movie` already matched; only `ygsys_ms` blocked them.
- `ygsys_ms`: JP has no autoload (`msd_run_autoload`, US mode 3), so the modes are 1 check, 2 check2, 3 and 6 load,
  4 save, 5 delete. The save version is 0x10001 (US 0x10002). In `lMs_UtilityAct_Check` a successful check falls through.

## Update 2026-12-03 (13): 787/799, nine JP rewrites

- C in JP: `dd_pad_guide`, `f_hud3`, `ygsys_PerfectDetail`, `f_pdamenu`, `shop_list`, `f_egg`, `dk_help_ui`, `t_cfgdraw`,
  `dd_duel_options`.
- `f_egg`: JP builds a weighted list (`fegg_weights`) and shuffles it (`fegg_swap`); US picks one of five fixed lists.
- `t_cfgdraw` / `dd_duel_options`: same JP edits in both; `sel_group` is incremented in the `for` header (matches US too).
- Maps fixed by hand: `f_egg` rodata 0x088392B4, `shop_list` data 0x088201D4, `dk_help_ui` rodata 0x08822398.
- `ygfont` still 70/72: in JP `lYgFont_PrintLine64Local` and `lYgFont_GetStrSizeLocal` call `lYgFont_GetWordWidth` when
  `lYgFont_ThisCodeSeparate(c) >= 0`, and keep `extra` in a1 across that call. Not reproduced; the C has the plain logic.
  The small-capital height adds `unk50c3c` instead of -0x20.

## Update 2026-12-03 (14): 788/799, ygfont

- `ygfont` is 72/72 in JP. The missing piece was `static` on `lYgFont_ThisCodeSeparate` (local in the JP `.symtab`): mwcc
  then knows which registers the function uses and keeps `extra` in a1 across the call. Without `static` it assumes every
  caller-saved register is lost. Worth trying on other functions that keep a value in a caller-saved register over a call.

## Update 2026-12-04 (15): 791/799, ds_state, sc_state, f_bag

- `ds_layout_scroll` / `sc_layout_scroll`: JP has no `cols <= 0` test, and `cols` is `(unsigned char)view` (matches all versions).
- `fbag_open`: JP does not call `fbag_list0_resume` / `fbag_list1_resume`; `b` is a member address (`&field_bag.state`), which mwcc
  keeps in $s1 where it would fold `&field_bag`; locals in the order `d, f`. The item heights of both small menus and the title ruby
  use `RUBY_LANG()` (the full link caught these, `check_file` masks `jal`).
- `f_bag` data: JP has no `fbag_tabs_en`; rodata starts at 0x0883897C, data is 0x0883CCC0-0x0883CCE8.
- All game files are C in JP; the 8 left are SDK (`crt0*`, `libgu*`).
