# gmodules (fase 1)

Fonte: `build/decomp/<módulo>/index.tsv` gerado por `tools/ghidra/ExportDecomp.java`; tabela por `tools/gmodule_summary.py`. Endereços na base `0x08804000`.

## Três tipos de módulo

1. **Cena** — tem `_start` (PRX `e_entry` ≠ 0, ou `.text+0` quando `e_entry` = 0) que chama `EhScript_RegisterScript(main, exit, dados)`. É carregada pela thread `ehscript` via `EhScript_SetNextScript(nome)` / `YgSys_ModeShift_Call` / `YgSys_ModeShift_Return`, usando a tabela de ids do BOOT (`lYgSys_ModeShift_GetPrxName`, `0x08853a2c`): 1 libdebug_menu, 2 libstory, 3 libduel_draw, 4 libdeck, 5 libfield, 6 libduel_mgr, 7 libshop, 8 libsdchr_viewer, 9 liblabo, 10 libmovie_viewer, 11 libcutin_viewer, 12 libsand_box, 13 libtitle, 14 libhtml_view. Os módulos `libdebug_menu`, `libsdchr_viewer`, `libmovie_viewer`, `libcutin_viewer` e `libsand_box` **não existem no disco**: cenas de desenvolvimento removidas.
2. **Biblioteca de sub-tela** — `_start` retorna 0 e exporta 3 a 7 funções (tipicamente `init(modo, heap)`, `update()` com máquina de estados, `draw()`/`close()`). A cena dona **importa essas funções por NID** (stubs `lib<x>_<addr>` em `symbols/us/<cena>.txt`) e, quando precisa da sub-tela, pede o carregamento com `EhFile_NbReadModule(2, "lib<x>.prx", callback, 0)`; o callback recebe o id do módulo e chama `sceKernelStartModule(id, 4, &1, 0, 0)`; o kernel da PSP resolve os stubs pendentes da cena nesse momento (ligação tardia). Observado em `libtitle` (`FUN_08805ac0` → `FUN_08805b14` → `FUN_0880a8ac`) e nas chamadas `libcharalist_08804F48()` / `librecipe_viewer_08805874()` da máquina de estados do título.

Grafo de dependências (quem importa quem, nº de funções): libtitle ← cardalbum 3, charalist 7, deck_tutorial 3, duelrecord 3, limitlist 3, recipe_viewer 3, select_card 4, tutoriallist 4 · libstory ← os mesmos + conv_machine 3, password 3, field 6, shop 5 · liblabo ← cardalbum, charalist, conv_machine, duelrecord, limitlist, password, select_card, tutoriallist · libdeck ← deck_tutorial 3, recipe_viewer 3 · libconv_machine ← select_card 4 · libduel_mgr ← duel_eng 143, duel_draw 38, deck_swap 3, tutorial 7 · libtutorial ← duel_eng 143, duel_draw 38 · libdeck_swap ← duel_draw 38 · libduel_draw ← duel_eng 143. Para o port: a ordem de carga dos módulos é dada por esse grafo, e os stubs viram chamadas diretas.

3. **Biblioteca importada** — `libduel_eng` (143 exports) é importada por NID pela `libduel_draw`, como a `libehsys`.

## Tabela

| Módulo | Papel | main / exit da cena | Funções | Maior função | libehsys distintas | Chamadas de engine mais frequentes |
|---|---|---|---|---|---|---|
| libcardalbum | biblioteca | — | 1308 | `FUN_088077b8` (1304 B) | 121 | EhPad_Get (7), YgSys_GetAssignButton (7), EhPckt_GuTexFilter (6), mtx_store (6), YgSys_SndPlaySE (6) |
| libcharalist | biblioteca | — | 1291 | `FUN_08808844` (2392 B) | 86 | EhPckt_GuTexFilter (16), EhPckt_GuSpriteMode (16), EhPckt_GuDrawSprite (16), EhPckt_GuAmbientColor (16), EhGimPckt_SetTextureSimple (15), YgFont_SetSize (8) |
| libconv_machine | biblioteca | — | 1291 | `FUN_088076d8` (2568 B) | 132 | EhPckt_GuEnable (7), mtx_store (7), EhPckt_GuDisable (6), EhPckt_Close (6), EhPckt_Open (6) |
| libdeck | cena | `FUN_0880b98c` / `FUN_0880bab4` | 1558 | `FUN_088060b0` (2920 B) | 176 | EhPckt_GuAmbientColor (33), EhGimPckt_SetTextureSimple (30), YgSys_GetStrFromResource (27), EhPckt_GuTexFilter (27), EhPckt_GuDrawSprite (27) |
| libdeck_swap | biblioteca | — | 1477 | `FUN_08814c24` (1780 B) | 123 | EhPckt_GuAmbientColor (25), EhPckt_GuTexFilter (24), EhPckt_GuDrawSprite (24), EhPckt_GuSpriteMode (24), EhGimPckt_SetTextureSimple (22) |
| libdeck_tutorial | biblioteca | — | 1520 | `FUN_0880cdc8` (2980 B) | 140 | EhPckt_GuAmbientColor (33), EhPckt_GuSpriteMode (32), EhPckt_GuDrawSprite (32), EhPckt_GuTexFilter (31) |
| libduel_draw | cena | `FUN_0880647c` / `FUN_08806688` | 2689 | `FUN_08835954` (5956 B) | 348 | EhPckt_Open (100), EhPckt_Close (100), mtx_store (89), EhGum_PushMatrix (71), EhGum_LoadIdentity (70) |
| libduel_eng | biblioteca | — | 4334 | `FUN_088f2d70` (12260 B) | 104 | CARD_IsMonster (243), CARD_GetType (174), CARD_GetLevel (61), CARD_GetIcon (55), CARD_IsThisToken (53), CARD_IsThisSameCard (44) |
| libduel_mgr | cena | `FUN_08804034` / `FUN_08804a34` | 1591 | `FUN_0880a2b8` (2800 B) | 159 | YgSys_GetDuelSettingPtr (43), YgSys_IsNetActive (21), EhPckt_GuTexFilter (20), EhPckt_GuAmbientColor (19), EhGimPckt_SetTextureSimple (19) |
| libduelrecord | biblioteca | — | 1270 | `FUN_088060a4` (1548 B) | 56 | EhPckt_GuTexFilter (8), EhPckt_GuSpriteMode (7), EhGimPckt_SetTextureSimple (7), EhPckt_GuAmbientColor (7), EhPckt_GuDrawSprite (7), YgFont_SetSize (5) |
| libfield | cena | `FUN_08804038` / `FUN_0880412c` | 1847 | `FUN_0880d4f4` (3140 B) | 247 | YgSys_GetStrFromResource (53), EhGimPckt_SetTextureSimple (47), EhPckt_GuAmbientColor (46), YgSys_GetLang (42), YgFont_SetSize (37) |
| libhtml_view | cena | `FUN_08804034` / `LAB_08804084` | 1283 | `FUN_08804508` (300 B) | 16 | strcat (2), EhScript_RegisterScript (1), blkVSync (1), sceKernelChangeCurrentThreadAttr (1), YgSys_ModeShift_Return (1) |
| liblabo | cena | `FUN_08804034` / `LAB_088048c4` | 1285 | `FUN_08804034` (2192 B) | 36 | YgFont_Printf (4), sprintf (3), EhPad_Get (2), YgSys_GetAssignButton (2), EhPckt_Open (2) |
| liblimitlist | biblioteca | — | 1305 | `FUN_088076ec` (1700 B) | 111 | EhPckt_GuTexFilter (10), EhPckt_GuSpriteMode (9), EhPckt_GuAmbientColor (9), EhPckt_GuDrawSprite (9), EhGimPckt_SetTextureSimple (8) |
| libpassword | biblioteca | — | 1277 | `FUN_08804b1c` (1996 B) | 99 | YgSys_GetStrFromResource (6), EhPad_Get (6), YgSys_SndPlaySE (5), YgFont_GetCharNumOnDrawScreen (5), YgSys_wcscpy (5) |
| librecipe_viewer | biblioteca | — | 1313 | `FUN_08807c0c` (1640 B) | 105 | EhPckt_GuDrawSprite (13), EhPckt_GuSpriteMode (13), EhPckt_GuAmbientColor (13), EhPckt_GuTexFilter (12), EhGimPckt_SetTextureSimple (10) |
| libselect_card | biblioteca | — | 1441 | `FUN_08808d88` (1948 B) | 150 | EhPckt_GuAmbientColor (24), EhPckt_GuSpriteMode (23), EhPckt_GuDrawSprite (23), EhPckt_GuTexFilter (23), EhGimPckt_SetTextureSimple (21) |
| libshop | cena | `FUN_08804304` / `FUN_08804394` | 1456 | `FUN_08815b9c` (4620 B) | 240 | EhPckt_GuTexFilter (34), EhPckt_GuSpriteMode (31), EhPckt_GuDrawSprite (31), EhGimPckt_SetTextureSimple (30), EhPckt_GuAmbientColor (29) |
| libstory | cena | `FUN_08804038` / `LAB_08804258` | 1938 | `FUN_08806d40` (2216 B) | 95 | blkVSync (51), YgSys_SetLoading (13), YgSys_wcscpy (10), rand_next (5), YgSys_SetExtra (5) |
| libtitle | cena | `FUN_08804034` / `LAB_08804218` | 1698 | `FUN_0880d454` (3168 B) | 197 | YgSys_SndPlaySE (28), EhFolder_SearchFile (27), YgFont_SetSize (26), YgFont_SetDefaultColor (26), YgFont_SetShadowFlg (24) |
| libtutorial | biblioteca | — | 1613 | `FUN_0880812c` (1004 B) | 93 | EhPckt_GuDisable (7), EhPckt_GuEnable (7), EhPckt_GuColor (6), EhPad_Get (5), EhFolder_SearchFile (5) |
| libtutoriallist | biblioteca | — | 1268 | `FUN_088048f0` (1332 B) | 63 | EhPckt_GuTexFilter (8), EhPckt_GuSpriteMode (7), EhPckt_GuAmbientColor (7), EhGimPckt_SetTextureSimple (7), EhPckt_GuDrawSprite (7), YgSys_GetStrFromResource (4) |

Nota: para `libcharalist`, `libdeck`, `libdeck_swap`, `libduel_draw`, `liblimitlist`, `librecipe_viewer`, `libshop` e `libtutorial` o PRX tem `e_entry` ≠ 0; a função em `.text+0` é só a primeira do módulo (`text_start`), e o `_start` real está em `symbols/us/<m>.txt`.

## Máquinas de estado das cenas

Função com mais `case` por módulo (candidata a máquina de estados principal): libtitle `FUN_08806ef0` (40 estados, estado em `DAT_094306f8`, 0x28 = sair), libfield `FUN_0880ed50` (54), libstory `FUN_08806d40` (165), libduel_mgr `FUN_08808540` (75), libdeck `FUN_0881e5c0` (80), libshop `FUN_08805ab4` (15), libtutorial `FUN_08804ca4` (32), libduel_draw `FUN_08838d74` (364 — despacho de efeitos visuais), libduel_eng `FUN_088d4dc4` (103 — despacho de comandos do duelo, par de `duel_cmd`).

## Dados e strings por módulo

- **libfield**: tabela de 29 salas `bg_NN_NN [R_HOSTEL_OUTSIDE]`, `[R_HOSTEL_101]`… (dormitório, mapa do campus); carrega `field/bustup/bu_%s.ehp.gz` (retratos). Usa `YgSys_GetLang` 42 vezes: textos por idioma.
- **libstory**: scripts em `script/st01_t01_*`, `script/st02_t01_*` e `e3/script/st01_t01_` (resíduo da demo E3), arquivos `.bin.gz` dentro dos EHPs (`SysMsg`, `ImpChrMsg`, `ImpMapMsg`, `FieldCon.bin`, `FieldPos.bin`, `ItemCon.bin`, `CardCon.bin`, `MailESM.bin`, `Lesson*`); heap `HeapMovie`. 51 chamadas a `blkVSync`: a história é um script interpretado quadro a quadro.
- **liblabo**: "Labo Debug Menu", "Password Machine", "Rental", `ChrID : %03d`, `VOICE : %03d : %s` — menu de depuração que sobrou no jogo final (cena 9).
- **libhtml_view**: URLs `http://www.konami.jp/gs/game/yugioh_tf/dl/`, `dleu/`, `dlus/` e `/PSP/SAVEDATA/`: visualizador de conteúdo baixável (16 funções da engine apenas).
- **libduel_draw**: `cutin_da_faces/`, `DA_boy_B01.iff`…, `0000.iff`: modelos/texturas `.iff` por personagem; `host0:../src/duel_draw/DuelViewParam.txt`.
- **libduel_eng**: vocabulário do parser de setup (`TurnPlayer`, `Phase`, `EquipAct`, durações).
- **libtutorial**: `tutorial/`, `tutorial_`, `CardIn`, `[END]`, formato `7%s$C0`.
- **libshop**: `box_side%02d.iff`, `box_tex%02d.iff` (modelos dos boosters); heap próprio de 6 MB.
- **libcardalbum/charalist/duelrecord/limitlist**: cada um lê `database/<nome>.ehp`; **libpassword/conv_machine**: `labo/password.ehp`, `labo/conv_machine.ehp`.
- Strings `gfisb` / `jegfis` em vários módulos: ordem de idiomas (g, f, i, s, b / j, e, g, f, i, s) usada para montar nomes de arquivo por idioma.
