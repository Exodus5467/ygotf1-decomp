// @range 0x088621A0-0x08862A60
/* Duel help index: a second list window (entries first..last of a table pack) whose items are
   either a heading (marker entry 3 at the start of the text) or a bulleted line (entry 4 as
   bullet), with a frame that follows the list and a scrollbar. */
#include "region.h"
#include "dd_duelui.h"

typedef struct HelpIndex {             /* 0x08C5B56C, 0x118 */
    int state;                         /* 0x000 */
    void *heap;                        /* 0x004 */
    void *frame_gim;                   /* 0x008 */
    void *parts_gim;                   /* 0x00C */
    void *texts;                       /* 0x010 */
    void *pack;                        /* 0x014 */
    DdList list;                       /* 0x018 */
    Menu menu;                         /* 0x04C */
    MenuItemDef def;                   /* 0x098 */
    int first;                         /* 0x110 */
    int last;                          /* 0x114 */
} HelpIndex;

extern HelpIndex help_index;

unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
void *ui_nine_patch(void *dl, int x, int y, int u, int v, int cw, int ch, int w, int h, int sx, int sy);
void *ui_rect(void *dl, int x, int y, int w, int h, unsigned int color);
void *ui_panel(void *dl, void *gim, int x, int y, int w, int h, unsigned int color);
void *ui_panel_pulse(void *dl, void *gim, int x, int y, int w, int h, unsigned int color, int t);
void *ui_scrollbar(void *dl, void *gim, int x, int y, int h, int total, int scroll, int len, int on);

void hidx_reset(int first, int last);
void *hidx_draw_bg(void *dl, int x, int y, int w, int h);
void *hidx_draw_item(void *dl, int i, int x, int y, int w, int h);
void *hidx_draw_item_bg(void *dl, int i, int x, int y, int w, int h);
void *hidx_draw_cursor(void *dl, int x, int y, int w, int h);
int hidx_item_h(int i, int w);
void *hidx_scrollbar(void *dl, int x, int y, int h, int total, int scroll);
void hidx_font(void);
int hidx_is_heading(unsigned short *text);

void hidx_init(void *heap, void *frame_gim, void *parts_gim, void *texts, void *pack, int first, int last)
{
    DdList *l = &help_index.list;
    MenuItemDef *d = &help_index.def;

    memset(&help_index, 0, sizeof(help_index));
    help_index.texts = texts;
    help_index.pack = pack;
    help_index.heap = heap;
    help_index.frame_gim = frame_gim;
    help_index.parts_gim = parts_gim;
    ygBasicWindow_Init(&help_index.menu, heap);
    memset(d, 0, sizeof(*d));
    d->visible = 1;
    d->color = 0xFFFFFFFF;
    d->style = 0;
    ygBasicWindow_Create(&help_index.menu, d);
    memset(l, 0, sizeof(*l));
    l->pad_t = 1;
    l->no_cancel = 1;
    l->no_accept = 1;
    l->x = 7;
    l->y = 31;
    l->w = 191;
    l->h = 205;
    l->pad_b = 2;
    l->pad_r = 16;
    l->draw_bg = hidx_draw_bg;
    l->draw_item = hidx_draw_item;
    l->draw_item_bg = hidx_draw_item_bg;
    l->draw_cursor = hidx_draw_cursor;
    l->item_h = hidx_item_h;
    l->pad_l = 0;
    list_reset(l);
    hidx_reset(first, last);
}

void hidx_reset(int first, int last)
{
    DdList *l = &help_index.list;

    help_index.state = 0;
    help_index.first = first;
    l->count = last - first + 1;
    l->cursor = 0;
    help_index.last = last;
}

void hidx_update(void)
{
    list_layout(&help_index.list);
}

void *hidx_draw(void *dl)
{
    return list_draw(dl, &help_index.list);
}

void hidx_term(void)
{
    list_term(&help_index.list);
    ygBasicWindow_Term(&help_index.menu);
    memset(&help_index, 0, sizeof(help_index));
}

void hidx_set_active(int on)
{
    list_set_active(&help_index.list, on);
}

int hidx_cursor(void)
{
    return list_cursor(&help_index.list);
}

void hidx_set_cursor(int c)
{
    list_set_cursor(&help_index.list, c);
}

void *hidx_draw_bg(void *dl, int x, int y, int w, int h)
{
    DdList *l = &help_index.list;

    return hidx_scrollbar(dl, 185, 32, 205, l->scroll, l->total);
}

void *hidx_draw_item(void *dl, int i, int x, int y, int w, int h)
{
    unsigned short buf[0x100];
    HelpIndex *hi = &help_index;
    unsigned short *text = YgSys_GetStrFromResource(help_index.texts, i + help_index.first);
    int heading = hidx_is_heading(text);
    unsigned short *mark;
    int mw;

    hidx_font();
    YgFont_SetEhPckt(dl);
    if (heading) {
        mark = YgSys_GetStrFromResource(hi->pack, 3);
        mw = sceVfpuScalarCeil((float)YgFont_GetStrWidth(mark) / 64.0f);
        YgSys_wcscpy(buf, text + 1);
        YgFont_PrintLine64(x << 6, (y + 1) << 6, (480 - x) << 6, mark);
        YgFont_PrintBox64((x + mw) << 6, (y + 1) << 6, (w - mw + VER(0, 1)) << 6, (h + VER(0, 1)) << 6, buf, -1);
    } else {
        mark = YgSys_GetStrFromResource(hi->pack, 4);
        mw = sceVfpuScalarCeil((float)YgFont_GetStrWidth(mark) / 64.0f);
        YgFont_PrintLine64(x << 6, (y + 1) << 6, (480 - x) << 6, mark);
        YgFont_PrintBox64((x + mw) << 6, (y + 1) << 6, (w - mw + VER(0, 1)) << 6, (h + VER(0, 1)) << 6, text, -1);
    }
    return YgFont_GetEhPckt();
}

void *hidx_draw_item_bg(void *dl, int i, int x, int y, int w, int h)
{
    HelpIndex *hi = &help_index;

    if (hidx_is_heading(YgSys_GetStrFromResource(help_index.texts, i + help_index.first))) {
        dl = EhPckt_GuAmbientColor(dl, 0xFF8DB6C5);
        dl = EhPckt_GuBlendFunc(dl, 0, 2, 3, 0, 0);
        dl = EhPckt_GuEnable(dl, 4);
        dl = EhPckt_GuTexFilter(dl, 0, 0);
        dl = EhPckt_GuEnable(dl, 9);
        dl = EhGimPckt_SetTextureSimple(dl, hi->parts_gim);
        dl = ui_nine_patch(dl, x, y + 1, 0, 0x70, 11, 11, w, h - 1, 1, 1);
    }
    return ui_rect(dl, x, y + h - 1, w, 1, 0xFF879FA5);
}

void *hidx_draw_cursor(void *dl, int x, int y, int w, int h)
{
    HelpIndex *hi = &help_index;

    if (help_index.list.active)
        return ui_panel_pulse(dl, hi->parts_gim, x, y + 1, w, h - 1, 0, *EhGe_GetInfo());
    return ui_panel(dl, hi->parts_gim, x, y, w, h - 1, 0);
}

void *hidx_scrollbar(void *dl, int x, int y, int h, int total, int scroll)
{
    MenuItemDef *d = &help_index.def;

    d->w = 13;
    d->h = h - 1;
    d->x = x;
    d->y = y;
    ygBasicWindow_Draw(&dl, &help_index.menu);
    dl = ui_scrollbar(dl, help_index.frame_gim, x + 2, y + 6, h - 11, total, scroll, h - 3, help_index.list.active);
    return dl;
}

int hidx_item_h(int i, int w)
{
    unsigned short *text = YgSys_GetStrFromResource(help_index.texts, i + help_index.first);
    unsigned short *mark = YgSys_GetStrFromResource(help_index.pack, 3);
    int mw;

    hidx_font();
    mw = sceVfpuScalarCeil((float)YgFont_GetStrWidth(mark) / 64.0f);
#if VERSION >= VERSION_EU
    text = hidx_is_heading(text) ? text + 1 : text;
    return (float)YgFont_GetStrBoxHeight((w - mw + 1) << 6, text) / 64.0f;
#endif
    return sceVfpuScalarCeil((float)YgFont_GetStrBoxHeight((w - mw + VER(0, 1)) << 6, text) / 64.0f);
}

#if VERSION == VERSION_JP
void hidx_font(void)
{
    YgFont_SetRubyCharFlg(1);
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFF000000);
    if (YgSys_GetSaleZone() == 0)
        YgFont_SetJpnTabooFlg(1);
    else
        YgFont_SetWordSeparateFlg(1);
}
#else
void hidx_font(void)
{
    if (YgSys_GetSaleZone() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetRubyCharFlg(1);
    } else {
        YgFont_SetWordSeparateFlg(1);
        YgFont_SetRubyCharFlg(0);
    }
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFF000000);
}
#endif

/* a heading starts with the marker character of entry 3 */
int hidx_is_heading(unsigned short *text)
{
    unsigned short *mark = YgSys_GetStrFromResource(help_index.pack, 3);

    return *text == *mark;
}
