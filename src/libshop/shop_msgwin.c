// @range 0x08808B44-0x08809D2C
// @rodata 0x0881C15C-0x0881C178
/* Message window of the shop: a menu item that slides in and out, the text typed a few pixels per
   frame on up to three lines (speed from the options, held button to hurry), pages and the blinking
   "next" arrow, and the font state it draws with. */
#include "libshop.h"

void YgSys_SndPlaySE(int id);
int YgSys_IsExtra(unsigned int bit);
unsigned short YgSys_GetAssignButton(int flag);
unsigned int YgSys_GetMessageSpeed(void);
GfxState *EhGe_GetInfo(void);
#ifdef __MWERKS__
void vec2_lerp(float t, float *out, float *a, float *b);
#else
void vec2_lerp(float *out, float *a, float *b, float t);
#define vec2_lerp(t, out, a, b) vec2_lerp(out, a, b, t) /* port: argument order of the definition */
#endif
int YgSys_wcslen(const unsigned short *s);
void YgFont_SetJpnTabooFlg(int on);
void YgFont_SetChColorFlg(int on);
void YgFont_SetShadowFlg(int on);
void YgFont_SetWordSeparateFlg(int on);
void YgFont_SetRubyCharFlg(int on);
int YgFont_GetRubyCharFlg(void);
void YgFont_SetLinePitch(int v);
unsigned short YgFont_GetDrawOption(void);
void YgFont_SetDrawOption(unsigned short flags);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);

void shop_msgwin_reset(int x, int w, int size, int input, int style);
void shop_msgwin_set_size(int size);
void shop_msgwin_open(void);
int shop_msg_typing(void);
int shop_msgwin_moving(void);
void shop_msgwin_setup(void);
void shop_msg_blink(void);
void shop_msg_type(void);
void shop_msg_layout(void);
void shop_msgwin_place(void);
void shop_draw_icon(unsigned int **list, int x, int y, int z, int u, int v, int w, int h, int frame);
unsigned short shop_msg_font_push(void);
void shop_msg_font_pop(unsigned short flags);
void shop_msg_measure(void);

/* extra pixels between the lines: 1 in Japan and America, 3 in Europe */
static inline int shop_line_gap(void)
{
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
    return gap;
}

/* pixels typed per frame for each message speed */
static const int shop_msg_speed[3] = { 10, 20, 480 };

void shop_msgwin_init(void *heap, int x, int w, int size, int input, int style)
{
    memset(&shop_msg, 0, sizeof(shop_msg));
    shop_msg.heap = heap;
    shop_msg.x = x;
    shop_msg.w = w;
    shop_msg.font_size = size;
    shop_msg.input = input;
    shop_msg.style = style;
    shop_msgwin_setup();
}

void shop_msgwin_reset(int x, int w, int size, int input, int style)
{
    ShopMsgWin *m = &shop_msg;

    shop_msg.n_lines = 0;
    shop_msg.text = 0;
    shop_msg.speed = YgSys_GetMessageSpeed();
    shop_msg.input = input;
    shop_msg.style = style;
    memset(shop_msg.lines, 0, sizeof(shop_msg.lines));
    shop_msg.line = 0;
    shop_msg.start = 0;
    shop_msg.done = 0;
    shop_msg.closed = 0;
    shop_msg.full = 0;
    shop_msg.shown = 0;
    shop_msg.narrow = 0;
    shop_msg.from[0] = x;
    shop_msg.from[1] = 300.0f;
    shop_msg.to[0] = x;
    shop_msg.to[1] = 210.0f;
    shop_msg.pos[0] = x;
    shop_msg.pos[1] = 300.0f;
    shop_msg.def.x = x;
    if (YgSys_GetSaleZone() == 0) {
        m->n_lines = 2;
        m->narrow = 1;
    } else {
        m->n_lines = 3;
        m->narrow = 0;
    }
    shop_msgwin_set_size(size);
    shop_msg_set(0, 0);
    shop_msgwin_place();
    m->state = 0;
}

void shop_msgwin_free(void)
{
    shop_msg.icon = 0;
    ygBasicWindow_Term(&shop_msg.menu);
    memset(&shop_msg, 0, sizeof(shop_msg));
}

/* per frame: slide in/out, type the text, advance on the button; 1 once the text was dismissed */
int shop_msgwin_update(void)
{
    ShopMsgWin *m = &shop_msg;
    unsigned int trig = EhPad_Get()->b.trig;
    int i;
    int fast;

    shop_msg.speed = YgSys_GetMessageSpeed();
    switch (shop_msg.state) {
    case 0:
        break;
    case 1:
        vec2_lerp(m->t, m->pos, m->from, m->to);
        if (m->t >= 1.0f) {
            m->state = 2;
        } else {
            m->t += 0.1f + 0.1f * m->t;
            if (m->t > 1.0f)
                m->t = 1.0f;
        }
        break;
    case 2:
        if (m->speed == 2) {
            for (i = 0; i < m->n_lines; i++)
                shop_msg_type();
        } else {
            shop_msg_type();
        }
        shop_msg_blink();
        if (m->input) {
            if (YgSys_IsExtra(7) && (EhPad_Get()->b.down & 0x200) &&
                (EhPad_Get()->b.down & YgSys_GetAssignButton(0)) && EhGe_GetInfo()->frame % 3 == 0)
                fast = 1;
            else
                fast = 0;
            if (m->hold == 0 && ((trig & YgSys_GetAssignButton(0)) || fast)) {
                if (m->done) {
                    if (m->closed == 0) {
                        m->closed = 1;
                        YgSys_SndPlaySE(0x6219);
                    }
                } else if (m->full) {
                    shop_msg_layout();
                    m->start = m->shown;
                    shop_msg_measure();
                    m->full = 0;
                    m->page++;
                    YgSys_SndPlaySE(0x6219);
                } else {
                    for (i = 0; i < m->n_lines; i++) {
                        m->lines[m->line].w += shop_msg_speed[2];
                        shop_msg_type();
                        if (m->done || m->full)
                            break;
                    }
                }
            }
        }
        if (m->text == 0)
            m->closed = 1;
        break;
    case 3:
        vec2_lerp(m->t, m->pos, m->from, m->to);
        if (m->t <= 0.0f) {
            m->state = 0;
        } else {
            m->t -= 0.1f + 0.1f * m->t;
            if (m->t < 0.0f)
                m->t = 0.0f;
        }
        break;
    }
    if (m->state)
        shop_msgwin_place();
    return m->closed;
}

/* the "next" arrow: source rect and offset from the window corner */
const struct {
    short u, v, w, h;
    int dx, dy;
} shop_msg_icon_spr = { 0x38, 0x4A, 14, 14, -20, -20 };

#if VERSION == VERSION_JP
extern unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
void shop_msgwin_draw(unsigned int **list)
{
    ShopMsgWin *m = &shop_msg;
    MenuItemDef *d = &shop_msg.def;
    unsigned short flags;
    ShopMsgLine *l;
    int i;
    int y;
    int h;
    int off;
    int adj;
    float fh;
    int x0, y0, w0, h0;

    if (shop_msg.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw((void **)list, &m->menu);
    if (m->text != 0) {
        flags = shop_msg_font_push();
        for (i = 0; i <= m->line; i++) {
            l = &m->lines[i];
            if (l->w > 0) {
                if (l->y < 0x110) {
                    *list = EhPckt_GuScissor(*list, l->x, l->y, l->w + 1,
                                             l->y + l->h + 1 < 0x110 ? l->h + 1 : 0x110 - l->y);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (l->y < 0x110) {
                    fh = YgFont_GetStrHeight() / 64.0f;
                    off = (int)(m->page * ((1.0f + fh) * m->n_lines));
                    adj = -off;
                    ygBasicWindow_GetWndStringRect(&m->menu, &m->def, &x0, &y0, &w0, &h0);
                    if (off > 0)
                        adj = -((unsigned short)YgFont_GetStrBoxSize(w0 << 6, (off + 2) << 6, m->text) >> 6);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x0 << 6, (y0 + adj) << 6, w0 << 6, 0x4400, m->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        shop_msg_font_pop(flags);
    }
    if (m->input != 0 && shop_msg_typing() == 0 && shop_msgwin_moving() == 0 && m->icon != 0) {
        y = d->x + d->w;
        h = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, m->icon);
        shop_draw_icon(list, y + shop_msg_icon_spr.dx, h + shop_msg_icon_spr.dy, 0, shop_msg_icon_spr.u,
                       shop_msg_icon_spr.v, shop_msg_icon_spr.w, shop_msg_icon_spr.h, ((unsigned int)m->blink / 10) & 1);
    }
}
#else
void shop_msgwin_draw(unsigned int **list)
{
    ShopMsgWin *m = &shop_msg;
    MenuItemDef *d = &shop_msg.def;
    unsigned short flags;
    ShopMsgLine *l;
    int i;
    int g;
    int y;
    int h;
    int off;
    float fh;
    int x0, y0, w0, h0;

    if (shop_msg.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw((void **)list, &m->menu);
    if (m->text != 0) {
        flags = shop_msg_font_push();
        for (i = 0; i <= m->line; i++) {
            l = &m->lines[i];
            switch (YgSys_GetSaleZone()) {
            default:
                g = 3;
                y = l->y - 2;
                h = l->h + 4;
                break;
            case 0:
            case 1:
                y = l->y;
                g = 1;
                h = l->h + 1;
                break;
            }
            if (l->w > 0) {
                if (y < 0x110) {
                    h = y + h < 0x110 ? h : 0x110 - y;
                    *list = EhPckt_GuScissor(*list, l->x, y, l->w + 1, h);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (y < 0x110) {
                    fh = YgFont_GetStrHeight() / 64.0f;
                    off = -(int)(m->page * (m->n_lines * (fh + g)));
                    ygBasicWindow_GetWndStringRect(&m->menu, &m->def, &x0, &y0, &w0, &h0);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x0 << 6, (y0 + off) << 6, w0 << 6, 0x4400, m->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        shop_msg_font_pop(flags);
    }
    if (m->input != 0 && shop_msg_typing() == 0 && shop_msgwin_moving() == 0 && m->icon != 0) {
        y = d->x + d->w;
        h = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, m->icon);
        shop_draw_icon(list, y + shop_msg_icon_spr.dx, h + shop_msg_icon_spr.dy, 0, shop_msg_icon_spr.u,
                       shop_msg_icon_spr.v, shop_msg_icon_spr.w, shop_msg_icon_spr.h, ((unsigned int)m->blink / 10) & 1);
    }
}
#endif

void shop_msgwin_set_size(int size)
{
    MenuItemDef *d = &shop_msg.def;

    d->font_size = size;
    d->title_font_size = size;
}

/* shows `text` (UCS-2) from its start; `title` nonzero shows the title bar */
void shop_msg_set(unsigned short *text, int title)
{
    MenuItemDef *d = &shop_msg.def;
    ShopMsgWin *m;

    d->show_title = title != 0;
    shop_msg.done = 0;
    shop_msg.closed = 0;
    shop_msg.full = 0;
    shop_msg.shown = 0;
    shop_msg.page = 0;
    d->title = (unsigned short *)title;
    (m = &shop_msg)->text = text;
    shop_msg_layout();
    shop_msg_measure();
    if (m->state == 0)
        shop_msgwin_open();
}

void shop_msgwin_open(void)
{
    shop_msg.state = 1;
}

void shop_msgwin_close(void)
{
    shop_msg.state = 3;
}

/* 1 while the text is still being typed */
int shop_msg_typing(void)
{
    ShopMsgWin *m = &shop_msg;

    if (shop_msg.done)
        return 0;
    if (m->full)
        return 0;
    if (m->text == 0)
        return 0;
    return m->state == 2;
}

/* 1 while the window slides */
int shop_msgwin_moving(void)
{
    switch (shop_msg.state) {
    case 1:
    case 3:
        return 1;
    }
    return 0;
}

void shop_msgwin_setup(void)
{
    MenuItemDef *d = &shop_msg.def;

    ygBasicWindow_Init(&shop_msg.menu, shop_msg.heap);
    memset(d, 0, sizeof(MenuItemDef));
    d->visible = 1;
    d->auto_title = 1;
    d->font_flag4 = 1;
    d->style = shop_msg.style;
    d->style2 = 2;
    d->pad_t = 2;
    d->show_title = 0;
    d->x = shop_msg.x;
    d->y = 0xD2;
    d->text = 0;
    d->title = 0;
    d->w = shop_msg.w;
    d->h = 0x3C;
    d->color = -1;
    d->title_color = -1;
    d->font_size = shop_msg.font_size;
    d->text_color = 0xFF000000;
    d->pad_l = 4;
    d->title_font_size = shop_msg.font_size;
    d->pad_r = 0x14;
    ygBasicWindow_Create(&shop_msg.menu, d);
    shop_msgwin_reset(shop_msg.x, shop_msg.w, shop_msg.font_size, shop_msg.input, shop_msg.style);
}

void shop_msg_blink(void)
{
    ShopMsgWin *m = &shop_msg;

    if (shop_msg_typing() == 0)
        m->blink++;
}

/* types the current line a few pixels further; next line, page or end of the text */
void shop_msg_type(void)
{
    ShopMsgWin *m = &shop_msg;
    ShopMsgLine *l;
    unsigned short flags;
    int w;

    if (shop_msg.text == 0) {
        m->done = 1;
        return;
    }
    if (m->done)
        return;
    if (m->full)
        return;
    l = &m->lines[m->line];
    YgFont_GetRubyCharFlg();
    flags = shop_msg_font_push();
    w = (YgFont_GetStrWidth(m->text + l->start) >> 6) + 1;
    w = w < m->line_w ? w : m->line_w;
    shop_msg_font_pop(flags);
    l->w += shop_msg_speed[m->speed];
    if (l->w < w)
        return;
    l->w = w;
    if (m->state != 2)
        return;
    m->shown += m->lines[m->line].len;
    if (m->shown - 1 == YgSys_wcslen(m->text)) {
        m->blink = 0;
        m->done = 1;
    } else if (m->line == m->n_lines - 1) {
        m->blink = 0;
        m->full = 1;
    } else {
        m->line++;
    }
}

/* positions of the lines inside the window */
void shop_msg_layout(void)
{
    ShopMsgWin *m = &shop_msg;
    MenuItemDef *d = &shop_msg.def;
    ShopMsgLine *l;
#if VERSION == VERSION_JP
    int gap;
    int lh;
    int i, y, extra;
    unsigned short flags = shop_msg_font_push();
#else
    unsigned short flags = shop_msg_font_push();
    int gap;
    int lh;
    int i, y, extra;
#endif
    int x0, y0, w0, h0;

    gap = shop_line_gap();
    m->line = 0;
    m->start = 0;
    ygBasicWindow_GetWndStringRect(&m->menu, d, &x0, &y0, &w0, &h0);
    m->line_w = w0;
    lh = YgFont_GetStrHeight() >> 6;
    for (i = 0; i < m->n_lines; i++) {
        m->lines[i].x = x0;
        m->lines[i].y = y0 + i * lh;
        m->lines[i].w = 0;
        m->lines[i].h = lh;
        m->lines[i].start = 0;
        if (YgSys_GetSaleZone())
#if VERSION == VERSION_JP
            m->lines[i].y += i * 1;
#else
            m->lines[i].y += i * gap;
#endif
    }
    shop_msg_font_pop(flags);
}

/* moves the window to its animated position */
void shop_msgwin_place(void)
{
    ShopMsgWin *m = &shop_msg;
    MenuItemDef *d = &shop_msg.def;
    ShopMsgLine *l;
#if VERSION == VERSION_JP
    int gap;
    int lh;
    int i, y, extra;
    unsigned short flags = shop_msg_font_push();
#else
    unsigned short flags = shop_msg_font_push();
    int gap;
    int lh;
    int i, y, extra;
#endif
    int x0, y0, w0, h0;

    gap = shop_line_gap();
    m->def.x = m->pos[0];
    m->def.y = m->pos[1];
    ygBasicWindow_GetWndStringRect(&m->menu, d, &x0, &y0, &w0, &h0);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    for (i = 0; i < m->n_lines; i++) {
        m->lines[i].x = x0;
        m->lines[i].y = y0 + i * lh;
        if (YgSys_GetSaleZone())
#if VERSION == VERSION_JP
            m->lines[i].y += i * 1;
#else
            m->lines[i].y += i * gap;
#endif
    }
    shop_msg_font_pop(flags);
}

void shop_draw_icon(unsigned int **list, int x, int y, int z, int u, int v, int w, int h, int frame)
{
    *list = EhPckt_GuSpriteMode(*list, w, h, w, h);
    *list = EhPckt_GuDrawSprite(*list, x, y, z, u + w * frame, v, 0, 0);
}

/* sets the font of the window; returns the flags to restore */
unsigned short shop_msg_font_push(void)
{
    ShopMsgWin *m = &shop_msg;
    MenuItemDef *d = &shop_msg.def;
    unsigned short flags = YgFont_GetDrawOption();
    int gap;

    gap = shop_line_gap();
    if (YgSys_GetSaleZone() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetRubyCharFlg(m->narrow);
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

void shop_msg_font_pop(unsigned short flags)
{
    YgFont_SetDrawOption(flags);
    YgFont_SetLinePitch(0);
}

/* characters of each line of the page */
void shop_msg_measure(void)
{
    ShopMsgWin *m = &shop_msg;
    ShopMsgLine *l;
#if VERSION == VERSION_JP
    int c;
    int i;
    unsigned short flags;
#else
    unsigned short flags;
    int c;
    int i;
#endif

    if (shop_msg.text == 0)
        return;
    flags = shop_msg_font_push();
    YgFont_SetDefaultColor(0);
    c = m->start;
    for (i = 0; i < m->n_lines; i++) {
        m->lines[i].start = c;
        l = &m->lines[i];
        l->len = YgFont_PrintBox64(m->lines[i].x << 6, m->lines[i].y << 6, m->line_w << 6,
                                    (m->lines[i].h + 2) << 6, m->text + c, -1);
#if VERSION >= VERSION_US
        if ((unsigned int)(c + l->len) < YgSys_wcslen(m->text) && m->text[c + l->len] == ' ')
            l->len++;
#endif
        c += l->len;
    }
    shop_msg_font_pop(flags);
}
