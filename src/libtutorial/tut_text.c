// @range 0x08809A5C-0x0880AC6C
// @data 0x0880F938-0x0880F954
/* Text box of the talk windows: a menu window that slides in and out, the message typed line by
   line at the speed of the game options (or skipped with a button), pages of two or three lines
   and the blinking "next" icon while the box waits for the player. */
#include "libtutorial.h"

typedef struct TutLine {         /* one line of the page, 0x18 bytes */
    int x, y;
    int w;                       /* +0x08 width typed so far */
    int h;
    int start;                   /* +0x10 first character */
    int count;                   /* +0x14 characters on the line */
} TutLine;

typedef struct TutText {         /* tut_tb 0x08817930, 0x180 bytes */
    int state;                   /* +0x000 0 hidden, 1 opening, 2 shown, 3 closing */
    float t;                     /* +0x004 slide 0..1 */
    Menu menu;                   /* +0x008 */
    MenuItemDef def;             /* +0x054 */
    void *heap;                  /* +0x0CC */
    int x;                       /* +0x0D0 */
    int w;                       /* +0x0D4 */
    int size;                    /* +0x0D8 font size */
    int lines;                   /* +0x0DC lines per page (2 in Japanese, 3 otherwise) */
    int text_w;                  /* +0x0E0 */
    unsigned short *text;        /* +0x0E4 */
    int speed;                   /* +0x0E8 game option 0..2 */
    int wait;                    /* +0x0EC wait for the button at the end */
    int style;                   /* +0x0F0 */
    TutLine line[3];             /* +0x0F4 */
    int cur;                     /* +0x13C line being typed */
    int pos;                     /* +0x140 first character of the page */
    int page;                    /* +0x144 */
    int finished;                /* +0x148 whole text typed */
    int done;                    /* +0x14C button pressed at the end */
    int page_full;               /* +0x150 */
    int next_pos;                /* +0x154 */
    int flag8000;                /* +0x158 */
    void *icon;                  /* +0x15C tuto_duel01.gim */
    unsigned int blink;          /* +0x160 */
    int no_skip;                 /* +0x164 */
    float pos2[2];               /* +0x168 current position */
    float from[2];               /* +0x170 */
    float to[2];                 /* +0x178 */
} TutText;

extern TutText tut_tb;

void *vec2_lerp(float *out, const float *a, const float *b, float t);
unsigned int YgSys_GetMessageSpeed(void);
int YgSys_GetSaleZone(void);
int YgSys_IsExtra(unsigned int bit);
unsigned int *EhGe_GetInfo(void);
void YgFont_SetLinePitch(int v);
unsigned int YgSys_wcslen(const unsigned short *s);
void *EhGimPckt_SetTextureSimple(void *list, void *g);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);

void tut_text_reset(int x, int w, int size, int wait, int style);
void tut_text_build(void);
void tut_text_blink(void);
void tut_text_advance(void);
void tut_text_layout(void);
void tut_text_relayout(void);
void tut_text_icon(void **list, int x, int y, int z, int u, int v, int w, int h, int frame);
unsigned short tut_text_font_begin(void);
void tut_text_font_end(unsigned short flags);
void tut_text_paginate(void);
void tut_text_set_size(int size);
void tut_text_set(unsigned short *text, unsigned short *name);
void tut_text_open(void);
int tut_text_typing(void);
int tut_text_anim_busy(void);

int tut_text_speeds[3] = { 10, 20, 480 };    /* width typed per frame by speed option */
const struct {
    short u, v, w, h;
    int dx, dy;
} tut_text_icon_spr = { 0x38, 0x4A, 14, 14, -20, -20 };  /* the "next" icon: source rect and offset */

void tut_text_init(void *heap, int x, int w, int size, int wait, int style)
{
    memset(&tut_tb, 0, 0x180);
    tut_tb.heap = heap;
    tut_tb.x = x;
    tut_tb.w = w;
    tut_tb.size = size;
    tut_tb.wait = wait;
    tut_tb.style = style;
    tut_text_build();
}

void tut_text_reset(int x, int w, int size, int wait, int style)
{
    TutText *t = &tut_tb;

    tut_tb.lines = 0;
    tut_tb.text = 0;
    tut_tb.speed = YgSys_GetMessageSpeed();
    tut_tb.wait = wait;
    tut_tb.style = style;
    memset(tut_tb.line, 0, 0x48);
    tut_tb.cur = 0;
    tut_tb.pos = 0;
    tut_tb.finished = 0;
    tut_tb.done = 0;
    tut_tb.page_full = 0;
    tut_tb.next_pos = 0;
    tut_tb.flag8000 = 0;
    tut_tb.from[0] = x;
    tut_tb.from[1] = 300.0f;
    tut_tb.to[0] = x;
    tut_tb.to[1] = 210.0f;
    tut_tb.pos2[0] = x;
    tut_tb.pos2[1] = 300.0f;
    tut_tb.def.x = x;
    if (YgSys_GetSaleZone() == 0) {
        t->lines = 2;
        t->flag8000 = 1;
    } else {
        t->flag8000 = 0;
        t->lines = 3;
    }
    tut_text_set_size(size);
    tut_text_set(0, 0);
    tut_text_relayout();
    t->state = 0;
}

/* per frame: slide, typing (speed 2 types every line at once), skip with the button; returns
   nonzero once the player confirmed the end of the text */
int tut_text_update(void)
{
    TutText *t = &tut_tb;
    unsigned int trig = EhPad_Get()->b.trig;
    int i;
    int skip;
    int step;

    tut_tb.speed = YgSys_GetMessageSpeed();
    switch (tut_tb.state) {
    case 0:
        break;
    case 1:
        vec2_lerp(t->pos2, t->from, t->to, t->t);
        if (t->t >= 1.0f) {
            t->state = 2;
        } else {
            t->t += 0.1f + 0.1f * t->t;
            if (t->t > 1.0f)
                t->t = 1.0f;
        }
        break;
    case 2:
        if (tut_tb.speed == 2) {
            for (i = 0; i < t->lines; i++)
                tut_text_advance();
        } else {
            tut_text_advance();
        }
        tut_text_blink();
        if (t->wait != 0) {
            if (YgSys_IsExtra(7) && (EhPad_Get()->b.down & 0x200) &&
                (EhPad_Get()->b.down & YgSys_GetAssignButton(0)) && *EhGe_GetInfo() % 3 == 0)
                skip = 1;
            else
                skip = 0;
            if (t->no_skip == 0 && ((trig & YgSys_GetAssignButton(0)) || skip)) {
                if (t->finished != 0) {
                    if (t->done == 0) {
                        t->done = 1;
                        YgSys_SndPlaySE(0x6219);
                    }
                } else if (t->page_full != 0) {
                    tut_text_layout();
                    t->pos = t->next_pos;
                    tut_text_paginate();
                    t->page_full = 0;
                    t->page++;
                    YgSys_SndPlaySE(0x6219);
                } else {
                    i = 0;
                    if (t->lines > 0) {
                        step = tut_text_speeds[2];
                        do {
                            t->line[t->cur].w += step;
                            tut_text_advance();
                            if (t->finished != 0 || t->page_full != 0)
                                break;
                            i++;
                        } while (i < t->lines);
                    }
                }
            }
        }
        if (t->text == 0)
            t->done = 1;
        break;
    case 3:
        vec2_lerp(t->pos2, t->from, t->to, t->t);
        if (t->t <= 0.0f) {
            t->state = 0;
        } else {
            t->t -= 0.1f + 0.1f * t->t;
            if (t->t < 0.0f)
                t->t = 0.0f;
        }
        break;
    }
    if (t->state != 0)
        tut_text_relayout();
    return t->done;
}

#if VERSION == VERSION_JP
extern unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
void tut_text_draw(void **list)
{
    TutText *t = &tut_tb;
    MenuItemDef *d = &tut_tb.def;
    unsigned short flags;
    int i;
    TutLine *l;
    int y;
    int h;
    int x0, y0, w0, h0;
    int off;
    int adj;
    float fh;

    if (tut_tb.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw(list, &t->menu);
    if (t->text != 0) {
        flags = tut_text_font_begin();
        for (i = 0; i <= t->cur; i++) {
            l = &t->line[i];
            if (l->w > 0) {
                if (l->y < 0x110) {
                    *list = EhPckt_GuScissor(*list, l->x, l->y, l->w + 1,
                                             l->y + l->h + 1 < 0x110 ? l->h + 1 : 0x110 - l->y);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (l->y < 0x110) {
                    fh = YgFont_GetStrHeight() / 64.0f;
                    off = (int)(t->page * ((1.0f + fh) * t->lines));
                    adj = -off;
                    ygBasicWindow_GetWndStringRect(&t->menu, &t->def, &x0, &y0, &w0, &h0);
                    if (off > 0)
                        adj = -((unsigned short)YgFont_GetStrBoxSize(w0 << 6, (off + 2) << 6, t->text) >> 6);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x0 << 6, (y0 + adj) << 6, w0 << 6, 0x4400, t->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        tut_text_font_end(flags);
    }
    if (t->wait != 0 && tut_text_typing() == 0 && tut_text_anim_busy() == 0 && t->icon != 0) {
        y = d->x + d->w;
        h = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, t->icon);
        tut_text_icon(list, y + tut_text_icon_spr.dx, h + tut_text_icon_spr.dy, 0, tut_text_icon_spr.u,
                      tut_text_icon_spr.v, tut_text_icon_spr.w, tut_text_icon_spr.h, (t->blink / 10) & 1);
    }
}
#else
void tut_text_draw(void **list)
{
    TutText *t = &tut_tb;
    MenuItemDef *d = &tut_tb.def;
    unsigned short flags;
    int i;
    TutLine *l;
    int g;
    int y;
    int h;
    int x0, y0, w0, h0;
    int off;

    if (tut_tb.state == 0)
        return;
    YgFont_SetRubyCharFlg(0);
    ygBasicWindow_Draw(list, &t->menu);
    if (t->text != 0) {
        flags = tut_text_font_begin();
        for (i = 0; i <= t->cur; i++) {
            l = &t->line[i];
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
                    h = (y + h < 0x110) ? h : 0x110 - y;
                    *list = EhPckt_GuScissor(*list, l->x, y, l->w + 1, h);
                    *list = EhPckt_GuEnable(*list, 2);
                }
                if (y < 0x110) {
                    float fh = (float)YgFont_GetStrHeight() / 64.0f;

                    off = -(int)((float)t->page * ((float)t->lines * (fh + (float)g)));
                    ygBasicWindow_GetWndStringRect(&t->menu, &t->def, &x0, &y0, &w0, &h0);
                    YgFont_SetEhPckt(*list);
                    YgFont_PrintBox64(x0 << 6, (y0 + off) << 6, w0 << 6, 0x4400, t->text, -1);
                    *list = YgFont_GetEhPckt();
                }
                *list = EhPckt_GuDisable(*list, 2);
            }
        }
        tut_text_font_end(flags);
    }
    if (t->wait != 0 && tut_text_typing() == 0 && tut_text_anim_busy() == 0 && t->icon != 0) {
        y = d->x + d->w;
        h = d->y + d->h;
        *list = EhPckt_GuAmbientColor(*list, 0xFFFFFFFF);
        *list = EhGimPckt_SetTextureSimple(*list, t->icon);
        tut_text_icon(list, y + tut_text_icon_spr.dx, h + tut_text_icon_spr.dy, 0, tut_text_icon_spr.u,
                      tut_text_icon_spr.v, tut_text_icon_spr.w, tut_text_icon_spr.h, (t->blink / 10) & 1);
    }
}
#endif

int tut_text_done(void)
{
    return tut_tb.done;
}

void tut_text_set_icon(void *gim)
{
    tut_tb.icon = gim;
}

void tut_text_set_size(int size)
{
    MenuItemDef *d = &tut_tb.def;

    d->font_size = size;
    d->title_font_size = size;
}

void tut_text_set_wait(int on)
{
    tut_tb.wait = on;
}

/* name (the speaker) goes in the title bar */
void tut_text_set(unsigned short *text, unsigned short *name)
{
    MenuItemDef *d = &tut_tb.def;
    /* both arms equal: keeps &tut_tb in $s0 across the calls (a plain pointer is folded) */
    TutText *t = name ? &tut_tb : &tut_tb;

    d->show_title = name != 0;
    tut_tb.finished = 0;
    tut_tb.done = 0;
    tut_tb.page_full = 0;
    tut_tb.next_pos = 0;
    tut_tb.page = 0;
    d->title = name;
    tut_tb.text = text;
    tut_text_layout();
    tut_text_paginate();
    if (t->state == 0)
        tut_text_open();
}

void tut_text_open(void)
{
    tut_tb.state = 1;
}

void tut_text_close(void)
{
    tut_tb.state = 3;
}

int tut_text_typing(void)
{
    TutText *t = &tut_tb;

    if (tut_tb.finished != 0)
        return 0;
    if (t->page_full != 0)
        return 0;
    if (t->text == 0)
        return 0;
    return t->state == 2;
}

int tut_text_anim_busy(void)
{
    switch (tut_tb.state) {
    case 1:
    case 3:
        return 1;
    }
    return 0;
}

/* slide target: x, y and width of the box */
void tut_text_place(int x, int y, int w)
{
    tut_tb.pos2[0] = x;
    tut_tb.pos2[1] = y;
    tut_tb.w = w;
    tut_tb.state = 2;
    tut_tb.def.w = w;
}

void tut_text_build(void)
{
    MenuItemDef *d = &tut_tb.def;

    ygBasicWindow_Init(&tut_tb.menu, tut_tb.heap);
    memset(d, 0, 0x78);
    d->visible = 1;
    d->auto_title = 1;
    d->font_flag4 = 1;
    d->style = tut_tb.style;
    d->style2 = 2;
    d->pad_t = 2;
    d->x = tut_tb.x;
    d->show_title = 0;
    d->y = 0xD2;
    d->w = tut_tb.w;
    d->text = 0;
    d->title = 0;
    d->h = 0x3C;
    d->color = 0xFFFFFFFF;
    d->title_color = 0xFFFFFFFF;
    d->font_size = tut_tb.size;
    d->title_font_size = tut_tb.size;
    d->text_color = 0xFF000000;
    d->pad_l = 4;
    d->pad_r = 0x14;
    ygBasicWindow_Create(&tut_tb.menu, d);
    tut_text_reset(tut_tb.x, tut_tb.w, tut_tb.size, tut_tb.wait, tut_tb.style);
}

void tut_text_blink(void)
{
    TutText *t = &tut_tb;

    if (tut_text_typing() == 0)
        t->blink++;
}

/* type more of the current line; at its end go to the next line, the next page or stop */
void tut_text_advance(void)
{
    TutText *t = &tut_tb;
    TutLine *l;
    unsigned short flags;
    int w;
    int n;

    if (tut_tb.text == 0) {
        t->finished = 1;
        return;
    }
    if (t->finished != 0)
        return;
    if (t->page_full != 0)
        return;
    l = &t->line[t->cur];
    YgFont_GetRubyCharFlg();
    flags = tut_text_font_begin();
    w = (YgFont_GetStrWidth(t->text + l->start) >> 6) + 1;
    w = (w < t->text_w) ? w : t->text_w;
    tut_text_font_end(flags);
    n = tut_text_speeds[t->speed];
    l->w += n;
    if (l->w < w)
        return;
    l->w = w;
    if (t->state != 2)
        return;
    t->next_pos += t->line[t->cur].count;
    n = t->next_pos - 1;
    if (n == YgSys_wcslen(t->text)) {
        t->blink = 0;
        t->finished = 1;
    } else if (t->cur == t->lines - 1) {
        t->blink = 0;
        t->page_full = 1;
    } else {
        t->cur++;
    }
}

#if VERSION == VERSION_JP
void tut_text_layout(void)
{
    TutText *t = &tut_tb;
    int i;
    unsigned short flags = tut_text_font_begin();
    int lh;
    int x, y, w, h;

    tut_tb.cur = 0;
    tut_tb.pos = 0;
    ygBasicWindow_GetWndStringRect(&tut_tb.menu, &tut_tb.def, &x, &y, &w, &h);
    tut_tb.text_w = w;
    lh = YgFont_GetStrHeight() >> 6;
    i = 0;
    if (tut_tb.lines > 0) {
        do {
            t->line[i].x = x;
            t->line[i].y = y + i * lh;
            t->line[i].w = 0;
            t->line[i].h = lh;
            t->line[i].start = 0;
            if (YgSys_GetSaleZone() != 0)
                t->line[i].y += i;
            i++;
        } while (i < t->lines);
    }
    tut_text_font_end(flags);
}
#else
void tut_text_layout(void)
{
    TutText *t = &tut_tb;
    MenuItemDef *d = &tut_tb.def;
    unsigned short flags = tut_text_font_begin();
    int g;
    int x, y, w, h;
    int lh;
    int i;

#if VERSION == VERSION_JP
    g = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        g = 1;
        break;
    default:
        g = 3;
    }
#endif
    t->cur = 0;
    t->pos = 0;
    ygBasicWindow_GetWndStringRect(&t->menu, d, &x, &y, &w, &h);
    t->text_w = w;
    lh = YgFont_GetStrHeight() >> 6;
    for (i = 0; i < t->lines; i++) {
        t->line[i].x = x;
        t->line[i].y = y + i * lh;
        t->line[i].w = 0;
        t->line[i].h = lh;
        t->line[i].start = 0;
        if (YgSys_GetSaleZone() != 0)
            t->line[i].y += i * g;
    }
    tut_text_font_end(flags);
}
#endif

#if VERSION == VERSION_JP
void tut_text_relayout(void)
{
    TutText *t = &tut_tb;
    int i;
    unsigned short flags = tut_text_font_begin();
    int x, y, w, h;
    int lh;

    tut_tb.def.x = (int)tut_tb.pos2[0];
    tut_tb.def.y = (int)tut_tb.pos2[1];
    ygBasicWindow_GetWndStringRect(&tut_tb.menu, &tut_tb.def, &x, &y, &w, &h);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    i = 0;
    if (tut_tb.lines > 0) {
        do {
            t->line[i].x = x;
            t->line[i].y = y + i * lh;
            if (YgSys_GetSaleZone() != 0)
                t->line[i].y += i;
            i++;
        } while (i < t->lines);
    }
    tut_text_font_end(flags);
}
#else
void tut_text_relayout(void)
{
    TutText *t = &tut_tb;
    MenuItemDef *d = &tut_tb.def;
    unsigned short flags = tut_text_font_begin();
    int lh;
    int x, y, w, h;
    int i;
    int g;

#if VERSION == VERSION_JP
    g = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        g = 1;
        break;
    default:
        g = 3;
    }
#endif
    t->def.x = (int)t->pos2[0];
    t->def.y = (int)t->pos2[1];
    ygBasicWindow_GetWndStringRect(&t->menu, d, &x, &y, &w, &h);
    lh = (YgFont_GetStrHeight() >> 6) + 1;
    for (i = 0; i < t->lines; i++) {
        t->line[i].x = x;
        t->line[i].y = y + i * lh;
        if (YgSys_GetSaleZone() != 0)
            t->line[i].y += i * g;
    }
    tut_text_font_end(flags);
}
#endif

/* frame-th w x h cell of a strip */
void tut_text_icon(void **list, int x, int y, int z, int u, int v, int w, int h, int frame)
{
    *list = EhPckt_GuSpriteMode(*list, w, h, w, h);
    *list = EhPckt_GuDrawSprite(*list, x, y, z, u + w * frame, v, 0, 0);
}

/* font state of the box; returns the previous flags for tut_text_font_end */
unsigned short tut_text_font_begin(void)
{
    TutText *t = &tut_tb;
    MenuItemDef *d = &tut_tb.def;
    unsigned short flags;
    int g;

    flags = YgFont_GetDrawOption();
#if VERSION == VERSION_JP
    g = 1;
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        g = 1;
        break;
    default:
        g = 3;
    }
#endif
    if (YgSys_GetSaleZone() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetRubyCharFlg(t->flag8000);
    } else {
        YgFont_SetWordSeparateFlg(1);
        YgFont_SetRubyCharFlg(0);
    }
    YgFont_SetChColorFlg(1);
    YgFont_SetSize(d->font_size, d->font_size);
    YgFont_SetShadowFlg(d->font_flag4);
    YgFont_SetDefaultColor(d->text_color);
    YgFont_SetLinePitch(g << 6);
    return flags;
}

void tut_text_font_end(unsigned short flags)
{
    YgFont_SetDrawOption(flags);
    YgFont_SetLinePitch(0);
}

/* split the text from pos into the lines of a page (a space at a line end is skipped) */
#if VERSION == VERSION_JP
void tut_text_paginate(void)
{
    TutText *t = &tut_tb;
    int pos;
    int i;
    unsigned short flags;
    int e;

    if (tut_tb.text == 0)
        return;
    flags = tut_text_font_begin();
    YgFont_SetDefaultColor(0);
    pos = t->pos;
    for (i = 0; i < t->lines; i++) {
        TutLine *l = &t->line[i];

        l->start = pos;
        l->count = YgFont_PrintBox64(l->x << 6, l->y << 6, t->text_w << 6, (l->h + 2) << 6, t->text + pos, -1);
        e = pos + l->count;
        pos += l->count;
    }
    tut_text_font_end(flags);
}
#else
void tut_text_paginate(void)
{
    TutText *t = &tut_tb;
    unsigned short flags;
    int pos;
    int i;
    int e;

    if (tut_tb.text == 0)
        return;
    flags = tut_text_font_begin();
    YgFont_SetDefaultColor(0);
    pos = t->pos;
    for (i = 0; i < t->lines; i++) {
        TutLine *l = &t->line[i];

        l->start = pos;
        l->count = YgFont_PrintBox64(l->x << 6, l->y << 6, t->text_w << 6, (l->h + 2) << 6, t->text + pos, -1);
        e = pos + l->count;
        if (e < YgSys_wcslen(t->text)) {
            if (t->text[e] == ' ')
                l->count++;
        }
        pos += l->count;
    }
    tut_text_font_end(flags);
}
#endif
