// @range 0x0880A248-0x0880A99C
// @rodata 0x0880E544-0x0880E564
// @data 0x0880E8D4-0x0880E8D8
/* Entry points of the recipe viewer sub-screen (init / per-frame update): working heap, the lists
   of existing recipes and saved decks, the load -> fade in -> list / recipe / menu -> fade out ->
   release state machine and the result (selected recipe). */
#include "region.h"
#include "librecipe_viewer.h"
#include "game.h"
#include "card_db.h"

#define RV_HEAP_SIZE EUV(0x400000, 0x420000)

DeckName *YgSys_GetFixRecipeInfo(int i);
void YgSysDLFile_LoadInit(void *heap);
void EhPad_SetRepCountDefault(void);
void rv_build_list(RecipeData *d, RvRecipe *r);
void rv_counter_step(void);
int rv_name_update(void);
void rv_info_update(void);
void rv_load_lists(void);
void rv_set_title_anim(void);
void rv_set_tab_anim(void);
void rv_select(void);
void rv_input_list(void);
void rv_input_recipe(void);
void rv_input_menu(void);
int recipe_viewer_release(void);

int _start(void)
{
    return 0;
}

/* 0x0880A250: export */
void recipe_viewer_init(int mode, RvParams *p)
{
    int i;
    int n;
    RecipeData rd;

    memset(&rv, 0, sizeof(rv));
    if (p) {
        rv.heap = p->heap;
        rv.cip = p->cip;
        rv.deck_pack = p->deck_pack;
        rv.on_delete = p->on_delete;
        rv.on_select = p->on_select;
    }
    rv.mode = mode;
    if (rv.heap == 0) {
        rv.fpl = sceKernelCreateFpl("", 2, 0, RV_HEAP_SIZE, 1, 0);
        sceKernelAllocateFpl(rv.fpl, &rv.fpl_mem, 0);
        rv.heap = EhHeap_Create(rv.fpl_mem, RV_HEAP_SIZE);
    }
    n = 0;
    rv.n_recipes = 0;
    for (i = 1; i < 351; i++) {
        DeckName *d = YgSys_GetFixRecipeInfo(i);
        if (YgSys_Recipe_GetLevel(i)) {
            n++;
            if (d->set) {
                RvRecipe *r = &rv.recipes[rv.n_recipes++];
                r->index = i;
                r->number = n;
                r->kind = d->val;
                YgSys_Recipe_Id2Deck(i, &rd);
                rv_build_list(&rd, r);
            }
        }
    }
    for (i = 0; i < 50; i++) {
        SaveRec *s = YgSys_GetUserRecipePtr(i);
        RvRecipe *r = &rv.decks[i];
        memset(r, 0, sizeof(*r));
        if (s->used) {
            r->index = i;
            rv_build_list(&s->recipe, r);
        }
    }
    rvres_init();
    if (mode == 0) {
        YgSys_SndUnLoadPackAll();
        YgSys_SndLoadPack(330);
    }
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    if (rv.mode == 1)
        rv.state = 1;
    else
        YgSysDLFile_LoadInit(rv.heap);
}

/* 0x0880A520: export; -1 while running, -2 on cancel, else the selection */
int recipe_viewer_update(void)
{
    if (rv.busy)
        return -1;
    if (rv.info) {
        rv_info_update();
        return -1;
    }
    rv_counter_step();
    if (rv.osk) {
        if (rv_name_update()) {
            YgFade_FadeOut(1, 0xFF000000, 16);
            rv.state = 6;
            if (rv.mode == 0)
                YgSys_SndStopBGMAll_FadeOut(600);
        }
        return -1;
    }
    switch (rv.state) {
    case 0:
        rv_load_lists();
        if (!rv.loaded)
            rv.loaded = rvres_poll();
        break;
    case 1:
        if (!rv.loaded && !rvres_poll())
            break;
        rv_set_title_anim();
        rv_set_tab_anim();
        rv_select();
        rv.state = 2;
        YgFade_FadeIn(1, 0xFF000000, 16);
        YgSys_SndPlayBGM(6);
        break;
    case 2:
        if (YgFade_IsFadeFinish())
            rv.state = 3;
        break;
    case 3:
        rv_input_list();
        break;
    case 4:
        rv_input_recipe();
        break;
    case 5:
        rv_input_menu();
        break;
    case 6:
        if (YgFade_IsFadeFinish())
            rv.state = 7;
        break;
    case 7:
        if (recipe_viewer_release()) {
            if (!rv.cancelled) {
                unsigned int t = rv.tab;
                RvPos *p = &((RecipeViewer *)(char *)&rv)->pos[t];
                int v = p->top + p->cursor;

                if (t == 1)
                    v = rv.recipes[v].index;
                switch (rv.mode) {
                case 1:
                    return v;
                case 2:
                    return (unsigned short)v | t << 16;
                }
            }
            return -2;
        }
        break;
    }
    return -1;
}

int recipe_viewer_release(void)
{
    switch (rv.step) {
    case 0:
        switch (rv.mode) {
        default:
            YgSys_CardDetail_Term();
            YgSysCIP_DestroyHandle(rv.cip);
            rv.step++;
            break;
        case 2:
        case 1:
            rv.step = 2;
            break;
        }
        break;
    case 1:
        if (YgSysCIP_IsDestroyed(rv.cip))
            rv.step++;
        break;
    case 2:
        switch (rv.mode) {
        case 2:
        case 1:
            break;
        default:
            rvres_free();
            break;
        }
        if (rv.ext) {
            EhHeap_Free(rv.heap, rv.ext);
            rv.ext = 0;
        }
        if (rv.fpl > 0) {
            sceKernelFreeFpl(rv.fpl, rv.fpl_mem);
            sceKernelDeleteFpl(rv.fpl);
        }
        EhPad_SetRepCountDefault();
        return 1;
    }
    return 0;
}
