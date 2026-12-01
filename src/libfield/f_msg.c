// @range 0x08815FD8-0x08817218
// @rodata 0x08838AE0-0x08838AFC
/* The message window of the field (field_msg; libtitle's tmsg is a trimmed copy): a system menu frame
   sliding in and out, up to three lines typed at the text speed of the options, the pages, the
   "next" cursor and the input that skips or advances the text. */
#include "libfield.h"

int YgSys_IsExtra(unsigned int bit);
unsigned short YgSys_GetAssignButton(int flag);
int YgSys_GetMessageSpeed(void);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);

void fmsg_create(void);
void fmsg_blink_tick(void);
void fmsg_type(void);
void fmsg_layout(void);
void fmsg_place(void);
void fmsg_sprite(void **list, int x, int y, int z, int u, int v, int w, int h, int frame);
unsigned short fmsg_font_begin(void);
void fmsg_font_end(unsigned short flags);
void fmsg_paginate(void);

const int fmsg_speeds[3] = { 10, 20, 480 };  /* characters per frame by text speed */
const struct {
    short u, v, w, h;
    int dx, dy;
} fmsg_cursor_spr = { 0x38, 0x4A, 14, 14, -20, -20 };

void fmsg_init(void *heap, int x, int w, int size, int input, int style)
{
    memset(&field_msg, 0, sizeof(field_msg));
    field_msg.heap = heap;
    field_msg.x = x;
    field_msg.w0 = w;
    field_msg.size = size;
    field_msg.input = input;
    field_msg.style = style;
    fmsg_create();
}

void fmsg_reset(int x, int w, int size, int input, int style)
{
    FieldMsg *const m = &field_msg;
    float f;

    field_msg.nlines = 0;
    field_msg.text = 0;
    field_msg.speed = YgSys_GetMessageSpeed();
    field_msg.input = input;
    field_msg.style = style;
    memset(field_msg.line, 0, sizeof(field_msg.line));
    field_msg.cur = 0;
    field_msg.pos = 0;
    field_msg.all = 0;
    field_msg.done = 0;
    field_msg.more = 0;
    field_msg.typed = 0;
    field_msg.wide = 0;
    f = x;
    field_msg.from.y = 300.0f;
    field_msg.from.x = f;
    field_msg.to.x = f;
    field_msg.to.y = 210.0f;
    field_msg.pos2.x = f;
    field_msg.pos2.y = 300.0f;
    field_msg.def.x = x;
    if (YgSys_GetSaleZone() == 0) {
        m->nlines = 2;
        m->wide = 1;
    } else {
        m->wide = 0;
        m->nlines = 3;
    }
    fmsg_set_size(size);
    fmsg_set_text(0, 0);
    fmsg_place();
    m->state = 0;
}

void fmsg_free(void)
{
    field_msg.cursor = 0;
    ygBasicWindow_Term(&field_msg.menu);
    memset(&field_msg, 0, sizeof(field_msg));
}

int fmsg_update(void)
{
    FieldMsg *const m = &field_msg;
    unsigned int trig = EhPad_Get()->b.trig;
    int skip;
    int i;

    switch (field_msg.speed = YgSys_GetMessageSpeed(), field_msg.state) {
    case 0:
        break;
    case 1:
        vec2_lerp(&m->pos2, &m->from, &m->to, m->t);
        if (m->t >= 1.0f) {
            m->state = 2;
        } else {
            m->t = m->t + (0.1f + 0.1f * m->t);
            if (m->t > 1.0f)
                m->t = 1.0f;
        }
        break;
    case 2:
        if (m->speed == 2) {
            for (i = 0; i < m->nlines; i++)
                fmsg_type();
        } else {
            fmsg_type();
        }
        fmsg_blink_tick();
        if (m->input != 0) {
            if (YgSys_IsExtra(7) && (EhPad_Get()->b.down & 0x200) && (EhPad_Get()->b.down & YgSys_GetAssignButton(0)) &&
                *EhGe_GetInfo() % 3 == 0)
                skip = 1;
            else
                skip = 0;
            if (m->lock == 0 && ((trig & YgSys_GetAssignButton(0)) || skip)) {
                if (m->all) {
                    if (m->done == 0) {
                        m->done = 1;
                        YgSys_SndPlaySE(0x6219);
                    }
                } else if (m->more) {
                    fmsg_layout();
                    m->pos = m->typed;
                    fmsg_paginate();
                    m->more = 0;
                    m->page++;
                    YgSys_SndPlaySE(0x6219);
                } else {
                    for (i = 0; i < m->nlines; i++) {
                        m->line[m->cur].shown += fmsg_speeds[2];
                        fmsg_type();
                        if (m->all || m->more)
                            break;
                    }
                }
            }
        }
        if (m->text == 0)
            m->done = 1;
        break;
    case 3:
        vec2_lerp(&m->pos2, &m->from, &m->to, m->t);
        if (m->t <= 0.0f) {
            m->state = 0;
        } else {
            m->t = m->t - (0.1f + 0.1f * m->t);
            if (m->t < 0.0f)
                m->t = 0.0f;
        }
        break;
    }
    if (m->state != 0)
        fmsg_place();
    return m->done;
}

#if VERSION == VERSION_JP
extern unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
void fmsg_draw(void **list)
{
    FieldMsg *const m = &field_msg;
    MenuItemDef *const d = &field_msg.def;
    unsigned short flags;
    FieldMsgLine *l;
    int i;
    int y;
    int h;
    int off;
    int adj;
    float fh;
    int x, yy, w, hh;

    if (field_msg.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw(list, &m->menu);
    if (m->text != 0) {
        flags = fmsg_font_begin();
        for (i = 0; i <= m->cur; i++) {
            l = &m->line[i];
            if (l->shown > 0) {
                if (l->y < 0x110) {
                    *list = EhPckt_GuScissor(*list, l->x, l->y, l->shown + 1,
                                             l->y + l->h + 1 < 0x110 ? l->h + 1 : 0x110 - l->y);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (l->y < 0x110) {
                    fh = YgFont_GetStrHeight() / 64.0f;
                    off = (int)(m->page * ((1.0f + fh) * m->nlines));
                    adj = -off;
                    ygBasicWindow_GetWndStringRect(&m->menu, &m->def, &x, &yy, &w, &hh);
                    if (off > 0)
                        adj = -((unsigned short)YgFont_GetStrBoxSize(w << 6, (off + 2) << 6, m->text) >> 6);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x << 6, (yy + adj) << 6, w << 6, 0x4400, m->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        fmsg_font_end(flags);
    }
    if (m->input != 0 && fmsg_waiting() == 0 && fmsg_moving() == 0 && m->cursor != 0) {
        int cy = d->x + d->w;
        int ch = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, m->cursor);
        fmsg_sprite(list, cy + fmsg_cursor_spr.dx, ch + fmsg_cursor_spr.dy, 0, fmsg_cursor_spr.u, fmsg_cursor_spr.v,
                    fmsg_cursor_spr.w, fmsg_cursor_spr.h, (m->blink / 10) & 1);
    }
}
#else
void fmsg_draw(void **list)
{
    FieldMsg *const m = &field_msg;
    MenuItemDef *const d = &field_msg.def;
    unsigned short flags;
    FieldMsgLine *l;
    int i;
    int gap;
    int y;
    int h;
    int off;
    float fh;
    int x, yy, w, hh;

    if (field_msg.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw(list, &m->menu);
    if (m->text != 0) {
        flags = fmsg_font_begin();
        for (i = 0; i <= m->cur; i++) {
            l = &m->line[i];
            switch (YgSys_GetSaleZone()) {
            default:
                gap = 3;
                y = l->y - 2;
                h = l->h + 4;
                break;
            case 0:
            case 1:
                y = l->y;
                gap = 1;
                h = l->h + 1;
                break;
            }
            if (l->shown > 0) {
                if (y < 0x110) {
                    h = y + h < 0x110 ? h : 0x110 - y;
                    *list = EhPckt_GuScissor(*list, l->x, y, l->shown + 1, h);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (y < 0x110) {
                    fh = YgFont_GetStrHeight() / 64.0f;
                    off = -(int)(m->page * (m->nlines * (fh + gap)));
                    ygBasicWindow_GetWndStringRect(&m->menu, &m->def, &x, &yy, &w, &hh);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x << 6, (yy + off) << 6, w << 6, 0x4400, m->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        fmsg_font_end(flags);
    }
    if (m->input != 0 && fmsg_waiting() == 0 && fmsg_moving() == 0 && m->cursor != 0) {
        y = d->x + d->w;
        h = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, m->cursor);
        fmsg_sprite(list, y + fmsg_cursor_spr.dx, h + fmsg_cursor_spr.dy, 0, fmsg_cursor_spr.u, fmsg_cursor_spr.v,
                    fmsg_cursor_spr.w, fmsg_cursor_spr.h, (m->blink / 10) & 1);
    }
}
#endif

int fmsg_done(void)
{
    return field_msg.done;
}

void fmsg_set_cursor(void *gim)
{
    field_msg.cursor = gim;
}

MenuItemDef *fmsg_def(void)
{
    return &field_msg.def;
}

Vec2 *fmsg_pos(void)
{
    return &field_msg.pos2;
}

void fmsg_lock(int on)
{
    field_msg.lock = on;
}

void fmsg_set_size(int size)
{
    MenuItemDef *const d = &field_msg.def;

    d->font_size = size;
    d->title_font_size = size;
}

void fmsg_set_input(int on)
{
    field_msg.input = on;
}

void fmsg_set_text(unsigned short *text, int title)
{
    MenuItemDef *const d = &field_msg.def;
    FieldMsg *m;

    d->show_title = title != 0;
    field_msg.all = 0;
    field_msg.done = 0;
    field_msg.more = 0;
    field_msg.typed = 0;
    field_msg.page = 0;
    d->title = (unsigned short *)title;
    (m = &field_msg)->text = text;
    fmsg_layout();
    fmsg_paginate();
    if (m->state == 0)
        fmsg_open();
}

void fmsg_open(void)
{
    field_msg.state = 1;
}

void fmsg_close(void)
{
    field_msg.state = 3;
}

int fmsg_active(void)
{
    return field_msg.state != 0;
}

int fmsg_waiting(void)
{
    FieldMsg *m = &field_msg;

    if (m->all)
        return 0;
    if (m->more)
        return 0;
    if (m->text == 0)
        return 0;
    return m->state == 2;
}

int fmsg_moving(void)
{
    switch (field_msg.state) {
    case 1:
    case 3:
        return 1;
    }
    return 0;
}

void fmsg_create(void)
{
    MenuItemDef *d = &field_msg.def;

    ygBasicWindow_Init(&field_msg.menu, field_msg.heap);
    memset(d, 0, 0x78);
    d->visible = 1;
    d->auto_title = 1;
    d->font_flag4 = 1;
    d->style = field_msg.style;
    d->style2 = 2;
    d->pad_t = 2;
    d->show_title = 0;
    d->x = field_msg.x;
    d->y = 210;
    d->w = field_msg.w0;
    d->text = 0;
    d->title = 0;
    d->h = 60;
    d->color = 0xFFFFFFFF;
    d->title_color = 0xFFFFFFFF;
    d->font_size = field_msg.size;
    d->text_color = 0xFF000000;
    d->pad_l = 4;
    d->title_font_size = field_msg.size;
    d->pad_r = 20;
    ygBasicWindow_Create(&field_msg.menu, d);
    fmsg_reset(field_msg.x, field_msg.w0, field_msg.size, field_msg.input, field_msg.style);
}

void fmsg_blink_tick(void)
{
    FieldMsg *const m = &field_msg;

    if (fmsg_waiting() == 0)
        m->blink++;
}

void fmsg_type(void)
{
    FieldMsg *const m = &field_msg;
    FieldMsgLine *l;
    unsigned short flags;
    int w;

    if (field_msg.text == 0) {
        m->all = 1;
    } else if (m->all == 0 && m->more == 0) {
        l = &m->line[m->cur];
        YgFont_GetRubyCharFlg();
        flags = fmsg_font_begin();
        w = (YgFont_GetStrWidth(m->text + l->start) >> 6) + 1;
        w = w < m->w ? w : m->w;
        fmsg_font_end(flags);
        l->shown += fmsg_speeds[m->speed];
        if (l->shown >= w) {
            l->shown = w;
            if (m->state == 2) {
                m->typed += m->line[m->cur].count;
                if (m->typed - 1 == YgSys_wcslen(m->text)) {
                    m->blink = 0;
                    m->all = 1;
                } else if (m->cur == m->nlines - 1) {
                    m->blink = 0;
                    m->more = 1;
                } else {
                    m->cur++;
                }
            }
        }
    }
}

#if VERSION == VERSION_JP
void fmsg_layout(void)
{
    FieldMsg *const m = &field_msg;
    int i;
    unsigned short flags = fmsg_font_begin();
    int lh;
    int x, y, w, h;

    field_msg.cur = 0;
    field_msg.pos = 0;
    ygBasicWindow_GetWndStringRect(&field_msg.menu, &field_msg.def, &x, &y, &w, &h);
    field_msg.w = w;
    lh = YgFont_GetStrHeight() >> 6;
    i = 0;
    if (field_msg.nlines > 0) {
        do {
            m->line[i].x = x;
            m->line[i].y = y + i * lh;
            m->line[i].shown = 0;
            m->line[i].h = lh;
            m->line[i].start = 0;
            if (YgSys_GetSaleZone())
                m->line[i].y += i;
            i++;
        } while (i < m->nlines);
    }
    fmsg_font_end(flags);
}
#else
void fmsg_layout(void)
{
    FieldMsg *const m = &field_msg;
    MenuItemDef *const d = &field_msg.def;
    unsigned short flags = fmsg_font_begin();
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
    m->cur = 0;
    m->pos = 0;
    ygBasicWindow_GetWndStringRect(&m->menu, d, &x, &y, &w, &h);
    m->w = w;
    lh = YgFont_GetStrHeight() >> 6;
    for (i = 0; i < m->nlines; i++) {
        m->line[i].x = x;
        m->line[i].y = y + i * lh;
        m->line[i].shown = 0;
        m->line[i].h = lh;
        m->line[i].start = 0;
        if (YgSys_GetSaleZone())
#if VERSION == VERSION_JP
            m->line[i].y += i * 1;
#else
            m->line[i].y += i * gap;
#endif
    }
    fmsg_font_end(flags);
}
#endif

#if VERSION == VERSION_JP
void fmsg_place(void)
{
    FieldMsg *const m = &field_msg;
    int i;
    unsigned short flags = fmsg_font_begin();
    int x, y, w, h;
    int lh;

    field_msg.def.x = field_msg.pos2.x;
    field_msg.def.y = field_msg.pos2.y;
    ygBasicWindow_GetWndStringRect(&field_msg.menu, &field_msg.def, &x, &y, &w, &h);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    i = 0;
    if (field_msg.nlines > 0) {
        do {
            m->line[i].x = x;
            m->line[i].y = y + i * lh;
            if (YgSys_GetSaleZone())
                m->line[i].y += i;
            i++;
        } while (i < m->nlines);
    }
    fmsg_font_end(flags);
}
#else
void fmsg_place(void)
{
    FieldMsg *const m = &field_msg;
    MenuItemDef *const d = &field_msg.def;
    unsigned short flags = fmsg_font_begin();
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
    m->def.x = m->pos2.x;
    m->def.y = m->pos2.y;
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
    fmsg_font_end(flags);
}
#endif

void fmsg_sprite(void **list, int x, int y, int z, int u, int v, int w, int h, int frame)
{
    *list = EhPckt_GuSpriteMode(*list, w, h, w, h);
    *list = EhPckt_GuDrawSprite(*list, x, y, z, u + w * frame, v, 0, 0);
}

/* sets the font state of the window; returns the previous flags */
unsigned short fmsg_font_begin(void)
{
    FieldMsg *const m = &field_msg;
    MenuItemDef *const d = &field_msg.def;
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

void fmsg_font_end(unsigned short flags)
{
    YgFont_SetDrawOption(flags);
    YgFont_SetLinePitch(0);
}

/* how many characters of the text fit on each line from the current position */
void fmsg_paginate(void)
{
    FieldMsg *const m = &field_msg;
    FieldMsgLine *l;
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

    if (field_msg.text == 0)
        return;
    flags = fmsg_font_begin();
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
    fmsg_font_end(flags);
}
