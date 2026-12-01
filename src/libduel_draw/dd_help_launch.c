// @range 0x08864B80-0x08865060
// @rodata 0x0887288C-0x088728A4
/* Help screen launched from the duel: checks it is allowed, fades out the duel, runs the help
   scene (duel or deck help by the current phase) on its own draw layer and fades back. */
#include "dd_duelui.h"

extern int hl_prev_mode;               /* 0x08C5B968 draw mode before the help */
extern int hl_state;                   /* 0x08C5B96C 0 fade out, 1 help, 2 fade back */
extern int hl_category;                /* 0x08C5B970 */

int dd_mode_get(void);
void dd_mode_push(int mode);
void dd_mode_set_flag(int mode);
void *dd_mode_draw_one(void *dl, int mode);
void dd_mode_pop(void);
void *dd_heap_get(void);
void *dd_gim_get(int id);
void *dd_bin_get(int id);
int dd_view_x14_get(void);
int dd_is_tag_duel(void);
int dd_cutin_looping(void);
void dd_scene_flags(int id, int on);
int dv_phase(void);
int dv_08835924(void);
void blkVSync(void);

int YgSys_IsNetActive(void);
int YgSys_xDuel_IsBusy(int i);
int YgSys_GetLang(void);
int YgFade_IsFadeFinish(void);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_Draw(void **list);
int EhPckt_GetCurType(void);
int EhPckt_Close(void *list);
void *EhPckt_Open(int layer, unsigned int *size);
void hscene_init(int category, void *heap, void *frame_gim, void *texts, void *pack);
int hscene_update(void);
void *hscene_draw(void *dl);
int hscene_term(void);

int hl_allowed(void);
void hl_close(void);

int hl_open(void)
{
#if VERSION == VERSION_JP
    switch (dd_mode_get()) {
    case 6:
    case 8:
    case 5:
        return 0;
    }
    if (YgSys_IsNetActive() != 0)
        return 0;
    if (dd_is_tag_duel() != 0)
        return 0;
    if (dd_cutin_looping() != 0)
        return 0;
#else
    if (hl_allowed() == 0)
        return 0;
#endif
    hl_prev_mode = dd_mode_get();
    dd_mode_push(8);
    dd_mode_set_flag(0);
    return 1;
}

void hl_start(void)
{
    int cat = 0;

    switch (dv_phase()) {
    case 0:
        cat = 4;
        break;
    case 1:
        cat = 5;
        break;
    case 2:
    case 4:
        cat = 6;
        break;
    case 3:
        cat = 7;
        break;
    case 5:
        cat = 8;
        break;
    }
    if (dv_08835924() == 5 || dv_08835924() == 4 || (hl_prev_mode == 4 && dd_view_x14_get() == 2))
        cat = 9;
    hl_category = cat;
    hl_state = 0;
    YgFade_FadeOut(1, 0xFF000000, 16);
}

void hl_term(void)
{
    while (!hscene_term())
        blkVSync();
}

void *hl_draw(void *dl)
{
    int layer;

    switch (hl_state) {
    case 0:
    case 2:
        dl = dd_mode_draw_one(dl, hl_prev_mode);
        layer = EhPckt_GetCurType();
        EhPckt_Close(dl);
        dl = EhPckt_Open(9, 0);
        dl = EhPckt_GuDisable(dl, 1);
        YgFade_Draw(&dl);
        dl = EhPckt_GuEnable(dl, 1);
        EhPckt_Close(dl);
        dl = EhPckt_Open(layer, 0);
        break;
    case 1:
        dl = EhPckt_GuDisable(dl, 1);
        dl = hscene_draw(dl);
        dl = EhPckt_GuEnable(dl, 1);
        YgFont_SetRubyCharFlg(0);
        break;
    }
    return dl;
}

void hl_update(void)
{
    void *heap;
    void *gim;
    void *texts;
    int done;

#if VERSION >= VERSION_US
    dd_mode_set_flag(0);
#endif
    switch (hl_state) {
    case 0:
        if (YgFade_IsFadeFinish()) {
            hl_state = 1;
            dd_scene_flags(0x87, 0);
            heap = dd_heap_get();
            gim = dd_gim_get(0x40020);
            texts = dd_bin_get(YgSys_GetLang() + 0x80017);
            hscene_init(hl_category, heap, gim, texts, dd_bin_get(YgSys_GetLang() + 0x8001E));
        }
        break;
    case 2:
        if (YgFade_IsFadeFinish())
            dd_mode_pop();
        break;
    case 1:
        done = hscene_update();
        YgFont_SetRubyCharFlg(0);
        if (done)
            hl_close();
        break;
    }
}

int hl_running(void)
{
    return hl_state == 1;
}

void hl_close_alias(void)
{
    hl_close();
}

#if VERSION >= VERSION_US
/* the help is available outside link duels, tag-duel partner turns and some modes */
int hl_allowed(void)
{
    int m;

    if (YgSys_GetDuelSettingPtr()->pad10e[0x118 - 0x10E] == 5)
        return 0;
    m = dd_mode_get();
    switch (m) {
    case 6:
    case 8:
    case 5:
        return 0;
    }
    if (YgSys_IsNetActive() != 0)
        return 0;
    if (dd_is_tag_duel() != 0)
        return 0;
    if (dd_cutin_looping() != 0)
        return 0;
    return !YgSys_xDuel_IsBusy(2);
}
#endif

void hl_close(void)
{
    hl_state = 2;
    dd_scene_flags(0x87, 1);
    YgFade_FadeIn(1, 0xFF000000, 16);
}
