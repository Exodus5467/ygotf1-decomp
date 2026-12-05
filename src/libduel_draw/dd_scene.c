// @range 0x08806434-0x08807064
// @pool-eu 0x0886E594
// @data 0x08874A58-0x08874A90
/* The duel scene itself: the scene flags, the standalone test main (loads two recipe decks and
   libduel_eng.prx and runs a duel without libduel_mgr), the per-frame draw of the layers, the
   view state (tag duel, the two highlighted card locations) and small queries on the game state. */
#include "dd_d1.h"

/* other ranges of libduel_draw */
void dd_api_init(int base, int size);
void dd_api_term(void);
void dd_api_set_param(DdDuelParam *p);
void dd_api_load_start(void);
int dd_api_load_ready(void);
int dd_api_view_start(void);
int dd_api_view_stop(void);
void dd_api_nop1(void);
void dd_api_update(void);
int dd_api_draw(void);
void dd_view_draw3d(void);
void dd_view_update(float dt);

int dd_lpp_get(int p);
int dd_chr_term(void);
void dd_heap_clear(void);
int dd_mode_get(void);
void *dd_mode_draw(void *list);
int *dd_pad(void);
void dd_tasks_draw(void);
void dd_tasks_update(float dt);
void func_08823234(void);
void dd_chara_draw(void);
void dd_chara_update(void);
void dd_chara_update2(float dt);
void caption_draw(void);
int dv_turn_side(void);
int dv_turn(void);
int dv_player_is2(void);
int dv_is_view_side(int player);
int dv_is_type0(int player);
int dv_must_answer(int player);
int dv_08835924(void);
int dv_zone_faceup(int player, int zone, int index);

/* BOOT */
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);
int sceKernelCreateFpl(const char *name, int part, int attr, unsigned int size, unsigned int blocks, void *opt);
int sceKernelAllocateFpl(int fpl, void **data, unsigned int *timeout);
int sceKernelDeleteFpl(int fpl);
void *EhHeap_Create(void *mem, unsigned int size);
void duel_player_type_set(int player, int type);
void YgSys_SetLoading(int on);
void YgSys_ModeShift_Return(unsigned short from, unsigned short arg);
void sceKernelDcacheWritebackInvalidateAll(void);
int blkLoadAndStartModule(int dir, const char *name);
int sceKernelStopModule(int modid, unsigned int argsize, void *argp, int *status, void *option);
int sceKernelUnloadModule(int modid);
unsigned int *EhPckt_GuDepthRange(unsigned int *list, int near, int far);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuClearColor(void *list, unsigned int rgba);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClearDepth(void *list, unsigned int s);
void *EhPckt_GuClear(void *list, int flags);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
int YgFade_Draw(void **list);
void *YgSys_GetDuelResultLatestPtr(void);
unsigned int YgSys_IsDuelOption(int which);
int YgSys_IsNetActive(void);
unsigned short YgSys_GetAssignButton(int flag);
int YgSys_xDuel_IsBusyALL(void);
unsigned int YgSys_GetDuelActionSpeed(void);


/* sets (on > 0) or clears (on == 0) the scene flags `mask`; returns their previous value */
int dd_scene_flags(int mask, int on)
{
    DdScene *sc = &dd_scene;
    int old = mask & sc->flags;

    if (on == 0)
        sc->flags &= ~mask;
    else if (on > 0)
        sc->flags |= mask;
    return old;
}

void dd_test_update(void);
void dd_test_exit(void);
void dd_eng_load(void);
void dd_test_init(void);

/* scene main of the standalone test: duel between recipe decks 1 and 25 */
void dd_test_main(void)
{
    DdDuelParam p;
    RecipeData deck1;
    RecipeData deck0;
    void *mem_main;
    void *mem_movie;
    int fpl_main;
    int fpl_movie;
    void *heap;

    YgSys_Recipe_Id2Deck(1, &deck0);
    YgSys_Recipe_Id2Deck(25, &deck1);
    memset(&p, 0, sizeof(p));
    p.n = 2;
    p.chr[0] = 1;
    p.chr[1] = 5;
    p.deck[0] = &deck0;
    p.deck[1] = &deck1;
    p.first = 0;
    dd_eng_load();
    dd_test_init();
    fpl_main = sceKernelCreateFpl("HeapMain", 2, 0, 0x900000, 1, 0);
    fpl_movie = sceKernelCreateFpl("HeapMovie", 2, 0, 0x200000, 1, 0);
    sceKernelAllocateFpl(fpl_main, &mem_main, 0);
    sceKernelAllocateFpl(fpl_movie, &mem_movie, 0);
    heap = EhHeap_Create(mem_main, 0x900000);
    dd_api_init((int)heap, (int)EhHeap_Create(mem_movie, 0x200000));
    dd_api_set_param(&p);
    dd_api_load_start();
    while (!dd_api_load_ready())
        blkVSync();
    duel_player_type_set(0, 0);
    duel_player_type_set(1, 1);
    YgSys_SetLoading(0);
    dd_api_view_start();
    EhSys_ChangeMode(0, (int (*)(void))dd_test_update, 0);
    do {
        blkVSync();
        dd_api_draw();
    } while (!(EhPad_Get()->b.trig & 1));
    EhSys_ChangeMode(0, 0, 0);
    dd_api_view_stop();
    dd_api_term();
    sceKernelDeleteFpl(fpl_movie);
    sceKernelDeleteFpl(fpl_main);
    YgSys_ModeShift_Return(3, 0);
}

void dd_eng_unload(void);

/* scene exit */
void dd_test_exit(void)
{
    dd_chr_term();
    dd_res_term();
    EfScrSys_Term();
    dd_heap_clear();
    dd_eng_unload();
}

/* per-frame callback of the standalone test */
void dd_test_update(void)
{
    dd_api_nop1();
    dd_api_update();
}

/* loads and starts libduel_eng.prx (standalone test) */
void dd_eng_load(void)
{
    sceKernelDcacheWritebackInvalidateAll();
    dd_scene.eng = blkLoadAndStartModule(2, "libduel_eng.prx");
}

void dd_test_init(void)
{
}

/* stops and unloads libduel_eng.prx */
void dd_eng_unload(void)
{
    int status;

    sceKernelStopModule(dd_scene.eng, 0, 0, &status, 0);
    sceKernelUnloadModule(dd_scene.eng);
    dd_scene.eng = -1;
}

/* per-frame draw of the duel view, layer by layer */
void dd_view_draw(void)
{
    void *list;

    EhPckt_Close(EhPckt_GuDepthRange(EhPckt_Open(0, 0), 50000, 10000));
    if (!dd_scene_flags(8, -1))
        dd_view_draw3d();
    dd_view_update(1.0f / 30.0f);
    if (dd_scene_flags(0x10, -1))
        dd_scene_flags(0x10, 0);
    if (!dd_scene_flags(0x10, -1) && dd_scene_flags(8, -1)) {
        EhPckt_Close(EhPckt_GuScissor(EhPckt_Open(7, 0), 100, 0, 280, 272));
        EhPckt_Close(EhPckt_GuClear(EhPckt_GuClearDepth(EhPckt_GuClearStencil(EhPckt_GuClearColor(EhPckt_Open(7, 0), 0xFF000000), 0), 0), 0x17));
        dd_chara_draw();
        EhPckt_Close(EhPckt_GuDisable(EhPckt_Open(7, 0), 2));
        dd_chara_update();
    }
    EhPckt_Close(dd_mode_draw(EhPckt_Open(7, 0)));
    dd_tasks_draw();
    dd_tasks_update(1.0f / 30.0f);
    if (!dd_scene_flags(0x10, -1) && dd_scene_flags(8, -1)) {
        caption_draw();
        dd_chara_update2(1.0f / 30.0f);
    }
    if (dd_scene_flags(4, -1))
        func_08823234();
    if (dd_scene_flags(0x20, -1)) {
        list = EhPckt_Open(9, 0);
        list = EhPckt_GuDisable(list, 1);
        YgFade_Draw(&list);
        EhPckt_Close(list);
    }
}

PadState *dd_pad_get(void)
{
    return EhPad_Get();
}

/* clears the view state */
void dd_view_clear(void)
{
    memset(&dd_view, 0, sizeof(DdView));
}

void dd_view_term(void)
{
}

int dd_view_tag_get(void)
{
    return dd_view.tag;
}

void dd_view_tag_set(int tag)
{
    dd_view.tag = tag;
}

/* 1 unless byte 0x119 of the game state is 2 */
int dd_game_flag119(void)
{
    return ((unsigned char *)YgSys_GetDuelSettingPtr())[0x119] != 2;
}

/* result of duel `n` of a series as won (1) or lost (0) for `player`, -1 unknown */
int dd_series_result(int player, int n)
{
    if (n >= ((DuelResults *)YgSys_GetDuelResultLatestPtr())->n_duels)
        return -1;
    switch (((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[n]) {
    case 1:
        return player != 0;
    case 2:
        return player == 0;
    case 3:
        return 2;
    }
    return -1;
}

/* player whose input drives the duel view, or -1 */
int dd_input_player(void)
{
    DdView *v = &dd_view;

    if (dv_must_answer(1)) {
        v->idle[0] = 0;
        if (++v->idle[1] > 0x28)
            return 1;
    } else if (dv_must_answer(0)) {
        v->idle[1] = 0;
        if (++v->idle[0] > 0x28)
            return 0;
    } else {
        v->idle[0] = 0;
        v->idle[1] = 0;
    }
    if (dv_08835924())
        return 0;
    if (dd_mode_get() == 2)
        return 0;
    if (dd_mode_get() == 4)
        return 0;
    return dv_turn_side();
}

int dd_08806B5C(int side)
{
    return dd_lpp_get(side);
}

/* character slot `i` of the game state */
void *dd_game_slot(int i)
{
    return (char *)YgSys_GetDuelSettingPtr() + 0x130 + i * sizeof(PlayerSlot);
}

int dd_08806BA4(void)
{
    return dv_turn() + 1;
}

/* 2 when flag 8 is set, else 1 or (no card selected) */
int dd_08806BC4(void)
{
    DdView *v = &dd_view;

    if (dd_scene_flags(8, -1))
        return 2;
    if (dv_player_is2() == 2 || !dv_must_answer(dv_player_is2()) || YgSys_xDuel_IsBusyALL() ||
        !dv_is_type0(dv_player_is2()))
        return 1;
    return !v->x10;
}

int dd_view_x14_get(void)
{
    return dd_view.x14;
}

void dd_view_x14_set(int v)
{
    dd_view.x14 = v;
}

int dd_08806C84(int player)
{
    int *p = dd_pad();

    if (YgSys_IsDuelOption(2) == 0 || dv_is_type0(player) || YgSys_IsNetActive() || (*p & YgSys_GetAssignButton(1)))
        return 0;
    return 1;
}

/* 1 in a tag duel (byte 0x118 of the game state is 2) */
int dd_is_tag_duel(void)
{
    return ((unsigned char *)YgSys_GetDuelSettingPtr())[0x118] == 2;
}

/* the two highlighted card locations */
void dd_view_locs_get(DdLoc *a, DdLoc *b)
{
    DdView *v = &dd_view;

    if (a)
        *a = v->a;
    if (b)
        *b = v->b;
}

/* sets the highlighted locations; hand indexes 1..4 of the field rows fold into the zone */
void dd_view_locs_set(DdLoc a, DdLoc b)
{
    DdView *v = &dd_view;

    if (a.idx > 0 && a.idx < 5) {
        a.zone += a.idx;
        a.idx = 0;
    }
    if (b.idx > 0 && b.idx < 5) {
        b.zone += b.idx;
        b.idx = 0;
    }
    v->a = a;
    v->b = b;
}

/* 1 when the card at `loc` can be shown face up to the viewer */
int dd_loc_visible(DdLoc loc)
{
    int zone = loc.zone;
    int player;
    unsigned int index;
    DdCobj *c;

    if (zone == 11)
        goto own;
    if (zone == 10 || (zone >= 5 && zone < 10) || (zone >= 0 && zone < 5))
        goto field;
    switch (zone) {
    default:
        return 0;
    case 13:
    case 12:
    case 14:
    case 15:
        return dv_zone_faceup(loc.player, zone, loc.idx) != 0;
    }
field:
    c = dd_cobj_at(loc.player, zone, loc.idx);
    if (c && c->loc.f14)
        return 1;
own:
    player = loc.player;
    if (dv_is_view_side(player) || dv_zone_faceup(player, zone, index = loc.idx))
        return 1;
    c = dd_cobj_at(player, zone, index);
    if (c) {
        if (c->a7 || c->a6 || c->b0)
            return 1;
    }
    return 0;
}

void dd_view_x10_set(int v)
{
    dd_view.x10 = v;
}

int dd_08807024(void)
{
    return -1;
}

int dd_0880702C(void)
{
    return 0;
}

float dd_speed_tab[4] = { 0.5f, 1.0f, 2.0f, 5.0f };

/* animation speed of the duel option (0..3) */
float dd_speed_get(void)
{
    return dd_speed_tab[YgSys_GetDuelActionSpeed()];
}
