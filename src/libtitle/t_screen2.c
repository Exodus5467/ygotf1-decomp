// @range 0x0880B7D0-0x0880C0F0
// @rodata 0x0882AD1C-0x0882AD68
/* Title screen, second part: the new game prompt, continuing (save load), and the options screen
   (state 13: a tabbed panel of settings). */
#include "libtitle.h"
void title_newgame_win_init(void);

void YgSys_SndStop_FadeOut(int x, int ms);

void title_start_menu_init(void);
void title_start_menu_update(void);
void title_newgame_update(void);
void title_continue_update(void);
void title_load_save_update(void);
void title_apply_volumes(void);
void topt_panel_init(void);
void *topt_tab_label(void *list, int i0, int x, int y, int w);
void *topt_item_label(void *list, int i0, int x, int y);
int tpanel_update(TPanel *p);
void *tpanel_draw(void *list, TPanel *p);
void *title_start_label(void *list, int i, int x, int y, int w);
void *title_newgame_text(void *list, int x, int y);

/* sub 6: "start a new game?" */
void title_newgame_update(void)
{
    Title *const t = &title;
    MenuWidget *const w = &title.win[0];

    switch (title.step) {
    case 0:
        title_goto_fade(0, 0xFFF, 0xFFF);
        t->next_step = 2;
        t->step = 1;
        break;
    case 1:
        break;
    case 2:
        title_newgame_win_init();
        t->step = 3;
    case 3:
        switch (YgSelWnd_Cont(w)) {
        case -1:
            break;
        case -2:
            title_goto_fade(1, 5, 0);
            t->step = 4;
            break;
        case -3:
            break;
        case 0:
            title_goto_fade(1, 8, 0);
            t->step = 4;
            break;
        }
        break;
    case 4:
        break;
    case 5:
        break;
    }
}

void *title_newgame_text(void *list, int x, int y)
{
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    return title_msg_text(list, x, y, 256, 0, 16);
}

/* sub 7: read the save, then the options screen */
void title_continue_update(void)
{
    Title *const t = &title;

    switch (title.step) {
    case 0:
        if (YgSys_Ms_UtilityInit(1, t->heap))
            t->step++;
        break;
    case 1:
        switch (YgSys_Ms_UtilityAct()) {
        case 0:
        case 1:
            break;
        case 2:
            t->step++;
            break;
        case 3:
            t->step++;
            break;
        }
        break;
    case 2:
        t->step++;
        break;
    case 3:
        t->state = 8;
        t->sub = 0;
        t->step = 0;
        title_set_state(8, 0);
        break;
    case 4:
        break;
    }
}

/* sub 5: load the save and go to the main menu */
void title_load_save_update(void)
{
    Title *const t = &title;

#if VERSION >= VERSION_EU
    /* EU: the title pack is reloaded when the save holds another language */
    switch (title.step) {
    case 0:
    case 1:
    case 2:
        t->lang = YgSys_GetLang();
        if (YgSys_Ms_UtilityInit(4, t->heap) == 0)
            break;
        t->step = 3;
        break;
    case 3:
        switch (YgSys_Ms_UtilityAct()) {
        case 0:
        case 1:
            break;
        case 2:
            title_apply_volumes();
            t->step = 4;
            break;
        case 3:
            t->step = 7;
            break;
        }
        break;
    case 4:
        t->cfg_lang = YgSys_GetLang();
        if (t->lang != t->cfg_lang) {
            title_lang_load(1);
            YgSys_SetLoading(1);
            t->step = 5;
        } else {
            DuelCard_Init();
            YgSys_SetLoading(1);
            t->step = 6;
        }
        break;
    case 5:
        if (t->sub == 6) {
            DuelCard_Init();
            t->step = 6;
        }
        break;
    case 6:
        if (DuelCard_IsReady()) {
            YgSys_SetLoading(0);
            title_set_state(9, 0);
        }
        break;
    case 7:
        title_set_state(5, 0);
        break;
    case 8:
        break;
    }
#else
    switch (title.step) {
    case 0:
    case 1:
    case 2:
#if VERSION == VERSION_JP
        if (YgSys_Ms_UtilityInit(3, t->heap))
            t->step = 3;
        /* JP falls through */
#else
        if (YgSys_Ms_UtilityInit(4, t->heap) == 0)
            break;
        t->step = 3;
        break;
#endif
    case 3:
        switch (YgSys_Ms_UtilityAct()) {
        case 0:
        case 1:
            break;
        case 2:
            title_apply_volumes();
#if VERSION >= VERSION_US
            YgSys_SetLoading(1);
#endif
            DuelCard_Init();
            t->step = 4;
            break;
        case 3:
            t->step = 5;
            break;
        }
        break;
    case 4:
        if (DuelCard_IsReady()) {
#if VERSION >= VERSION_US
            YgSys_SetLoading(0);
#endif
            title_set_state(9, 0);
        }
        break;
    case 5:
        title_set_state(5, 0);
        break;
    case 6:
        break;
    }
#endif
    t->prev_sub = t->sub;
}

void title_apply_volumes(void)
{
    YgSys_SndSetVolume(2, YgSys_SndGetVolume(2));
    YgSys_SndSetVolume(0, YgSys_SndGetVolume(0));
    YgSys_SndSetVolume(1, YgSys_SndGetVolume(1));
}

/* state 13: options */
void topt_enter(short state, short sub)
{
    title.state = state;
    title.sub = sub;
    title.step = 0;
    title.frame = 0;
    title.color0 = 0xFFFFFFFF;
    title.color1 = 0xFFFFFFFF;
    topt_panel_init();
    title_ehf_load(5, 2, 0, 480);
    title_ehf_load(6, 2, 0, 480);
    title_ehf_load(13, 2, 0, 16);
}

void topt_update(void)
{
    Title *const t = &title;
    TPanel *const p = &title.panel;
    int r;

    switch (title.sub) {
    case 0:
        title_goto_fade(0, 0xFFF, 2);
        t->sub = 1;
        break;
    case 1:
        break;
    case 2:
        if (title_ehf_frame(13) != 16)
            goto done;
        title_ehf_anim(13, 2, 17, 96);
        t->sub = 3;
        break;
    case 3:
        r = tpanel_update(p);
        switch (r) {
        case -1:
            break;
        case -2:
            title_goto_fade(1, 9, 11);
            t->frame = 0;
            t->sub = 4;
            break;
        case -3:
            break;
        default:
            title_goto_fade(1, 33, p->cur);
            t->next_step = r;
            t->frame = 0;
            t->sub = 4;
            break;
        }
        break;
    case 4:
        break;
    case 5:
        break;
    }
done:
    t->prev_sub = t->sub;
}

void *topt_draw(void *list)
{
    Title *const t = &title;
    TPanel *const p = &title.panel;
    TBox *b = &p->box;
    MenuWidget *w = &p->mw;

    list = title_ehf_draw(list, 6);
    list = title_ehf_draw(list, 5);
    if (title.sub >= 2) {
        list = title_ehf_draw(list, 13);
        list = title_screen_label(list);
    }
    b->no_cursor = 1;
    switch (t->sub) {
    case 3:
        w->draw_cursor = 0;
        b->no_cursor = 0;
        break;
    case 4:
        break;
    case 5:
        break;
    }
    list = tpanel_draw(list, p);
    t->frame++;
    return list;
}

void topt_panel_init(void)
{
    TPanel *const p = &title.panel;
    TBox *b = &p->box;
    MenuWidget *w = &p->mw;

    tpanel_init(p, title.heap);
    w->count = 20;
    w->rows = 8;
    b->count = w->count;
    b->n = w->rows;
    p->tab[0].draw = topt_tab_label;
    p->tab[1].draw = topt_tab_label;
    p->tab[2].draw = topt_tab_label;
    b->text = 0;
    b->draw = 0;
    w->draw_item = (MenuDrawItemFn)topt_item_label;
}

void *topt_tab_label(void *list, int i0, int x, int y, int w)
{
    TPanel *const p = &title.panel;
    unsigned short i = i0;
    TTab *tb = &p->tab[i];
    int tx = x + 8;
    int ty;

    if (p->cur == i) {
        ty = y + 4;
        list = EhPckt_GuScissor(list, tx, ty, 81, 14);
    } else {
        ty = y + 5;
        list = EhPckt_GuScissor(list, tx, ty, 81, 10);
    }
    list = EhPckt_GuEnable(list, 2);
    list = title_sprite(list, 1, i + 66, tx, ty);
    YgFont_SetSize(13, 13);
    if (p->cur == i)
        YgFont_SetDefaultColor(tb->text_color);
    else
        YgFont_SetDefaultColor(tb->text_color_off);
    YgFont_SetShadowFlg(1);
    list = title_msg_draw(list, tx + 14, ty, w, 0, i + 33, 0);
    return EhPckt_GuDisable(list, 2);
}

void *topt_item_label(void *list, int i0, int x, int y)
{
    unsigned int id = (unsigned short)i0;

    switch (title.panel.cur) {
    case 0:
        id += 16;
        break;
    case 1:
        id += 26;
        break;
    case 2:
        id += 33;
        break;
    }
    list = title_sprite(list, 1, 61, x + 1, y - 1);
    YgFont_SetSize(13, 13);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetShadowFlg(1);
    return title_msg_draw(list, x + 21, y + 1, 218, 0, id, 2);
}
