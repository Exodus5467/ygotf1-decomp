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

## Atualização 2026-12-01: 680/783 (sem o region_loop)

Feito sem `tools/region_loop.py` (ver `exdocs/jp-loop-unsafe.md`): edição de C, `qualified` só nas entradas afetadas de
`config/jp/ranges.json`, `splat_config.py` só nos módulos afetados, gate `build/_check.sh` + `_checkall.sh` (23/23 nas duas regiões).

- Arquivos que já batiam e só esperavam um endereço JP: `gfx` (`sceGuSwapBuffers`), `dk_main` (`dk_heap_mem` 0x08823F90,
  `dk_scene_data` 0x08823F7C, lidos do `lui/addiu` do JP), `dt_filter` (falso positivo: `dt_profile` só aparece num comentário).
- Funções que não existem no JP: `fld_bgm_volume` (`f_item`) e `vfpu_memmove` (`vfpu_mem`, cuja parte mwcc fica vazia no JP;
  `vfpu_mem_gcc` precisou de `qualified` próprio, que dizia "parent vfpu_mem is asm").
- Constantes: `dd_card_declare` (largura 200, como `ll_menu`), `ai_cond6` (`duel_ai_cards` tem 0x100 entradas, JP 0x08905C90),
  `t_fdlobby` (`TSUB()` nos números de sub-tela), `ds_sortmenu`/`sc_sort` (`ds/sc_draw_button` sem o argumento de cor no JP).
- `symbols/jp/BOOT.txt` corrigido pelo `.symtab` do BOOT JP: `sceGuSwapBuffers` em 0x08805AB4 (o region_map tinha posto
  `gu_draw_buffer_cur` ali), `gu_DrawBuffer` (= `sceGuDrawBuffer`) 0x0880526C -> 0x08805274, `sceGuDebugFlush` 0x0880836C -> 0x0880835C.
  O `.symtab` JP é a fonte confiável para os nomes/endereços do BOOT; um `region_gen` refeito desfaz essas correções de função
  (só dados têm `jpaddr:`).

## Atualização 2026-12-01 (2): 691/783, famílias das telas de deck

As quatro telas de deck (`dk_` editor, `ds_` troca, `dt_` tutorial, `sc_` seleção de cartas) são quase cópias; a mesma
diferença JP se repete em cada uma. Mesmo fluxo sem o region_loop.

- `*_draw_help` (`dk/ds/sc_parts`): a caixa de ajuda de 0xBC que o `dt_parts` já tinha.
- `*_draw_word_bar` (`dk/ds/dt/sc_word`): JP enche `progress * 0xA2 / 1000` com mínimo 4 (US `progress * 0x9A / 1000 + 8`);
  `dk/dt_draw_word_win` cursor de altura 0xE; `DkWordWin` de 0x44 bytes no JP (`sizeof` em vez do literal 0x54).
- `*_draw_info` (`ds_draw`, `sc_info`; também `dk_cards`, `dt_edraw`, que seguem em asm por outras funções): JP não liga a
  fonte matricial no nome e imprime o tipo logo depois dele, com `YgFont_PrintLine64` (sem `+ 0x40`, sem Fit).
- `ds/sc_draw_button` sem o argumento de cor no JP (`t.color` fica 0): `ds_icons`, `sc_info` e os chamadores
  (`*_action`, `*_fmenu`, `*_sort*`; `ds/sc_draw_action_item` no JP não acinzenta).
- `sc_draw_title`: `YgFont_PrintLine64` em vez de `PrintLineFit64`, largura 0x3D80. O `check_file` mascara alvos de `jal`;
  só o link mostrou a troca de import.
- Ainda em asm nessas famílias, com diferenças de 100 a 280 palavras: `*_draw_row(_small)`, `*_fmenu_open/draw_values`,
  `*_action_step2`, `*_action_mark_open`, `*_layout_scroll`, `dk/dt_move`, `dk_help`, `dt_lesson`, `sc_input_mark`.

## Atualização 2026-12-01 (3): 706/783, dados diferentes e constantes (sem o region_loop)

Mesmo fluxo sem o loop (`_qual.py`, `_regen2.sh`, gate `_check.sh` + `_checkall.sh`; scripts em `build/`, gitignored).
Helper novo (scratch, `build/_jpf.sh MODULE FILE FUNC [ctx]`): diff unificado do original JP contra a compilação `-DREGION_JP` de
uma função, com os operandos relocados mascarados e a lista de chamadas do original por nome.

- **Dados diferentes (8 arquivos)**: `dk_draw` (JP não tem `dk_title_x`; `@data` vazio mapeia a<b iguais, `splat_config.py` pula
  o `@data` vazio), `rv_menu` (`rv_menu_items[1]`), `ca_index` (alfabeto de 26 letras), `modmgr` (`SYSTEM_MODULES` 5 e 6 com 0,0),
  `shop_main` (`shop/all.ehp`), `dd_chr_models2/3` (poses de repouso de chr19/chr40), `menu_widget` (um idioma só: 4 textos, sem
  `YgFont_GetFontSizeFit64`). O mapa de dados por âncoras estava errado em `dk_draw` e `menu_widget` (início do bloco no JP achado
  pelos bytes); em `dmgr_partner` e `t_partner` o início do `@data` sobe porque a tabela de nomes de arquivo tem 32 entradas no JP
  (38 no US): `names[38][0x40]` local ou global vira `[32]` e o bloco `d_menu_partner_*` some.
- **Constantes**: `JPV(us, jp)` em `region.h`. `Ms_UtilityInit` modo 5/6 -> 4/5 (o JP reaproveita o `4` do `switch`), passo do menu de
  opções 3 -> 2 (`first`, `tcfg_create`, `opt_init`), `fbm_update`, espaçamento das setas 68 -> 48 (`tcfg_arrows`).
  `SLOT_RECIPE_OFF`/`sizeof(PlayerSlot)` no `duel_finish` (e `duel_deck_stats_cur` ganhou `jpaddr:0x0891A330`); `DMGR_GS_SIZE` 0x700 em
  `dmgr_main` (já tem 22/23; falta `dmgr_voices_load`); buffers `name[DECK_NAME_LEN]` nos `*_draw_deck`.
- **Estrutura**: `dd_ev_36()` não é chamada no fim de `dd_ev_03/49`; `tcfg_update` sem o caso especial do passo 3 (JP decrementa e
  só então testa a língua); `YgAdh_Init` sem zerar `net_umd_count/net_pad_count`; `t_menu` com `x/w` do ramo "não japonês" 180/160
  e o ramo do menu principal `x=160 w=160 y=50 h=26`.
- **Janelas de mensagem** (`t_msg`, `f_msg`, `shop_msgwin`, `tut_text`: mesmas funções, mesmos números de palavras): no JP `gap` é
  sempre 1 (sem o `switch (YgSys_GetSaleZone())`) e a soma é `i * 1`; ordem dos locais `flags` depois de `i, y, extra` no shop. Falta
  `*_draw` (189 palavras) e `*_paginate`/`measure` (74): reescritos, mesmos em quatro arquivos.
- **Não explicado**: `t_fddraw` bate 8/8 no `check_file`, mas qualificado o link JP desloca o `.data` em 0x170 (os rodatas e o `@data`
  têm o mesmo tamanho do US). Fica em `jp_todo.txt`.
- **Reescritos (ficam em asm)**: `net_main` (`YgAdh_Update`: outra máquina de estados), `dd_help_window`/`dd_help_launch`/`dd_help_index`
  (janela de ajuda), `t_lang` (`tlang_update`), `cardinfo`/`cardlist`/`font`, `dmgr_result`, `drec_draw`, `f_egg`, `f_pdamenu`,
  `dd_duel_options`/`t_cfgdraw` (`draw`/`row`/`text`).

## Atualização 2026-12-01 (4): 707/783 (tier 4)

- **t_fdvscpu** em C: os números de sub-tela do `title.sub` e dos `next_sub` são um a menos a partir do 4 (`TSUB`); a tela de entrada
  (`case 0` de `tfd_draw`) não desenha nada; `TFdDeckFlags` está 16 bytes antes (`JPV(0xA8C, 0xA7C)`); `tfd_rule_item` desenha o
  número em `x + 5` e o orden dos locais é `n, tx, ty, id, t, name, lit, f`. O mapa de rodata começa 4 bytes depois (a primeira palavra
  é da tabela do `t_fdnet`, que o JP tem uma entrada maior).
- **f_bag** 27/28 (`BAG_LANG()` = 0 no JP: só o ramo japonês; `fbag_tab_draw_off` desenha duas tiras `fld_draw_cell1`; `fbag_item0_draw`
  calcula `(y + 1) * 64` uma vez; `fbag_item1_draw` usa `cursor_w - 0x21` direto de `field_bag`; `fbag_help` sem o teste `sel >= 0`;
  `fbag_update` sem o botão 0x8000 na aba 2; `fbag_draw` usa `fbag_tabs_jp` no lugar). Falta `fbag_open`: a forma bate (título
  centralizado depois do create com `240.0f - 0.5f * w`, aba sem `switch` de língua), mas o mwcc guarda o `-1` das cores num registrador
  salvo extra (s0 livre depois do `st`) e o original não; permutar locais/pragmas não resolveu (melhor: 110 palavras).
- **dd_duel_options** 17/19: `opt_update` (`first = JPV(3, 2)`, o ramo de subir sem o caso `== 3` e com o teste de língua), `opt_text`
  (sem o centralizar). Faltam `opt_draw` (713 palavras) e `opt_row` (239): reescritos.

## Atualização 2026-12-01 (5): 712/783 (tier 1: só dados)

- Cinco arquivos já tinham texto idêntico e só o `@data` mudava de lugar/tamanho: bastou mapear o bloco de dados em `ranges.json`
  (`build/_finddata.py MODULE US_START US_END` acha o endereço JP pelos bytes do início e do fim; `build/_mapdata.py` grava as chaves).
  `f_chr` (JP começa em 0x8839A98, o preenchimento de alinhamento antes do `field_chr_flat_ofs` é 8 bytes), `f_face`, `ehf_cmd`
  (0x28 no JP), `html_url` (JP tem 2 URLs: `dl/` e `konami.co.jp`; `case 1..6` e `default` usam a segunda) e `cip`
  (JP só tem os arquivos `_j` e `_e`; `lg_apchCIPName`/`mName` = `{j, e, j, j, j, j}`).
- `dk_mode`: mapear o bloco (0x1C8 em 0x882271C) não basta, `dk_set_mode` é uma reescrita (small); revertido.
- `f_date`: o JP não tem `fdate_text_us` (bloco de dados 0x14, sem a tabela de sufixos), e `fdate_draw` é reescrita pequena.

## Atualização 2026-12-01 (6): 716/783, janelas de mensagem (tier 2)

`t_msg`, `f_msg`, `shop_msgwin` e `tut_text` em C (mesmas quatro funções, mesma receita; gate 23/23 nas duas regiões).

- **paginate/measure**: o JP não pula o espaço depois da quebra (sem `YgSys_wcslen`, sem `count++`); ordem dos locais `pos, i, flags`
  (`c, i, flags` no shop) para os registradores saírem `flags=s2, i=s3, pos=s4`.
- **layout/place (relayout)**: estilo misto do original: o início usa `tmsg.x` direto (global), o laço usa `m->line[i]`. Forma que bate:
  `i = 0; if (G.nlines > 0) { do { ...; i++; } while (i < m->nlines); }` com `int i` declarado antes de `flags`, e `y += i` (sem `gap`).
  O `shop_msg_layout/place` já batiam só com `gap = 1`.
- **draw (190 palavras)**: o JP não tem o `switch (YgSys_GetSaleZone())` do laço; usa `l->y`/`l->h` direto (sem `y`/`h` locais),
  `off = (int)(page * ((1.0f + fh) * nlines))` e, quando `off > 0`, `adj = -((unsigned short)YgFont_GetStrBoxSize(w<<6, (off+2)<<6, text) >> 6)`
  (o `YgFont_GetStrBoxSize` é um import de libehsys, declarado no próprio arquivo). Condição do scissor: `l->y + l->h + 1 < 0x110 ? l->h + 1 : 0x110 - l->y`.
- Scratch (gitignored): `build/_msgjp.py`, `build/_wrapjp.py FILE FUNC NEWFILE` (embrulha a função em `#ifdef REGION_JP ... #else ... #endif`).

## Atualização 2026-12-01 (7): 720/783, janela de ajuda do duelo (tier 2)

`dd_help_launch`, `dd_help_window`, `dd_help_index` e `dd_help_scene` em C. A ajuda do JP não ramifica por idioma:
- `hl_allowed` não existe no JP: o corpo (modo 5/6/8, rede, duelo em dupla, cutin) está inline em `hl_open`, sem a checagem de
  `DuelSetting` nem o `YgSys_xDuel_IsBusy`; `hl_update` não chama `dd_mode_set_flag(0)`.
- fontes (`help_font_flags`, `hidx_font`, `hscene_top_font`, `hguide_font`): `SetRubyCharFlg(1/0)` direto, sem o `if (GetSaleZone()==0)`
  (em `hidx_font` o teste fica no fim, depois do `SetDefaultColor`).
- `hidx_*`: larguras sem o `+ 1` (`JPV(1, 0)`); `help_draw` e `help_draw_item` com y fixo 6; `hscene_draw_top` e `hguide_draw` usam
  `YgFont_PrintLine64` (sem Fit) com posições fixas (`hguide_draw` sem o `switch (YgSys_GetLang())`).
- `dd_help_scene`: o `@rodata` perde a tabela do `switch` (0xD8 -> 0xC0), mapa de rodata novo em `ranges.json`.
- `dd_pad_guide`: `guide_caption` usa `YgFont_PrintLine64(px, py, 480 - px)`; `guide_draw` ainda não bate (118 linhas de diff: o JP
  calcula `mw = max(w)`, `tw = 2*mw`, `th = max(h)` sem gravar nos arrays, e os registradores saem em outra ordem).
- `t_lang`: `tlang_enter` bate (JP: `hilite_idx = cfg_lang = lang`, sem `-1` nem `cursor`); `tlang_update` é outra máquina de estados (sem o bloco
  do `blink`, `cfg_lang = r` sem `+ 1`, e o `sub` não vai para 3), ainda em asm. `shop_list_header`/`shop_list_row`: reescritas com posições fixas (~190 palavras).

## Atualização 2026-12-01 (8): 740/783, telas de deck (tier 3)

As quatro telas de deck (`dk`, `ds`, `dt`, `sc`) são clones: uma mesma edição serve nas quatro. Em C agora: `*_action`, `*_fmenu`, `*_cards`/`dt_edraw`/`sc_panes`, `dk_mode`/`dt_mode`,
`dk_move`/`dt_move`, `dk_help`, `dt_lesson`, `dt_text`, `sc_input`.
- **`*_action_step2`**: o JP não tem o `done` (cases 2/3 não fecham o menu com `ReqestCloseAnim`; o fim é sempre `step = 0; cancelled = accepted = 0`).
  **`*_action_mark_open`**: sem `def.max_w = 0xF4` (o `item_w = 0xF4` fica).
- **`*_fmenu_open_values`**: caso 7 com `def->w = 0xA3` (US 0xB7) e sem `pad_l/pad_r += 10`. **`*_draw_fmenu_values`**: sem o recentro de `bx`;
  `bw = m->def.w - 0xD` é calculado dentro do `if (gim != 0)`; o rótulo usa `PrintLine64((bx+4)<<6, (y-0xF)<<6, (480-(bx+4))<<6)`.
  `ScWordWin` (sc_fmenu) encolhe 0x10 com `WORD_LEN`: `pad[0x48 - (32 - WORD_LEN) * 2]` e `sizeof` nos `EhHeap_Alloc/memset`.
- **`*_flight_*`**: janela de destino com largura `0xAE` (US 0xE0) e limite do `tab` `0x57` (US 0x70); em `*_flight_undo` o JP não testa `dst[0] < 2`
  (`DK_FLIGHT_SRC2_OK`). `dt_cmd_hint`: largura `0x6B` (US 0x93). `dt_win_open`: sem `max_w/max_h`; **o JP chama `YgSys_GetLang`, não `GetSaleZone`**
  (o `check_file` mascara os `jal`, só o link inteiro pega a troca).
- **`dk_help`**: cabeçalho com `PrintLine64(0x580, 0x280, 29312, ...)`; `dk_help_header_font` sem o `if (GetSaleZone()==0)`.
- **`*_set_mode`**: o JP chama `select_tab(0, 0, 2)` depois do `if (tab >= 0)`, não antes. Tabelas `*_modes`: o JP tem 8 bytes (dk) / 4 bytes (dt) de
  zeros depois da tabela (alinhamento do `*_tabs` seguinte); no dk virou uma 9ª linha zerada, no dt um `struct { DtMode m[8]; short pad[2]; }`.
- **linhas de carta** (`*_draw_row`, `*_draw_row_small`): o JP só tem `if (GetLang()!=0) MatrixFontFlg(1)` antes e `MatrixFontFlg(0)` (sem `if`) depois do nome;
  nenhum `WordSeparateFlg` dentro do par (o do `row_small` fora do par ficam). `dt_draw_title`: x do contador fixo em 0x19D, `dt_count_x` não existe no JP
  (o bloco de dados encolhe 12 bytes, ajustado no mapa).
- **`dt_text`**: as funções `draw/layout/relayout/paginate/font_begin` são cópias das de `tut_text`; o port foi mecânico (`build/_port_text.py`).
- **`sc_input`**: uma só linguagem nas tabelas de abas (`SC_TAB_LANGS`, `SC_TABS()`); o `sc_tab_pos/rect` não chama `YgSys_GetLang`.
- Em aberto: `ds_layout_scroll`/`sc_layout_scroll` (o JP mascara `total` antes de `view`; nenhuma variação de tipos/ordem de locais reproduziu os 109 words),
  `dk_help_ui` (`dk_help_bar_draw` grande).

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
