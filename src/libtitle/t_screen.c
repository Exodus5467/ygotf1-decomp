// @range 0x0880AFA0-0x0880B7D0
// @rodata 0x0882ACA0-0x0882AD1C
/* The title screen (state 5: press start, then NEW GAME / CONTINUE / ... with the title call voice)
   and the new game prompt window. */
#include "libtitle.h"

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

void title_screen_enter(short state, short sub)
{
    Title *const t = &title;

    YgSys_GetLang();
    switch (sub) {
    case 0:
        t->color0 = 0xFFFFFFFF;
        t->color1 = 0xFFFFFFFF;
        title_goto_fade_n(0, 30, 0xFFF, 0xFFE);
        t->state = state;
        t->sub = sub;
        t->step = 0;
        t->frame = 0;
        break;
    case TSCR(11):
        t->color0 = 0xFF404040;
        t->color1 = 0xFFFFFFFF;
        title_goto_fade(0, 5, 4);
        title_start_menu_init();
        title_start_menu_update();
        t->state = state;
        t->sub = sub;
        t->step = 0;
        t->frame = 0;
        break;
    }
    title_ehf_load(0, 2, 0, 89);
    title_ehf_load(1, 2, 0, 119);
    if (sub != TSCR(8))
        YgSys_SndPlayBGM(4);
}

void title_screen_update(void)
{
    Title *const t = &title;
    unsigned int trig = EhPad_Get()->b.trig;

    if (title_ehf_frame(0) == 89)
        title_ehf_anim(0, 2, 90, 129);
    switch (t->sub) {
    case 0:
    case TSCR(8):
    case TSCR(9):
    case TSCR(11):
        break;
    case 1:
        if (YgSys_GetLang() == 0) {
            t->voice = (int)rand_next() % 43 + 0x61C1;
            YgSys_SndPlaySE(t->voice);
        }
        t->sub++;
    case 2:
        if (tcfade_step(&t->cfade) == 0) {
            if ((trig & 8) || (trig & YgSys_GetAssignButton(0))) {
                YgSys_SndPlaySE(0x6213);
                title_ehf_load(1, 2, 120, 164);
                tcfade_init(&t->cfade, &t->color0, 0xFF404040, 15);
                tcfade_start(&t->cfade);
                t->sub++;
                t->next_sub = 4;
            } else if (t->frame >= 990) {
                if (t->no_movie) {
                    title_goto_fade(1, 32, 0);
                    t->sub = 0;
                    t->frame = 0;
                    YgSys_SndStopBGMAll_FadeOut(600);
                } else {
                    title_goto_fade(1, 3, 0);
                    t->sub = 0;
                    t->frame = 0;
                    YgSys_SndStopBGMAll_FadeOut(600);
                }
            }
        } else {
            t->frame = 0;
        }
        break;
    case 3:
        if (tcfade_step(&t->cfade) == 0) {
            title_start_menu_init();
            t->sub = t->next_sub;
        }
        break;
    case 4:
        title_start_menu_update();
        break;
    case 5:
#if VERSION >= VERSION_EU
    case 6:
#endif
        title_load_save_update();
        break;
    case TSCR(6):
        title_newgame_update();
        break;
    case TSCR(7):
        title_continue_update();
        break;
    case TSCR(10):
        if (t->step == 0) {
            title_goto_fade(1, 31, 0);
            t->step++;
        }
        break;
    }
    t->prev_sub = t->sub;
}

void *title_screen_draw(void *list)
{
    Title *const t = &title;

#if VERSION >= VERSION_EU
    if (title.sub != 9 && t->sub != 5 && t->sub != 6) {
#else
    if (title.sub != 8) {
#endif
        YgSys_GetLang();
        list = title_ehf_draw(list, 0);
        switch (t->sub) {
        case 0:
        case 1:
#if VERSION >= VERSION_EU
        case 8:
        case 9:
        case 10:
            break;
#else
        case 5:
        case 7:
        case 8:
        case 9:
            break;
#endif
        case 2:
        case 3:
        case TSCR(10):
            list = title_ehf_draw(list, 1);
            break;
        case 4:
        case TSCR(11):
            list = tmenu_draw(list, &t->tm[0]);
            break;
        case TSCR(6):
            if (t->step >= 3)
                list = twin_draw(list, &t->win[0]);
            break;
        }
        t->frame++;
    }
    return list;
}

void title_start_menu_init(void)
{
    TMenu *const m = &title.tm[0];

    tmenu_init(m);
    m->b07 = 0;
    if (YgSys_IsGameData())
        m->cursor = 1;
    else
        m->cursor = 0;
    m->n = 2;
    m->x = 140;
    m->y = 198;
    m->w = 200;
    m->h = 24;
    tmenu_set_fade(m, 4, 1);
    m->draw = (TMenuDrawFn)title_start_label;
}

void title_start_menu_update(void)
{
    Title *const t = &title;
    TMenu *const m = &title.tm[0];

    YgSys_GetLang();
    switch (title.step) {
    case 0:
    case 1:
        switch (tmenu_update(m, 1)) {
        case -2:
            tcfade_init(&t->cfade, &t->color0, 0xFFFFFFFF, 15);
            tcfade_start(&t->cfade);
            t->sub = 2;
            t->frame = 0;
            title_ehf_anim(1, 2, 0, 119);
            break;
        case 0:
            title_goto_fade(1, 8, 0);
            t->step = 2;
            YgSys_InitPersonalInfo();
            break;
        case 1:
            title_goto_fade(1, 0xFFF, 5);
            t->step = 2;
            break;
        case 2:
            title_goto_fade(1, 0xFFF, TSCR(8));
            t->step++;
            break;
        case 3:
            title_goto_fade(1, 6, 0);
            t->step++;
            break;
        case -3:
        case -1:
            break;
        }
        break;
    case 2:
        if (t->voice != 0) {
            YgSys_SndStop_FadeOut(t->voice, 1000);
            t->voice = 0;
        }
        break;
    case 3:
        break;
    }
}

void *title_start_label(void *list, int i, int x, int y, int w)
{
    TMenu *m = &title.tm[0];
    int ty = y + 4;
    unsigned short k = i;
    int id = k + 16;
    unsigned int c;

    if (m->state >= 2 || (m->fade_color[k] & 0xFF000000) == 0xFF000000) {
        c = tmenu_text_color(m, i);
        YgFont_SetSize(15, 15);
        YgFont_SetDefaultColor(c);
        YgFont_SetShadowFlg(1);
        list = title_msg_draw(list, x, ty, w, 0, id, 1);
    }
    return list;
}

void title_newgame_win_init(void)
{
    MenuWidget *const w = &title.win[0];
    MenuItemDef *d = &w->def;

    twin_init(w);
    d->style = 2;
    d->open_anim = 2;
    d->close_anim = 2;
    d->x = 80;
    d->y = 96;
    d->h = 96;
    d->w = 300;
    w->no_input = 0;
    w->no_cancel = 0;
    w->cancel_blocked = 0;
    w->keep_open = 0;
    w->f0_4 = 0;
    w->cancel_resets = 0;
    w->draw_all = (MenuDrawRectFn)title_newgame_text;
    d->title = 0;
    twin_open(w);
}
