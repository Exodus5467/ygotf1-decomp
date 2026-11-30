// @range 0x0880B874-0x0880BD30
/* Scene 4 (deck editor): module entry, the scene thread (init, per-frame loop until the editor asks
   to leave, fade out, save the deck), its exit and draw callbacks, and the setup of the lists, fonts
   and menu after the resources are loaded. */
#include "libdeck.h"
#include "menu.h"

int sceKernelChangeCurrentThreadAttr(unsigned int clear, unsigned int set);
void YgSys_ModeShift_GetLatestInfo(SceneTrans *out);
void YgSys_ModeShift_Return(unsigned short from, unsigned short arg);
int EhSys_ChangeMode(int id, int (*update)(void), int (*exit)(void));
void blkVSync(void);
int YgSys_SndGetPlayingInfo(int id);
void YgSys_SndUnLoadPackAll(void);
void YgSys_SndLoadPack(int x);
void YgSys_SndStopBGMAll_FadeOut(int arg);
int YgFade_IsFadeFinish(void);
void YgSys_CardDetail_Term(void);
void EhHeap_Destroy(void *h);
void recipe_viewer_draw(void);
void dt_draw(void);
void YgSys_GetWordList(void *dst);
int YgSys_GetDeckMenuType(void);
void YgFont_SetLinePitch(int v);
void YgSys_GetDeckName(void *dst);

/* other parts of this module */
void dk_lists_init(void);
void dk_lists_free(void);
void dk_deck_store(void);
int dk_input(void *pad);
void dk_set_mode(unsigned short mode);
void dk_cardlist_setup(void);
void dk_check_rewards(void);
void dk_update(void);
void dk_res_init(void);
int dk_res_load(void);
void dk_res_free_alias(void);
void dk_draw_scene(void);
void *dk_help_draw(void *list);

extern unsigned char dk_scene_data[];  /* 0x0882427C */
extern unsigned char dk_heap_mem[];    /* 0x08824290, 0xDAE000 bytes */

void dk_main(void);
void dk_exit(void);
void dk_draw_exit(void);

int _start(void)
{
    EhScript_RegisterScript((int (*)(void))dk_main, (int (*)(void))dk_exit, dk_scene_data);
    return 0;
}

void dk_init(void)
{
    SceneTrans t;

    memset(dk_lists, 0, DK_BLK_SIZE);
    memset(&dkv, 0, sizeof(dkv));
    YgSys_ModeShift_GetLatestInfo(&t);
    dk_scene_arg = t.arg;
    dk_heap = EhHeap_Create(dk_heap_mem, 0xDAE000);
    sceKernelChangeCurrentThreadAttr(0, 0x4000);
    if (!(YgSys_SndGetPlayingInfo(6) & 1)) {
        YgSys_SndUnLoadPackAll();
        YgSys_SndLoadPack(330);
    }
    dk_res_init();
    while (!dk_res_load())
        blkVSync();
    dk_setup();
}

void dk_main(void)
{
    dk_init();
    YgSys_SetLoading(0);
    EhSys_ChangeMode(4, (int (*)(void))dk_draw, (int (*)(void))dk_draw_exit);
    YgFade_FadeIn(1, 0xFF000000, 16);
    YgSys_SndPlayBGM(6);
    do {
        blkVSync();
        dk_update();
    } while (!dk_input(EhPad_Get()));
    YgFade_FadeOut(1, 0xFF000000, 16);
    if (dk_scene_arg != 2)
        YgSys_SndStopBGMAll_FadeOut(600);
    while (!YgFade_IsFadeFinish())
        blkVSync();
    EhSys_ChangeMode(0, 0, 0);
    YgSys_SetLoading(1);
    blkVSync();
    dk_deck_store();
    blkVSync();
    YgSys_ModeShift_Return(4, dk_scene_arg);
}

void dk_exit(void)
{
    dk_lists_free();
    ygBasicWindow_Term(&dk_menu);
    YgSys_CardDetail_Term();
    if (dk_cip != 0) {
        YgSysCIP_DestroyHandle(dk_cip);
        while (!YgSysCIP_IsDestroyed(dk_cip))
            blkVSync();
        dk_cip = 0;
    }
    if (dk_module > 0) {
        sceKernelStopModule(dk_module, 0, 0, 0, 0);
        sceKernelUnloadModule(dk_module);
        dk_module = 0;
    }
    EhHeap_Destroy(dk_heap);
}

void dk_draw(void)
{
    if (dkv.info) {
        YgSys_PerfectDetail_Draw();
    } else if (dkv.help) {
        EhPckt_Close(dk_help_draw(EhPckt_Open(4, 0)));
    } else if (dkv.recipe) {
        recipe_viewer_draw();
    } else if (dkv.tutorial) {
        dt_draw();
    } else {
        dk_draw_scene();
    }
}

void dk_draw_exit(void)
{
    dk_res_free_alias();
}

void dk_setup(void)
{
    dk_lists_init();
    YgSys_GetWordList(dk_profile);
    dkv.side = 1;
    dkv.pane[0].list = &dk_lists[0];
    dkv.pane[1].list = &dk_lists[3];
    dk_set_mode(YgSys_GetDeckMenuType());
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    YgFont_SetLinePitch(0);
    ygBasicWindow_Init(&dk_menu, dk_heap);
    dk_cardlist_setup();
    YgSys_GetDeckName(dk_deck_name);
    dk_check_rewards();
}
