// @range 0x08819C04-0x0881CA2C
// @data 0x08875E60-0x08875F84
// @rodata 0x0887015C-0x08870180
/* The card list window of prompts (choose N cards out of a list: deck search, graveyard, ...):
   list of card rows (picture, name, attribute, ATK/DEF, level), picks with min/max, a sort window
   (key and direction), a filter window by card kind and an options window (card info, sort,
   filter, ...). */
#include "dd_field_ui.h"
#include "allegrex.h"

typedef struct DdSelDesc {             /* what the caller passes to dd_sel_open */
    int n;
    int unk4;
    int *ids;                          /* +0x08 card ids */
    int reverse;                       /* +0x0C sort by index from the end */
    unsigned short *title;             /* +0x10 0: the default title */
} DdSelDesc;

typedef struct DdSel {                 /* 0x2CA8 at 0x08C547B4 */
    MenuWidget list;                   /* +0x0000 */
    MenuWidget sub;                    /* +0x0120 sort/filter/options window */
    unsigned short title[0x100];       /* +0x0240 */
    int done;                          /* +0x0440 the cursor is on the OK button */
    int n_all;                         /* +0x0444 */
    int ids[512];                      /* +0x0448 */
    int n;                             /* +0x0C48 entries after the filter */
    int filt[512];                     /* +0x0C4C */
    int order[512];                    /* +0x144C sorted entries (indexes into ids) */
    int n_saved;                       /* +0x1C4C */
    int saved[512];                    /* +0x1C50 order before the sort window */
    int max;                           /* +0x2450 */
    int min;                           /* +0x2454 */
    int n_picked;                      /* +0x2458 */
    int picked[512];                   /* +0x245C */
    int last;                          /* +0x2C5C entry whose card is shown */
    int mode;                          /* +0x2C60 0 list, 1 sort, 2 options, 3 filter */
    int key;                           /* +0x2C64 sort key */
    int dir;                           /* +0x2C68 */
    int key_saved;                     /* +0x2C6C */
    int dir_saved;                     /* +0x2C70 */
    int filter;                        /* +0x2C74 */
    int filter_saved;                  /* +0x2C78 */
    int opts[8];                       /* +0x2C7C */
    int n_opts;                        /* +0x2C9C */
    int opts_w;                        /* +0x2CA0 */
    int reverse;                       /* +0x2CA4 */
} DdSel;

typedef struct DdSelOpt {              /* an entry of the options window */
    int id;
    int u, v;                          /* icon */
    int text;
} DdSelOpt;

typedef struct DdUv16 {
    short u, v;
} DdUv16;

extern DdSel dd_sel;                   /* 0x08C547B4 */

DdSelOpt dd_sel_opts[5] = {
    { 0, 0, 0x42, 4 }, { 1, 0x4E, 0x69, 0x35 }, { 2, 0x5B, 0x69, 0x36 }, { 3, 0x4E, 0x5C, 0x34 }, { 4, 0x34, 0x4F, 0x33 },
};
typedef struct DdQ { short c[2]; } DdQ;
short dd_sel_qmark[2] = { '?', 0 };
/* (attribute-icon mask, icon) of the row icons */
int dd_sel_icons[11][2] = {
    { 2, 0 }, { 4, 2 }, { 8, 3 }, { 0x10, 1 }, { 0x20, 4 }, { 0x40, 6 }, { 0x80, 5 }, { 0x100, 7 }, { 0x200, 7 },
    { 0x400, 8 }, { 0x800, 9 },
};
DdUv16 dd_sel_key_uv[10] = {
    { 0x1F, 0xF }, { 0, 0x20 }, { 0x44, 0x20 }, { 0x33, 0x20 }, { 0x11, 0x20 },
    { 0x22, 0x20 }, { 0x66, 0x20 }, { 0x55, 0x20 }, { 0x44, 0x31 }, { 0x11, 0x31 },
};
DdUv16 dd_sel_dir_uv[2] = { { 0x22, 0x31 }, { 0x33, 0x31 } };
unsigned char dd_sel_trap_order[8] = { 9, 9, 2, 1, 4, 0, 3, 0 };
unsigned char dd_sel_spell_order[8] = { 0x13, 0x0A, 0x13, 0x13, 0x0B, 0x13, 0x13, 0 };
int dd_sel_filter_icon[7] = { 0, 0, 1, 2, 3, 7, 8 };
DdUv16 dd_sel_filter_uv[7] = {
    { 0x66, 0x5E }, { 0, 0x5E }, { 0x11, 0x5E }, { 0x22, 0x5E }, { 0x33, 0x5E }, { 0x44, 0x5E }, { 0x55, 0x5E },
};

unsigned short *dd_text(int id);
unsigned int *dd_pad(void);
void *dd_alloc(int size);
void dd_free(void *p);
void *dd_heap_get(void);
void *dd_gim_get(int id);
void dd_info_select(int uid);
void dd_mode_push(int id);
void dd_mode_set_flag(int id);
void dd_mode_set_sel_cb(void (*cb)(void));
void dd_mode_set_card(int id);
int dd_is_tag_duel(void);
#if VERSION >= VERSION_US
int hl_allowed(void);
#endif
void hl_open(void);
void opt_open(void);
void func_08825B9C(MenuWidget *w);
unsigned int *dd_wline_draw(unsigned int *list, int a, int n, float *v, int b);
unsigned int *dd_wline_sprite(unsigned int *list, int a, float *p, float *q);
unsigned int *func_088212C4(unsigned int *list, int x, int y, int icon);
unsigned int *dd_card_texture(unsigned int *list, int uid);
int dv_0884C824(void);
unsigned short *dv_0884C7EC(int i);
int dv_0884C8E4(int id);
int duel_0884C830(int id);
void declare_open(int a);
void dv_0884C7C0(int id);
void dv_w624_set(int n);
void dv_0884CB8C(int id, int k);
unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
void *memcpy(void *d, const void *s, unsigned int n);
int ygBasicWindow_GetWndStringBottom(Menu *m, MenuItemDef *def);
int YgFont_PrintLine64(int x, int y, int w, unsigned short *text);
int YgFont_GetNextDrawXPos(void);
unsigned int *YgSys_CardDetail_Raw_DrawScrollArray_H(unsigned int *list, int x, int y, int up, int t, int on);
unsigned int *YgSys_CardDetail_Raw_DrawScrollBar_H(unsigned int *list, int x, int y, int w, int pos, int size);
unsigned short *YgSys_itow10(int v, unsigned short *out);
unsigned short *CARD_GetCardName(int id);
int CARD_GetFrame(int id);
int CARD_GetAtk2(int id);
int CARD_GetDef2(int id);
int CARD_GetLevel(int id);
unsigned int *YgSys_CardDetail_Raw_DrawCardKindIcon(unsigned int *list, int x, int y, int attr);
int CARD_GetIcon(int id);
int CARD_GetKind(int id);
unsigned int *YgSys_CardDetail_Raw_DrawMonsterLevel(unsigned int *list, int x, int y, int n, unsigned int color);
unsigned int *YgSys_CardDetail_Raw_DrawCardIcon2(unsigned int *list, int x, int y, int attr, int sub);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
int CARD_GetLimitation(int id);
int CARD_GetNameSort(int id);
int CARD_GetAttr(int id);
int CARD_GetType(int id);

int dd_sel_filter(int *out, int n, int filter);
void dd_sel_sort(int *list, int n, int key, int dir);
void dd_sel_set_minmax(int min, int max);
void *dd_sel_draw_item(void *list, int i, int x, int y);
void *dd_sel_draw_after(void *list, int x, int y, int w, int h);
void dd_sel_done_cb(void);
unsigned int *dd_sel_draw_key(unsigned int *list, int x, int y, int key);
unsigned int *dd_sel_draw_dir(unsigned int *list, int x, int y, int dir);
unsigned int *dd_sel_draw_filter_icon(unsigned int *list, int x, int y, int f);
int dd_sel_can_accept(void);
int dd_sel_key_of(int i, int id, int key);
void dd_sel_build_opts(void);
void *dd_sel_sort_draw_item(void *list, int i, int x, int y);
void *dd_sel_opts_draw_item(void *list, int i, int x, int y);
void *dd_sel_filter_draw_item(void *list, int i, int x, int y);
int dd_sel_cmp_up(const void *a, const void *b);
int dd_sel_cmp_down(const void *a, const void *b);

void dd_sel_reset(void)
{
    YgSelWnd_Term(&dd_sel.list);
    YgSelWnd_Term(&dd_sel.sub);
}

void dd_sel_open(DdSelDesc *d)
{
    DdSel *s = &dd_sel;
    MenuItemDef *w = &dd_sel.list.def;
    unsigned short *title = dd_text(0x2E);

    memset(s, 0, sizeof(DdSel));
    s->n_all = d->n;
    if (s->n_all > 0x200)
        s->n_all = 0x200;
    memcpy(s->ids, d->ids, s->n_all << 2);
    s->last = -1;
    s->max = 0;
    s->min = 0;
    s->n_picked = 0;
    s->reverse = d->reverse;
    s->dir = 1;
    s->filter = 0;
    s->key = 0;
    s->n = dd_sel_filter(s->filt, s->n_all, 0);
    memcpy(s->order, s->filt, s->n << 2);
    dd_sel_sort(s->order, s->n, s->key, s->dir);
    if (d->title != 0)
        YgSys_wcscpy(s->title, d->title);
    else
        YgSys_wcscpy(s->title, title);
    memset(s, 0, 0x120);
    w->visible = 1;
    w->auto_size = 1;
    w->font_flag4 = 1;
    w->show_title = 1;
    w->auto_title = 1;
    w->y = 0x32;
    w->w = 0xFE;
    w->color = -1;
    w->title_color = -1;
    w->pad_l = 2;
    w->pad_t = 2;
    w->pad_r = 2;
    w->pad_b = 2;
    w->style2 = 2;
    w->open_anim = 2;
    w->close_anim = 2;
    w->title = s->title;
    w->title_font_size = 0xC;
    w->style = 0;
    s->list.heap = dd_heap_get();
    s->list.no_input = 0;
    s->list.no_cancel = 1;
    s->list.cancel_blocked = 0;
    s->list.keep_open = 1;
    s->list.f0_4 = 0;
    s->list.cancel_resets = 0;
    s->list.center = 1;
    s->list.style = 3;
    s->list.rows = 5;
    s->list.item_w = 0x31;
    s->list.item_h = 0x98;
    s->list.draw_item = (MenuDrawItemFn)dd_sel_draw_item;
    s->list.count = s->n;
    s->list.draw_before = (MenuDrawRectFn)dd_sel_draw_after;
    s->list.accept_blocked = 1;
    s->list.item_y = 0x14;
    YgSelWnd_Init(&s->list);
    w->w = 0xFE;
    w->h += 0x2A;
    w->x = 0x13A - w->w / 2;
    s->list.cursor_h = 0x93 - s->list.item_y;
    YgSys_SndPlaySE(0x621A);
}

/* opens the list with the engine's candidates; pick between min and max */
void dd_sel_open_engine(int max, int min, unsigned short *title, int reverse)
{
    int ids[512];
    DdSelDesc d;
    int n, i;

    n = dv_0884C824();
    max = ALLEGREX_MIN(max, n);
    min = ALLEGREX_MIN(min, n);
    for (i = 0; i < n; i++)
        ids[i] = *dv_0884C7EC(i) & 0x1FFF;
    memset(&d, 0, sizeof(d));
    d.ids = ids;
    d.unk4 = 0;
    d.n = n;
    d.reverse = reverse;
    d.title = title;

    dd_sel_open(&d);
    dd_mode_push(2);
    dd_mode_set_sel_cb(dd_sel_done_cb);
    dd_mode_set_flag(0x31);
    dd_sel_set_minmax(min, max);
}

void *dd_sel_sub_draw(void *list);
void *dd_sel_sub_draw2(void *list);
void *dd_sel_sub_draw3(void *list);

void *dd_sel_draw(void *list)
{
    DdSel *s = &dd_sel;

    menu_draw(&list, &s->list);
    if (dd_sel.mode == 1)
        list = dd_sel_sub_draw(list);
    else if (s->mode == 2)
        list = dd_sel_sub_draw2(list);
    else if (s->mode == 3)
        list = dd_sel_sub_draw3(list);
    return list;
}

int dd_sel_sort_update(void);
void dd_sel_open_sort(void);
int dd_sel_opts_update(void);
void dd_sel_open_opts(void);
void dd_sel_open_filter(void);
int dd_sel_filter_update(void);
void dd_sel_show(int i);
void dd_sel_toggle(int i);
void dd_sel_unpick(int i);

void dd_sel_update(void)
{
    DdSel *s = &dd_sel;
    unsigned int *pad = dd_pad();
    unsigned int ok = YgSys_GetAssignButton(0) & 0xFFFF;
    unsigned int cancel = YgSys_GetAssignButton(1) & 0xFFFF;
    int i;

    if (s->min > 0 || s->n_picked > 0)
        s->list.cancel_blocked = 1;
    else
        s->list.cancel_blocked = 0;
    if (s->list.state != 3) {
        YgSelWnd_Cont(&s->list);
        return;
    }
    switch (s->mode) {
    case 0:
        if (pad[1] & 0x1000) {
            dd_sel_open_opts();
            s->mode = 2;
        } else if (s->done == 0) {
            if (s->list.count > 0)
                YgSelWnd_Cont(&s->list);
            i = s->list.scroll + s->list.cursor;
            if (s->last != i) {
                s->last = i;
                dd_sel_show(i);
            }
            if (pad[1] & ok) {
                dd_sel_toggle(i);
            } else if (pad[1] & cancel) {
                dd_sel_unpick(i);
            } else if ((pad[3] & 0x40) || s->list.count == 0) {
                s->done = 1;
                s->list.no_cancel = 0;
                YgSys_SndPlaySE(0x6212);
            }
        } else if ((pad[3] & 0x10) && s->list.count > 0) {
            s->list.no_cancel = 1;
            s->done = 0;
            YgSys_SndPlaySE(0x6212);
        } else if (s->min == 0 && s->max == 0) {
            if (pad[1] & (ok | cancel))
                dd_sel_unpick(-1);
        } else if (dd_sel_can_accept() != 0) {
            if (pad[1] & ok) {
                YgSys_SndPlaySE(0x6213);
                YgSelWnd_ReqestCloseAnim(&s->list);
            } else if (pad[1] & cancel) {
                dd_sel_unpick(-1);
                s->list.no_cancel = 1;
                s->done = 0;
            }
        } else if (pad[1] & (ok | cancel))
            YgSys_SndPlaySE(0x6215);
        break;
    case 1:
        if (dd_sel_sort_update() != 0)
            s->mode = 0;
        break;
    case 2:
        switch (dd_sel_opts_update()) {
        case 1:
            s->mode = 0;
            break;
        case 2:
            dd_sel_open_sort();
            s->mode = 1;
            break;
        case 3:
            dd_sel_open_filter();
            s->mode = 3;
            break;
        }
        break;
    case 3:
        if (dd_sel_filter_update() != 0) {
            s->mode = 0;
            if (s->list.count == 0) {
                s->done = 1;
                s->list.no_cancel = 0;
                YgSys_SndPlaySE(0x6212);
            }
        }
        break;
    }
}

int dd_sel_busy(void)
{
    switch (dd_sel.list.state) {
    case 0:
    case 1:
    case 6:
        return 0;
    }
    return 1;
}

int dd_sel_active(void)
{
    return dd_sel.list.state == 3;
}

void dd_sel_set_minmax(int min, int max)
{
    dd_sel.min = min;
    dd_sel.max = max;
}

int dd_sel_get_picked(int *out)
{
    DdSel *s = &dd_sel;

    if (out != 0)
        memcpy(out, s->picked, s->n_picked << 2);
    return s->n_picked;
}

void dd_sel_close(void)
{
    YgSelWnd_ReqestCloseAnim(&dd_sel.list);
}

unsigned int *dd_sel_draw_number(unsigned int *list, int x, int y, int v);
int dd_sel_icons_of(int *out, int attr);
unsigned int *dd_sel_draw_icon(unsigned int *list, int x, int y, int icon);

/* a row of the list: picture, pick mark, name, frame, ATK/DEF and level */
void *dd_sel_draw_item(void *dl, int i, int x, int y)
{
    DdSel *s = &dd_sel;
    unsigned int *list;
    int id = s->order[(unsigned short)i];
    int f = dv_0884C8E4(id);
    int uid;

    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(dl, 0, 1);
    uid = duel_0884C830(id);
    if (uid <= 0)
        uid = -1;
    {
        float r[12] = { 0 };
        int icons[4];
        unsigned short num[8];
        void *gim;
        int k, n, atk, def, lv;
        unsigned short *name;
        r[0] = (float)(x + 4);
        r[9] = r[0];
        r[1] = (float)(y + 0x14);
        r[3] = (float)(x + 0x2C);
        r[6] = r[3];
        r[4] = (float)(y + 0x15);
        r[7] = (float)(y + 0x93);
        r[10] = r[7];
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuSpriteMode(EhPckt_GuAmbientColor(list, 0xFFFFFFFF), 0x25, 0xF, 0x25, 0xF);
        list = EhPckt_GuDrawSprite(list, x + 5, y + 0x19, 0, (f & 0x1000) ? 0x58 : 0x30, 0x10, 0, 0);
        n = dd_sel_icons_of(icons, f);
        if (n == 1) {
            list = dd_sel_draw_icon(list, x + 0x10, y + 0x19, icons[0]);
        } else if (n == 2) {
            list = dd_sel_draw_icon(list, x + 8, y + 0x19, icons[0]);
            list = dd_sel_draw_icon(list, x + 0x18, y + 0x19, icons[1]);
        }
        list = dd_card_texture(list, uid);
        list = EhPckt_GuSpriteMode(list, 0x40, 0x40, 0x20, 0x2E);
        list = EhPckt_GuDrawSprite(list, x + 8, y + 0x2D, 0, 0, 0, 0, 0);
        k = -1;
        {
            int j;

            for (j = 0; j < s->n_picked; j++) {
                if (s->picked[j] == s->order[(unsigned short)i]) {
                    k = j;
                    break;
                }
            }
        }
        if (k >= 0) {
            gim = dd_gim_get(0x40005);
            if (gim != 0)
                list = EhGimPckt_SetTextureSimple(list, gim);
            list = EhPckt_GuTexFunc(list, 0, 1);
            list = EhPckt_GuEnable(list, 4);
            list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
            list = EhPckt_GuSpriteMode(list, 0x17, 0xE, 0x17, 0xE);
            list = EhPckt_GuDrawSprite(list, x + 0xD, y + 0x27, 0, 0x35, 0x69, 0, 0);
            if (s->max == 1) {
                list = func_088212C4(list, x + 0x12, y + 0x27, 0xB);
            } else {
                YgSys_itow10(k + 1, num);
                YgFont_SetEhPckt(list);
                YgFont_SetSize(0xC, 0xC);
                YgFont_SetDefaultColor(0xFF000000);
                YgFont_PrintLine64((x + (0x31 - (YgFont_GetStrWidth(num) >> 6)) / 2) << 6, (y + 0x29) << 6, 0xA00, num);
                list = YgFont_GetEhPckt();
            }
        }
        if (uid > 0) {
            name = CARD_GetCardName(uid);
            YgFont_SetEhPckt(list);
            YgFont_SetSize(0xC, 0xC);
            YgFont_SetDefaultColor(0xFF000000);
            YgFont_PrintLine64((x + 4) << 6, (y + 0x5F) << 6, 0xA00, name);
            list = YgFont_GetEhPckt();
            switch (CARD_GetFrame(uid)) {
            case 0:
            case 1:
            case 2:
            case 3:
                gim = dd_gim_get(0x40006);
                if (gim != 0)
                    list = EhGimPckt_SetTextureSimple(list, gim);
                list = EhPckt_GuSpriteMode(EhPckt_GuAmbientColor(list, 0xFFFFFFFF), 8, 8, 8, 8);
                list = EhPckt_GuDrawSprite(list, x + 6, y + 0x6E, 0, 0, 0x53, 0, 0);
                list = EhPckt_GuDrawSprite(list, x + 6, y + 0x7B, 0, 9, 0x53, 0, 0);
                atk = CARD_GetAtk2(uid);
                def = CARD_GetDef2(uid);
                lv = CARD_GetLevel(uid);
                if (atk == 0xFFFF)
                    atk = -1;
                if (def == 0xFFFF)
                    def = -1;
                list = dd_sel_draw_number(list, x + 0xF, y + 0x6C, atk);
                list = dd_sel_draw_number(list, x + 0xF, y + 0x79, def);
                list = YgSys_CardDetail_Raw_DrawMonsterLevel(EhPckt_GuAmbientColor(list, 0xFFFFFFFF), x + 6, y + 0x86, lv, 0xFF000000);
                list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
                break;
            case 7:
            case 8:
                list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
                if (CARD_GetIcon(uid) == 0) {
                    list = YgSys_CardDetail_Raw_DrawCardKindIcon(list, x + 0x10, y + 0x6C, CARD_GetKind(uid));
                } else {
                    list = YgSys_CardDetail_Raw_DrawCardKindIcon(list, x + 6, y + 0x6C, CARD_GetKind(uid));
                    list = YgSys_CardDetail_Raw_DrawCardIcon2(list, x + 0x19, y + 0x6C, CARD_GetKind(uid), CARD_GetIcon(uid));
                }
                break;
            }
        }
        if (s->done == 0 && s->mode == 2 && (unsigned short)i == s->list.scroll + s->list.cursor) {
            s->sub.def.x = x + (0x31 - s->sub.def.w) / 2;
            s->sub.def.y = y + 0x32 - s->sub.def.h;
        }
        return list;
    }
}

/* sort and filter bar, scroll bar and the OK button */
#if VERSION >= VERSION_EU
int YgSys_GetLang(void);
/* EU: a narrower button font in language 2 */
#define SEL_BUTTON_FONT()                  do {                                       if (YgSys_GetLang() == 2)                  YgFont_SetSize(10, 12);            else                                       YgFont_SetSize(12, 12);        } while (0)
#else
#define SEL_BUTTON_FONT() YgFont_SetSize(0xC, 0xC)
#endif

void *dd_sel_draw_after(void *dl, int x0, int y0, int w0, int h0)
{
    DdSel *s = &dd_sel;
    MenuItemDef *d = &s->list.def;
    unsigned int *list;
    int x = d->x + d->pad_l + 4;       /* left edge of the list + 4 */
    int y = ygBasicWindow_GetWndStringBottom(&s->list.menu, d);
    int cx = d->w - 9;
    unsigned short *t = dd_text(0x2D);
    void *gim;
    int by;
    int px, bw, pos, size, tw, n, bx;

    YgFont_SetEhPckt(dl);
    YgFont_SetSize(0xC, 0xC);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLine64((x + 4) << 6, (y + 2) << 6, 0x3C40, t);
    list = YgFont_GetEhPckt();
    px = YgFont_GetNextDrawXPos() >> 6;
    gim = dd_gim_get(0x40005);
    if (gim != 0)
        list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = dd_sel_draw_key(list, px + 0xC, y - 1, s->key);
    list = dd_sel_draw_dir(list, px + 0x1F, y - 1, s->dir);
    if (s->filter != 0) {
        t = dd_text(0x42);
        YgFont_SetEhPckt(list);
        YgFont_PrintLine64((px + 0x35) << 6, (y + 2) << 6, (0x1E0 - (px + 0x35)) << 6, t);
        list = YgFont_GetEhPckt();
        px = YgFont_GetNextDrawXPos() >> 6;
        gim = dd_gim_get(0x40006);
        if (gim != 0)
            list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = dd_sel_draw_filter_icon(list, px + 0xC, y - 1, s->filter);
    }
    n = s->list.count;
    bw = cx - 30;
    bx = x + 5;
    by = y + 0x9E;
    /* the scroll bar under the list, between its two arrows */
    if (n == 0)
        pos = 0;
    else
        pos = s->list.scroll * bw / n;
    if (n == 0)
        size = bw;
    else
        size = s->list.rows * bw / n;
    gim = dd_gim_get(0x40004);
    if (gim != 0)
        list = EhGimPckt_SetTextureSimple(list, gim);
    list = YgSys_CardDetail_Raw_DrawScrollArray_H(list, bx, by, 1, EhGe_GetInfo()[1], pos > 0);
    bx += 10;
    list = YgSys_CardDetail_Raw_DrawScrollBar_H(list, bx, by, bw, pos, size);
    bx += bw;
    list = YgSys_CardDetail_Raw_DrawScrollArray_H(list, bx, by, 0, EhGe_GetInfo()[1], s->list.scroll < s->list.count - s->list.rows);
    cx = x + cx / 2;
    {
        int ty = y + 0xAE;
        SEL_BUTTON_FONT();
        if (s->min == 0 && s->max == 0)
            t = dd_text(0x31);
        else
            t = dd_text(0x16);
        tw = (YgFont_GetStrWidth(t) >> 6) + 2;
        list = YgSelWnd_DrawButton(list, &s->list, cx - 0x1E, ty - 6, 0, s->done != 0);
        SEL_BUTTON_FONT();
        if (dd_sel_can_accept() != 0)
            YgFont_SetDefaultColor(0xFF000000);
        else
            YgFont_SetDefaultColor(0xFF808080);
        YgFont_SetEhPckt(list);
        YgFont_PrintLine64((cx - tw / 2) << 6, (ty + 1) << 6, tw << 6, t);
    }
    return YgFont_GetEhPckt();
}

void dd_sel_show(int i)
{
    int uid = duel_0884C830(dd_sel.order[i]);

    if (uid < 1)
        uid = -1;
    dd_info_select(uid);
}

void dd_sel_toggle(int i)
{
    int id = dd_sel.order[i];
    DdSel *s = &dd_sel;
    int n = dd_sel.n_picked;
    int k;

    for (k = 0; k < n; k++) {
        if (id == s->picked[k]) {
            if (k < n - 1)
                memcpy(&s->picked[k], &s->picked[k + 1], (n - k - 1) * 4);
            s->n_picked--;
            YgSys_SndPlaySE(0x6214);
            return;
        }
    }
    if (n >= s->max) {
        YgSys_SndPlaySE(0x6215);
    } else {
        s->picked[n] = id;
        s->n_picked++;
        YgSys_SndPlaySE(0x6213);
        if (s->n_picked >= s->max) {
            s->done = 1;
            s->list.no_cancel = 0;
        }
    }
}

void dd_sel_unpick(int i)
{
    DdSel *s = &dd_sel;

    if (dd_sel.n_picked == 0) {
        if (s->list.cancel_blocked) {
            YgSys_SndPlaySE(0x6215);
            return;
        }
        YgSelWnd_ReqestCloseAnim(&s->list);
        YgSys_SndPlaySE(0x6214);
    } else {
        s->n_picked--;
        YgSys_SndPlaySE(0x6214);
    }
}

/* end of the prompt: the picks go back to the engine */
void dd_sel_done_cb(void)
{
    int picks[512];
    int n = dd_sel_get_picked(picks);
    int i;

    dv_0884C7C0(picks[0]);
    dv_w624_set(n);
    for (i = 0; i < n; i++)
        dv_0884CB8C(picks[i], i + 1);
}

/* ATK/DEF digits right-aligned at x + 0x15 ("?" when unknown) */
unsigned int *dd_sel_draw_number(unsigned int *list, int x, int y, int v)
{
    short q[2];

    YgFont_SetEhPckt(list);
    YgFont_SetSize(10, 0xC);
    if (v < 0) {
        *(DdQ *)q = *(DdQ *)dd_sel_qmark;
        YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) << 6, (unsigned short *)q);
    } else {
        x += 0x15;
        v = ALLEGREX_MIN(ALLEGREX_MAX(v, 0), 9999);
        do {
            char d[4] = { 0 };
            d[0] = v % 10 + '0';
            YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) << 6, (unsigned short *)d);
            v /= 10;
            x -= 7;
        } while (v > 0);
    }
    return YgFont_GetEhPckt();
}

typedef struct DdSelIconTab {
    int v[11][2];                      /* (flag mask, icon) */
} DdSelIconTab;

/* up to two icons of a candidate's flags */
int dd_sel_icons_of(int *out, int attr)
{
    DdSelIconTab tab;
    int n;
    int i;

    tab = *(DdSelIconTab *)dd_sel_icons;
    n = 0;
    for (i = 0; i < 11; i++) {
        if (attr & tab.v[i][0]) {
#if VERSION >= VERSION_EU
            out[n] = tab.v[i][1];
            n++;
#else
            n++;
            *out++ = tab.v[i][1];
#endif
            if (n > 1)
                break;
        }
    }
    return n;
}

unsigned int *dd_sel_draw_icon(unsigned int *list, int x, int y, int icon)
{
    void *gim = dd_gim_get(0x40005);

    if (gim != 0)
        list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuSpriteMode(list, 0x10, 0x10, 0x10, 0x10);
    return EhPckt_GuDrawSprite(list, x, y, 0, (icon % 8) << 4, (icon / 8) << 4, 0, 0);
}


void dd_sel_open_sort(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;

    func_08825B9C(w);
    d->title = dd_text(0x21);
    w->cancel_blocked = 0;
    w->style = 3;
    w->count = 10;
    w->rows = 10;
    w->draw_item = (MenuDrawItemFn)dd_sel_sort_draw_item;
    w->item_h = 0x11;
    w->item_w = 0x11;
    YgSelWnd_Init(w);
    d->x = 0xF0;
    d->y = 0x32;
    memcpy(dd_sel.saved, dd_sel.order, dd_sel.n << 2);
    dd_sel.n_saved = dd_sel.n;
    dd_sel.dir_saved = dd_sel.dir;
    dd_sel.key_saved = dd_sel.key;
    YgSys_SndPlaySE(0x6216);
}

void dd_sel_sub_reset(void)
{
    YgSelWnd_Term(&dd_sel.sub);
}

int dd_sel_sort_update(void)
{
    MenuWidget *w = &dd_sel.sub;
    DdSel *s = &dd_sel;
    int r = YgSelWnd_Cont(w);
    unsigned int *pad;
    int k;
    int changed;

    if (r == -1) {
        changed = 0;
        pad = dd_pad();
        if (ygBasicWindow_IsFinishAnim(&w->menu, &w->def) == 0)
            return 0;
        if (pad[1] & 0x50) {
            changed = 1;
            s->dir = !s->dir;
            YgSys_SndPlaySE(0x6212);
        }
        k = w->scroll + w->cursor;
        if (s->key != k) {
            s->key = k;
            changed = 1;
        }
        if (changed) {
            memcpy(s->order, s->saved, s->n << 2);
            dd_sel_sort(s->order, s->n, s->key, s->dir);
        }
        return 0;
    }
    if (r == -2) {
        memcpy(s->order, s->saved, 0x800);
        s->key = s->key_saved;
        s->dir = s->dir_saved;
    }
    dd_sel_sub_reset();
    return 1;
}

void *dd_sel_sub_draw(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

/* an entry of the sort window; the current key also shows both directions */
void *dd_sel_sort_draw_item(void *dl, int i, int x, int y)
{
    DdSel *s = &dd_sel;
    unsigned int *list = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    void *gim = dd_gim_get(0x40005);
    int k;

    if (gim != 0)
        list = EhGimPckt_SetTextureSimple(list, gim);
    i = (unsigned short)i;
    list = dd_sel_draw_key(list, x, y, i);
    if (i == s->sub.scroll + s->sub.cursor) {
        float r[12] = { 0 };

        r[0] = (float)(x + 8);
        r[1] = (float)(y + 0x1A);
        r[3] = (float)(x + 0x19);
        r[4] = r[1];
        r[6] = r[3];
        r[7] = (float)(y + 0x2B);
        r[9] = r[0];
        r[10] = r[7];
        list = EhPckt_GuAmbientColor(list, 0xFF808080);
        list = dd_wline_sprite(list, 0, &r[0], &r[6]);
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = EhGimPckt_SetTextureSimple(list, gim);
        list = dd_sel_draw_dir(list, (int)r[0], (int)r[1], !s->dir);
#if VERSION >= VERSION_EU
        for (k = 0; k < 4; k++) {
            r[k * 3] -= 4.0f;
            r[k * 3 + 1] -= 4.0f;
        }
#else
        for (k = 0; k < 12; k += 3) {
            r[k] -= 4.0f;
            r[k + 1] -= 4.0f;
        }
#endif
        list = EhPckt_GuAmbientColor(list, 0x80FFFFFF);
        list = dd_wline_sprite(list, 0, &r[0], &r[6]);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = EhGimPckt_SetTextureSimple(list, gim);
        list = dd_sel_draw_dir(list, (int)r[0], (int)r[1], s->dir);
    }
    return list;
}

unsigned int *dd_sel_draw_key(unsigned int *list, int x, int y, int key)
{
    list = EhPckt_GuSpriteMode(list, 0x11, 0x11, 0x11, 0x11);
    return EhPckt_GuDrawSprite(list, x, y, 0, dd_sel_key_uv[key].u, dd_sel_key_uv[key].v, 0, 0);
}

unsigned int *dd_sel_draw_dir(unsigned int *list, int x, int y, int dir)
{
    dir = dir != 0;
    list = EhPckt_GuSpriteMode(list, 0x11, 0x11, 0x11, 0x11);
    return EhPckt_GuDrawSprite(list, x, y, 0, dd_sel_dir_uv[dir].u, dd_sel_dir_uv[dir].v, 0, 0);
}

typedef struct DdSelKey {
    unsigned short id;
    unsigned short idx;
    int key;
} DdSelKey;

/* sorts the entries by key (ties by index) */
void dd_sel_sort(int *list, int n, int key, int dir)
{
    DdSel *s = &dd_sel;
    DdSelKey *k;
    int i;

    if (n == 0)
        return;
    k = dd_alloc(n << 3);
    for (i = 0; i < n; i++) {
        int id = list[i];
        k[i].id = id;
        k[i].idx = i;
        k[i].key = dd_sel_key_of(id, s->ids[id], key);
    }
    if (dir != 0)
        qsort(k, n, 8, dd_sel_cmp_down);
    else
        qsort(k, n, 8, dd_sel_cmp_up);
    for (i = 0; i < n; i++)
        list[i] = k[i].id;
    if (k != 0)
        dd_free(k);
}

/* sort value of a card for a key (0 list order, 1 sort, 2 kind, 3 level, 4 ATK, 5 DEF, 6 type,
   7 attribute, 8 spell/trap kind, 9 limit) */
int dd_sel_key_of(int i, int id, int key)
{
    DdSel *s = &dd_sel;
    int a;

    switch (key) {
    case 0:
        return s->reverse ? 0x200 - i : i;
    case 1:
        return CARD_GetNameSort(id);
    case 2:
        return CARD_GetFrame(id);
    case 9:
        return CARD_GetLimitation(id);
    }
    switch (CARD_GetFrame(id)) {
    case 7:
        if (key != 8)
            break;
        return dd_sel_trap_order[CARD_GetIcon(id)];
    case 8:
        if (key != 8)
            break;
        return dd_sel_spell_order[CARD_GetIcon(id)];
    default:
        switch (key) {
        case 3:
            return 0xFFFF - CARD_GetLevel(id);
        case 4:
            a = CARD_GetAtk(id);
            if (a == 0xFFFF)
                a = 0x10000;
            else
                a = 0xFFFF - a;
            return a;
        case 5:
            a = CARD_GetDef(id);
            if (a == 0xFFFF)
                a = 0x10000;
            else
                a = 0xFFFF - a;
            return a;
        case 6:
            return CARD_GetType(id);
        case 7:
            return CARD_GetAttr(id);
        }
    }
    return 0xFFFF7FFF;
}

int dd_sel_cmp_down(const void *pa, const void *pb)
{
    const DdSelKey *a = pa;
    const DdSelKey *b = pb;

    if (a->key == b->key) {
        if (a->idx < b->idx)
            return -1;
        if (b->idx < a->idx)
            return 1;
    } else {
        if (a->key == 0xFFFF7FFF)
            return 1;
        if (b->key == 0xFFFF7FFF)
            return -1;
        if (b->key > a->key)
            return -1;
        if (a->key > b->key)
            return 1;
    }
    return 0;
}

int dd_sel_cmp_up(const void *pa, const void *pb)
{
    const DdSelKey *a = pa;
    const DdSelKey *b = pb;

    if (a->key == b->key) {
        if (a->idx > b->idx)
            return -1;
        if (b->idx > a->idx)
            return 1;
    } else {
        if (a->key == 0xFFFF7FFF)
            return 1;
        if (b->key == 0xFFFF7FFF)
            return -1;
        if (b->key > a->key)
            return 1;
        if (a->key > b->key)
            return -1;
    }
    return 0;
}

int dd_sel_can_accept(void)
{
    DdSel *s = &dd_sel;

    if (dd_sel.min == 0 && s->max == 0)
        return 1;
    if (s->n_picked >= s->min)
        return 1;
    return 0;
}

void dd_sel_open_opts(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;
    MenuItemDef *ld = &dd_sel.list.def;

    dd_sel_build_opts();
    func_08825B9C(w);
    d->pad_t = 2;
    d->pad_b = 2;
    d->pad_l = 2;
    d->pad_r = 2;
    d->title = 0;
    w->cancel_blocked = 0;
    w->style = 2;
    d->show_title = 0;
    w->count = dd_sel.n_opts;
    w->draw_item = (MenuDrawItemFn)dd_sel_opts_draw_item;
    w->rows = dd_sel.n_opts;
    w->item_w = dd_sel.opts_w + 0x12;
    w->item_h = 0x11;
    YgSelWnd_Init(w);
    d->tab = 1;
    d->tab_x = d->w / 2;
    d->x = ld->x + ld->w / 2 - d->w / 2;
    d->y = ld->y + ld->h - 0x1E - d->h;
    YgSys_SndPlaySE(0x6216);
}

void dd_sel_sub_reset2(void)
{
    YgSelWnd_Term(&dd_sel.sub);
}

/* 0 open, 1 closed, 2 sort, 3 filter */
int dd_sel_opts_update(void)
{
    DdSel *s = &dd_sel;
    int r = YgSelWnd_Cont(&dd_sel.sub);
    int ret;

    if (r == -1)
        return 0;
    ret = 1;
    if (r != -2) {
        switch (s->opts[r]) {
        case 0:
            dd_mode_set_card(s->ids[s->order[s->list.scroll + s->list.cursor]]);
            dd_mode_push(5);
            dd_mode_set_flag(0x31);
            break;
        case 1:
            ret = 2;
            break;
        case 2:
            ret = 3;
            break;
        case 3:
            opt_open();
            break;
        case 4:
            hl_open();
            break;
        }
    }
    dd_sel_sub_reset2();
    return ret;
}

void *dd_sel_sub_draw2(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

void *dd_sel_opts_draw_item(void *dl, int i, int x, int y)
{
    DdSelOpt *o = &dd_sel_opts[dd_sel.opts[(unsigned short)i]];
    unsigned int *list = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    unsigned short *t;

    list = EhPckt_GuTexFilter(list, 0, 1);
    list = EhGimPckt_SetTextureSimple(list, dd_gim_get(0x40005));
    list = EhPckt_GuSpriteMode(list, 0xD, 0xD, 0xD, 0xD);
    list = EhPckt_GuDrawSprite(list, x, y + 1, 0, o->u, o->v, 0, 0);
    YgFont_SetSize(0xC, 0xC);
    t = dd_text(o->text);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLine64((x + 0xF) << 6, (y + 1) << 6, (0x1E0 - (x + 0xF)) << 6, t);
    return YgFont_GetEhPckt();
}

/* entries of the options window: card info (when the card is known), sort, filter, ... */
void dd_sel_build_opts(void)
{
    DdSel *s = &dd_sel;
    int n = 0;
    int id, w;

    if (dd_sel.done == 0) {
        id = s->order[s->list.scroll + s->list.cursor];
        dv_0884C8E4(id);
        if (!(duel_0884C830(id) > 0) == 0) {
            s->opts[n] = 0;
            n++;
        }
    }
    s->opts[n++] = 1;
    s->opts[n++] = 2;
    if (dd_is_tag_duel() == 0)
        s->opts[n++] = 3;
#if VERSION == VERSION_JP
    if (dd_is_tag_duel() == 0 && YgSys_IsNetActive() == 0)
#else
    if (hl_allowed() != 0)
#endif
        s->opts[n++] = 4;
    s->n_opts = n;
    s->opts_w = 0;
    YgFont_SetSize(0xC, 0xC);
    for (n = 0; n < s->n_opts; n++) {
        w = YgFont_GetStrWidth(dd_text(dd_sel_opts[s->opts[n]].text)) >> 6;
        if (w > s->opts_w)
            s->opts_w = w;
    }
}

/* entries passing filter (0 all, else the attribute icon of dd_sel_filter_icon) */
int dd_sel_filter(int *out, int n, int filter)
{
    DdSel *s = &dd_sel;
    int want, k, i;

    if (filter == 0) {
        for (i = 0; i < n; i++)
            out[i] = i;
        return n;
    }
    want = dd_sel_filter_icon[filter];
    k = 0;
    for (i = 0; i < n; i++) {
        int a = CARD_GetFrame(s->ids[i]);
        if (a == want) {
            out[k] = i;
            k++;
        }
    }
    return k;
}


void dd_sel_open_filter(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;

    func_08825B9C(w);
    d->title = dd_text(0x42);
    w->cancel_blocked = 0;
    w->style = 3;
    w->count = 7;
    w->rows = 7;
    w->draw_item = (MenuDrawItemFn)dd_sel_filter_draw_item;
    w->item_h = 0x11;
    w->item_w = 0x11;
    YgSelWnd_Init(w);
    d->x = 0xF0;
    d->y = 0x32;
    memcpy(dd_sel.saved, dd_sel.order, dd_sel.n << 2);
    dd_sel.filter_saved = dd_sel.filter;
    YgSys_SndPlaySE(0x6216);
}

int dd_sel_filter_update(void)
{
    MenuWidget *w = &dd_sel.sub;
    DdSel *s = &dd_sel;
    int r = YgSelWnd_Cont(w);
    int f;
    int changed;

    if (r == -1) {
        changed = 0;
        f = w->scroll + w->cursor;
        if (s->filter != f) {
            s->filter = f;
            changed = 1;
        }
        if (changed) {
            s->n = dd_sel_filter(s->filt, s->n_all, s->filter);
            memcpy(s->order, s->filt, s->n << 2);
            dd_sel_sort(s->order, s->n, s->key, s->dir);
            s->list.count = s->n;
            if (s->list.scroll + s->list.cursor >= s->list.count) {
                s->list.scroll = 0;
                s->list.cursor = 0;
            }
        }
        return 0;
    }
    if (r == -2) {
        s->n = dd_sel_filter(s->filt, s->n_all, s->filter_saved);
        memcpy(s->order, s->filt, s->n << 2);
        dd_sel_sort(s->order, s->n, s->key, s->dir);
        s->list.count = s->n;
        s->filter = s->filter_saved;
        if (s->list.scroll + s->list.cursor >= s->list.count) {
            s->list.scroll = 0;
            s->list.cursor = 0;
        }
    }
    dd_sel_sub_reset();
    return 1;
}

void *dd_sel_sub_draw3(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

void *dd_sel_filter_draw_item(void *dl, int i, int x, int y)
{
    void *gim;

    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    gim = dd_gim_get(0x40006);
    if (gim != 0)
        dl = EhGimPckt_SetTextureSimple(dl, gim);
    return dd_sel_draw_filter_icon(dl, x, y, (unsigned short)i);
}

unsigned int *dd_sel_draw_filter_icon(unsigned int *list, int x, int y, int f)
{
    list = EhPckt_GuSpriteMode(list, 0x11, 0x11, 0x11, 0x11);
    return EhPckt_GuDrawSprite(list, x, y, 0, dd_sel_filter_uv[f].u, dd_sel_filter_uv[f].v, 0, 0);
}
