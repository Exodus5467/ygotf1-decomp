// @range 0x088157E0-0x08815ED4
/* Entry points of the deck swap screen called by libduel_mgr between the duels of a match (init
   with the game state and the partners, per-frame update until the screen is done, unload) and the
   popups (incomplete deck, leaving, search result, time out). */
#include "libdeck_swap.h"
#include "menu.h"

extern MenuWidget ds_popup;            /* 0x0881B170 */
extern unsigned short ds_popup_text[0x400]; /* 0x0881A970 */
extern short ds_popup_timer;           /* 0x0881A96C frames the time-out popup was shown */

int sceKernelChangeCurrentThreadAttr(unsigned int clear, unsigned int set);
int YgSys_GetLang(void);
int YgSys_IsNetActive(void);
void *dd_heap_get(void);
void *dd_cards_cip_h(void);
int YgSelWnd_Cont(MenuWidget *w);
void YgSelWnd_Init(MenuWidget *w);
void YgSelWnd_Term(MenuWidget *w);
void menu_draw(void **dl, MenuWidget *w);
unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
void ds_res_init(void);
int ds_load_step(void);
void ds_res_free(void);
void ds_lists_free(void);
void ds_lists_commit(int timeout);
void ds_update_anim(void);
void ds_update_input(void);
int ds_unload(void);

int _start(void)
{
    return 0;
}

/* export: the deck to swap cards in (main, extra, side) and the partners whose cards it holds */
void libdeck_swap_088157E8(RecipeData *deck, int n_partners, unsigned short *partners)
{
    memset(&ds, 0, sizeof(ds));
    memset(&dsv, 0, sizeof(dsv));
    ds.heap = dd_heap_get();
    ds.cip = dd_cards_cip_h();
    ds.deck = deck;
    ds.n_partners = n_partners;
    ds.partners = partners;
    sceKernelChangeCurrentThreadAttr(0, 0x4000);
    ds_res_init();
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    ds.state = 0;
}

/* export: once per frame; 1 when the screen is done */
int libdeck_swap_088158E0(void)
{
    switch (ds.state) {
    case 0:
        if (ds_load_step() != 0) {
            YgSys_SetLoading(0);
            YgFade_FadeIn(1, 0xFF000000, 16);
            ds.state = 1;
            if (YgSys_IsNetActive())
                ds.time_limit = 5400;
            switch (((unsigned char *)YgSys_GetDuelSettingPtr())[0x11C]) {   /* duel kind */
            case 4:
            case 5:
                YgSys_SndPlayBGM(13);
                break;
            default:
                YgSys_SndPlayBGM(12);
                break;
            }
        }
        return 0;
    case 9:
        if (YgFade_IsFadeFinish())
            ds.state = 10;
        break;
    case 10:
        YgSys_SetLoading(1);
        return ds_unload() != 0;
    }
    ds_update_anim();
    ds_update_input();
    return 0;
}

int ds_unload(void)
{
    ds_res_free();
    ds_lists_free();
    return 1;
}

/* 2 deck incomplete, 3 leave (keep the deck), 4 search result (arg = count), 5 time out */
void ds_popup_open(unsigned short id, unsigned short arg)
{
    MenuWidget *m = &ds_popup;
    MenuItemDef *d = &ds_popup.def;
    unsigned char buttons = 1;

    if (dsv.popup != 0)
        YgSelWnd_Term(&ds_popup);
    memset(m, 0, sizeof(MenuWidget));
    memset(ds_popup_text, 0, sizeof(ds_popup_text));
    d->visible = 1;
    d->auto_size = 1;
    d->font_flag4 = 1;
    d->max_w = 0xF0;
    d->color = -1;
    d->pad_l = 10;
    d->pad_r = 10;
    d->pad_t = 8;
    d->font_size = 12;
    d->text_color = 0xFF000000;
    d->style = 0;
    d->pad_b = 0;
    d->open_anim = 2;
    d->close_anim = 2;
    switch (id) {
    case 2:
        YgSys_wcscpy(ds_popup_text, YgSys_GetStrFromResource(res_get(0x8033), 0x8D));
        m->initial = 4;
        buttons = 2;
        m->cancel_resets = 1;
        break;
    case 3:
        YgSys_wcscpy(ds_popup_text, YgSys_GetStrFromResource(res_get(0x8033), 0x8E));
        m->cancel_blocked = 1;
        break;
    case 4:
        if (arg <= 0)
            YgSys_wcscpy(ds_popup_text, YgSys_GetStrFromResource(res_get(0x8033), 0x89));
        else
            YgSys_swprintf(ds_popup_text, YgSys_GetStrFromResource(res_get(0x8033), 0x81), arg);
        m->initial = 1;
        m->cancel_resets = 1;
        break;
    case 5:
        YgSys_wcscpy(ds_popup_text, YgSys_GetStrFromResource(res_get(0x8033), 0x9E));
        ds_popup_timer = 0;
        buttons = 0;
        d->pad_b = 8;
        break;
    }
    d->text = ds_popup_text;
    m->heap = ds.heap;
    m->no_cancel = 1;
    m->buttons = buttons;
    YgSelWnd_Init(m);
    d->x = (480 - d->w) / 2;
    d->y = (272 - d->h) / 2;
    dsv.popup = id;
}

/* the popup's input; the time-out popup closes the screen by itself after 46 frames */
void ds_popup_update(void)
{
    int r = YgSelWnd_Cont(&ds_popup);

    if (dsv.popup == 5 && ds.state < 9 && ds_popup_timer++ > 45) {
        ds_lists_commit(0);
        YgFade_FadeOut(1, 0xFF000000, 16);
        ds.state = 9;
        YgSelWnd_Term(&ds_popup);
        dsv.popup = 0;
    }
    if (r != -1) {
        YgSelWnd_Term(&ds_popup);
        switch (dsv.popup) {
        case 2:
            if (r == 1) {
                ds_lists_commit(1);
                YgFade_FadeOut(1, 0xFF000000, 16);
                ds.state = 9;
            }
            break;
        }
        dsv.popup = 0;
    }
}

void *ds_popup_draw(void *list)
{
    menu_draw(&list, &ds_popup);
    return list;
}
