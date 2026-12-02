// @range 0x0880C728-0x0880D6C0
// @rodata 0x08822574-0x088225B0
// @data 0x08822BF4-0x08822C24
/* Scene steps: the rewards checked when the editor is entered from the story (first deck, owned
   cards...), the deck name input, the per-frame update that runs the sub-screens (card info, help,
   recipe viewer, deck tutorial, each faded in and out) and the cursor's info text, and the
   callback that keeps the id of a sub-screen module loaded asynchronously. */
#include "libdeck.h"
#if VERSION >= VERSION_EU
#include "ocg_eu.h"
#endif

unsigned char YgSys_GetTutorialStatus(int i);
void YgSys_SetTutorialStatus(int i, unsigned char v);
int YgSys_IsTutolial(void);
int YgSys_HowManyTheCardInTrunk(unsigned short id);
void YgSys_PerfectDetail_Init(int id, void *gim, void *bg);
int YgSys_PerfectDetail_Main(void);
void YgSys_PerfectDetail_SetViewOCGPackList(void *gim, void *names, void *list);
int YgSys_PerfectDetail_SetPictChange(void);
int YgFade_IsFadeFinish(void);
int EhFile_NbReadModule(int dir, const char *name, int (*cb)(void *, int), void *arg);
int sceKernelStartModule(int modid, unsigned int argsize, void *argp, int *status, void *option);
void YgSysCIP_DestroyHandle(Cip *c);
int YgSysCIP_IsDestroyed(Cip *c);
void recipe_viewer_init(int op, void *cfg);
int recipe_viewer_update(void);
void dt_init(int lesson, void *cfg);
int dt_update(void);

void dk_popup_open(int msg, int arg);
void dk_bg_anim_update(void);
void dk_action_reopen(DkEnt *e);
int dk_osk_open(void *a, void *b, int max, void *c);
int dk_osk_update(int mode);
void dk_help_init(int page, void *heap, void *gim, void *strtbl, void *labels);
void dk_help_open(int page, void *heap, void *gim, void *strtbl, void *labels);
int dk_help_update(void);
int dk_help_close(void);
#ifdef __MWERKS__
void dk_deck_save(void);
#else
void dk_deck_save(int slot); /* only its address is taken (cfg.save) */
#endif
#ifdef __MWERKS__
void dk_deck_load(void);
#else
void dk_deck_load(RecipeData *d, unsigned short *name); /* only its address is taken (cfg.load) */
#endif
void *dk_pack_get(void);
int dk_res_load(void);
void dk_cardlist_setup(void);

extern int dk_tut_module;              /* 0x095D26FC libdeck_tutorial module id */
extern void *dk_cip_mem;               /* 0x095D2700 card image reader memory (released while the tutorial runs) */

typedef struct DkRecipeCfg {           /* recipe_viewer_init */
    void *heap;
    Cip *cip;
    void *pack;
#ifdef __MWERKS__
    void (*save)(void);
    void (*load)(void);
#else
    void (*save)(int slot);                              /* RvParams.on_delete */
    void (*load)(RecipeData *d, unsigned short *name);  /* RvParams.on_select */
#endif
} DkRecipeCfg;

typedef struct DkTutorialCfg {         /* dt_init */
    void *heap;
    void *pack;
} DkTutorialCfg;

int dk_module_loaded(int *slot, int id);
void dk_info_run(void);
void dk_help_run(void);
void dk_recipe_run(void);
void dk_tutorial_run(void);

/* entered from the story: grants the deck-building rewards still pending (message 7 shown in
   mode 1): 0 first visit, 1 an owned card of attribute icon 3, 2 the one granted elsewhere,
   3 / 4 at least 150 / 300 cards owned */
void dk_check_rewards(void)
{
    int id;

    if (dk_scene_arg != 1)
        return;
    if (YgSys_GetTutorialStatus(0) != 2) {
        YgSys_SetTutorialStatus(0, 2);
        dk_flags.lo = 0;
        if (YgSys_IsTutolial()) {
            dk_popup_open(7, dk_flags.lo);
            YgSys_SndPlaySE(0x621A);
            return;
        }
    }
    if (YgSys_GetTutorialStatus(1) != 2) {
        for (id = 4007; id < 6958; id++) {
            if (CARD_GetCardExistFlag(id) && YgSys_HowManyTheCardInTrunk(id) > 0 && CARD_IsThisFusionMonster(id)) {
                YgSys_SetTutorialStatus(1, 2);
                dk_flags.lo = 1;
                if (YgSys_IsTutolial()) {
                    dk_popup_open(7, dk_flags.lo);
                    YgSys_SndPlaySE(0x621A);
                    return;
                }
                break;
            }
        }
    }
    if (YgSys_GetTutorialStatus(2) != 2 && YgSys_GetTutorialStatus(2) == 1) {
        YgSys_SetTutorialStatus(2, 2);
        dk_flags.lo = 2;
        if (YgSys_IsTutolial()) {
            dk_popup_open(7, dk_flags.lo);
            YgSys_SndPlaySE(0x621A);
            return;
        }
    }
    if (YgSys_GetTutorialStatus(3) != 2) {
        int n = 0;
        int i;

        for (i = 4007; i < 6958; i++) {
            if (CARD_GetCardExistFlag(i))
                n += YgSys_HowManyTheCardInTrunk(i);
        }
        if (n >= 150) {
            YgSys_SetTutorialStatus(3, 2);
            dk_flags.lo = 3;
            if (YgSys_IsTutolial()) {
                dk_popup_open(7, dk_flags.lo);
                YgSys_SndPlaySE(0x621A);
                return;
            }
        }
    }
    if (YgSys_GetTutorialStatus(4) != 2) {
        int i;
        int n = 0;

        for (i = 4007; i < 6958; i++) {
            if (CARD_GetCardExistFlag(i))
                n += YgSys_HowManyTheCardInTrunk(i);
        }
        if (n >= 300) {
            YgSys_SetTutorialStatus(4, 2);
            dk_flags.lo = 4;
            if (YgSys_IsTutolial()) {
                dk_popup_open(7, dk_flags.lo);
                YgSys_SndPlaySE(0x621A);
            }
        }
    }
}

/* deck name input on the system keyboard */
void dk_name_input_open(void *a, void *b, void *c)
{
    if (dk_osk_open(a, b, DK_OSK_MAX, c) == 0)
        dkv.busy = 1;
}

void dk_name_input_update(void)
{
    if (dk_osk_update(4))
        dkv.busy = 0;
}

/* per frame: the sub-screen being shown, else the cursor timer ("new" mark cleared after 16
   frames) and the info text when the card changes */
void dk_update(void)
{
    DkEnt *e;

    if (dk_flags.b7) {
        dk_tutorial_run();
    } else if (dk_flags.info) {
        dk_info_run();
    } else if (dk_help_page) {
        dk_help_run();
    } else if (dk_flags.deck_op) {
        dk_recipe_run();
    } else {
        if (++dkv.cursor.timer >= 0x10) {
            if (dkv.cursor.ent != 0)
                dkv.cursor.ent->marked = 1;
            if (dkv.cursor.timer > 0x8000)
                dkv.cursor.timer = 0x100;
        }
        if (!dkv.lock && (e = dk_cur_entry(dkv.side)) != 0 && e->id != dkv.cursor.id)
            dk_info_update();
    }
}

/* the card info screen: fade out, open, run until closed, fade back */
void dk_info_run(void)
{
    DkEnt *e;

    switch (dk_substep) {
    case 0:
        YgFade_FadeOut(1, 0xFF000000, 16);
        dk_substep++;
    case 1:
        if (YgFade_IsFadeFinish() == 0)
            return;
        e = dk_cur_entry(dkv.side);
        YgSys_PerfectDetail_Init(e->id, dk_res_get(0x800C), dk_res_get(0x8012));
#if VERSION >= VERSION_EU
        if (YgSys_GetSaleZone() == 6)
            OCG_SET_ALL_ZONES(dk_res_get, dk_res_get(0x8015), 0x8038)
        else
#endif
        YgSys_PerfectDetail_SetViewOCGPackList(dk_res_get(0x8015), dk_res_get(0x8036), dk_res_get(0x8037));
        YgSys_PerfectDetail_SetPictChange();
        dkv.info = 1;
        dk_substep++;
        return;
    case 2:
        if (YgSys_PerfectDetail_Main() == 0)
            return;
        dkv.info = 0;
        YgFade_FadeIn(1, 0xFF000000, 16);
        dk_substep++;
    case 3:
        if (YgFade_IsFadeFinish()) {
            dk_substep = 0;
            dk_flags.info = 0;
        }
        return;
    default:
        return;
    }
}

/* the help viewer (page 0xFF: the contents) */
void dk_help_run(void)
{
    switch (dk_substep) {
    case 0:
        YgSys_SndPlaySE(0x6217);
        YgFade_FadeOut(1, 0xFF000000, 16);
        dk_substep++;
    case 1:
        if (YgFade_IsFadeFinish() == 0)
            return;
        if (dk_help_page == 0xFF)
            dk_help_init(13, dk_heap, dk_res_get(0x8014), dk_res_get(0x8034), dk_res_get(0x8035));
        else
            dk_help_open(dk_help_page, dk_heap, dk_res_get(0x8014), dk_res_get(0x8034), dk_res_get(0x8035));
        dkv.help = 1;
        dk_substep++;
        return;
    case 2:
        if (dk_help_update() == 0)
            return;
        dk_substep++;
    case 3:
        if (dk_help_close() == 0)
            return;
        dkv.help = 0;
        YgFade_FadeIn(1, 0xFF000000, 16);
        dk_substep++;
    case 4:
        if (YgFade_IsFadeFinish()) {
            dk_substep = 0;
            dk_help_page = 0;
        }
        return;
    default:
        return;
    }
}

/* librecipe_viewer (deck recipes: save / load the deck), loaded on first use */
void dk_recipe_run(void)
{
    int one;
    DkRecipeCfg cfg;
    int r;

    switch (dk_substep) {
    case 0:
        YgFade_FadeOut(1, 0xFF000000, 16);
        dk_substep++;
    case 1:
        if (YgFade_IsFadeFinish())
            dk_substep++;
        break;
    case 2:
        if (dk_module == 0) {
            YgSys_SetLoading(1);
            dkv.loading = 1;
            if (EhFile_NbReadModule(2, "librecipe_viewer.prx", (int (*)(void *, int))dk_module_loaded, &dk_module) == 0)
                break;
            dk_substep++;
            break;
        }
        dk_substep++;   /* already loaded: skip starting it */
        (*(volatile unsigned short *)&dk_substep)++;
        break;
    case 3:
        if (dk_module == 0)
            break;
        one = 1;
        sceKernelStartModule(dk_module, 4, &one, 0, 0);
        dk_substep++;
        break;
    case 4:
        cfg.heap = dk_heap;
        cfg.cip = dk_cip;
        cfg.pack = dk_pack_get();
        cfg.save = dk_deck_save;
        cfg.load = dk_deck_load;
        recipe_viewer_init(dk_flags.deck_op, &cfg);
        dkv.recipe = 1;
        YgSys_SetLoading(0);
        dkv.loading = 0;
        dk_substep++;
        break;
    case 5:
        r = recipe_viewer_update();
        if (r == -1)
            break;
        if (r >= 0) {
            if (dk_flags.deck_op != 1 && dk_flags.deck_op == 2)
                dk_action_reopen(dk_cur_entry(dkv.side));
        }
        YgFade_FadeIn(1, 0xFF000000, 16);
        dkv.recipe = 0;
        dk_substep++;
    case 6:
        if (YgFade_IsFadeFinish()) {
            dk_substep = 0;
            dk_flags.deck_op = 0;
        }
        break;
    }
}

/* libdeck_tutorial (lesson dk_flags.lo): the card images are released while it runs and loaded
   again afterwards */
void dk_tutorial_run(void)
{
    int one;
    DkTutorialCfg cfg;

    switch (dk_substep) {
    case 0:
        YgFade_FadeOut(1, 0xFF000000, 16);
        dk_substep++;
        break;
    case 1:
        if (YgFade_IsFadeFinish())
            dk_substep++;
        break;
    case 2:
        if (dk_cip != 0)
            YgSysCIP_DestroyHandle(dk_cip);
        if (dk_tut_module == 0) {
            YgSys_SetLoading(1);
            dkv.loading = 1;
            if (EhFile_NbReadModule(2, "libdeck_tutorial.prx", (int (*)(void *, int))dk_module_loaded, &dk_tut_module) == 0)
                break;
        }
        dk_substep++;
        break;
    case 3:
        if (dk_tut_module == 0)
            break;
        one = 1;
        sceKernelStartModule(dk_tut_module, 4, &one, 0, 0);
        dk_substep++;
        break;
    case 4:
        if (YgSysCIP_IsDestroyed(dk_cip) == 0)
            break;
        dk_cip = 0;
        if (dk_cip_mem != 0) {
            EhHeap_Free(dk_heap, dk_cip_mem);
            dk_cip_mem = 0;
        }
        cfg.heap = dk_heap;
        cfg.pack = dk_pack_get();
        dt_init(dk_flags.lo, &cfg);
        dkv.tutorial = 1;
        dkv.loading = 0;
        dk_substep++;
        break;
    case 5:
        if (dt_update() == 0)
            break;
        dkv.tutorial = 0;
        dkv.loading = 1;
        sceKernelStopModule(dk_tut_module, 0, 0, 0, 0);
        sceKernelUnloadModule(dk_tut_module);
        dk_tut_module = 0;
        dk_substep++;
    case 6:
        if (dk_res_load() == 0)
            break;
        dk_cardlist_setup();
        dk_bg_anim_update();
        dkv.loading = 0;
        YgFade_FadeIn(1, 0xFF000000, 16);
        dk_substep++;
    case 7:
        if (YgFade_IsFadeFinish()) {
            dk_substep = 0;
            dk_flags.b7 = 0;
            dk_check_rewards();
        }
        break;
    }
}

/* EhFile_NbReadModule callback: keeps the module id */
int dk_module_loaded(int *slot, int id)
{
    int loaded = id > 0;

    if (loaded)
        *slot = id;
    return loaded;
}
