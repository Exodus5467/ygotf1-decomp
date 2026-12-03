// @range 0x08804000-0x08805FF8
// @data 0x0881A14C-0x0881A1D4
// @rodata 0x08819D20-0x08819D90
/* Scene 6 (duel): module entry, the scene thread (load libduel_draw and the codecs, deck swap,
   tutorial, the duel itself, result screen, net teardown), its exit and draw callbacks, and the
   setup of a duel (players, decks, life points, music). */
#include "libduel_mgr.h"

/* libduel_eng */
int duel_0884D874(void);
int duel_series_result(void);
int duel_finish(void);
void duel_log_init(int mode, void *buf);
void duel_host_cb_set(void (*cb)(void));
void duel_host_args_get(int *out);
void duel_view_player_set(int p);
void duel_setup_mode_set(int v);
void duel_setup_10_set(int v);
void duel_player_type_set(int p, int t);
void duel_deck_set4(int i, void *src);
void duel_start_decks(int a);
void duel_lp_set(unsigned int p, int lp);
int duel_tag_slot(int side);
int duel_must_answer(int p);
void duel_0884CE44(void);
void duel_0884CEBC(unsigned int p);

/* libduel_draw */
void dd_api_init(void *heap_big, void *heap);
void dd_api_term(void);
void dd_api_set_param(void *setup);
void dd_api_view_end(void);
void dd_api_load_start(void);
int dd_api_load_ready(void);
void dd_api_set_disks(int *slots, int side);
void dd_api_view_start(void);
void dd_api_free_cutins(void);
void dd_api_nop1(void);
void dd_api_update(void);
void dd_api_nop2(float t);
int dd_api_draw(void);
void dd_event_dispatch(int cmd, int a, int b, int c);

/* libdeck_swap, libtutorial */
void libdeck_swap_08806654(void);
void libdeck_swap_088157E8(void *gs, int n, void *partners);
int libdeck_swap_088158E0(void);
void tut_init(int id, void (*start)(void), void (*host)(void));
void tut_term(void);
void tut_frame(void);
int tut_is_finished(void);
int tut_get_lock(void);

#if VERSION >= VERSION_EU
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
int YgSys_GetLang(void);
#endif

/* this module */
void dmgr_menu_draw(void);
void dmgr_result_draw(void);
void dmgr_events_draw(void);
void dmgr_host_cb(void);
void dmgr_event_reset(void);
void dmgr_net_draw(void);
int dmgr_partner_sync(void);
void dmgr_menu_init(void *buf, void *heap);
int dmgr_menu_update(void);
void dmgr_menu_close(void);
void dmgr_result_init(void);
int dmgr_result_update(void);
void dmgr_event_dispatch(void);

extern unsigned char dmgr_heap_big[0x938000];
extern unsigned char dmgr_heap_mem[0x1C8000];
extern unsigned char dmgr_scene_data[];

int dmgr_draw(void);
int dmgr_state_exit(void);
int dmgr_start_read_done(void *arg, int r);
void dmgr_start_free(void);
void dmgr_start_load(void);
int dmgr_start_lp(void);
int dmgr_view_player(void);
void dmgr_sound_reset(void);
void dmgr_load_draw(void);
int dmgr_load_modules(void);
void dmgr_deck_swap(void);
void dmgr_tutorial_start_cb(void);
void dmgr_tutorial(void);
void dmgr_answer_time_reset(void);
void dmgr_voices_load(void);
void dmgr_start_duel(void);
void dmgr_fade_update(void);
void dmgr_answer_time_update(void);
int dmgr_net_lost(void);

unsigned int dmgr_mode_tab[4][2] = {
    { 0, 0 }, { 0x44CEED80, 0x44CFA3D1 }, { 0x44CF13CB, 0x44CEF7C6 }, { 0x44CFE1E6, 0x44CEEF52 },
};
#if VERSION >= VERSION_EU
/* EU: the tutorial's set is the last entry of the table */
#define TUTORIAL_BGM dmgr_bgm_sets[6]
#else
#define TUTORIAL_BGM dmgr_tutorial_bgm
#endif
DmgrBgm dmgr_bgm_sets[EUV(6, 7)] = {
    { { 0, 0, 0 }, { 0, 0, 0 } },
    { { 0x30, 0x31, 0x32 }, { 9, 0xA, 9 } },
    { { 0x30, 0x31, 0x32 }, { 9, 0xA, 9 } },
    { { 0x33, 0x34, 0x35 }, { 9, 0xA, 9 } },
    { { 0x36, 0x37, 0x38 }, { 9, 0xB, 9 } },
    { { 0x39, 0x3A, 0x3B }, { 9, 0xB, 9 } },
#if VERSION >= VERSION_EU
    { { 0x25, 0x25, 0x25 }, { 0x25, 0x25, 0x25 } },
#endif
};
#if VERSION < VERSION_EU
DmgrBgm dmgr_tutorial_bgm = { { 0x25, 0x25, 0x25 }, { 0x25, 0x25, 0x25 } };
#endif

int dmgr_main(void);
int dmgr_exit(void);

int module_entry(void)
{
    EhScript_RegisterScript(dmgr_main, dmgr_exit, dmgr_scene_data);
    return 0;
}

int dmgr_main(void)
{
    unsigned short from;
    PadState *pad;
    DmgrGameHdr *gs;
    DuelResults *res;
    SysSave *save;
    int loaded;
    int r;

    from = YgSys_ModeShift_GetFromID(6);
    pad = EhPad_Get();
    gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    res = YgSys_GetDuelResultLatestPtr();
    save = YgSys_GetPersonalInfoPtr();
    sceKernelChangeCurrentThreadAttr(0, 0x4000);
    YgSys_srandRTC();
    memset(&dmgr, 0, sizeof dmgr);
    dmgr.heap_big = EhHeap_Create(dmgr_heap_big, 0x938000);
    dmgr.heap = EhHeap_Create(dmgr_heap_mem, 0x1C8000);
    EhSys_ChangeMode(6, dmgr_draw, dmgr_state_exit);
    dmgr_sound_reset();
    switch (from) {
    case 13:
        switch (gs->kind) {
        case 1:
        case 5:
            dmgr.state = 2;
            dmgr.load_step = 0;
            dmgr.sub = 0;
            break;
        case 2:
            dmgr.state = 9;
            dmgr.sub = 0;
            dmgr.next_state = 19;
            break;
        }
        break;
    case 1:
        YgSys_SetLoading(0);
        dmgr.state = 12;
        break;
    case 2:
        switch (gs->kind) {
        case 5:
            gs->mode = dmgr_mode_tab[gs->mode][rand_next() & 1];
            gs->side = 0;
            dmgr.load_step = 0;
            dmgr.sub = 0;
            dmgr.state = 2;
            break;
        case 1:
            dmgr.load_step = 0;
            dmgr.sub = 0;
            dmgr.state = 2;
            break;
        case 4:
        case 3:
            break;
        case 2:
            dmgr.state = 9;
            dmgr.sub = 0;
            dmgr.next_state = 19;
            break;
        }
        break;
    case 15:
        break;
    }
    if (gs->kind == 5) {
        memcpy(dmgr.cfg_save, &save->cfg, 8);
        YgSys_SetDuelActionSpeed(2);
        YgSys_SetDuelOption(0, 1);
        YgSys_SetDuelOption(2, 0);
        YgSys_SetAutoDuel(1);
    }
    memcpy(dmgr.gs_save, gs, DMGR_GS_SIZE);
    while (!dmgr.quit) {
        switch (dmgr.state) {
        case 2:
            YgSys_SetLoading(1);
            dmgr_voices_load();
            YgSys_SndLoadPack(0x151);
            switch (gs->bgm_set) {
            case 4:
            case 5:
                YgSys_SndLoadPack(13);
                break;
            default:
                YgSys_SndLoadPack(12);
                break;
            }
            if (gs->kind2 == 2 && res->n_duels != 0) {
                dmgr.state = 8;
                dmgr.sub = 0;
                dmgr.next_state = 3;
            } else {
                dmgr.state = 3;
            }
            break;
        case 3:
            dmgr_start_load();
            while (!dmgr.start_loaded) {
                blkVSync();
            }
            dmgr_menu_init(dmgr.start_buf, dmgr.heap);
            dmgr.state = 4;
            break;
        case 4:
            loaded = 0;
            dmgr.load_step = 0;
            for (;;) {
                r = dmgr_menu_update();
                if (loaded && r >= 3) {
                    dmgr.fade = 7;
                    dmgr.state = 5;
                    goto next;
                }
                if (r > 0) {
                    gs->side = r - 1;
                    if (YgSys_IsNetActive() != 0 && YgAdh_Game_GetMyTeam() == 1) {
                        gs->side ^= 1;
                    }
                }
                dmgr.busy = 0;
                if (!loaded) {
                    loaded = dmgr_load_modules();
                    if (loaded) {
                        dmgr_menu_close();
                    }
                }
                if (!dmgr.busy && dmgr_net_lost()) {
                    dmgr.state = 18;
                    goto next;
                }
                blkVSync();
            }
        case 5:
            dmgr_start_free();
            while (YgSys_SndGetPlayingNumBGM() != 0) {
                blkVSync();
            }
            YgSys_SndUnLoadBGMAll();
            YgSys_SndUnLoadPack(0x151);
            dmgr_start_duel();
            break;
        case 1:
            if (dmgr.fade != 2) {
                switch (gs->kind) {
                case 1:
                    if (dmgr.answered) {
                        dmgr.fade = 5;
                    }
                    break;
                case 5: {
                    unsigned short mask;

                    switch (YgSys_ModeShift_GetFromID(6)) {
                    case 13:
                        mask = 0xFFFF;
                        dmgr.timer++;
                        break;
                    case 2:
                    case 1:
                        mask = 8;
                        dmgr.timer = 0;
                        break;
                    }
                    if ((pad->b.dir_rep & mask) || dmgr.timer >= 3600 || dmgr.answered) {
                        dmgr.fade = 5;
                    }
                    break;
                }
                }
            }
            dd_api_draw();
            break;
        case 6:
            YgAdh_Game_SetRunningDuel(0);
            dd_api_view_end();
            if (duel_finish() != 0) {
                dmgr_result_init();
                dmgr.state = 7;
            } else {
                r = 0;
                do {
                    YgSys_SndCancelDuelVoice(r);
                    r++;
                } while (r < 4);
                YgSys_SndStopBGMAll_FadeOut(200);
                dmgr.state = 18;
            }
            break;
        case 7:
            switch (dmgr_result_update()) {
            case 0:
                break;
            case 1:
                if (duel_series_result() == 0) {
                    dmgr.state = 2;
                } else {
                    dmgr.state = 18;
                }
                break;
            case 2:
                res->mode = 0;
                res->result = 0;
                res->lp[1] = 0;
                res->lp[0] = 0;
                res->n_duels = 0;
                res->duels[2] = 0;
                res->duels[1] = 0;
                res->duels[0] = 0;
                memcpy(gs, dmgr.gs_save, DMGR_GS_SIZE);
                dmgr.state = 2;
                break;
            }
            break;
        case 8:
            dmgr_deck_swap();
            break;
        case 9:
            dmgr_load_draw();
            while (!dmgr.draw_loaded) {
                if (EhModule_IsAllLoaded() != 0) {
                    dd_api_init(dmgr.heap_big, dmgr.heap);
                    dmgr.draw_loaded = 1;
                }
                blkVSync();
            }
            if (!dmgr.mod8_loaded) {
                EhModule_Load(8);
                while (!dmgr.mod8_loaded) {
                    dmgr.mod8_loaded = EhModule_IsAllLoaded();
                    blkVSync();
                }
            }
            dmgr.state = 10;
            break;
        case 10:
            dmgr_tutorial();
            break;
        case 18:
            if (YgSys_IsNetActive() != 0) {
                if (YgAdh_GetState() == 0x1F) {
                    YgAdh_ChangeState(0x21);
                    break;
                }
                if (YgAdh_GetState() != -1) {
                    break;
                }
                YgAdh_Game_SetRunningDuel(0);
            }
            dmgr.state = 19;
            break;
        case 19:
            dmgr.quit = 1;
            YgSys_SetLoading(1);
            break;
        }
    next:
        if (dmgr.state < 18 && dmgr_net_lost()) {
            dmgr.state = 18;
        }
        blkVSync();
    }
    EhSys_ChangeMode(0, 0, 0);
    blkVSync();
    if (YgSys_ModeShift_GetFromID(6) == 2 && gs->rematch == 1 && duel_series_result() == 2) {
        YgSys_ModeShift_ForceJump(6, 13, 1);
    } else {
        YgSys_ModeShift_Return(6, 0);
    }
}

int dmgr_exit(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    SysSave *save = YgSys_GetPersonalInfoPtr();

    if (dmgr.swap_loaded) {
        EhModule_Unload(10);
    }
    if (dmgr.codecs_loaded) {
        movie_unload_prx();
    }
    if (dmgr.mod8_loaded) {
        EhModule_Unload(8);
    }
    if (dmgr.draw_loaded) {
        dd_api_term();
        EhModule_Unload(9);
    }
    if (YgSys_IsNetActive() != 0) {
        YgAdh_Term();
    }
    if (gs->kind == 5) {
        memcpy(&save->cfg, dmgr.cfg_save, 8);
    }
    YgSys_SetAutoDuel(0);
    YgSys_SndSilentOFF();
}

#if VERSION >= VERSION_EU
/* -O4,s loads the constant from .rodata; the original has it right after dmgr_draw's jump table, and a literal
   would go to the end of the object's .rodata */
extern const float dmgr_frame_time;
#define FRAME_TIME dmgr_frame_time
#else
#define FRAME_TIME (1.0f / 30.0f)
#endif

int dmgr_draw(void)
{
    unsigned int size;
    unsigned int *list;
    int n;

    EhPckt_SetPtr(list = EhPckt_Open(0, &size));
    sceGuStart(2, list, size);
    sceGuClearColor(0);
    sceGuClearDepth(0);
    sceGuClearStencil(0);
    sceGuClear(0x17);
    n = (int)EhPckt_GetPtr();
    EhPckt_Close((unsigned int *)(n + sceGuFinish() - 8));
    YgFont_SetDefaultColor(0xFFFFFFFF);
    dmgr.frame++;
    switch (dmgr.state) {
    case 1:
        dmgr.answered = duel_0884D874();
        YgSys_xDuel_ResetBusyALL();
        dd_api_nop1();
        dd_api_update();
        dd_api_nop2(FRAME_TIME);
        dmgr_events_draw();
        dmgr_answer_time_update();
        break;
    case 10:
        if (dmgr.sub == 1) {
            tut_frame();
            duel_0884D874();
            YgSys_xDuel_ResetBusyALL();
            dd_api_nop1();
            dd_api_update();
            dd_api_nop2(FRAME_TIME);
            dmgr_events_draw();
        }
        break;
    case 4:
        dmgr_menu_draw();
        break;
    case 7:
        dmgr_result_draw();
        break;
    case 8:
        if (dmgr.sub == 2) {
            libdeck_swap_08806654();
        }
        break;
    case 0:
    case 2:
    case 3:
    case 5:
    case 6:
    case 9:
    case 11:
    case 18:
    case 19:
        break;
    default:
        dmgr.state = 19;
        break;
    }
    dmgr_fade_update();
}

#if VERSION >= VERSION_EU
const float dmgr_frame_time = 1.0f / 30.0f;
#endif

int dmgr_state_exit(void)
{
}

int dmgr_start_read_done(void *arg, int r)
{
    dmgr.start_loaded = 1;
    return 1;
}

void dmgr_start_free(void)
{
    if (dmgr.start_buf) {
        EhHeap_Free(dmgr.heap, dmgr.start_buf);
        dmgr.start_buf = 0;
    }
    dmgr.start_loaded = 0;
}

#if VERSION >= VERSION_EU
#define START_PACK path     /* one pack per language */
#else
#define START_PACK "start/start_all.ehp"
#endif

void dmgr_start_load(void)
{
#if VERSION >= VERSION_EU
    char path[0x40];

#endif
    YgSys_GetDuelSettingPtr();
    dmgr_start_free();
#if VERSION >= VERSION_EU
    memset(path, 0, sizeof path);
    strcpy(path, "start/start_");
    switch (YgSys_GetLang()) {
    case 2:
        strcat(path, "g.ehp");
        break;
    case 3:
        strcat(path, "f.ehp");
        break;
    case 4:
        strcat(path, "i.ehp");
        break;
    case 5:
        strcat(path, "s.ehp");
        break;
    default:
        strcat(path, "e.ehp");
        break;
    }
#endif
    dmgr.start_buf = EhHeap_Alloc(dmgr.heap, EhFile_GetFileSize(4, START_PACK));
    EhFile_NbRead(4, START_PACK, dmgr.start_buf, 0x1C8000, dmgr_start_read_done,
                            dmgr.start_buf);
}

int dmgr_start_lp(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    int lp;

    switch (gs->lp_level) {
    case 1:
        lp = 2000;
        break;
    case 2:
        lp = 4000;
        break;
    case 3:
        lp = 12000;
        break;
    case 4:
        lp = 16000;
        break;
    default:
        lp = 8000;
        break;
    }
    return lp;
}

int dmgr_view_player(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    int i;
    unsigned int sides = 0;
    int n = 2;

    if (gs->partner_mode == 2) {
        n = 4;
    }
    for (i = 0; i < n; i++) {
        if (gs->slot[i].type == 1) {
            switch (i) {
            case 0:
            case 2:
                sides |= 1;
                break;
            case 1:
            case 3:
                sides |= 2;
                break;
            }
        }
    }
    return sides == 2;
}

void dmgr_sound_reset(void)
{
    memset(YgSys_GetDuelResultLatestPtr(), 0, 0x2A0);
    YgSys_SndStopAll();
    while (YgSys_SndGetPlayingNumBGM() + YgSys_SndGetPlayingNumSE() != 0) {
        blkVSync();
    }
    YgSys_SndUnLoadPackAll();
    YgSys_SndLoadPack(0x14A);
    YgSys_SndLoadPack(0x14C);
}

void dmgr_load_draw(void)
{
    int argp;
    int status;

    if (dmgr.draw_loaded == 0) {
        dmgr.mod_args.size = 0x14;
        dmgr.mod_args.a = 0;
        dmgr.mod_args.b = 0x4000;
        dmgr.mod_args.c = 0;
        dmgr.mod_args.d = 0;
        argp = 0;
        EhModule_LoadEx(9, 4, &argp, &status, &dmgr.mod_args);
    }
}

int dmgr_load_modules(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    DmgrDrawSetup setup;
    PlayerSlot *s;
    int i;

    switch (dmgr.load_step) {
    case 0:
        dmgr_load_draw();
        dmgr.load_step++;
        break;
    case 1:
        if (dmgr.draw_loaded) {
            dmgr.load_step++;
        } else if (EhModule_IsAllLoaded() != 0) {
            dd_api_init(dmgr.heap_big, dmgr.heap);
            dmgr.draw_loaded = 1;
        } else {
            dmgr.busy = 1;
        }
        break;
    case 2:
        if (!dmgr.mod8_loaded) {
            EhModule_Load(8);
        }
        dmgr.load_step++;
        break;
    case 3:
        if (dmgr.mod8_loaded) {
            dmgr.load_step++;
        } else if (EhModule_IsAllLoaded() != 0) {
            dmgr.mod8_loaded = 1;
        } else {
            dmgr.busy = 1;
        }
        break;
    case 4:
        if (!dmgr.codecs_loaded) {
            movie_load_prx(0, 1);
        }
        dmgr.load_step++;
        break;
    case 5:
        if (dmgr.codecs_loaded) {
            dmgr.load_step++;
        } else if (movie_is_loaded_prx() != 0) {
            dmgr.codecs_loaded = 1;
        } else {
            dmgr.busy = 1;
        }
        break;
    case 6:
        if (YgSys_IsNetActive() != 0) {
            if (dmgr_partner_sync() == 0) {
                break;
            }
        } else {
            for (i = 0; i < 4; i++) {
                s = &gs->slot[i];
                if (s->type == 1) {
                    memcpy(SLOT_RECIPE(s), gs, 0x108);
                }
            }
        }
        memset(&setup, 0, sizeof setup);
        switch (gs->partner_mode) {
        case 1:
            setup.n = 2;
            break;
        case 2:
            setup.n = 4;
            break;
        default:
            dmgr.state = 19;
            return 0;
        }
        for (i = 0; i < setup.n; i++) {
            s = &gs->slot[i];
            setup.type[i] = gs->slot[i].type;
            setup.type2[i] = gs->slot[i].type2;
            setup.deck[i] = SLOT_RECIPE(s);
        }
        switch (gs->partner_mode) {
        case 1:
            setup.order[1] = 1;
            setup.order[0] = 0;
            break;
        case 2:
            if (gs->side != 0) {
                setup.order[0] = 2;
                setup.order[1] = 1;
            } else {
                setup.order[0] = 0;
                setup.order[1] = 3;
            }
            break;
        }
        dd_api_set_param(&setup);
        dd_api_load_start();
        dmgr.load_step++;
        break;
    case 7:
        if (dd_api_load_ready() != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

void dmgr_deck_swap(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();

    dmgr.busy = 0;
    switch (dmgr.sub) {
    case 0:
        if (YgSys_IsNetActive() != 0) {
            YgAdh_Game_SendPhase(5);
        }
        YgSys_SetLoading(1);
        dd_api_free_cutins();
        EhModule_Load(10);
        dmgr.sub++;
        break;
    case 1:
        if (dmgr.swap_loaded) {
            libdeck_swap_088157E8(gs, YgSys_GetRentalCount(), gs->extra);
            dmgr.sub++;
        } else if (EhModule_IsAllLoaded() != 0) {
            dmgr.swap_loaded = 1;
        } else {
            dmgr.busy = 1;
        }
        break;
    case 2:
        if (libdeck_swap_088158E0() == 1) {
            dmgr.sub++;
        }
        break;
    case 3:
        EhModule_Unload(10);
        YgSys_SetLoading(1);
        dmgr.swap_loaded = 0;
        dmgr.state = dmgr.next_state;
        break;
    }
}

void dmgr_tutorial_start_cb(void)
{
    dmgr_event_reset();
    dmgr_answer_time_reset();
}

void dmgr_tutorial(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    DmgrSeq *q = &dmgr.seq;
    int done;

    switch (dmgr.sub) {
    case 0:
        YgSys_SetLoading(1);
        blkVSync();
        EhModule_Load(11);
        while (!EhModule_IsAllLoaded()) {
            blkVSync();
        }
        tut_init(gs->tutorial, dmgr_tutorial_start_cb, dmgr_host_cb);
        for (done = 0; done < 3; done++) {
            q->bgm.a[done] = TUTORIAL_BGM.a[done];
            q->bgm.b[done] = TUTORIAL_BGM.b[done];
        }
        dmgr.sub++;
        break;
    case 1:
        done = 0;
        if (tut_get_lock() == 0) {
            done = dd_api_draw();
        }
        if (done | tut_is_finished()) {
            dmgr.sub++;
        }
        break;
    case 2:
        tut_term();
        EhModule_Unload(11);
        YgSys_SetLoading(1);
        dmgr.sub = 0;
        dmgr.state = dmgr.next_state;
        break;
    }
}

void dmgr_answer_time_reset(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    int *t = YgSys_GetDuelResultLatestPtr();
    int n;

    if (gs->kind == 2) {
        n = 0;
    } else {
        switch (gs->time_level) {
        case 1:
            n = 900;
            break;
        case 2:
            n = 1800;
            break;
        case 3:
            n = 5400;
            break;
        case 4:
            n = 9000;
            break;
        default:
            n = 0;
            break;
        }
    }
    n--;
    t[3] = n;
    t[2] = n;
    t[1] = n;
    t[0] = n;
}

void dmgr_voices_load(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    int i;
    int v;
    int j;
    int n;

    YgSys_SndUnLoadBGMAll();
    for (i = 0; i < 4; i++) {
        PlayerSlot *s = &gs->slot[i];
        if (s->voice_obj != 0) {
            YgSys_SndUnLoadPack(s->voice_obj);
            s->voice_obj = 0;
        }
    }
#if VERSION == VERSION_JP
    if (YgSys_GetLang() != 0)
        return;
#endif
    n = gs->partner_mode == 2 ? 4 : 2;
    for (j = 0; j < n; j++) {
        PlayerSlot *s = &gs->slot[j];
        if (s->type < 2) {
            s->voice_obj = 0;
        } else {
            s->voice_obj = v = YgSys_SndGetCvPack_UseID(s->type, s->type2);
            if (v != 0) {
                YgSys_SndLoadPack(v);
            }
        }
    }
}

void dmgr_start_duel(void)
{
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    DmgrSeq *q = &dmgr.seq;
    int order[2];
    int i;

    memset(q, 0, sizeof *q);
    for (i = 0; i < 3; i++) {
        q->bgm.a[i] = dmgr_bgm_sets[gs->bgm_set].a[i];
        q->bgm.b[i] = dmgr_bgm_sets[gs->bgm_set].b[i];
    }
    YgSys_SndLoadPack(q->bgm.a[0]);
    YgSys_SetLoading(0);
    duel_log_init(0, 0);
    duel_host_cb_set(dmgr_host_cb);
    duel_view_player_set(2);
    duel_setup_mode_set(gs->mode);
    duel_setup_10_set(gs->side);
    if (YgSys_IsNetActive() != 0) {
        YgAdh_Game_InitSendQueue();
        YgAdh_Game_SetRunningDuel(1);
        i = YgAdh_Game_GetMyTeam();
        if (i >= 2) {
            duel_view_player_set(0);
        } else {
            duel_view_player_set(i);
        }
    } else {
        duel_view_player_set(dmgr_view_player());
    }
    switch (gs->partner_mode) {
    case 1:
        order[1] = 1;
        order[0] = 0;
        break;
    case 2:
        if (gs->side != 0) {
            order[0] = 2;
            order[1] = 1;
        } else {
            order[0] = 0;
            order[1] = 3;
        }
        break;
    }
    for (i = 0; i < 2; i++) {
        switch (gs->slot[order[i]].type) {
        case 0:
            duel_player_type_set(i, 2);
            break;
        case 1:
            duel_player_type_set(i, 0);
            break;
        default:
            if (YgSys_IsNetActive() != 0 && i != YgAdh_Game_GetMyTeam()) {
                duel_player_type_set(i, 2);
            } else {
                duel_player_type_set(i, 1);
            }
            break;
        }
    }
    dd_api_set_disks(order, gs->side);
    dd_api_view_start();
    switch (gs->partner_mode) {
    case 1:
        for (i = 0; i < 2; i++) {
            duel_deck_set4(i, SLOT_RECIPE(&gs->slot[i]));
        }
        duel_start_decks(0);
        break;
    case 2:
        if (gs->side != 0) {
            duel_deck_set4(2, SLOT_RECIPE(&gs->slot[0]));
            duel_deck_set4(0, SLOT_RECIPE(&gs->slot[2]));
            duel_deck_set4(1, SLOT_RECIPE(&gs->slot[1]));
            duel_deck_set4(3, SLOT_RECIPE(&gs->slot[3]));
        } else {
            duel_deck_set4(0, SLOT_RECIPE(&gs->slot[0]));
            duel_deck_set4(2, SLOT_RECIPE(&gs->slot[2]));
            duel_deck_set4(3, SLOT_RECIPE(&gs->slot[1]));
            duel_deck_set4(1, SLOT_RECIPE(&gs->slot[3]));
        }
        duel_start_decks(1);
        break;
    default:
        return;
    }
    duel_lp_set(0, dmgr_start_lp());
    duel_lp_set(1, dmgr_start_lp());
    dd_event_dispatch(13, 0, dmgr_start_lp(), 0);
    dd_event_dispatch(13, 1, dmgr_start_lp(), 0);
    dmgr_event_reset();
    YgSys_xDuel_ResetBusyALL();
    dmgr.answered = 0;
    dmgr.timer = 0;
    dmgr.fade = 6;
    dmgr.state = 11;
    dmgr_answer_time_reset();
}

void dmgr_host_cb(void)
{
    int args[4];

    duel_host_args_get(args);
    dmgr_event_dispatch();
    if (args[0] != 1) {
        dd_event_dispatch(args[0], args[1], args[2], args[3]);
    }
}

void dmgr_fade_update(void)
{
    unsigned int *list;

    YgSys_GetDuelResultLatestPtr();
    if (dmgr.fade != 0) {
        switch (dmgr.fade) {
        case 5:
            YgFade_FadeOut(1, 0xFF000000, 0x40);
            dmgr.fade = 2;
            return;
        case 6:
            YgFade_FadeIn(1, 0xFFFFFFFF, 0x10);
            dmgr.fade = 3;
            dmgr.state = 1;
            break;
        case 7:
            YgFade_FadeIn(1, 0xFFFFFFFF, 0x10);
            break;
        }
        list = EhPckt_Open(9, 0);
        list = EhPckt_GuDisable(list, 1);
        if (YgFade_Draw(&list) != 0) {
            switch (dmgr.fade) {
            case 1:
                dmgr.fade = 0;
                break;
            case 2:
                dmgr.fade = 0;
                dmgr.state = 6;
                break;
            case 3:
                dmgr.fade = 0;
                break;
            case 4:
                YgFade_FadeIn(1, 0xFFFFFFFF, 0x10);
                dmgr.fade = 3;
                dmgr.state = 1;
                break;
            }
        }
        EhPckt_Close(list);
    }
}

void dmgr_answer_time_update(void)
{
    int *t = YgSys_GetDuelResultLatestPtr();
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    int i;
    int k;
    int id;
    int *p;

    if (YgSys_IsNetActive() != 0) {
        for (i = 0; i < 2; i++) {
            k = duel_tag_slot(i);
            id = gs->slot[k].net_id;
            if (id == YgAdh_Game_GetMyID()) {
                if (duel_must_answer(i) != 0) {
                    p = &t[k];
                    if (*p > 0) {
                        (*p)--;
                    }
                    if (*p == 0) {
                        duel_0884CE44();
                        switch (k) {
                        case 0:
                        case 2:
                            duel_0884CEBC(0);
                            break;
                        case 1:
                        case 3:
                            duel_0884CEBC(1);
                            break;
                        }
                    }
                }
                YgAdh_Game_SendRemainderTime(t[k]);
            } else {
                t[k] = YgAdh_Game_RecvRemainderTime(id);
            }
        }
    } else {
        for (i = 0; i < 2; i++) {
            k = duel_tag_slot(i);
            if (gs->slot[k].type < 2 && duel_must_answer(i) != 0) {
                if (t[k] > 0) {
                    t[k]--;
                }
            }
        }
        for (k = 0; k < 4; k++) {
            if (t[k] == 0) {
                duel_0884CE44();
                switch (k) {
                case 0:
                case 2:
                    duel_0884CEBC(0);
                    break;
                case 1:
                case 3:
                    duel_0884CEBC(1);
                    break;
                }
                return;
            }
        }
    }
}

int dmgr_net_lost(void)
{
    if (YgSys_IsNetActive() == 0) {
        return 0;
    }
    switch (YgAdh_GetState()) {
    case -1:
    case 10:
        YgSys_SndStopAll();
        return !EhFile_IsNbReading();
    }
    return 0;
}
