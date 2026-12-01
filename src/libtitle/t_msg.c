// @range 0x0880C0F0-0x0880C998
/* The message window of the title (tmsg): a system menu frame with up to three lines of text laid out
   by the font layer, the line positions and the text pagination. */
#include "libtitle.h"

void tmsg_reset(int x, int unused, int size, int a, int style);
void tmsg_set_size(int size);
void tmsg_set_text(unsigned short *text, int b);
void tmsg_mark_done(void);
void tmsg_create(void);
void tmsg_layout(void);
void tmsg_place(void);
unsigned short tmsg_font_begin(void);
void tmsg_font_end(unsigned short flags);
void tmsg_paginate(void);

void tmsg_init(void *heap, int x, int w, int size, int a, int style)
{
    memset(&tmsg, 0, sizeof(tmsg));
    tmsg.heap = heap;
    tmsg.x = x;
    tmsg.w0 = w;
    tmsg.size = size;
    tmsg.u0ec = a;
    tmsg.style = style;
    tmsg_create();
}

void tmsg_reset(int x, int unused, int size, int a, int style)
{
    TMsgWin *const m = &tmsg;
    float f;

    tmsg.nlines = 0;
    tmsg.text = 0;
    tmsg.speed = YgSys_GetMessageSpeed();
    tmsg.u0ec = a;
    tmsg.style = style;
    memset(tmsg.line, 0, sizeof(tmsg.line));
    tmsg.u13c = 0;
    tmsg.pos = 0;
    tmsg.u148 = 0;
    tmsg.u14c = 0;
    tmsg.u150 = 0;
    tmsg.u154 = 0;
    tmsg.wide = 0;
    f = x;
    tmsg.fy2 = 300.0f;
    tmsg.fx2 = f;
    tmsg.fx3 = f;
    tmsg.fy3 = 210.0f;
    tmsg.fx = f;
    tmsg.fy = 300.0f;
    tmsg.def.x = x;
    if (YgSys_GetSaleZone() == 0) {
        m->nlines = 2;
        m->wide = 1;
    } else {
        m->wide = 0;
        m->nlines = 3;
    }
    tmsg_set_size(size);
    tmsg_set_text(0, 0);
    tmsg_place();
    m->done = 0;
}

void tmsg_free(void)
{
    tmsg.u15c = 0;
    ygBasicWindow_Term(&tmsg.menu);
    memset(&tmsg, 0, sizeof(tmsg));
}

void tmsg_set_size(int size)
{
    MenuItemDef *const d = &tmsg.def;

    d->font_size = size;
    d->title_font_size = size;
}

void tmsg_set_text(unsigned short *text, int b)
{
    MenuItemDef *const d = &tmsg.def;
    TMsgWin *m;

    d->show_title = b != 0;
    tmsg.u148 = 0;
    tmsg.u14c = 0;
    tmsg.u150 = 0;
    tmsg.u154 = 0;
    tmsg.u144 = 0;
    d->title = (unsigned short *)b;
    (m = &tmsg)->text = text;
    tmsg_layout();
    tmsg_paginate();
    if (m->done == 0)
        tmsg_mark_done();
}

void tmsg_mark_done(void)
{
    tmsg.done = 1;
}

void tmsg_create(void)
{
    MenuItemDef *const d = &tmsg.def;

    ygBasicWindow_Init(&tmsg.menu, tmsg.heap);
    memset(d, 0, sizeof(*d));
    d->visible = 1;
    d->auto_title = 1;
    d->font_flag4 = 1;
    d->style = tmsg.style;
    d->style2 = 2;
    d->pad_t = 2;
    d->show_title = 0;
    d->x = tmsg.x;
    d->y = 210;
    d->text = 0;
    d->title = 0;
    d->w = tmsg.w0;
    d->h = 60;
    d->color = 0xFFFFFFFF;
    d->title_color = 0xFFFFFFFF;
    d->font_size = tmsg.size;
    d->text_color = 0xFF000000;
    d->pad_l = 4;
    d->title_font_size = tmsg.size;
    d->pad_r = 20;
    ygBasicWindow_Create(&tmsg.menu, d);
    tmsg_reset(tmsg.x, tmsg.w0, tmsg.size, tmsg.u0ec, tmsg.style);
}

#if VERSION == VERSION_JP
void tmsg_layout(void)
{
    TMsgWin *const m = &tmsg;
    int i;
    unsigned short flags = tmsg_font_begin();
    int lh;
    int x, y, w, h;

    tmsg.u13c = 0;
    tmsg.pos = 0;
    ygBasicWindow_GetWndStringRect(&tmsg.menu, &tmsg.def, &x, &y, &w, &h);
    tmsg.w = w;
    lh = YgFont_GetStrHeight() >> 6;
    i = 0;
    if (tmsg.nlines > 0) {
        do {
            m->line[i].x = x;
            m->line[i].y = y + i * lh;
            m->line[i].u08 = 0;
            m->line[i].h = lh;
            m->line[i].start = 0;
            if (YgSys_GetSaleZone())
                m->line[i].y += i;
            i++;
        } while (i < m->nlines);
    }
    tmsg_font_end(flags);
}
#else
void tmsg_layout(void)
{
    TMsgWin *const m = &tmsg;
    MenuItemDef *const d = &tmsg.def;
    unsigned short flags = tmsg_font_begin();
    int gap;
    int lh;
    int i;
    int x, y, w, h;


#if VERSION == VERSION_JP
    gap = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        gap = 1;
        break;
    default:
        gap = 3;
        break;
    }
#endif
    m->u13c = 0;
    m->pos = 0;
    ygBasicWindow_GetWndStringRect(&m->menu, d, &x, &y, &w, &h);
    m->w = w;
    lh = YgFont_GetStrHeight() >> 6;
    for (i = 0; i < m->nlines; i++) {
        m->line[i].x = x;
        m->line[i].y = y + i * lh;
        m->line[i].u08 = 0;
        m->line[i].h = lh;
        m->line[i].start = 0;
        if (YgSys_GetSaleZone())
#if VERSION == VERSION_JP
            m->line[i].y += i * 1;
#else
            m->line[i].y += i * gap;
#endif
    }
    tmsg_font_end(flags);
}
#endif

#if VERSION == VERSION_JP
void tmsg_place(void)
{
    TMsgWin *const m = &tmsg;
    int i;
    unsigned short flags = tmsg_font_begin();
    int x, y, w, h;
    int lh;

    tmsg.def.x = tmsg.fx;
    tmsg.def.y = tmsg.fy;
    ygBasicWindow_GetWndStringRect(&tmsg.menu, &tmsg.def, &x, &y, &w, &h);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    i = 0;
    if (tmsg.nlines > 0) {
        do {
            m->line[i].x = x;
            m->line[i].y = y + i * lh;
            if (YgSys_GetSaleZone())
                m->line[i].y += i;
            i++;
        } while (i < m->nlines);
    }
    tmsg_font_end(flags);
}
#else
void tmsg_place(void)
{
    TMsgWin *const m = &tmsg;
    MenuItemDef *const d = &tmsg.def;
    unsigned short flags = tmsg_font_begin();
    int x, y, w, h;
    int lh;
    int i;
    int gap;

#if VERSION == VERSION_JP
    gap = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        gap = 1;
        break;
    default:
        gap = 3;
        break;
    }
#endif
    m->def.x = m->fx;
    m->def.y = m->fy;
    ygBasicWindow_GetWndStringRect(&m->menu, d, &x, &y, &w, &h);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    for (i = 0; i < m->nlines; i++) {
        m->line[i].x = x;
        m->line[i].y = y + i * lh;
        if (YgSys_GetSaleZone())
#if VERSION == VERSION_JP
            m->line[i].y += i * 1;
#else
            m->line[i].y += i * gap;
#endif
    }
    tmsg_font_end(flags);
}
#endif

/* sets the font state of the window; returns the previous flags */
unsigned short tmsg_font_begin(void)
{
    TMsgWin *const m = &tmsg;
    MenuItemDef *const d = &tmsg.def;
    unsigned short flags = YgFont_GetDrawOption();
    int gap;

#if VERSION == VERSION_JP
    gap = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        gap = 1;
        break;
    default:
        gap = 3;
        break;
    }
#endif
    if (YgSys_GetSaleZone() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetRubyCharFlg(m->wide);
    } else {
        YgFont_SetWordSeparateFlg(1);
        YgFont_SetRubyCharFlg(0);
    }
    YgFont_SetChColorFlg(1);
    YgFont_SetSize(d->font_size, d->font_size);
    YgFont_SetShadowFlg(d->font_flag4);
    YgFont_SetDefaultColor(d->text_color);
    YgFont_SetLinePitch(gap << 6);
    return flags;
}

void tmsg_font_end(unsigned short flags)
{
    YgFont_SetDrawOption(flags);
    YgFont_SetLinePitch(0);
}

/* how many characters of the text fit on each line from the current position */
void tmsg_paginate(void)
{
    TMsgWin *const m = &tmsg;
    TMsgLine *l;
#if VERSION == VERSION_JP
    int pos;
    int i;
    unsigned short flags;
#else
    unsigned short flags;
    int pos;
    int i;
#endif
    unsigned int end;

    if (tmsg.text == 0)
        return;
    flags = tmsg_font_begin();
    YgFont_SetDefaultColor(0);
    for (i = 0, pos = m->pos; i < m->nlines; i++) {
        m->line[i].start = pos;
        l = &m->line[i];
        l->count = YgFont_PrintBox64(m->line[i].x << 6, m->line[i].y << 6, m->w << 6,
                                      (m->line[i].h + 2) << 6, m->text + pos, -1);
        end = pos + l->count;
#if VERSION >= VERSION_US
        if (end < YgSys_wcslen(m->text) && m->text[end] == ' ')
            l->count++;
#endif
        pos += l->count;
    }
    tmsg_font_end(flags);
}
