# JP build: editing the shared C so it reproduces the JP bytes

Date: 2026-11-30. State: `make REGION=jp check-all` and `make check-all` -> 23/23 MATCH; **591 of 783** src files are C in the JP build (was 552).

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
- Counts one lower/higher in several places (title menu/language counts, effect ids >= 247 shifted by one in `dd_fx_*`): constants per function.

## Next (not done)

- `config/jp/jp_todo.txt`: font_layout_text/wtext (large), cardlist/cardinfo (`card_draw_stats` has no `fade` argument in JP), libtitle
  (~20 functions with one constant), libfield/libshop/libcharalist/libselect_card `calls another function` (callee differs), `dd_fx_*` id shift,
  the `*_draw_word_bar` progress bar (`progress * 0xA2 / 1000`, min 4), ds/dt/sc `*_draw_info/row/help` geometry.
- Files whose `.data` differs (`dk_draw` `dk_title_x` table is absent in JP, `dd_chr_models*`, `shop_main`) need data variants, not only code.
- Reproduce (WSL, tree on ext4, CRLF -> LF done by the sync): `bash build/_loop2.sh [--max-iter N] [module...]` (see `build/_*.sh` in the main checkout).
