# EU files not in C (SDK excluded), cheapest first

Snapshot 2026-12-05 (updated after the spelling sweep, the tier 0/A pass and the medium-tier pass of 2026-12-14: solved files removed; words of partly solved ones not re-measured), per-file compile with `-O4,s`. Words = differing instruction words; size = ours/original, in words (original includes padding).
Tier of a file = its worst function. 0: no function differs (data/symbol/rodata blocker). A: same size, <=11 words. B: same size <=60 words, or size off <=2 and <=30 words. C: size off <=8. D: larger size gap.
Within a tier: fewer functions, then fewer words.

| Tier | File | Funcs | Words | Differing functions (words, ours/orig) | Note |
|---|---|---|---|---|---|
| A | libduel_eng/ai_08832B54 | 1 | 8 | `duel_08832D14` 8w 235/235 |  |
| A | libduel_eng/field_count | 1 | 8 | `duel_zone_usable` 8w 211/211 |  |
| A | libduel_eng/ai_08850164 | 1 | 9 | `duel_08850164` 9w 890/890 |  |
| A | libduel_draw/dd_action_menu | 1 | 11 | `func_0882228C` 11w 162/162 |  |
| A | libduel_draw/dd_fx_orb | 1 | 7 | `dd_fx_orb_update` 7w 477/477 |  |
| B | libduel_draw/dd_fx_fusion | 1 | 12 | `dd_fx_fusion_update` 12w 1430/1430 |  |
| B | BOOT/common/efscrsys/efs_ptcl_sha | 1 | 14 | `Efs_Ptcl_Shad_Basic` 14w 315/315 |  |
| B | libduel_eng/ai_08846498 | 1 | 14 | `duel_08846498` 14w 58/60 |  |
| B | libduel_draw/dd_field | 1 | 14 | `dd_field_update` 14w 183/183 |  |
| B | libduel_eng/attack_check | 1 | 15 | `duel_attack_check` 15w 839/839 |  |
| B | BOOT/common/snd/snd_file | 1 | 18 | `Snd_FileReadWatchEntry` 18w 33/34 |  |
| B | libduel_draw/dd_lp_digits | 1 | 19 | `lpc_drum` 19w 184/184 |  |
| B | libduel_eng/ai_08827618 | 1 | 21 | `duel_08827A90` 21w 61/59 |  |
| B | libduel_draw/dd_dice | 1 | 21 | `dd_dice_draw` 21w 135/135 |  |
| B | libduel_eng/field_bonus | 1 | 22 | `duel_field_base_stats` 22w 387/388 |  |
| B | libduel_eng/field_st | 1 | 22 | `duel_count_same_name_other` 22w 79/79 |  |
| B | libduel_draw/dd_fx_burst | 1 | 23 | `dd_burst2_update` 23w 1078/1078 |  |
| B | BOOT/common/ehsys/ehge | 1 | 25 | `lEhGe_AllRecoverAndClear` 25w 46/47 |  |
| B | libduel_eng/card_find | 1 | 25 | `duel_list_find_id` 25w 26/25 |  |
| B | BOOT/common/ehsys/ehpad | 1 | 28 | `lEhPad_CheckRepeat` 28w 31/32 |  |
| B | libduel_eng/ai_cond3 | 1 | 29 | `duel_088102DC` 29w 37/37 |  |
| B | BOOT/src/main/ygsys_CardImgPack | 1 | 30 | `lCIP_AllReadReadEnd` 30w 60/60 |  |
| B | BOOT/src/main/ygsys_recipe | 1 | 30 | `YgSys_Recipe_DoUseDuel` 30w 234/234 |  |
| B | libduel_eng/ai_0885D4E4 | 1 | 31 | `duel_0885DA60` 31w 95/95 |  |
| B | libduel_draw/dd_wline | 1 | 31 | `dd_wline_draw` 31w 278/278 |  |
| B | BOOT/common/ehsys/ehflash | 1 | 32 | `lEhfDraw_DrawPrim` 32w 310/310 |  |
| B | libduel_draw/dd_fx_pyre | 1 | 33 | `dd_pyre_update` 33w 1176/1176 |  |
| B | BOOT/common/ehsys/ehpckt | 1 | 36 | `lEhPckt_InitPacket` 36w 83/83 |  |
| B | libduel_draw/dd_fx_swirl | 1 | 38 | `dd_fx_swirl_update` 38w 449/449 |  |
| B | BOOT/src/net_src/adhoc/matching/matching_handler | 1 | 39 | `get_minfo_id` 39w 54/54 |  |
| B | libduel_draw/dd_fx_glow | 1 | 52 | `dd_fx_glow_update` 52w 995/995 | 2026-12-14: 48w left |
| B | libduel_eng/ai_08840B5C | 2 | 28 | `duel_0884107C` 11w 101/101, `duel_088413D0` 17w 107/107 |  |
| B | libduel_eng/req_088D28F8 | 1 | 40 | `duel_req_088D5DEC` 40w 127/127 |  |
| B | libduel_eng/ai_088070A8 | 2 | 63 | `duel_08807C7C` 44w 442/442, `duel_088087C0` 19w 1268/1268 | 2026-12-14: `duel_08807C7C` 22w only with a guarded declaration order; parked |
| B | libduel_eng/effects_088BC9E0 | 3 | 34 | `duel_088BDE24` 9w 74/74, `duel_088BFB48` 20w 71/69, `duel_088BFF08` 5w 28/28 |  |
| B | libduel_eng/effects_088B1EAC | 2 | 33 | `duel_088B1F74` 29w 50/51, `duel_088B2460` 4w 531/531 |  |
| C | BOOT/common/ehsys/ehmodule | 1 | 24 | `EhModule_Init` 24w 38/34 |  |
| C | libduel_eng/effects_zd | 1 | 40 | `duel_088905D0` 40w 91/92 |  |
| C | libduel_eng/effects_v | 1 | 62 | `duel_088862DC` 62w 195/195 |  |
| C | libduel_eng/field_stats | 1 | 73 | `duel_field_stats` 73w 2979/2979 |  |
| C | libduel_draw/dd_fx_rock | 1 | 80 | `dd_fx_rock_update` 80w 674/675 |  |
| C | libduel_eng/ai_08838548 | 1 | 95 | `duel_08838A84` 95w 576/579 |  |
| C | BOOT/common/ehsys/ehfile | 1 | 103 | `lEhFileUMD_Recursive_AnalyzeDirectoryRecord` 103w 147/145 |  |
| C | BOOT/common/tgdraw/tgMaterialAnimFn | 1 | 137 | `tgMtrlAnim_Evaluate` 137w 152/159 | 2026-12-14: 15w left (register allocation) |
| C | libduel_draw/dd_duel_options | 1 | 343 | `opt_draw` 343w 766/766 |  |
| C | BOOT/src/duel_card/card_psp/Card_Info | 2 | 13 | `CARD_GetCardIDByPassword` 1w 24/24, `CARD_GetCardGenreFlg` 12w 22/26 |  |
| C | libduel_eng/effects_088B9CC8 | 2 | 74 | `duel_088BAB94` 61w 153/153, `duel_088BB310` 13w 138/138 |  |
| C | libduel_eng/card_desc | 2 | 76 | `duel_card_desc` 33w 64/65, `duel_0884E9E8` 43w 75/73 | 2026-12-14: only `duel_card_desc` left, 33w (default-branch scheduling) |
| C | libduel_eng/effects_0889CD38 | 2 | 82 | `duel_088A0328` 28w 153/153, `duel_088A1584` 54w 66/65 | 2026-12-14: only `duel_088A1584` left, 54w |
| C | BOOT/src/main/ygsys_dlfile | 2 | 192 | `YgSysDLFile_GetFileList` 118w 244/244, `lYgSysDLFile_GetCard` 74w 81/82 |  |
| C | libduel_eng/ai_0884F038 | 2 | 224 | `duel_0884F398` 111w 170/168, `duel_0884F654` 113w 173/171 |  |
| C | libduel_eng/ai_08835AEC | 2 | 232 | `duel_08836370` 187w 264/265, `duel_088367A8` 45w 49/49 |  |
| C | BOOT/common/tgdraw/tgModel | 2 | 243 | `tgModel_Create` 7w 255/255, `ltgModel_Draw_DynamicToonTexUse_Pre` 236w 375/373 |  |
| C | libduel_eng/deck_setup | 2 | 301 | `duel_deck_build_uids` 123w 123/120, `duel_piles_swap` 178w 211/208 |  |
| C | BOOT/src/main/ygbasicwindow | 2 | 536 | `ygBasicWindow_UpdateVtxBuffer` 518w 596/595, `ygBasicWindow_GetVtxCount` 18w 53/54 |  |
| C | BOOT/common/efscrsys/efscrsys | 3 | 73 | `EfScrSys_EnumEffects` 32w 51/52, `lEfScrSys_LoadEfsFile` 39w 163/163, `lEfScrSys_SearchFunction` 2w 72/72 | 2026-12-14: only `lEfScrSys_LoadEfsFile` left, 39w |
| C | libduel_eng/req_step | 1 | 66 | `duel_req_host_3b_table` 66w 67/67 |  |
| C | BOOT/src/main/ygselwindow | 3 | 242 | `YgSelWnd_Init` 62w 191/189, `menu_draw` 85w 626/622, `YgSelWnd_Cont` 95w 392/386 |  |
| C | libduel_eng/effects_08867F54 | 3 | 262 | `duel_088686B0` 4w 51/51, `duel_08868C28` 136w 200/195, `duel_08868F80` 122w 125/126 |  |
| C | libduel_eng/ai_08839360 | 3 | 305 | `duel_0883BB00` 112w 1829/1829, `duel_0883D798` 2w 930/930, `duel_0883E63C` 191w 688/690 |  |
| C | libduel_eng/field_props | 2 | 312 | `duel_field_level` 77w 257/259, `duel_field_type_ex` 235w 300/299 |  |
| C | libduel_eng/leave_field | 3 | 433 | `duel_088CC8EC` 394w 2182/2182, `duel_088CFBA4` 17w 840/840, `duel_act_apply` 22w 208/208 |  |
| C | BOOT/common/ehsys/ehheap | 4 | 157 | `lEhHeap_IncreaseCtrlArea` 139w 189/184, `lEhHeap_SearchCtrl` 8w 34/34, `lEhHeap_SplitArea` 4w 180/180, `lEhHeap_ConnectPrePost` 6w 70/70 |  |
| C | libduel_eng/effects_088A8B94 | 4 | 221 | `duel_088A9174` 53w 95/94, `duel_088AB3D0` 54w 108/106, `duel_088ABE60` 112w 162/160, `duel_088ADF28` 2w 38/38 |  |
| C | libduel_eng/field_active | 4 | 426 | `duel_find_effect_card` 135w 151/157, `duel_count_active` 114w 162/160, `duel_count_monster_active` 85w 109/113, `duel_count_monster_active_atk` 92w 120/124 |  |
| C | libduel_eng/ai_0880B448 | 4 | 558 | `duel_0880C60C` 26w 699/699, `duel_0880DC1C` 344w 468/463, `duel_0880E690` 162w 232/227, `duel_0880EC5C` 26w 203/203 |  |
| C | BOOT/common/snd/snd_thread | 4 | 682 | `Sndi_ThreadReverbSetSamples` 52w 93/93, `Sndi_ThreadAtracSurroundFilter` 102w 104/105, `Sndi_MainThreadProgAtracSetOrder` 86w 94/92, `Sndi_MainThreadProgAtrac` 442w 545/542 |  |
| C | libduel_eng/effects_088A67D8 | 5 | 187 | `duel_088A67D8` 48w 137/136, `duel_088A6D2C` 49w 74/75, `duel_088A77A8` 49w 146/145, `duel_088A79F0` 18w 160/160, `duel_088A8058` 23w 65/64 |  |
| C | libduel_eng/effects_088C004C | 3 | 403 | `duel_088C01F8` 24w 40/41, `duel_088C050C` 24w 38/39, `duel_088C0CD0` 355w 415/413 |  |
| C | libduel_eng/ai_08815E90 | 6 | 844 | `duel_08815E90` 9w 154/154, `duel_0881616C` 83w 154/155, `duel_088163E4` 15w 98/98, `duel_0881657C` 284w 296/295, `duel_08818C34` 367w 561/560, `duel_0881956C` 86w 387/385 |  |
| C | libduel_eng/effects_088C134C | 4 | 68 | `duel_088C134C` 36w 93/94, `duel_088C1B88` 14w 127/127, `duel_088C2CA8` 9w 89/89, `duel_088C2E14` 9w 89/89 | 2026-12-14: only `duel_088C1B88` left, 14w (9w with `int i`, but that breaks US/JP) |
| C | libduel_eng/ai_cond6 | 8 | 419 | `duel_08814EC8` 26w 244/244, `duel_08815288` 18w 32/30, `duel_0881530C` 60w 69/65, `duel_08815548` 131w 151/152, `duel_088157AC` 83w 101/102, `duel_088159C8` 58w 73/74, `duel_08815BD0` 21w 142/142, `duel_08815E20` 22w 28/29 |  |
| C | BOOT/common/snd/snd_main | 9 | 390 | `Snd_Main` 65w 161/160, `Sndi_SetGetFreeUsrIDBuf` 48w 62/61, `Sndi_GetPlayerIndex` 53w 187/187, `Snd_PlayBGM_S` 21w 90/90, `Snd_Stop` 71w 104/106, `Sndi_OpenVagChannelBit` 17w 27/32, `Sndi_CloseVagChannelBit` 52w 53/54, `Sndi_MakeBGMChannelCond` 44w 53/54, `Snd_UnLoadPackDataAll` 19w 46/44 |  |
| C | BOOT/src/main/ygsys | 18 | 338 | `YgSys_InitPersonalInfo` 125w 152/153, `YgSys_IsUpdatedPersonalInfo` 7w 26/26, `YgSys_GetPersonalInfoSize` 1w 2/2, `YgSys_AddExp` 20w 34/37, `YgSys_DuelOrder` 27w 168/174, `YgSys_GetTrustMaxNPC` 7w 25/25, `YgSys_GetSaleZone` 1w 2/2, `YgSys_GetChrPatternID` 5w 33/33, `YgSys_GetChrVoiceKind` 5w 28/28, `YgSys_GetChrComponent` 5w 38/38, `lYgSys_IsThisCardDLOnly` 6w 26/26, `YgSys_wcslen` 7w 8/9, `YgSys_wcsfind` 10w 14/15, `lYgSys_atoi` 31w 35/34, `YgSys_swprintf` 46w 343/343, `YgSys_toupper` 17w 31/35, `YgSys_islower` 1w 30/30, `YgSys_tolower` 17w 31/35 | rodata 0x8875598-0x8875600 size changed (0x68 -> 0x74); YgSys_GetChrNameFromID reaches 0x8875598 (offset 0xfe8 into a symbol) at another offset in JP; uses game_state2, which has no EU address |
| D | libduel_eng/ai_cond5 | 1 | 26 | `duel_08813E74` 26w 38/76 |  |
| D | libduel_eng/battle_calc | 1 | 2554 | `duel_088482F8` 2554w 2709/2726 |  |
| D | libduel_eng/duel_dialog | 2 | 4 | `duel_0884ACD8` 0w 16/39, `duel_0884ADAC` 4w 49/49 | 2026-12-14: `duel_0884ACD8` matches; `duel_0884ADAC` 4w (loop base `duel_dlg_cards - 8`) |
| D | libduel_eng/ai_088400B0 | 2 | 146 | `duel_088406C4` 63w 97/11, `duel_08840854` 83w 84/172 |  |
| D | libduel_eng/ai_08830E94 | 2 | 237 | `duel_08831590` 204w 423/413, `duel_08831C2C` 33w 79/74 |  |
| D | BOOT/src/main/ygsys_CardDetail | 2 | 370 | `YgSys_CardDetail_Draw2_WithPosition` 219w 298/307, `YgSys_CardDetail_Raw_DrawCardText` 151w 172/204 |  |
| D | libduel_eng/duel_result | 2 | 1230 | `duel_records_update` 443w 452/491, `duel_bonus_calc` 787w 798/801 |  |
| D | libduel_eng/ai_cond | 3 | 92 | `duel_ai_0881EE58` 4w 77/77, `duel_ai_0881F58C` 19w 45/43, `duel_ai_0881FEC0` 69w 88/79 | 2026-12-14: only `duel_ai_0881EE58` left, 4w (scheduling) |
| D | BOOT/common/ehsys/ehgum | 3 | 132 | `_EhGum_CheckUpdate` 20w 24/26, `EhGum_StoreContext` 53w 61/38, `EhGum_LoadContext` 59w 59/35 | 2026-12-14: only `EhGum_LoadContext` left, 22w |
| D | libduel_eng/ai_cond0 | 3 | 214 | `duel_ai_0881D17C` 74w 101/82, `duel_ai_0881D464` 90w 95/68, `duel_ai_0881D9C8` 50w 72/142 |  |
| D | libduel_eng/duel_draws | 3 | 492 | `duel_088C4864` 417w 771/761, `duel_088C5E78` 38w 250/250, `duel_088C6A10` 37w 61/59 |  |
| D | libduel_eng/ai_cond2 | 7 | 394 | `duel_ai_0881AA48` 4w 85/85, `duel_ai_0881AB94` 47w 54/37, `duel_ai_0881B55C` 53w 68/53, `duel_ai_0881BA44` 38w 52/53, `duel_ai_0881BB3C` 84w 110/102, `duel_ai_0881BDB4` 93w 120/105, `duel_ai_0881BF94` 75w 97/83 |  |
| D | BOOT/src/main/ygsys_PerfectDetail | 9 | 379 | `YgSys_PerfectDetail_Init` 1w 42/42, `YgSys_PerfectDetail_Main` 147w 195/224, `YgSys_PerfectDetail_Draw` 8w 769/769, `lYgSys_PerfectDetail_SetScrollArea` 48w 133/142, `lYgSys_PerfectDetail_DrawAtkDef` 2w 55/55, `lYgSys_PerfectDetail_DrawNumbers` 73w 73/69, `lYgSys_PerfectDetail_DrawTextLabel` 88w 92/158, `lYgSys_PerfectDetail_DrawAOCGPackList` 12w 170/170, `lYgSys_PerfectDetail_DrawLRButton` 0w 55/229 |  |
| D | BOOT/src/main/ygfont | 9 | 680 | `YgFont_RectPrintRaw64` 8w 114/114, `lYgFont_ThisCodeSeparate` 42w 43/43, `YgFont_PrintLine64` 105w 197/192, `lYgFont_PrintLine64Local` 167w 517/520, `YgFont_PrintLineFit64` 47w 104/102, `YgFont_GetFontSizeFit64` 67w 91/88, `lYgFont_GetStrSizeLocal` 108w 303/306, `lYgFont_GetWordWidth` 128w 190/223, `lYgFont_OpBufFlash` 8w 307/307 |  |
| D | BOOT/src/net_src/adhoc/ygadh | 16 | 417 | `lAdh_IsAliveAddr` 31w 33/36, `lAdh_DeleteLockAddr` 2w 48/16, `lAdh_GetLockAddrIndex` 31w 31/32, `lAdh_UpdateLockAddr` 23w 26/57, `lAdh_check_alive_group` 26w 28/33, `lAdh_create_parent_room_members` 67w 70/81, `lAdh_check_alive_game_players` 64w 95/100, `YgAdh_Lobby_GetGroupList` 57w 59/63, `YgAdh_Lobby_CreateGroup` 8w 48/48, `YgAdh_Lobby_EnterGroup` 1w 44/44, `YgAdh_Lobby_EnterGroup2` 1w 47/47, `YgAdh_Parent_GetMemberList` 31w 43/45, `YgAdh_Parent_LockOnMember` 2w 53/53, `YgAdh_Parent_EnterGameGroup` 29w 31/35, `YgAdh_Child_GetMemberList` 37w 49/59, `YgAdh_Child_GetParentInfo` 7w 87/87 |  |
| D | libduel_eng/ai_08820618 | 16 | 1261 | `duel_08820948` 241w 257/248, `duel_08820D44` 3w 53/53, `duel_ai_step_08820E08` 67w 84/82, `duel_08820F60` 16w 27/25, `duel_08820FD0` 40w 48/80, `duel_08821124` 475w 480/475, `duel_08821888` 120w 145/140, `duel_ai_step_08821ABC` 83w 97/95, `duel_ai_atk_update` 44w 939/939, `duel_08826548` 21w 58/56, `duel_0882662C` 21w 58/56, `duel_08826AE0` 21w 58/56, `duel_08826C0C` 37w 108/108, `duel_08826DB8` 38w 112/112, `duel_08827044` 16w 53/51, `duel_088271EC` 18w 63/61 |  |
