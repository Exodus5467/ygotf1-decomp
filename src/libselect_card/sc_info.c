// @range 0x0880D54C-0x0880E64C
// @rodata 0x0881A984-0x0881A9D4
/* The card info strip under the panes (name, icons, level, ATK/DEF, scrolling description), the
   icon wrappers, a button icon with its label, the pane shade, the sort value bubble next to the
   cursor, and the card action menu (opened with Circle). */
#include "libselect_card.h"
#include "menu.h"

typedef struct ScButton {              /* sc_draw_button */
    unsigned short res;                /* resource id of the icon */
    unsigned char u, v;                /* +0x02 */
    unsigned short text;               /* +0x04 strTbl.bin entry */
} ScButton;


void YgFont_SetMatrixFontFlg(int on);
unsigned short *CARD_GetCardDesc(int id);
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText_Simple(int id);
void *YgSys_CardDetail_DrawSimple(void *list, ScScroll *s);
unsigned int YgFont_GetRepresentFontSize(void);
unsigned short sc_cur_index(unsigned short side);
int sc_sort_value(ScEnt *e, unsigned short sort);
unsigned int sc_tab_pos(unsigned short i);
void *sc_draw_type_icon(void *list, unsigned short x, unsigned short y, unsigned short type);
void *sc_draw_attr_icon(void *list, unsigned short x, unsigned short y, unsigned short attr);
void *sc_draw_kind_icon(void *list, unsigned short x, unsigned short y, unsigned short kind);
void *sc_draw_limit_icon(void *list, unsigned short x, unsigned short y, unsigned short n);
void *sc_draw_pack_icon(void *list, unsigned short x, unsigned short y, unsigned short n);
void *sc_action_draw_items(void *list, int x, int y, int w, int h);
void sc_action_step0(void);
void sc_action_step1(void);
void sc_action_step2(void);
void sc_action_step3(void);
void sc_action_step4(void);
void sc_action_step5(void);
int sc_action_close(void);

/* the strip under the panes: the card list's own strip in one-pane modes, else name, icons, level,
   ATK/DEF and the description scrolling sideways */
void *sc_draw_info(void *list, ScCursor *c)
{
    void *r;
    int x;
    int w;
    int x2;
    unsigned short level;

    if (scv.mode < 4) {
        r = YgSys_CardDetail_DrawSimple(list, &scv.cursor.scroll);
        if (c->id == 0)
            return r;
        if (YgSys_IsVisible(c->id))
            r = sc_draw_flag_icon(r, PT(0x7B, 0x87), 2, res_get(0x800A));
    } else {
    if (c->id == 0)
        return list;
    list = sc_draw_kind_icon(list, 0x146, 0x100, CARD_GetAttr(c->id));
    if (CARD_IsMonster(c->id)) {
        list = sc_draw_type_icon(list, 0x158, 0x100, CARD_GetType(c->id));
        level = CARD_GetLevel(c->id);
        list = sc_draw_level(list, PT(0x16B, 0x103), level, 0xFFFFFFFF, res_get(0x8009));
        list = sc_draw_stat(list, (unsigned short)CARD_GetAtk2(c->id) << 16 | 2, PT(0x187, 0x102), 0xC0A, 0xFFFFFFFF, res_get(0x8009));
        list = sc_draw_stat(list, (unsigned short)CARD_GetDef2(c->id) << 16 | 3, PT(0x1B3, 0x102), 0xC0A, 0xFFFFFFFF, res_get(0x8009));
    } else if (CARD_GetIcon(c->id) != 0) {
        list = sc_draw_attr_icon(list, 0x158, 0x100, CARD_GetIcon(c->id));
    }
    if (YgSys_IsVisible(c->id))
        list = sc_draw_flag_icon(list, PT(0x1CE, 0xF5), 2, res_get(0x800A));
    YgFont_SetEhPckt(list);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFF00FFFF);
#if VERSION == VERSION_JP /* JP: no matrix font for the name, the type follows it directly (no fit) */
    YgFont_PrintLine64(0x180, 0x3CC0, 0x6C80, CARD_GetCardName(c->id));
    YgFont_SetDefaultColor(0xFF00FF00);
    x2 = YgFont_GetNextDrawXPos();
    YgFont_PrintLine64(x2, 0x3CC0, 0x6B00 - x2, YgSys_CardDetail_Raw_GetCardTypeText_Simple(c->id));
#else
    if (YgSys_GetLang() != 0)
        YgFont_SetMatrixFontFlg(1);
    YgFont_PrintLine64(0x180, 0x3CC0, 0x6C80, CARD_GetCardName(c->id));
    if (YgSys_GetLang() != 0)
        YgFont_SetMatrixFontFlg(0);
    YgFont_SetDefaultColor(0xFF00FF00);
    x2 = YgFont_GetNextDrawXPos() + 0x40;
    YgFont_PrintLineFit64(x2, 0x3CC0, 0x6B00 - x2, YgSys_CardDetail_Raw_GetCardTypeText_Simple(c->id));
#endif
    list = YgFont_GetEhPckt();
    list = EhPckt_GuScissor(list, 6, 0x100, 0x13D, 0x110);
    list = EhPckt_GuEnable(list, 2);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    if (YgSys_GetLang() != 0)
        YgFont_SetWordSeparateFlg(0);
    x = 0x180 - scv.scroll_pos;
    w = scv.scroll_pos + 0x5500;
    YgFont_PrintLine64(x, 0x4080, w, CARD_GetCardDesc(c->id));
    if (scv.scroll_max > 0) {
        x2 = YgFont_GetNextDrawXPos() + 0x2780;
        if (x2 < w + x)
            YgFont_PrintLine64(x2, 0x4080, w - (x2 - x), CARD_GetCardDesc(c->id));
    }
    if (YgSys_GetLang() != 0)
        YgFont_SetWordSeparateFlg(1);
    list = YgFont_GetEhPckt();
    r = EhPckt_GuDisable(list, 2);
    }
    return r;
}

void *sc_draw_type_icon(void *list, unsigned short x, unsigned short y, unsigned short type)
{
    return sc_draw_icon_a(list, x | y << 16, type, res_get(0x8007));
}

void *sc_draw_attr_icon(void *list, unsigned short x, unsigned short y, unsigned short attr)
{
    return sc_draw_icon_b(list, x | y << 16, attr, res_get(0x8007));
}

void *sc_draw_kind_icon(void *list, unsigned short x, unsigned short y, unsigned short kind)
{
    return sc_draw_icon_c(list, x | y << 16, kind, res_get(0x8007));
}

void *sc_draw_limit_icon(void *list, unsigned short x, unsigned short y, unsigned short n)
{
    return sc_draw_icon_d(list, x | y << 16, n, res_get(0x800A));
}

void *sc_draw_pack_icon(void *list, unsigned short x, unsigned short y, unsigned short n)
{
    return sc_draw_icon_e(list, x | y << 16, n, res_get(0x800A));
}

/* a button icon and its label */
#if VERSION == VERSION_JP /* JP buttons have no colour (t.color stays 0) */
void *sc_draw_button(void *list, ScButton *b, int x, int y)
#elif VERSION >= VERSION_EU
void *sc_draw_button(void *list, ScButton *b, int x, int y, int w, unsigned int color)
#else
void *sc_draw_button(void *list, ScButton *b, int x, int y, unsigned int color)
#endif
{
    ScIconText t;

    memset(&t, 0, sizeof(t));
    t.w = 0x11;
    t.h = 0x11;
    t.u = b->u;
    t.v = b->v;
    t.gim = res_get(b->res);
    t.text = YgSys_GetStrFromResource(res_get(0x8033), b->text);
#if VERSION >= VERSION_US
    t.color = color;
#endif
#if VERSION >= VERSION_EU
    return sc_draw_icon_text(list, &t, x, y, w);
#else
    return sc_draw_icon_text(list, &t, x, y);
#endif
}

/* darkens pane side and tab button tab */
void *sc_draw_shade(void *list, unsigned short side, unsigned short tab)
{
    ScLayout *ly = &scv.pane[side].lay;
    unsigned int pos = sc_tab_pos(tab);

    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, 0x80000000);
    list = EhPckt_GuSpriteMode(list, 0, 0, ly->w, ly->h);
    list = EhPckt_GuDrawSprite(list, ly->x, ly->y, 0, 0, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0, 0, (pos >> 16) & 0xFFFF, 0xF);
    list = EhPckt_GuDrawSprite(list, ly->x + (pos & 0xFFFF), 0x17, 0, 0, 0, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    return EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
}

/* the value of the sort key of the cursor's card, in a bubble beside the scroll bar */
void *sc_draw_detail(void *list)
{
    ScPane *p = &scv.pane[scv.side];
    ScList *l = p->list;
    unsigned short i = sc_cur_index(scv.side);
    ScEnt *e = SC_ENT(l, i);
    int sort = l->sort;
    unsigned int v;
    unsigned int sz;
    int x;
    int w;
    int r;
    int h;
    int cols;
    int hh;
    int y;
    int rows;
    int lw;

    if (e == 0)
        return list;
    v = sc_sort_value(e, sort);
    switch (sort) {
    case 3:
        w = 0x27;
        h = 0x14;
        break;
    case 4:
    case 5:
        w = 0x30;
        h = 0x13;
        break;
    case 1:
        YgFont_SetSize(14, 14);
        sz = YgFont_GetRepresentFontSize();
        sz = (sz >> 16 & 0xFFFF) >> 6;
        w = sz + 13;
        h = sz + 11;
        break;
    case 2:
    case 6:
    case 7:
    case 8:
    case 9:
        w = 0x1B;
        h = 0x1B;
        break;
    }
    hh = p->lay.h - 0x2B;
    y = p->lay.y + 12;
    cols = p->lay.cols;
    rows = (l->count + (cols - 1)) / cols;
    r = i / cols;
    x = p->lay.x + p->lay.w - 10 - w;
    if (rows == 0)
        y += (hh - h) / 2;
    else
        y = y + hh * r / rows - h / 2;
    list = sc_draw_box(list, x, y, w, h, res_get(0x8013));
    if (v == 0xFFFFFFFE)
        return list;
    switch (sort) {
    case 0:
        break;
    case 1: {
        unsigned short ch[2];

        YgFont_SetEhPckt(list);
        YgFont_SetSize(14, 14);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        {
            unsigned char *d = (unsigned char *)ch;
            int n = 4;

            if (d)
                do {
                    *d++ = 0;
                } while (--n);
        }
        ch[0] = CARD_GetTopCharCode(v);
        lw = YgFont_GetStrWidth(ch);
        YgFont_PrintLine64((x + 4 + (w - 9) / 2) * 64 - lw / 2, (y + 4) * 64, w << 6, ch);
        list = YgFont_GetEhPckt();
        break;
    }
    case 2:
        list = sc_draw_limit_icon(list, x + 5, y + 5, sc_kind_icon(v));
        break;
    case 9:
        list = sc_draw_pack_icon(list, x + 5, y + 5, v);
        break;
    case 3:
        list = sc_draw_level(list, PT(x + 5, y + 4), v, 0xFFFFFFFF, res_get(0x8009));
        break;
    case 4:
        if ((int)v > 0)
            v = (int)v / 100 * 100;
        else if (v == 0xFFFFFFFF)
            v = 0xFFFF;
        list = sc_draw_stat(list, (unsigned short)v << 16 | 2, PT(x + 5, y + 4), 0xA09, 0xFFFFFFFF, res_get(0x8009));
        break;
    case 5:
        if ((int)v > 0)
            v = (int)v / 100 * 100;
        else if (v == 0xFFFFFFFF)
            v = 0xFFFF;
        list = sc_draw_stat(list, (unsigned short)v << 16 | 3, PT(x + 5, y + 4), 0xA09, 0xFFFFFFFF, res_get(0x8009));
        break;
    case 8:
        list = sc_draw_attr_icon(list, x + 5, y + 5, v);
        break;
    case 6:
        list = sc_draw_type_icon(list, x + 5, y + 5, v);
        break;
    case 7:
        list = sc_draw_kind_icon(list, x + 5, y + 5, v);
        break;
    }
    return list;
}

/* opens the card action menu on e (or the reduced one on an empty slot) */
void sc_action_open(ScEnt *e)
{
    int n = 7;
    int dy = 8;
    MenuWidget *m;
    MenuItemDef *def;

    sc_action = EhHeap_Alloc(sc.heap, 0x18);
    if (sc_action == 0)
        return;
    memset(sc_action, 0, 0x18);
    sc_action->ent = e;
    if (e == 0) {
        n -= 2;
        dy -= 4;
        sc_action->no_ent = 1;
    }
    sc_action->menu = EhHeap_Alloc(sc.heap, 0x120);
    m = sc_action->menu;
    if (m == 0)
        return;
    def = &m->def;
    memset(m, 0, 0x120);
    def->visible = 1;
    def->style = 0;
    def->y = 0x3A;
    def->color = 0xFFFFFFFF;
    def->auto_size = 1;
    def->font_flag4 = 1;
    def->pad_l = 2;
    def->pad_t = 2;
    def->pad_r = 2;
    def->pad_b = 2;
    def->show_title = 1;
    def->auto_title = 1;
    switch (sc.kind) {
    case 0:
        def->title = YgSys_GetStrFromResource(res_get(0x8033), 0x8F);
        break;
    default:
        def->title = YgSys_GetStrFromResource(res_get(0x8033), 0x90);
        break;
    }
    def->style2 = 2;
    def->title_font_size = 0xC;
    def->title_color = 0xFFFFFFFF;
    def->open_anim = 2;
    def->close_anim = 2;
    m->heap = sc.heap;
    m->no_cancel = 1;
    m->keep_open = 1;
    m->style = 2;
    m->count = n;
    m->item_w = EUV(0xD4, 0xE8);
    m->item_h = 0x13;
    m->draw_all = sc_action_draw_items;
    if (sc.nhist <= 0)
        m->disabled |= 0x40;
    if (scv.pane[scv.side].list->filter == 0)
        m->disabled |= 0x20;
    YgSelWnd_Init(m);
    if (def->w < EUV(0xD4, 0xE8))
        def->w = EUV(0xD4, 0xE8);
    def->h += (short)dy;
    def->x = (0x1E0 - def->w) / 2;
    sc.state = 3;
}

/* state 3 */
int sc_input_action_menu(void)
{
    switch (sc_action->step) {
    case 0:
        sc_action_step0();
        break;
    case 1:
        sc_action_step1();
        break;
    case 2:
        sc_action_step2();
        break;
    case 10:
        return sc_action_close();
    case 3:
        sc_action_step3();
        break;
    case 4:
        sc_action_step4();
        break;
    case 5:
        sc_action_step5();
        break;
    }
    return 0;
}

void *sc_draw_action_menu(void *list)
{
    menu_draw(&list, sc_action->menu);
    if (sc_action->sub != 0)
        menu_draw(&list, sc_action->sub);
    return list;
}
