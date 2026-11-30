// @range 0x08805CA4-0x0880681C
// @data 0x0880DBA0-0x0880DC50
/* 2D part of the screen and the per-frame draw export: background, title bar with the completion
   percentage, the skip menu with the page number, the pointing hand over the cursor and the digits. */
#include "libcardalbum.h"

typedef struct CaPoint {       /* screen position of the hand (stored as two ints) */
    unsigned short x, pad0;
    unsigned short y, pad1;
} CaPoint;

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
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *ehf, void *opts);
GfxState *EhGe_GetInfo(void);
void EhGum_MatrixMode(int mode);
void YgSys_PerfectDetail_Draw(void);

void ca_gfx_begin3d(void);
void ca_book_draw(void);
void ca_pages_draw(void);
unsigned int *ca_draw_bg(unsigned int *list);
unsigned int *ca_draw_hand(unsigned int *list);
unsigned int *ca_draw_header(unsigned int *list);
unsigned int *ca_draw_footer(unsigned int *list);
unsigned int *ca_draw_number(unsigned int *list, int x, short y, int n, int step);
unsigned int *ca_index_draw(unsigned int *list);
CaPage *ca_cur_page(void);

/* `switch (state) { case K: return; }` no lugar do `state != K &&`: o return de case é alvo de desvio e faz o mwcc
   manter as cópias mortas depois de cada `b`, como o original (docs/matching.md, rodada 19) */
/* 0x08805CA4: export, once per frame */
void cardalbum_draw(void)
{
    unsigned int *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    switch (ca.state) {
    case 8:
        return;
    }
    if (ca.state == 0)
        return;
    {
        if (ca.detail) {
            YgSys_PerfectDetail_Draw();
        } else {
            list = EhPckt_Open(0, 0);
            list = EhPckt_GuEnable(list, 9);
            list = EhPckt_GuEnable(list, 4);
            list = EhPckt_GuTexFunc(list, 0, 1);
            list = EhPckt_GuTexFilter(list, 0, 0);
            list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
            list = EhPckt_GuDisable(list, 1);
            list = ca_draw_bg(list);
            EhPckt_Close(list);
            ca_gfx_begin3d();
            EhGum_MatrixMode(2);
            ca_book_draw();
            ca_pages_draw();
            list = EhPckt_Open(4, 0);
            list = EhPckt_GuEnable(list, 9);
            list = EhPckt_GuEnable(list, 4);
            list = EhPckt_GuTexFunc(list, 0, 1);
            list = EhPckt_GuTexFilter(list, 0, 0);
            list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
            list = EhPckt_GuDisable(list, 1);
            list = ca_draw_header(list);
            list = ca_draw_footer(list);
            if (ca.state == 3)
                list = ca_draw_hand(list);
            list = YgSys_CardDetail_DrawSimple(list, &ca.panel);
            if (ca.state == 5)
                list = ca_index_draw(list);
            EhPckt_Close(list);
            list = EhPckt_Open(5, 0);
            list = EhPckt_GuDisable(list, 1);
            YgFade_Draw((void **)&list);
            EhPckt_Close(list);
        }
    }
}

/* 480x272 background in 64-pixel strips; the bottom 16 lines come from the right edge, rotated */
unsigned int *ca_draw_bg(unsigned int *list)
{
    void *gim = ca_res_get(CA_BG);
    int i;
    int x;
    int v;
    int j;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 64, 256, 64, 256);
    for (i = 0, x = 0; i < 7; i++, x += 64)
        list = EhPckt_GuDrawSprite(list, x, 0, 0, x, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 32, 256, 32, 256);
    list = EhPckt_GuDrawSprite(list, i * 64, 0, 0, i * 64, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 16, 64, 64, 16);
    for (j = 0, v = 0; j < 4; j++, v += 64) {
        list = EhPckt_GuDrawSprite(list, 256 - (j + 1) * 64, 256, 0, 480, v, 0, 3);
        list = EhPckt_GuDrawSprite(list, 512 - (j + 1) * 64, 256, 0, 496, v, 0, 3);
    }
    return list;
}

/* where the hand points: the 18 card cells, then the menu entries */
CaPoint ca_hand_cells[18] = {
    { 180, 0, 57, 0 }, { 223, 0, 57, 0 }, { 266, 0, 57, 0 },
    { 349, 0, 57, 0 }, { 393, 0, 57, 0 }, { 436, 0, 57, 0 },
    { 178, 0, 113, 0 }, { 222, 0, 113, 0 }, { 266, 0, 113, 0 },
    { 350, 0, 113, 0 }, { 395, 0, 113, 0 }, { 440, 0, 113, 0 },
    { 175, 0, 171, 0 }, { 221, 0, 171, 0 }, { 266, 0, 171, 0 },
    { 352, 0, 171, 0 }, { 397, 0, 171, 0 }, { 442, 0, 171, 0 },
};
unsigned short ca_hand_menu[6] = { 173, 212, 251, 369, 408, 447 };

/* the pointing hand, tapping (frames 1 every other 4 frames) */
unsigned int *ca_draw_hand(unsigned int *list)
{
    void *gim = ca_res_get(CA_HAND);
    unsigned short x;
    unsigned short y;
    unsigned short v;
    int flip = 0;

    if (gim == 0)
        return list;
    v = 0x80;
    switch (ca.cur.area) {
    case 0:
        x = ca_hand_cells[ca.cur.pos].x;
        y = ca_hand_cells[ca.cur.pos].y;
        break;
    case 1:
        if (ca.cur.side == 0) {
            flip = 1;
            x = 0x96;
        } else {
            x = 0x1B8;
        }
        y = 200;
        v = 0xA0;
        break;
    case 2:
        y = 0xF0;
        x = ca_hand_menu[ca.cur.item];
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 32, 32, 32, 32);
    {
        unsigned char frames[10] = { 0, 0, 0, 0, 0, 1, 0, 1, 0, 1 };
        return EhPckt_GuDrawSprite(list, x, y, 0, frames[(EhGe_GetInfo()->frame >> 2) % 10] * 32 + 64, v, flip, 0);
    }
}

/* title bar: name of the screen, the "collected" label and the per mille as "99.9%" */
unsigned int *ca_draw_header(unsigned int *list)
{
    unsigned short ch[2] = { 0 };
    void *gim = ca_res_get(CA_MISC);
    int w;

    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 12, 25, 12, 25);
        list = EhPckt_GuDrawSprite(list, 0x91, 0, 0, 0, 20, 0, 0);
        list = EhPckt_GuSpriteMode(list, 1, 25, 0x137, 25);
        list = EhPckt_GuDrawSprite(list, 0x9D, 0, 0, 6, 20, 0, 0);
        list = EhPckt_GuSpriteMode(list, 12, 25, 12, 25);
        list = EhPckt_GuDrawSprite(list, 0x1D4, 0, 0, 13, 20, 0, 0);
    }
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(0x2580, 0x100, 0x2D00, YgSys_GetStrFromResource(ca_res_get(CA_STRINGS), 1));
    w = YgFont_GetStrWidth(YgSys_GetStrFromResource(ca_res_get(CA_STRINGS), 2));
    YgFont_PrintLine64(0x68C0 - w, 0x100, w + 0x40, YgSys_GetStrFromResource(ca_res_get(CA_STRINGS), 2));
    ch[0] = '%';
    YgFont_PrintLine64(0x7380, 0x100, 0x480, ch);
    if (ca.permille > 999) {
        list = YgFont_GetEhPckt();
        YgFont_SetSize(12, 14);
        return ca_draw_number(list, 0x1CC, 4, 100, 9);
    } else {
        ch[0] = '.';
        YgFont_PrintLine64(0x6FC0, 0x100, 0x840, ch);
        list = YgFont_GetEhPckt();
        YgFont_SetSize(12, 14);
        list = ca_draw_number(list, 0x1BF, 4, ca.permille / 10 % 100, 9);
        return ca_draw_number(list, 0x1CC, 4, ca.permille % 10, 9);
    }
}

/* skip menu (animated) with "page/pages", or the label of the extra pages */
unsigned int *ca_draw_footer(unsigned int *list)
{
    void *ehf = ca_res_get(CA_SKIPMENU);
    CaPage *p;
    int w;
    unsigned int opts[24] __attribute__((aligned(16)));  /* 16-byte aligned like a VFPU block */

    if (ehf) {
        memset(opts, 0, sizeof(opts));
        opts[0] = EhGe_GetInfo()->frame;
        list = EhfDraw_SetupViewPre(list);
        list = EhfDraw_DrawParam(list, ehf, opts);
        list = EhfDraw_SetupViewPost(list);
    }
    YgFont_SetSize(12, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    p = ca_cur_page();
    if (p) {
        if (p->page >= CA_PAGES(ca.n_cards)) {
            w = YgFont_GetStrWidth(YgSys_GetStrFromResource(ca_res_get(CA_STRINGS), 4));
            YgFont_SetEhPckt(list);
            YgFont_PrintLine64(0x4E40 - w / 2, 0x3DC0, 0xF00, YgSys_GetStrFromResource(ca_res_get(CA_STRINGS), 4));
            list = YgFont_GetEhPckt();
        } else {
            unsigned short slash[2] = { '/', 0 };
            list = ca_draw_number(list, 0x135, 0xF7, (p->page + 1) % 1000, 9);
            list = ca_draw_number(list, 0x157, 0xF7, CA_PAGES(ca.n_cards) % 1000, 9);
            YgFont_SetEhPckt(list);
            YgFont_PrintLine64(0x4D80, 0x3DC0, 0x2A80, slash);
            list = YgFont_GetEhPckt();
        }
    }
    return list;
}

/* n right-aligned with its last digit at x, digits `step` pixels apart */
unsigned int *ca_draw_number(unsigned int *list, int x, short y, int n, int step)
{
    unsigned short ch[2] = { '0', 0 };
    unsigned int cx = (unsigned short)x;

    YgFont_SetEhPckt(list);
    do {
        cx = (unsigned short)(cx - step);
        ch[0] = n % 10 + '0';
        YgFont_PrintLine64(cx * 64, y * 64, (480 - cx) * 64, ch);
        n /= 10;
    } while (n > 0);
    return YgFont_GetEhPckt();
}
