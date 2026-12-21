// @range 0x0881BA64-0x0881E0CC
// @data 0x0882F370-0x0882F384
// @rodata 0x0882B2D4-0x0882B344
/* End of the free duel setup: the password lobby (cards picked with libselect_card), the duel info
   panel, the vs CPU entry, the option list drawing, the character pick (libcharalist) and the entry
   message. */
#include "libtitle.h"
#include "region.h"

void *tpt_sprite_def(void *list, int i, short x, short y);
void YgFont_SetSize(int w, int h);
unsigned int YgFont_SetDefaultColor(unsigned int c);
void YgFont_SetShadowFlg(int on);
void *title_text_frame(void *list, int x, int y, int w, unsigned short *text, int align);
void *YgSysCIP_CreateHandle(void *handle, int bufsize, int prefetch);
void *YgSysCIP_CreateMiddleHandle(void *handle, int bufsize, int prefetch);
int YgSysCIP_IsCreated(void *c);
unsigned int *YgSysCIP_SetCardTexture(unsigned int *list, void *handle, int id, int variant, int *loaded_out);
int YgSys_GetCardOffset(unsigned short id);
void YgSys_CardDetail_Init(TCardListCfg *cfg);
void YgSys_CardDetail_Term(void);
void *YgSys_CardDetail_DrawSimple(void *list, TCardPanel *p);
void select_card_release(void);
void libselect_card_08804008(int mode, void *cfg, int *n, unsigned short *cards);
int libselect_card_088041C4(void);
void libselect_card_08807630(void);
PadState *EhPad_Get(void);
void *tbox_draw(void *list, TBox *b);
void *tframe_cursor(void *list, unsigned int color, int x, int y, int w, int h);
void *tframe_box(void *list, unsigned int color, int x, int y, int w, int h, int kind, int style, int mode);
void tscroll_calc(short *pos, short *len, TBox *b, short x, short y, short h);
void *tscroll_draw(void *list, unsigned int color, int x, int y, int h, int pos, int len);
void tfd_show_msgbox(MenuWidget *w, int msg);
int tfd_evt_handler(int a, int b);
int YgAdh_GetState(void);
void YgSys_SetDelivery(unsigned short id);
void YgSys_UpdateTrunk(unsigned short id, int dir);
void YgSys_SndStop(int x);
void *tfd_draw(void *list);
void *tfd_cursor_sprite(void *list, int i, int x, int y, int w, int h);
int tdl_deck_default(int id);

void *tfd_duelinfo_stub(void *list);
void *tfd_duelinfo_update(void *list);
void *tfd_duelinfo_draw(void *list);
void *tfd_duelinfo_icon(void *list);
void *tfd_duelinfo_enter_init(void *list);
void tfd_net_load_charalist(void);
int tfd_net_cb(void *arg, int id);
int tfd_lobby_handler(void);
void tfd_lobby_draw(void);
void tfd_pass_update(void);
int tfd_vscpu_entry_draw(void);
void tfd_net_mode_update(void);
void *tfd_config_draw_label(void *list);
void *tfd_main_text(void *list, int i, int x, int y, int w, int h);
int tfd_config_draw_sprite(void);
void *tfd_config_draw_text(void *list, int n, int style);
void *tfd_show_duelinfo(void *list, int i, int x, int y, int w, int h);
void *tfd_sprite_draw(void *list, unsigned short i, int x, int y, int w, int h);
int tfd_sprite_slidein(void);
void *tfd_sprite_anim(void *list, int i, int x, int y, int w, int h);
void *tfd_icon_draw(void *list, int id, int x, int y);
int tfd_load_selectcard(void *arg, int id);

/* the frame of a box of the lobby: no list, no scroll bar */
#define TFD_BOX(b, X, Y, W, H) \
    (b)->x = (X);              \
    (b)->ix = (b)->x + 6;      \
    (b)->y = (Y);              \
    (b)->iy = (b)->y + 6;      \
    (b)->w = (W);              \
    (b)->iw = (b)->w - 6;      \
    (b)->h = (H);              \
    (b)->ih = (b)->h - 6;      \
    (b)->color = 0xFFFFFFFF;   \
    (b)->color2 = 0xFFFFFFFF;  \
    (b)->style = 3;            \
    (b)->no_frame = 0;         \
    (b)->n = 1;                \
    (b)->count = 1;            \
    (b)->f1 = 1;               \
    (b)->no_cursor = 1;        \
    (b)->no_cells = 1;         \
    (b)->f4 = 1;               \
    (b)->no_scroll = 1;        \
    (b)->state = 0;            \
    (b)->frame = 0;            \
    (b)->pos = 0;              \
    (b)->cursor = 0;           \
    (b)->text = 0;             \
    (b)->draw = 0

/* names of the players of the ad hoc list; x computed after the two sprites: the induction variables
   come out in the order of use (x+8, x+10, x+0x22, deck) */
void *tfd_adhoc_pass_init(void *list, int mode)
{
    int i;
    int x;
    unsigned short *name;

    if (mode == 2) {
        for (i = 0; i < title.duel.list.n; i++) {
            list = tpt_sprite_def(list, 0x16, i * 0x74 + 8, 0x34);
            list = tpt_sprite_def(list, i + 0x12, i * 0x74 + 10, 0x36);
            x = i * 0x74 + 0x22;
            if ((name = title.duel.list.deck[i].name) != 0) {
                YgFont_SetSize(11, 11);
                YgFont_SetDefaultColor(0xFFFFFFFF);
                YgFont_SetShadowFlg(1);
                list = title_text_frame(list, x, 0x36, 0x40, name, 2);
            }
        }
    }
    return list;
}

void tfd_pass_init(void)
{
}

void tfd_pass_setup_init(void)
{
}

void tfd_pass_join_init(void)
{
}

void tfd_pass_select_init(void)
{
}

/* loads libselect_card, the card images and the card list */
void tfd_pass_update(void)
{
    TDuelCfg *d = &title.duel;
    Title *t = &title;
    TFdPassSel *ps = &d->psel;
    TFdPass *pa = &d->pass;
    TCardListCfg cfg;

    switch (title.step2) {
    case 0:
        memset(pa, 0, sizeof(TFdPass));
        ps->loaded = 1;
        t->u86d = 3;
        t->u874 = 10;
        ps->cip = 0;
        ps->mem = 0;
        t->u86c = 0;
        t->arg = 0;
        t->u87a = 0;
        EhFile_NbReadModule(2, "libselect_card.prx", tfd_net_cb, 0);
        YgSys_SetLoading(1);
        t->step2++;
        break;
    case 1:
        break;
    case 2:
        if (ps->cip != 0)
            break;
        ps->mem = EhHeap_Alloc(t->heap, 0x132000);
        ps->cip = YgSysCIP_CreateHandle(ps->mem, 0x132000, 0);
        t->step2++;
        break;
    case 3:
        if (YgSysCIP_IsCreated(ps->cip)) {
            tfd_net_load_charalist();
            t->step2++;
        }
        break;
    case 4:
        t->step2 = 4;
        memset(&cfg, 0, sizeof(cfg));
        cfg.gim = EhFolder_SearchFile(title_pack(), title_gim_name(12), 0);
        cfg.digits_gim = EhFolder_SearchFile(title_pack(), title_gim_name(13), 0);
        cfg.frame_ehf = EhFolder_SearchFile(title_pack(), title_ehf_name(3), 0);
        cfg.attr_gim = EhFolder_SearchFile(title_pack(), title_gim_name(14), 0);
        cfg.kind_gim = EhFolder_SearchFile(title_pack(), title_gim_name(15), 0);
        cfg.cip = ps->cip;
        YgSys_CardDetail_Init(&cfg);
        if (pa->cip == 0) {
            pa->mem = EhHeap_Alloc(t->heap, 0x5E2000);
            pa->cip = YgSysCIP_CreateMiddleHandle(pa->mem, 0x5E2000, 0);
            t->step2++;
        }
    case 5:
        if (YgSysCIP_IsCreated(pa->cip)) {
            YgSys_SetLoading(0);
            t->step++;
            t->step2 = 0;
            title_ehf_load(9, 2, 0, 0x1E0);
        }
        break;
    }
}

void tfd_lobby_update(void)
{
    TDuelCfg *d = &title.duel;
    Title *t = &title;
    TFdPassSel *ps = &d->psel;
    TFdPass *pa = &d->pass;

    switch (title.step) {
    case 0:
        t->step = 1;
    case 1:
        tfd_pass_update();
        t->step = 2;
        break;
    case 2:
        YgSys_SetLoading(0);
        title_fade_out(0);
        t->step++;
        break;
    case 3:
        if (title_fade_state() == 0)
            t->step = 0xB;
        break;
    case 4:
        break;
    case 5:
        break;
    case 0xB:
        pa->panel.id = -1;
        switch (tfd_lobby_handler()) {
        case -3:
            break;
        case -2:
            t->step = 0x1B;
            break;
        case -1:
            break;
        case 0:
            break;
        case 1:
            title_goto_fade(1, 0xFFF, TSUB(0xF));
            t->step = 0x1E;
            t->step2 = 0;
            ps->loaded = 1;
            break;
        case 2:
            break;
        }
        break;
    case 0x1B:
        title_fade_out(1);
        t->step = 0x1E;
        break;
    case 0x1D:
        title_goto_fade(1, 0xFFF, t->next_sub);
        t->step2 = 0;
        t->step = 0x1E;
        break;
    case 0x1E:
        if (title_fade_state() != 0)
            break;
        t->step = 0x1F;
    case 0x1F:
    case 0x21:
        tfd_lobby_draw();
        break;
    }
}

/* leaves the lobby: frees libselect_card and the card images */
void tfd_lobby_draw(void)
{
    TDuelCfg *d = &title.duel;
    Title *t = &title;
    TFdPassSel *ps = &d->psel;
    TFdPass *pa = &d->pass;

    if (d->psel.loaded) {
        select_card_release();
        title_module_stop();
        EhHeap_Free(t->heap, ps->mem);
    }
    YgSys_CardDetail_Term();
    EhHeap_Free(t->heap, pa->mem);
    title_set_state(t->state, TSUB(4));
}

/* input of the lobby: the five cards (two rows), then the buttons; returns the card chosen,
   1 to start, -2 to leave, -1 otherwise */
int tfd_lobby_handler(void)
{
    Title *const t = &title;
    TFdPass *pa = &title.duel.pass;
    PadState *pad = EhPad_Get();
    unsigned int rep = pad->b.rep;
    unsigned int trig = pad->b.trig;

    if (t->u86c == 0) {
        if (t->arg < 5) {
            if (trig & YgSys_GetAssignButton(0)) {
                pa->slot[t->arg].on = 1;
                return t->arg;
            }
            if (trig & YgSys_GetAssignButton(1)) {
                pa->slot[t->arg].on = 0;
            } else if (rep & 0x20) {
                if (t->arg < 4)
                    t->arg++;
                else
                    t->arg = 0;
            } else if (rep & 0x80) {
                if (t->arg > 0)
                    t->arg--;
                else
                    t->arg = 4;
            } else if (rep & 0x40) {
                t->arg += 5;
            }
        } else if (t->arg < 10) {
            if (!(trig & YgSys_GetAssignButton(0)) && !(trig & YgSys_GetAssignButton(1))) {
                if (rep & 0x20) {
                    if (t->arg < 9)
                        t->arg++;
                    else
                        t->arg = 5;
                } else if (rep & 0x80) {
                    if (t->arg > 5)
                        t->arg--;
                    else
                        t->arg = 9;
                } else if (rep & 0x10) {
                    t->arg -= 5;
                } else if (rep & 0x40) {
                    t->u86c++;
                }
            }
        }
    } else if (t->u87a == 0) {
        if (trig & YgSys_GetAssignButton(0)) {
            /* `case 1: return 1;` compared right after the li v0,1 of the dispatch: the branch goes straight
               to the epilogue and turns on the dead copies after each b (no-cleanup mode) */
            switch (t->u86c) {
            case 1:
                return 1;
            case 2:
                t->u87a = 1;
                break;
            }
        } else if (trig & YgSys_GetAssignButton(1)) {
            t->u87a = 1;
        } else if (rep & 0x20) {
            if (t->u86c < 2)
                t->u86c++;
            else
                t->u86c = 1;
        } else if (rep & 0x80) {
            if (t->u86c > 1)
                t->u86c--;
            else
                t->u86c = 2;
        } else if (rep & 0x10) {
            t->u86c = 0;
        }
    } else {
        if (trig & YgSys_GetAssignButton(0)) {
            t->u87a = 0;
            return -2;
        }
        if (trig & YgSys_GetAssignButton(1))
            t->u87a = 0;
    }
    return -1;
}

void *tfd_lobby_draw2(void *list)
{
    list = title_ehf_draw(list, 9);
    switch (title.step) {
    case 1:
        break;
    case 2:
    case 3:
    case 0xB:
    case 0x1B:
    case 0x1D:
    case 0x1E:
        list = tfd_duelinfo_stub(list);
        list = tfd_duelinfo_update(list);
        list = tfd_duelinfo_draw(list);
        list = tfd_duelinfo_icon(list);
        list = tfd_duelinfo_enter_init(list);
        break;
    case 0x1F:
    case 0x21:
        break;
    }
    return list;
}

/* frames of the lobby */
void *tfd_duelinfo_update(void *list)
{
    TBox *b = &title.panel.box;

    TFD_BOX(b, 0x95, 2, 0x128, 0x17);
    list = tbox_draw(list, b);
    TFD_BOX(b, 0x95, 0xF2, 0xEC, 0x17);
    list = tbox_draw(list, b);
    TFD_BOX(b, 0x183, 0xF2, 0x5B, 0x17);
    list = tbox_draw(list, b);
    TFD_BOX(b, 0x95, 0x1A, 0x149, 0xD6);
    list = tbox_draw(list, b);
    list = title_sprite(list, 1, 0x69, 0x9B, 0x7C);
    list = title_sprite_flip(list, 1, 0x69, 0x16E, 0x75, 0, 2);
    TFD_BOX(b, 0x9B, 0x1F, 0x13D, 0x5C);
    list = tbox_draw(list, b);
    TFD_BOX(b, 0x9B, 0x8E, 0x13D, 0x5C);
    return tbox_draw(list, b);
}

/* the empty card frames and the cards chosen */
void *tfd_duelinfo_draw(void *list)
{
    TDuelCfg *d = &title.duel;
    TFdPass *pa = &d->pass;
    TFdPassSel *ps = &d->psel;
    int j;
    int i;
    int y;
    int x;
    int loaded;

    y = 0x25;
    for (j = 0; j < 2; j++) {
        if (j != 0)
            y = 0x95;
        for (i = 0, x = 0xA6; i < 5; i++, x += 0x3C)
            list = title_sprite(list, 1, 0x6C, x, y);
    }
    {
        int y2;
        int j2;
        int n;
        int x2;
        int id;

        y2 = 0x25;
        n = ps->n;
        for (j2 = 0; j2 < 2; j2++) {
            if (j2 != 0) {
                y2 = 0x95;
                n = ps->n;
            }
            for (i = 0; i < n; i++) {
                id = ps->card[i];
                x2 = 0xA6 + i * 0x3C;
                list = YgSysCIP_SetCardTexture(list, pa->cip, id, YgSys_GetCardOffset(id), &loaded);
                list = EhPckt_GuTexFilter(list, 1, 1);
                list = EhPckt_GuSpriteMode(list, 0x40, 0x40, 0x36, 0x4D);
                list = EhPckt_GuDrawSprite(list, x2, y2, 0, 0, 0, 0, 0);
            }
        }
    }
    return list;
}

/* all the images of the chosen cards are loaded */
int tfd_duelinfo_check(void)
{
    TDuelCfg *d = &title.duel;
    TFdPass *pa = &d->pass;
    TFdPassSel *ps = &d->psel;
    int ok = 1;
    void *list = EhPckt_Open(0, 0);
    int i;
    int id;
    int loaded;

    for (i = 0; i < ps->n; i++) {
        id = ps->card[i];
        YgSysCIP_SetCardTexture(list, pa->cip, id, YgSys_GetCardOffset(id), &loaded);
        if (loaded == 0)
            ok = loaded;
    }
    EhPckt_Close(list);
    return ok != 0;
}

/* cursor and marks of the lobby */
void *tfd_duelinfo_icon(void *list)
{
    Title *t = &title;
    TFdPass *pa = &title.duel.pass;
    int x;
    int y;
    int w = 0x3E;
    int h = 0x55;
    int i;
    int sx;

    if (title.u86c == 0) {
        if (t->arg < 5) {
            x = t->arg * 0x3C + 0xA2;
            y = 0x21;
        } else if (t->arg < 10) {
            x = (t->arg - 5) * 0x3C + 0xA2;
            y = 0x91;
        }
    } else if (t->u86c == 1) {
        x = 0xB9;
        y = 0xF2;
        w = 0xC8;
        h = 0x17;
    } else {
        x = 0x183;
        y = 0xF2;
        w = 0x5B;
        h = 0x17;
    }
    if (t->u87a == 0)
        list = tframe_cursor(list, 0xFFFFFFFF, x, y, w, h);
    for (i = 0, sx = 0xBF; i < 5; i++, sx += 0x3A) {
        if (pa->slot[i].on)
            list = title_sprite(list, 1, 0x6A, sx, 0x20);
    }
    return list;
}

void *tfd_duelinfo_stub(void *list)
{
    return YgSys_CardDetail_DrawSimple(list, &title.duel.pass.panel);
}

/* the confirmation window */
void *tfd_duelinfo_enter_init(void *list)
{
    TBox *b = &title.panel.box;

    if (title.u87a != 0) {
        TFD_BOX(b, 0x78, 0x60, 0xF0, 0x50);
        list = tbox_draw(list, b);
    }
    return list;
}

void tfd_net_load_charalist(void)
{
    TFdPassSel *ps = &title.duel.psel;
    struct {
        void *heap;
        void *cip;
        int u08;
        void *pack;
    } cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.heap = title.heap;
    cfg.cip = ps->cip;
    cfg.pack = title_pack();
    libselect_card_08804008(2, &cfg, &ps->n, ps->card);
}

int tfd_net_cb(void *arg, int id)
{
    Title *t = &title;

    if (title_module_start(arg, id)) {
        t->step2++;
        t->sub_mod = id;
        return 1;
    }
    return 0;
}

void tfd_net_event_handler(void)
{
    Title *t = &title;

    switch (title.step) {
    case 0:
        t->step = 1;
    case 1:
        t->step = 2;
    case 2:
        YgSys_SetLoading(1);
        tfd_net_load_charalist();
        t->step = 0xB;
    case 3:
    case 0xB:
        if (libselect_card_088041C4() != 1)
            break;
        t->step = 0x1E;
    case 0x1B:
    case 0x1D:
    case 0x1E:
        if (tfd_duelinfo_check())
            YgSys_SetLoading(0);
        else
            YgSys_SetLoading(1);
        t->step = 0x1F;
        break;
    case 0x1F:
        if (tfd_duelinfo_check()) {
            title_fade_out(0);
            YgSys_SetLoading(0);
            t->sub = TSUB(0xE);
            t->step2 = 0;
            t->step = 3;
        }
        break;
    case 0x21:
        break;
    }
}

void tfd_net_lobby_machine(void)
{
    Title *t = &title;

    if (title.sub == TSUB(0xF)) {
        switch (t->step) {
        case 0:
        case 1:
        case 2:
        case 3:
            break;
        case 0xB:
        case 0x1B:
            libselect_card_08807630();
            break;
        case 0x1D:
        case 0x1E:
        case 0x1F:
        case 0x21:
            break;
        }
    } else if (t->sub == TSUB(9) && t->sub_shown) {
        charalist_draw();
    }
}

void tfd_net_mode_update(void)
{
    title.step = 0;
    title.step2 = 0;
    title.frame = 0;
    title.u86c = 0;
    title.u86d = 2;
    title.color0 = 0xFFFFFFFF;
    title.color1 = 0xFFFFFFFF;
    title_ehf_load(8, 2, 0, 0x1E0);
    title_ehf_load(0xE, 2, 0, 0x11);
}

void tfd_vscpu_entry_update(void)
{
    Title *t = &title;
    TDuelCfg *d = &title.duel;
    MenuWidget *w = &title.win[1];
    int card;

    switch (title.step) {
    case 0:
        t->step = 1;
    case 1:
        tfd_net_mode_update();
        title_fade_out(0);
        t->step = 2;
        break;
    case 2:
    case 3:
        if (title_fade_state() == 0)
            t->step = 4;
        break;
    case 4:
        title_ehf_load(0xE, 2, 0, 0x11);
        t->step = 5;
        break;
    case 5:
        if (title_ehf_frame(0xE) == 0x11) {
            title_ehf_anim(0xE, 2, 0x12, 0x35);
            if (t->sub == TSUB(0x13)) {
                card = d->card;
                if (d->card_ok) {
                    YgSys_SetDelivery(card);
                    YgSys_UpdateTrunk(card, 1);
                    YgSys_UpdateTrunk(card, 1);
                    YgSys_UpdateTrunk(card, 1);
                    tfd_show_msgbox(w, EUV(0x75, 0x76));
                } else {
                    tfd_show_msgbox(w, EUV(0x76, 0x77));
                }
                t->step = 0x14;
                YgSys_SndPlaySE(0x621A);
            } else {
                t->step = 0xB;
            }
        }
        break;
    case 0xB:
        if (tfd_vscpu_entry_draw())
            t->step = 0x1B;
        break;
    case 0x14:
        if (YgSelWnd_Cont(w) != -1) {
            if (YgAdh_GetState() == 0x15)
                tfd_evt_handler(2, 0);
            else
                tfd_evt_handler(8, 0);
            t->step = 0x1B;
        }
        break;
    case 0x1B:
        title_goto_fade(1, 0xFFF, TSUB(3));
        t->step = 0x1E;
        break;
    case 0x1D:
        title_goto_fade(1, 0xFFF, t->next_sub);
        t->step2 = 0;
        t->step = 0x1E;
        break;
    case 0x1E:
    case 0x1F:
        if (title_fade_state() == 0)
            t->step = 0x21;
        break;
    case 0x21:
        break;
    }
}

int tfd_vscpu_entry_draw(void)
{
    unsigned int trig = EhPad_Get()->b.trig;

    if (trig & YgSys_GetAssignButton(0))
        return 1;
    return (trig & YgSys_GetAssignButton(1)) != 0;
}

void *tfd_vscpu_entry_draw2(void *list)
{
    Title *t = &title;
    TDuelOpts *o = &title.duel.opts;
    MenuWidget *w = &title.win[1];
    int n = 0;

    list = title_ehf_draw(list, 8);
    if (title.step >= 5) {
        list = title_ehf_draw(list, 0xE);
        list = title_screen_label(list);
    }
    list = tbox_header(list, tfd_show_duelinfo);
    if (t->sub != TSUB(0x13))
        list = tbox_corner(list, tfd_sprite_anim);
    list = tfd_config_draw_text(list, 1, 9);
    if (t->sub != TSUB(0x13)) {
        list = tbox_help(list, tfd_sprite_slidein(), 0xC);
        list = tbox_main(list, tfd_main_text);
        if (t->step2 != 6)
            list = tfd_config_draw_label(list);
    }
    if (t->step2 != 0) {
        if (o->kind == 0) {
            int s = t->step2;
            if ((short)s < 4)
                n = (short)s - 1;
            else
                n = (short)s - 2;
        } else {
            n = 1;
        }
    }
    if (t->sub == TSUB(0x13))
        n = 1;
    list = tbox_side(list, 0x14, n, tfd_cursor_sprite);
    if (t->step == 0x14)
        list = twin_draw_center(list, w, 1);
    return list;
}

void *tfd_config_draw_label(void *list)
{
    int id = 0;

    switch (title.sub) {
    case TSUB(0x10):
        id = 0x4C;
        break;
    case TSUB(0x11):
        id = 0x4C;
        break;
    case TSUB(0x12):
        id = 0x4C;
        break;
    case TSUB(0x13):
        id = 0x4C;
        break;
    }
    return tbox_small(list, id, 9, 0x67, 0x135, 0x10);
}

#ifdef __MWERKS__
#pragma opt_propagation off /* the original computes y + 0x10 before moving x: the local yy is kept (no copy propagation) */
#endif
void *tfd_main_text(void *list, int i, int x, int y, int w, int h)
{
    int yy = y + 0x10;
    return title_msg_font(list, x, yy, 0x12C, 0xC, 0x22, 0, 0xF, 0xF, 0xFF404040);
}
#ifdef __MWERKS__
#pragma opt_propagation reset
#endif

/* input of the option list */
int tfd_config_draw_line(void)
{
    Title *t = &title;
    TPanel *p = &title.panel;
    MenuWidget *w = &p->mw;
    TBox *b = &p->box;
    unsigned int trig;

    tfd_config_draw_sprite();
    trig = EhPad_Get()->b.trig;
    if (title.u86c == 0 && p->f2) {
        YgSelWnd_Cont(w);
        b->pos = w->scroll + w->cursor;
        b->cursor = w->cursor;
        if (trig & YgSys_GetAssignButton(0)) {
            YgSys_SndStop(0x6213);
            if (title.duel.list.seat[b->pos].side != 0) {
                YgSys_SndPlaySE(0x6213);
                return b->pos;
            }
            YgSys_SndPlaySE(0x6215);
            return -1;
        }
        if (trig & YgSys_GetAssignButton(1)) {
            YgSys_SndPlaySE(0x6214);
            return -2;
        }
        return -1;
    }
    if (trig & YgSys_GetAssignButton(0)) {
        YgSys_SndPlaySE(0x6213);
        return b->count + t->u86c;
    }
    if (trig & YgSys_GetAssignButton(1)) {
        YgSys_SndPlaySE(0x6214);
        return -2;
    }
    return -1;
}

/* left/right on the buttons row */
int tfd_config_draw_sprite(void)
{
    Title *t = &title;
    int max = 0;
    unsigned int trig = EhPad_Get()->b.trig;

    if (title.u86d > 0)
        max = t->u86d - 1;
    if (trig & 0x20) {
        YgSys_SndPlaySE(0x6212);
        if (t->u86c < max)
            t->u86c++;
        else
            t->u86c = 0;
    } else if (trig & 0x80) {
        YgSys_SndPlaySE(0x6212);
        if (t->u86c > 0)
            t->u86c--;
        else
            t->u86c = max;
    }
    if (trig & YgSys_GetAssignButton(0)) {
        YgSys_SndPlaySE(0x6213);
        return t->u86c;
    }
    if (trig & YgSys_GetAssignButton(1)) {
        YgSys_SndPlaySE(0x6214);
        return -2;
    }
    return -1;
}

void *tfd_config_draw_rect(void *list)
{
    list = tfd_draw(list);
    title.frame++;
    return list;
}

/* the player list */
void *tfd_config_draw_text(void *list, int n, int style)
{
    TBox *b = &title.panel.box;

    b->x = 4;
    b->y = 0x35;
    b->w = 0x131;
    b->h = 0x2A;
    b->color = 0xFFFFFFFF;
    b->color2 = 0xFFFFFFFF;
    b->frame = 0x54;
    b->style = style + n % 5;
    b->no_frame = 1;
    b->f1 = 1;
    b->no_cursor = 1;
    b->no_cells = 1;
    b->f4 = 1;
    b->no_scroll = 1;
    b->state = 0;
    b->pos = 0;
    b->cursor = 0;
    if (n > 5)
        b->n = 5;
    else
        b->n = n;
    b->count = title.duel.list.n;
    b->text = 0;
    b->ix = b->x;
    b->iy = b->y;
    b->iw = b->w;
    b->ih = b->h;
    b->draw = (TBoxDrawFn)tfd_sprite_draw;
    return tbox_draw(list, b);
}

/* the deck list with its scroll bar */
void *tfd_config_draw_bg(void *list)
{
    TPanel *p = &title.panel;
    TBox *b;
    short x;
    short y;
    short h;
    short pos;
    short len;

    p->box.x = 0x136;
    p->box.ix = p->box.x + 6;
    p->box.y = 0x35;
    p->box.iy = p->box.y + 6;
    p->box.w = 0xF;
    p->box.iw = p->box.w - 6;
    p->box.h = 0xD6;
    p->box.ih = p->box.h - 6;
    p->box.color = 0xFFFFFFFF;
    p->box.color2 = 0xFFFFFFFF;
    p->box.frame = 0x54;
    p->box.style = 9;
    p->box.no_frame = 0;
    p->box.f1 = 1;
    p->box.no_cursor = 1;
    p->box.no_cells = 1;
    p->box.f4 = 1;
    p->box.no_scroll = 1;
    p->box.pos = p->mw.cursor + p->mw.scroll;
    p->box.n = 5;
    p->box.state = 0;
    p->box.text = 0;
    p->box.draw = 0;
    p->box.cursor = p->mw.cursor;
    p->box.count = 8;
    b = &p->box;
    list = tbox_draw(list, b);
    x = b->x + 4;
    y = b->y + 10;
    h = b->h - 20;
    tscroll_calc(&pos, &len, b, x, y, h);
    return tscroll_draw(list, 0xFFFFFFFF, x, y, h, pos, len);
}

/* title of the header box */
void *tfd_show_duelinfo(void *list, int i, int x, int y, int w, int h)
{
    Title *t = &title;
    TDuelCfg *d = &title.duel;
    int id = 0x22;

    switch (title.sub) {
    case TSUB(4):
        if (t->step >= 0xC && t->step < 0x1E && t->step != 0x1B && t->next_step != 0x1F && t->next_sub != TSUB(5))
            id = 0x28;
        break;
    case TSUB(5):
        id = 0x23;
        break;
    case TSUB(6):
        id = 0x24;
        break;
    case TSUB(7):
        id = 0x29;
        break;
    case TSUB(8):
        if (t->step < 0x18)
            id = 0x2B;
        else if (d->u005 < 6)
            id = 0x2D;
        else
            id = 0x2E;
        break;
    case TSUB(9):
        if (t->step < 0x18) {
            if (t->step2 == 0)
                id = 0x2A;
            else
                id = 0x2C;
        } else if (d->u005 < 6) {
            id = 0x2D;
        } else {
            id = 0x2E;
        }
        break;
    case TSUB(0xA):
    case TSUB(0xB):
    case TSUB(0xC):
    case TSUB(0xD):
    case TSUB(0xE):
    case TSUB(0xF):
        break;
    case TSUB(0x10):
        id = 0x25;
        break;
    case TSUB(0x11):
        id = 0x25;
        break;
    case TSUB(0x12):
        id = 0x26;
        break;
    case TSUB(0x13):
        id = 0x27;
        break;
    }
    return title_msg_font(list, x, y, w, 0xC, id, 0, 0xD, 0xD, 0xFFFFFFFF);
}

