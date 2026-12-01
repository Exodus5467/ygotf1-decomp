// @range 0x08804F48-0x08807F68
// @data 0x0880E01C-0x0880E138
/* Drawing of the screen: the window with the three tabs, four duelist lines (face, number and name,
   rank, stars of the deck level, win/draw/loss record), cursor and scroll bars, and the detail page
   (bust-up sliding in, profile text, rank, voice test bar). */
#include "libcharalist.h"
#include "allegrex.h"
#include "region.h"

unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *gim);
unsigned int *EhGimPckt_SetTextureFrameLevel(unsigned int *list, void *g, int frame, int cell, int pframe, int pcell);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *ehf, void *opts);
GfxState *EhGe_GetInfo(void);
int YgSys_swprintf(unsigned short *out, const unsigned short *fmt, ...);
int YgFont_PrintLineFit64(int x, int y, int w, unsigned short *text);
int YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, int max_glyphs);
int YgFont_GetNextDrawXPos(void);
unsigned short *YgSys_GetChrNameFromID(int i, int j);
int YgSys_GetNpcPairStatus(int i);
unsigned short YgSys_GetTrust(int i);
int YgSys_GetNpcType(int v);
unsigned short YgSys_GetVsRecord(int which, int i);

unsigned int *cl_draw_clear(unsigned int *list);
unsigned int *cl_draw_tabs(unsigned int *list, int x, int y, int w, int h);
unsigned int *cl_draw_entry(unsigned int *list, int x, int y, int w, int stars, int record, ClEntry *e);
unsigned int *cl_draw_card(unsigned int *list, int x, int y, ClEntry *e);
unsigned int *cl_draw_stars(unsigned int *list, int x, int y, ClEntry *e);
unsigned int *cl_draw_record(unsigned int *list, int x, int y, ClEntry *e);
void cl_draw_number(int x, int y, int n);
unsigned int *cl_draw_cursor(unsigned int *list, int x, int y, int w, int h);
void cl_draw_name(int x, int y, int w, unsigned short id);
unsigned int *cl_draw_rank(unsigned int *list, int x, int y, int dx, unsigned short rank);
unsigned int *cl_draw_arrow(unsigned int *list, int x, int y, unsigned char down, unsigned int period,
                            int blink, int base, unsigned int time, void *gim);
unsigned int *cl_draw_scrollbar(unsigned int *list, int x, int y, int h, int pos, int page, int total, int anim);
unsigned int *cl_draw_header(unsigned int *list);
unsigned int *cl_draw_dim(unsigned int *list, unsigned char alpha);
unsigned int *cl_draw_detail(unsigned int *list);
unsigned int *cl_draw_detail_frame(unsigned int *list, int x, int y);
unsigned int *cl_draw_bustup(unsigned int *list, ClEntry *e);
unsigned int *cl_draw_voicebar(unsigned int *list, int voice);
unsigned int *cl_draw_face(unsigned int *list, int x, int y, int face, int lit);
unsigned int *cl_draw_face_arrow(unsigned int *list, int x, int y, int face, int right);
unsigned int *cl_draw_portrait(unsigned int *list, unsigned short id, int x, int y, int scale, void *head, void *body);

/* `switch (state) { case K: return; }` no lugar do `state != K &&`: o return de case é alvo de desvio e faz o mwcc
   manter as cópias mortas depois de cada `b`, como o original (docs/matching.md, rodada 19) */
/* 0x08804F48: export, once per frame */
void charalist_draw(void)
{
    unsigned int *list;
    int stars = 1;
    int record = 1;
    int w;
    int y0;
    int fw;
    int x;
    int i;
    int k;
    int y;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    switch (cl.state) {
    case 6:
        return;
    }
    if (cl.state == 0)
        return;
    {
        list = EhPckt_Open(4, 0);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuDisable(list, 1);
        list = cl_draw_clear(list);
        w = 0x13C;
        y0 = 11;
        switch (cl.mode) {
        case 0:
        case 1:
            w += 0x90;
            list = cl_draw_header(list);
            y0 = 23;
            break;
        case 3:
            w += 0x65;
            record = 0;
            break;
        case 2:
            w += 0x2B;
            stars = 0;
            break;
        }
        fw = w + 20;
        x = (480 - fw) / 2;
        list = cl_draw_tabs(list, x, y0, fw, 0xF9);
        list = cl_draw_scrollbar(list, x + fw - 12, y0 + 27, 0xD1, cl.top[cl.tab], 4, cl.count[cl.tab], 1);
        for (i = 0, y = y0 + 20; i < 4; i++, y += 56) {
            k = cl.top[cl.tab] + i;
            if (k >= cl.count[cl.tab])
                break;
            list = cl_draw_entry(list, x + 5, y, w, stars, record, cl_entry(cl.tab, k));
        }
        switch (cl.state) {
        case 3:
            list = cl_draw_dim(list, cl.anim * 192 / 12);
            list = cl_draw_detail(list);
            break;
        default:
            if (cl.top[cl.tab] + cl.cursor[cl.tab] < cl.count[cl.tab])
                list = cl_draw_cursor(list, x + 6, y0 + 20 + cl.cursor[cl.tab] * 56, w - 2, 0x36);
            break;
        }
        EhPckt_Close(list);
        list = EhPckt_Open(5, 0);
        list = EhPckt_GuDisable(list, 1);
        YgFade_Draw((void **)&list);
        EhPckt_Close(list);
    }
}

unsigned int *cl_draw_clear(unsigned int *list)
{
    list = EhPckt_GuClearColor(list, 0xFF383B60);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    return EhPckt_GuClear(list, 0x17);
}

/* the list window with the three tabs on top; the current tab is lit */
unsigned int *cl_draw_tabs(unsigned int *list, int x, int y, int w, int h)
{
    void *tab = cl_res_get(0x1002);
    int y0;
    int v;
    int y1;
    int x1;
    int u0;
    int dy;
    int u1;
    int i;
    int tw;

    if (tab == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, tab);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    v = cl.tab * 32;
    y0 = y + 15;
    list = EhPckt_GuSpriteMode(list, 6, 6, 6, 6);
    list = EhPckt_GuDrawSprite(list, x, y0, 0, 64, v, 0, 0);
    y1 = y + h - 6;
    list = EhPckt_GuDrawSprite(list, x, y1, 0, 64, v + 11, 0, 0);
    list = EhPckt_GuSpriteMode(list, 14, 6, 14, 6);
    x1 = x + w - 14;
    list = EhPckt_GuDrawSprite(list, x1, y0, 0, 98, v, 0, 0);
    list = EhPckt_GuDrawSprite(list, x1, y1, 0, 98, v + 26, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 6, w - 20, 6);
    list = EhPckt_GuDrawSprite(list, x + 6, y0, 0, 70, v, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 6, y1, 0, 70, v + 11, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 1, 6, h - 27);
    list = EhPckt_GuDrawSprite(list, x, y0 + 6, 0, 64, v + 6, 0, 0);
    list = EhPckt_GuSpriteMode(list, 14, 1, 14, h - 27);
    list = EhPckt_GuDrawSprite(list, x1, y0 + 6, 0, 98, v + 6, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, w - 20, h - 27);
    list = EhPckt_GuDrawSprite(list, x + 6, y0 + 6, 0, 70, v + 6, 0, 0);
    YgFont_SetSize(13, 13);
    i = 0;
    v = 0;
    do {
        tw = w / (3 - i);
        dy = 0;
        w -= tw;
        if (i == 0)
            u0 = 0;
        else
            u0 = 16;
        u1 = i == 2 ? 48 : 32;
        if (i == cl.tab) {
            list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
            YgFont_SetDefaultColor(0xFFFFFFFF);
        } else {
            u0 += 8;
            u1 += 8;
            dy = 2;
            list = EhPckt_GuAmbientColor(list, 0x80FFFFFF);
            YgFont_SetDefaultColor(0xFF808080);
        }
        list = EhGimPckt_SetTextureSimple(list, tab);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 8, 18, 8, 18);
        list = EhPckt_GuDrawSprite(list, x, y, 0, u0, v, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + tw - 8, y, 0, u1, v, 0, 0);
        list = EhPckt_GuSpriteMode(list, 1, 18, tw - 16, 18);
        list = EhPckt_GuDrawSprite(list, x + 8, y, 0, u0 + 4, v, 0, 0);
        if (i != cl.tab) {
            list = EhPckt_GuScissor(list, x, y + dy, tw - 8, 13);
            list = EhPckt_GuEnable(list, 2);
        }
        YgFont_SetEhPckt(list);
        YgFont_PrintLine64((x + 4) * 64, (y + 3 + dy) * 64, (tw - 8) * 64, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), i + 0x60));
        list = YgFont_GetEhPckt();
        list = EhPckt_GuDisable(list, 2);
        i++;
        x += tw;
        v += 32;
    } while (i < 3);
    return list;
}

/* one line: card with face/number/name/rank, then the deck stars and the record when shown */
unsigned int *cl_draw_entry(unsigned int *list, int x, int y, int w, int stars, int record, ClEntry *e)
{
    void *parts = cl_res_get(0x1003);
    int xx;

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 8, 55, 8, 55);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xD4, 0x49, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + w - 8, y, 0, 0xE4, 0x49, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 55, w - 16, 55);
    list = EhPckt_GuDrawSprite(list, x + 8, y, 0, 0xDC, 0x49, 0, 0);
    list = cl_draw_card(list, x + 6, y + 4, e);
    xx = x + 0x135;
    if (stars) {
        list = cl_draw_stars(list, xx + 3, y + 5, e);
        xx += 0x65;
    }
    if (record)
        list = cl_draw_record(list, xx + 2, y + 5, e);
    return list;
}

/* rank -> string of its name */
unsigned short cl_rank_text[8] = { 0, 4, 5, 6, 7, 8, 9, 0 };

unsigned int *cl_draw_card(unsigned int *list, int x, int y, ClEntry *e)
{
    void *parts = cl_res_get(0x1003);
    int rank;
    int fx;
    int face;
    int lit;

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (!e->simple)
        rank = e->u.info->rank[e->u.info->cur];
    else
        rank = e->u.s.rank;
    list = EhPckt_GuSpriteMode(list, 100, 46, 100, 46);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0, 0x51, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 30, 1, 30);
    list = EhPckt_GuDrawSprite(list, x + 100, y, 0, 100, 0x51, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x12E, y, 0, 0x66, 0x51, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 30, 0xC9, 30);
    list = EhPckt_GuDrawSprite(list, x + 0x65, y, 0, 0x65, 0x51, 0, 0);
    YgFont_SetSize(11, 13);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    {
        unsigned short fmt[8] = { 'N', 'o', '.', '%', '0', '3', 'd', 0 };
        unsigned short num[16];
        YgSys_swprintf(num, fmt, e->num);
        fx = (x + 0x34) * 64;
        YgFont_PrintLine64(fx, y * 64, 0xB40, num);
    }
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetSize(13, 13);
    YgFont_PrintLineFit64(fx, (y + 15) * 64, 0xB40, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), 1));
    YgFont_PrintLineFit64(fx, (y + 32) * 64, 0xB40, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), 2));
    YgFont_SetSize(16, 16);
    cl_draw_name(x + 0x6A, y + 13, 200, e->id);
    list = YgFont_GetEhPckt();
    YgFont_SetSize(13, 13);
    list = cl_draw_rank(list, x + 100, y + 30, 6, rank);
    list = EhPckt_GuScissor(list, x + 3, y + 3, 40, 40);
    list = EhPckt_GuEnable(list, 2);
    if (!e->simple) {
        face = e->u.info->face + e->u.info->cur;
        lit = cl.state == 4 && e->id == cl.chosen;   /* the one just picked */
        list = cl_draw_face(list, x + 3, y + 3, face, lit);
        list = EhPckt_GuDisable(list, 2);
        if (e->u.info->cur > 0)
            list = cl_draw_face_arrow(list, x - 6, y + 35, face - 1, 0);
        if (e->u.info->cur < e->u.info->n - 1)
            list = cl_draw_face_arrow(list, x + 37, y + 35, face + 1, 1);
    } else {
        list = cl_draw_portrait(list, e->id, x - 2, y - 4, 100, cl_res_get(0x1006), cl_res_get(0x1007));
        list = EhPckt_GuDisable(list, 2);
    }
    return list;
}

/* the deck level as 1..3 stars; in the story mode the progress to the next level under them */
unsigned int *cl_draw_stars(unsigned int *list, int x, int y, ClEntry *e)
{
    void *parts = cl_res_get(0x1003);
    int i;
    int n;
    int v;
    int w;

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x62, 0x2E, 0x62, 0x2E);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x40, 0, 0, 0);
    v = YgSys_GetNpcPairStatus(e->id);
    switch (v) {
    case 3:
        n = 3;
        break;
    case 2:
        n = 2;
        break;
    case 1:
        n = 1;
        break;
    default:
        n = 0;
        break;
    }
    for (i = 0; i < n; i++) {
        list = EhPckt_GuSpriteMode(list, 30, 28, 30, 28);
        list = EhPckt_GuDrawSprite(list, x + i * 0x22, y, 0, 0x40 + i * 0x22, 0x2E, 0, 0);
    }
    if (cl.mode == 1 && YgSys_GetNpcType(e->id) == 1) {
        v = YgSys_GetTrust(e->id);
        w = v * 0x60 / 8000;
        if (w > 0) {
            if (v < 8000) {
                list = EhPckt_GuScissor(list, x + 1, y + 30, w, 16);
                list = EhPckt_GuEnable(list, 2);
            }
            list = EhPckt_GuSpriteMode(list, 12, 12, 12, 12);
            for (i = 0; i < 8; i++)
                list = EhPckt_GuDrawSprite(list, x + 1 + i * 12, y + 32, 0, 0xCE, 0, 0, 0);
            list = EhPckt_GuDisable(list, 2);
        }
    } else {
        list = EhPckt_GuSpriteMode(list, 1, 14, 1, 14);
        list = EhPckt_GuDrawSprite(list, x, y + 30, 0, 0xA4, 0x2E, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + 0x61, y + 30, 0, 0xA6, 0x2E, 0, 0);
        list = EhPckt_GuSpriteMode(list, 1, 14, 0x60, 14);
        list = EhPckt_GuDrawSprite(list, x + 1, y + 30, 0, 0xA5, 0x2E, 0, 0);
    }
    return list;
}

/* wins, draws and losses against the duelist */
unsigned int *cl_draw_record(unsigned int *list, int x, int y, ClEntry *e)
{
    void *parts = cl_res_get(0x1003);

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x29, 0x2E, 0x29, 0x2E);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xA4, 0, 0, 0);
    YgFont_SetSize(10, 12);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    cl_draw_number(x + 0x27, y, YgSys_GetVsRecord(0, e->id));
    cl_draw_number(x + 0x27, y + 15, YgSys_GetVsRecord(1, e->id));
    cl_draw_number(x + 0x27, y + 30, YgSys_GetVsRecord(2, e->id));
    return YgFont_GetEhPckt();
}

/* n (at most 999) right-aligned before x */
void cl_draw_number(int x, int y, int n)
{
    unsigned short ch[2] = { 0 };
    int cx;
    int v;
    int px;

    cx = x;
    v = n;
    if (v > 999)
        v = 999;
    px = x * 64;
    do {
        px -= 0x200;
        cx -= 8;
        ch[0] = v % 10 + '0';
        YgFont_PrintLine64(px, y * 64, (480 - cx) * 64, ch);
        v /= 10;
    } while (v > 0);
}

/* cursor box; pulses by 2 pixels every 8 frames */
unsigned int *cl_draw_cursor(unsigned int *list, int x, int y, int w, int h)
{
    void *parts = cl_res_get(0x1003);
    int grow;
    int d;
    int y0;
    int x0;
    int y1;
    int x1;
    int ym;

    if (parts == 0)
        return list;
    grow = ((EhGe_GetInfo()->frame >> 3) & 1) * 2;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuSpriteMode(list, 6, 6, 6, 6);
    d = grow / 2;
    y0 = y - 4 - d;
    x0 = x - 4 - d;
    list = EhPckt_GuDrawSprite(list, x0, y0, 0, 25, 20, 0, 0);
    x1 = x + w - 2 + d;
    list = EhPckt_GuDrawSprite(list, x1, y0, 0, 40, 20, 0, 0);
    y1 = y + h - 2 + d;
    list = EhPckt_GuDrawSprite(list, x0, y1, 0, 25, 41, 0, 0);
    list = EhPckt_GuDrawSprite(list, x1, y1, 0, 40, 41, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 1, 6, h + grow - 4);
    ym = y + 2 - d;
    list = EhPckt_GuDrawSprite(list, x0, ym, 0, 25, 26, 0, 0);
    list = EhPckt_GuDrawSprite(list, x1, ym, 0, 40, 26, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 6, w + grow - 4, 6);
    d = x + 2 - d;
    list = EhPckt_GuDrawSprite(list, d, y0, 0, 31, 20, 0, 0);
    list = EhPckt_GuDrawSprite(list, d, y1, 0, 31, 41, 0, 0);
    return list;
}

/* duelist name; in Japanese the ruby line above it moves it down */
void cl_draw_name(int x, int y, int w, unsigned short id)
{
    int h;

    if (YgSys_GetLang() == 0) {
        h = YgFont_GetStrHeight();
        YgFont_SetRubyCharFlg(1);
        y -= (YgFont_GetStrHeight() - h) >> 6;
    }
    CL_NAME_PRINT(x * 64, y * 64, w * 64, YgSys_GetChrNameFromID(0, id));
    YgFont_SetRubyCharFlg(0);
}

/* rank plate, colored by rank */
unsigned int *cl_draw_rank(unsigned int *list, int x, int y, int dx, unsigned short rank)
{
    void *parts = cl_res_get(0x1003);

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    switch (rank) {
    case 1:
        list = EhPckt_GuAmbientColor(list, 0xFF7E7FFF);
        break;
    case 2:
        list = EhPckt_GuAmbientColor(list, 0xFF87E9F5);
        break;
    case 3:
        list = EhPckt_GuAmbientColor(list, 0xFFFFAFA0);
        break;
    default:
        list = EhPckt_GuAmbientColor(list, 0xFFA7D2E9);
        break;
    }
    list = EhPckt_GuSpriteMode(list, 1, 16, 1, 16);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 100, 0x6F, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0xCA, y, 0, 0x66, 0x6F, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 16, 0xC9, 16);
    list = EhPckt_GuDrawSprite(list, x + 1, y, 0, 0x65, 0x6F, 0, 0);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(13, 13);
    YgFont_PrintLine64((x + dx) * 64, (y + 2) * 64, 0x3200, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), cl_rank_text[rank]));
    return YgFont_GetEhPckt();
}

/* scroll arrow (down = 1 for the lower one), blinking once per `period` frames */
unsigned int *cl_draw_arrow(unsigned int *list, int x, int y, unsigned char down, unsigned int period,
                            int blink, int base, unsigned int time, void *gim)
{
    unsigned int half = period >> 1;
    int v;
    float a;

    if (down == 1)
        v = 8;
    else
        v = 0;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (base) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuSpriteMode(list, 8, 8, 8, 8);
        list = EhPckt_GuDrawSprite(list, x, y, 0, 46, v + 48, 0, 0);
    }
    if (!blink)
        return list;
    time %= period;
    if (time < half)
        a = (float)time / (float)half;
    else
        a = (float)(period - time) / (float)half;
    if (a < 0.0f)
        a = 0.0f;
    if (a > 1.0f)
        a = 1.0f;
    list = EhPckt_GuAmbientColor(list, ((unsigned int)(255.0f * a) << 24) | 0xFFFFFF);
    list = EhPckt_GuSpriteMode(list, 8, 8, 8, 8);
    return EhPckt_GuDrawSprite(list, x, y, 0, 46, v, 0, 0);
}

/* scroll bar: knob size and position from the position, the window and the total; `anim` picks the
   knob frames */
unsigned int *cl_draw_scrollbar(unsigned int *list, int x, int y, int h, int pos, int page, int total, int anim)
{
    int track = h - 2;         /* becomes the knob offset */
    void *parts = cl_res_get(0x1003);
    int knob;
    int period_up;
    int period_down;
    int k;

    if (parts == 0)
        return list;
    if (total <= page) {
        knob = track;
        track = 0;
    } else {
        knob = ALLEGREX_MAX(page * track / total, 10);
        track = ALLEGREX_MIN(ALLEGREX_MAX(pos * (track - knob) / (total - page), 0), h - 2 - knob);
    }
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuSpriteMode(list, 8, 5, 8, 5);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 55, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y + h - 5, 0, 55, 15, 0, 0);
    list = EhPckt_GuSpriteMode(list, 8, 5, 8, h - 10);
    list = EhPckt_GuDrawSprite(list, x, y + 5, 0, 55, 5, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 5, 4, 5);
    k = anim & 1;
    list = EhPckt_GuDrawSprite(list, x + 2, y + track + 2, 0, 55, (k + 1) * 20, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 2, knob + (y + track - 3), 0, 55, k * 20 + 0x23, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 5, 4, knob - 10);
    list = EhPckt_GuDrawSprite(list, x + 2, y + track + 7, 0, 55, k * 20 + 0x19, 0, 0);
    period_up = EhGe_GetInfo()->fps;
    list = cl_draw_arrow(list, x, y - 7, 0, period_up, pos > 0, 1, EhGe_GetInfo()->frame, parts);
    period_down = EhGe_GetInfo()->fps;
    return cl_draw_arrow(list, x, y + h + 2, 1, period_down, pos < total - page, 1, EhGe_GetInfo()->frame, parts);
}

unsigned int *cl_draw_header(unsigned int *list)
{
    void *parts = cl_res_get(0x1003);

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 12, 23, 12, 23);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 20, 0, 0);
    list = EhPckt_GuDrawSprite(list, 468, 0, 0, 13, 20, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 23, 456, 23);
    list = EhPckt_GuDrawSprite(list, 12, 0, 0, 12, 20, 0, 0);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(0x200, 0x100, 0x7600, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), 3));
    return YgFont_GetEhPckt();
}

/* full screen black at `alpha` behind the detail page */
unsigned int *cl_draw_dim(unsigned int *list, unsigned char alpha)
{
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, alpha << 24);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    return EhPckt_GuEnable(list, 1);
}

/* detail page of the duelist under the cursor */
unsigned int *cl_draw_detail(unsigned int *list)
{
    ClEntry *e = cl_entry(cl.tab, cl.top[cl.tab] + cl.cursor[cl.tab]);
    unsigned short colon[2] = { ':', 0 };
    int x;
    int w;
    int nx;
    unsigned short *text;
    int px;
    int pw;

    list = cl_draw_bustup(list, e);
    x = 8;
    if (cl.anim < 12)
        x = 8 - (12 - cl.anim) * 299 / 12;
    list = cl_draw_detail_frame(list, x, 0x22);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    text = YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), 10);
    px = x + 7;
    pw = (480 - px) * 64;
    px *= 64;
    YgFont_PrintLine64(px, 0xC00, pw, text);
    w = YgFont_GetNextDrawXPos();
    YgFont_PrintLine64(px, 0x1000, pw, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), 11));
    if (w < YgFont_GetNextDrawXPos())
        w = YgFont_GetNextDrawXPos();
    YgFont_PrintLine64(w, 0xBC0, 0x800, colon);
    YgFont_PrintLine64(w, 0x1000, 0x800, colon);
    nx = YgFont_GetNextDrawXPos() >> 6;
    YgFont_SetSize(16, 16);
    cl_draw_name(nx + 7, 0x2E, 200, e->id);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFF163A4A);
    list = YgFont_GetEhPckt();
    text = e->u.info->text[e->u.info->cur];
    if (text) {
        if (YgSys_GetLang() == 0)
            YgFont_SetRubyCharFlg(1);
        list = EhPckt_GuScissor(list, 0, 0x55, 480, 0x99);
        list = EhPckt_GuEnable(list, 2);
        YgFont_SetEhPckt(list);
        YgFont_PrintBox64((x + 11) * 64, 0x1540 - cl.scroll, 0x4180, cl.scroll_max + 0x2640, text, -1);
        list = YgFont_GetEhPckt();
        list = EhPckt_GuDisable(list, 2);
        list = cl_draw_scrollbar(list, x + 0x112, 0x5B, 0x8D, (unsigned int)cl.scroll, 0x2640, cl.scroll_max + 0x2640, 0);
        if (YgSys_GetLang() == 0)
            YgFont_SetRubyCharFlg(0);
    }
    YgFont_SetDefaultColor(0xFF000000);
    list = cl_draw_rank(list, nx + 4, 0x3E, 3, e->u.info->rank[e->u.info->cur]);
    if (e->u.info->voice)
        list = cl_draw_voicebar(list, cl.voice);
    return list;
}

unsigned int *cl_draw_detail_frame(unsigned int *list, int x, int y)
{
    void *parts = cl_res_get(0x1003);

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 6, 6, 6);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xEC, 0x52, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x11D, y, 0, 0xFA, 0x52, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y + 0xD2, 0, 0xEC, 0x60, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x11D, y + 0xD2, 0, 0xFA, 0x60, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 6, 0x117, 6);
    list = EhPckt_GuDrawSprite(list, x + 6, y, 0, 0xF2, 0x52, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 6, y + 0xD2, 0, 0xF2, 0x60, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 1, 6, 0xCC);
    list = EhPckt_GuDrawSprite(list, x, y + 6, 0, 0xEC, 0x58, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x11D, y + 6, 0, 0xFA, 0x58, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x117, 0xCC);
    list = EhPckt_GuDrawSprite(list, x + 6, y + 6, 0, 0xF2, 0x58, 0, 0);
    x = x + 5U;                /* the inner frame (unsigned: the original does not fold the offsets) */
    y = y + 0x2DU;
    list = EhPckt_GuSpriteMode(list, 6, 6, 6, 6);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xEC, 0x66, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y + 0x9F, 0, 0xEC, 0x74, 0, 0);
    list = EhPckt_GuSpriteMode(list, 12, 6, 12, 6);
    list = EhPckt_GuDrawSprite(list, x + 0x10C, y, 0, 0xF4, 0x66, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x10C, y + 0x9F, 0, 0xF4, 0x74, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 6, 0x106, 6);
    list = EhPckt_GuDrawSprite(list, x + 6, y, 0, 0xF2, 0x66, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 6, y + 0x9F, 0, 0xF2, 0x74, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 1, 6, 0x99);
    list = EhPckt_GuDrawSprite(list, x, y + 6, 0, 0xEC, 0x6C, 0, 0);
    list = EhPckt_GuSpriteMode(list, 12, 1, 12, 0x99);
    list = EhPckt_GuDrawSprite(list, x + 0x10C, y + 6, 0, 0xF4, 0x6C, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x106, 0x99);
    return EhPckt_GuDrawSprite(list, x + 6, y + 6, 0, 0xF2, 0x6C, 0, 0);
}

/* the duelist's bust-up (body + mouth) sliding in with the page, cross-faded on costume change */
unsigned int *cl_draw_bustup(unsigned int *list, ClEntry *e)
{
    void *body = cl_bustup_get(e, 0);
    void *mouth;
    unsigned int opts[24];
    int x0;
    int k;
    int t;

    if (body == 0)
        return list;
    mouth = cl_bustup_get(e, 1);
    memset(opts, 0, sizeof(opts));
    opts[0] = EhGe_GetInfo()->frame;
    opts[3] = 0x10000;
    if (cl.fade) {
        opts[3] = 0x10004;
        opts[19] = cl.alpha;
        opts[18] = 0xFF;
        opts[17] = 0xFF;
        opts[16] = 0xFF;
    }
    x0 = 400;
    k = 250;
    if (e->id == 0x11) {
        x0 = 0x208;
        k = 0x1EF;
    }
    t = cl.anim * k / 12;
    if (t < cl.slide) {
        if (cl.slide - 20 < t)
            cl.slide = t;
        else
            cl.slide = cl.slide - 20;
    } else if (cl.slide < t) {
        if (t < cl.slide + 20)
            cl.slide = t;
        else
            cl.slide = cl.slide + 20;
    }
    ((float *)opts)[5] = x0 - cl.slide;
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, body, opts);
    list = EhfDraw_DrawParam(list, mouth, opts);
    return EhfDraw_SetupViewPost(list);
}

/* voice index -> string of its name */
unsigned short cl_voice_text[124] = {
    54, 55, 56, 56, 56, 56, 57, 57, 57, 57, 58, 58, 58, 58, 59, 59, 59, 60, 60, 60,
    60, 61, 61, 61, 61, 61, 61, 62, 63, 63, 63, 63, 64, 64, 64, 65, 65, 65, 66, 66,
    66, 67, 67, 67, 68, 68, 68, 69, 69, 69, 70, 70, 70, 71, 71, 71, 72, 72, 72, 73,
    74, 75, 95, 94, 94, 94, 94, 76, 76, 76, 77, 77, 77, 77, 78, 78, 78, 79, 79, 79,
    80, 80, 80, 81, 81, 81, 81, 82, 82, 83, 83, 84, 84, 84, 84, 84, 84, 84, 84, 85,
    85, 85, 85, 86, 86, 87, 87, 87, 88, 88, 88, 88, 88, 88, 88, 88, 88, 89, 90, 91,
    92, 92, 92, 93,
};

/* voice test bar: number and name of the voice, blinking arrows */
unsigned int *cl_draw_voicebar(unsigned int *list, int voice)
{
    void *gim = cl_res_get(0x1008);
    int i;
    int y;
    int x;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    y = 0xFC;
    if (cl.anim < 12)
        y += (12 - cl.anim) * 20 / 12;
    list = EhPckt_GuSpriteMode(list, 64, 20, 64, 20);
    for (i = 0, x = 0; i < 4; i++, x += 64)
        list = EhPckt_GuDrawSprite(list, x, y, 0, (i & 1) << 6, (i >> 1) * 20, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x2A, 20, 0x2A, 20);
    list = EhPckt_GuDrawSprite(list, i * 64, y, 0, 0, 0x28, 0, 0);
    if (EhGe_GetInfo()->frame >> 3 & 1) {
        if (voice > 0) {
            list = EhPckt_GuSpriteMode(list, 6, 10, 6, 10);
            list = EhPckt_GuDrawSprite(list, 0x65, y + 4, 0, 0x2A, 0x2C, 0, 0);
        }
        if (voice < cl.n_voices - 1) {
            list = EhPckt_GuSpriteMode(list, 6, 10, 6, 10);
            list = EhPckt_GuDrawSprite(list, 0x121, y + 4, 0, 0x30, 0x2C, 0, 0);
        }
    }
    if (cl.bgm_wait)
        return list;
    YgFont_SetSize(11, 14);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    cl_draw_number(0x60, y + 3, voice + 1);
    YgFont_SetSize(14, 14);
    YgFont_PrintLineFit64(0x1C00, (y + 3) * 64, 0x2B00, YgSys_GetStrFromResource(cl_res_get(CL_STRINGS), cl_voice_text[cl.voices[voice]]));
    return YgFont_GetEhPckt();
}

/* face icon (main_face02.gim when lit) */
unsigned int *cl_draw_face(unsigned int *list, int x, int y, int face, int lit)
{
    void *gim;

    if (lit == 0)
        gim = cl_res_get(0x1004);
    else
        gim = cl_res_get(0x1005);
    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 40, 40, 40, 40);
    return EhPckt_GuDrawSprite(list, x, y, 0, face % 8 * 40, face / 8 * 40, 0, 0);
}

/* small preview of the previous/next costume with a blinking arrow */
unsigned int *cl_draw_face_arrow(unsigned int *list, int x, int y, int face, int right)
{
    void *parts = cl_res_get(0x1003);
    void *gim;

    if (parts == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, parts);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 13, 13, 13, 13);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xE6, 0, 0, 0);
    if (EhGe_GetInfo()->frame >> 3 & 1) {
        if (right == 0) {
            list = EhPckt_GuSpriteMode(list, 8, 11, 8, 11);
            list = EhPckt_GuDrawSprite(list, x + 12, y + 1, 0, 0xCD, 0x10, 0, 0);
        } else {
            list = EhPckt_GuSpriteMode(list, 8, 11, 8, 11);
            list = EhPckt_GuDrawSprite(list, x - 8, y + 1, 0, 0xD5, 0x10, 0, 0);
        }
    }
    gim = cl_res_get(0x1004);
    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = EhPckt_GuSpriteMode(list, 40, 40, 10, 10);
    return EhPckt_GuDrawSprite(list, x + 1, y + 1, 0, face % 8 * 40, face / 8 * 40, 0, 0);
}
