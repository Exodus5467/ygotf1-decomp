// @range 0x08804B50-0x08805FF8
// @data 0x0880CBBC-0x0880CC1C
/* 2D part of the machine and the per-frame draw export: background, machine panel, the EHF
   animations of the panel, the message window with its cursor, the card coming out (rendered to a
   texture, then drawn zoomed and fading), the white flash, and the name of the new card. */
#include "libconv_machine.h"

typedef struct CmVtx {          /* GE vertex: uv, color, xyz (0x80019F) */
    float u, v;
    unsigned int color;
    float x, y, z;
} CmVtx;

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
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *EhPckt_GuDrawArray(unsigned int *list, int prim, unsigned int vtype, int count, void *indices, void *vertices);
void *EhPckt_GuGetMemory(unsigned int **list, int bytes);
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *YgSys_CardDetail_DrawSimpleFace(unsigned int *list, int x, int y, unsigned int id);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *gim);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *ehf, void *opts);
int EhfDraw_GetCurrentFrame(void *e);
int EhfDraw_GetLastFrame(void *e);
int EhfDraw_SetCurrentFrame(void *e, unsigned int frame);
GfxState *EhGe_GetInfo(void);
char *sceGeEdramGetAddr(void);
void EhGum_MatrixMode(int mode);
void YgSys_PerfectDetail_Draw(void);
void libselect_card_08807630(void);
int YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, int max_glyphs);
unsigned short *CARD_GetCardName(int id);

unsigned int *cm_draw_bg(unsigned int *list);
unsigned int *cm_draw_machine(unsigned int *list);
unsigned int *cm_draw_anim(unsigned int *list, int which);
unsigned int *cm_draw_message(unsigned int *list);
unsigned int *cm_draw_cards(unsigned int *list);
unsigned int *cm_draw_flash(unsigned int *list, unsigned char alpha);
unsigned int *cm_draw_dim(unsigned int *list, unsigned char alpha);
unsigned int *cm_draw_name(unsigned int *list, int x, int y);
unsigned int *cm_draw_hint(unsigned int *list);
void cm_anim_get(int which, unsigned short *id, unsigned short *speed);
void cm_gfx_begin3d(void);
void cm_draw_lid(void);
void cm_draw_card3d(CmCard *c);
void cm_draw_result3d(void);

/* `switch (cm.state) { case 0: return; }`: o return de case é alvo de desvio e faz o mwcc manter as cópias mortas
   depois de cada `b`, como o original (docs/matching.md, rodada 19); case 3 antes de 4/5 (testes 5, 4, 3) */
/* 0x08804B50: export, once per frame (libselect_card draws itself while it is up) */
void conv_draw(void)
{
    unsigned int *list;
    int i;

    if (cm.selecting) {
        libselect_card_08807630();
        return;
    }
    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    switch (cm.state) {
    case 0:
        return;
    }
    if (cm.detail) {
        YgSys_PerfectDetail_Draw();
        return;
    }
    list = EhPckt_Open(1, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    list = cm_draw_cards(list);
    list = cm_draw_bg(list);
    list = cm_draw_anim(list, 0);
    list = cm_draw_anim(list, 1);
    list = cm_draw_anim(list, 2);
    list = cm_draw_anim(list, 3);
    list = cm_draw_anim(list, 5);
    list = cm_draw_machine(list);
    list = cm_draw_message(list);
    EhPckt_Close(list);
    cm_gfx_begin3d();
    EhGum_MatrixMode(2);
    cm_draw_lid();
    switch (cm.state) {
    case 3:
        for (i = 0; i < cm.n_cards; i++)
            cm_draw_card3d(&cm.flying[i]);
        break;
    case 4:
    case 5:
        if (cm.dim) {
            list = EhPckt_Open(2, 0);
            list = cm_draw_dim(list, cm.dim);
            EhPckt_Close(list);
        }
        cm_draw_result3d();
        break;
    }
    list = EhPckt_Open(4, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    if (cm.state == 5) {
        list = cm_draw_name(list, cm.name_x, 0xDD);
        if (cm.name_shown)
            list = cm_draw_hint(list);
    }
    list = cm_draw_anim(list, 6);
    list = cm_draw_anim(list, 7);
    list = cm_draw_anim(list, 8);
    EhPckt_Close(list);
    list = EhPckt_Open(5, 0);
    list = EhPckt_GuDisable(list, 1);
    YgFade_Draw((void **)&list);
    EhPckt_Close(list);
}

/* 480x272 background in 64-pixel strips; the bottom 16 lines come from the right edge, rotated */
unsigned int *cm_draw_bg(unsigned int *list)
{
    void *gim = cm_res_get(0x1001);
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

/* the machine panel (cover.gim) */
unsigned int *cm_draw_machine(unsigned int *list)
{
    void *gim = cm_res_get(0x1002);
    int i;
    int u;
    int x;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 64, 160, 64, 160);
    for (i = 0, u = 0, x = 0x83; i < 3; i++, u += 64, x += 64)
        list = EhPckt_GuDrawSprite(list, x, 0x5A, 0, u, 0, 0, 0);
    return list;
}

/* animation slot `which` (cm_anims): plays at its speed, wrapping before the end */
unsigned int *cm_draw_anim(unsigned int *list, int which)
{
    unsigned short id;
    unsigned short speed;
    unsigned int opts[27];     /* EhfOpts, 0x60 used */
    void *e;
    int f;

    cm_anim_get(which, &id, &speed);
    if (speed == 0)
        return list;
    e = cm_res_get(id);
    if (e == 0)
        return list;
    memset(opts, 0, 0x60);
    opts[0] = EhGe_GetInfo()->frame;
    list = EhfDraw_SetupViewPre(list);
    if (speed == 1) {
        list = EhfDraw_DrawParam(list, e, opts);
    } else {
        f = EhfDraw_GetCurrentFrame(e);
        f += speed;
        if (f >= EhfDraw_GetLastFrame(e) - 1)
            f %= EhfDraw_GetLastFrame(e) - 1;
        EhfDraw_SetCurrentFrame(e, f);
        list = EhfDraw_DrawParam(list, e, opts);
    }
    list = EhfDraw_SetupViewPost(list);
    list = EhPckt_GuEnable(list, 4);
    return EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
}

/* message window text, typed out, with the blinking block cursor after it */
unsigned int *cm_draw_message(unsigned int *list)
{
    unsigned int cx;
    unsigned int cy;
    unsigned int x;
    unsigned int y;
    unsigned short ch[2];
    unsigned short w;
    unsigned short h;

    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(14, 14);
    YgFont_PrintBox64(0x940, 0x740, 0x4700, 0x780, cm.text, cm.text_pos);
    list = YgFont_GetEhPckt();
    if (cm.state == 5)
        return list;
    YgFont_SetSize(14, 14);
    if (cm.typing || (EhGe_GetInfo()->frame >> 3 & 1)) {
        cx = YgFont_GetNextDrawXPos();
        cy = YgFont_GetNextDrawYPos();
        y = (cy - YgFont_GetStrHeight()) >> 6;
        x = cx >> 6;
        memcpy(ch, YgSys_GetStrFromResource(cm_res_get(CM_STRINGS), 1), 2);
        ch[1] = 0;
        w = YgFont_GetStrWidth(ch) >> 6;
        h = YgFont_GetStrHeight() >> 6;
        if (x + w > 0x141) {
            x = 0x25;
            y += YgFont_GetStrHeight() >> 6;
        }
        list = EhPckt_GuDisable(list, 9);
        list = EhPckt_GuTexFunc(list, 4, 0);
        list = EhPckt_GuAmbientColor(list, YgFont_GetDefaultColor());
        list = EhPckt_GuSpriteMode(list, 0, 0, w - 2, h);
        list = EhPckt_GuDrawSprite(list, x + 1, y, 0, 0, 0, 0, 0);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    }
    return list;
}

/* corners of the card picture (u, v, then x, y on a 108x154 card) */
float cm_card_vtx[6][4] = {
    { 108.0f, 0.0f, 108.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 108.0f, 77.0f, 108.0f, 77.0f },
    { 0.0f, 77.0f, 0.0f, 77.0f },
    { 108.0f, 154.0f, 108.0f, 154.0f },
    { 0.0f, 154.0f, 0.0f, 154.0f },
};

/* the converted card (zooming, then folding open) and the cards burning in the machine */
unsigned int *cm_draw_cards(unsigned int *list)
{
    CmVtx *v;
    int z;
    int w;
    int h;
    int x;
    int y;
    int i;
    int d;
    float f;
    CmCard *c;
    int t;
    int cw;
    int ch;
    int cx;
    int cy;

    switch (cm.state) {
    case 4:
        if (cm.result == 0)
            break;
        v = EhPckt_GuGetMemory(&list, 0x90);
        z = cm.zoom;
        if (z > 0x80)
            z = 0x80;
        w = z * 0x4E / 128;
        h = z * 0x70 / 128;
        x = (0xB9 - w) / 2 + 0x83;
        y = (0x8D - h) / 2 + 0x5A;
        list = EhGe_StartRenderBuffer(list, 0x160000, 0xFFFFFFFF, 0x80, 0x100, 3);
        list = YgSys_CardDetail_DrawSimpleFace(list, 0, 0, cm.result);
        list = EhGe_FinishRenderBuffer(list);
        list = EhPckt_GuTexFlush(list);
        list = EhPckt_GuTexFunc(list, 0, 0);
        list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
        list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, sceGeEdramGetAddr() + 0x160000);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFF);
        memset(v, 0, 0x90);
        for (i = 0; i < 6; i++) {
            v[i].x = x + w * cm_card_vtx[i][0] / 108.0f;
            v[i].y = y + h * cm_card_vtx[i][1] / 154.0f;
            v[i].u = cm_card_vtx[i][2];
            v[i].v = cm_card_vtx[i][3];
            v[i].color = cm.glow << 24 | 0xFFFFFF;
        }
        if (cm.zoom > 0x80) {
            z = cm.zoom - 0x80;
            d = z * 0x6B / 8;
            v[2].x += d;
            v[3].x -= d;
            d = z * 0x70 / 32;
            v[0].y += d;
            v[1].y += d;
            v[4].y -= d;
            v[5].y -= d;
        }
        list = EhPckt_GuDrawArray(list, 4, 0x80019F, 6, 0, v);
    }
    list = EhPckt_GuTexFunc(list, 0, 1);
    switch (cm.flash_fade) {
    case 1:
        if (cm.flash >= 0xFB) {
            cm.flash = 0xFF;
            cm.flash_fade = 0;
        } else {
            cm.flash += 4;
        }
        break;
    case 2:
        if (cm.flash < 9) {
            cm.flash = 0;
            cm.flash_fade = 0;
        } else {
            cm.flash -= 8;
        }
        break;
    }
    list = cm_draw_flash(list, cm.flash);
    switch (cm.state) {
    case 4:
        for (i = 0; i < cm.n_cards; i++) {
            c = &cm.flying[i];
            if (c->state == 3 && c->t > 0) {
                t = 0x15 - c->t;
                cw = t * t * 0x4E / 0x1B9;
                ch = t * t * 0x70 / 0x1B9;
                cx = c->x + 220.0f - cw / 2;
                cy = c->y + 160.0f - ch / 2;
                list = EhPckt_GuTexFlush(list);
                list = EhGe_StartRenderBuffer(list, 0x160000, 0xFFFFFFFF, 0x80, 0x100, 3);
                list = YgSys_CardDetail_DrawSimpleFace(list, 0, 0, cm.cards[i]);
                list = EhGe_FinishRenderBuffer(list);
                list = EhPckt_GuTexFlush(list);
                list = EhPckt_GuTexFunc(list, 0, 0);
                list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
                list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, sceGeEdramGetAddr() + 0x160000);
                list = EhPckt_GuAmbientColor(list, (unsigned char)(t * 0xFF / 0x15) << 24 | 0xFFFFFF);
                list = EhPckt_GuSpriteMode(list, 0x6C, 0x9A, cw, ch);
                list = EhPckt_GuDrawSprite(list, cx, cy, 0, 0, 0, 0, 0);
            }
        }
    }
    list = EhPckt_GuTexFunc(list, 0, 1);
    return list;
}

/* full screen white flash at `alpha` over the panel animation 4 */
unsigned int *cm_draw_flash(unsigned int *list, unsigned char alpha)
{
    unsigned int *l;

    if (alpha == 0)
        return list;
    if (alpha == 0xFF)
        return cm_draw_anim(list, 4);
    list = EhPckt_GuTexFlush(list);
    list = EhGe_StartRenderBuffer(list, 0x174000, 0xFFFFFFFF, 0x200, 0x200, 3);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, 0xFF000000);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = cm_draw_anim(list, 4);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexFunc(list, 0, 0);
    l = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexImage(l, 0, 0x200, 0x200, 0x200, sceGeEdramGetAddr() + 0x174000);
    list = EhPckt_GuAmbientColor(list, alpha << 24 | 0xFFFFFF);
    list = EhPckt_GuSpriteMode(list, 480, 272, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    return EhPckt_GuTexFunc(list, 0, 1);
}

/* full screen black at `alpha` */
unsigned int *cm_draw_dim(unsigned int *list, unsigned char alpha)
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

/* name of the new card, red outlined */
unsigned int *cm_draw_name(unsigned int *list, int x, int y)
{
    unsigned short *name = CARD_GetCardName(cm.result);
    int py;
    int px;

    YgFont_SetShadowFlg(0);
    YgFont_SetEhPckt(list);
    if (name) {
        YgFont_SetSize(cm.name_size, 18);
        YgFont_SetDefaultColor(0xFF0000FF);
        py = (y + 1) * 64;
        YgFont_PrintLine64(x * 64, py, 0x7800, name);
        YgFont_PrintLine64((x + 2) * 64, py, 0x7800, name);
        px = (x + 1) * 64;
        YgFont_PrintLine64(px, y * 64, 0x7800, name);
        YgFont_PrintLine64(px, (y + 2) * 64, 0x7800, name);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        YgFont_PrintLine64(px, py, 0x7800, name);
    }
    YgFont_SetShadowFlg(1);
    return YgFont_GetEhPckt();
}

/* "press a button" hint in the corner */
unsigned int *cm_draw_hint(unsigned int *list)
{
    unsigned short *text = YgSys_GetStrFromResource(cm_res_get(CM_STRINGS), 7);
    int w;
    int h;

    YgFont_SetSize(14, 14);
    w = YgFont_GetStrWidth(text) + 0x40;
    h = YgFont_GetStrHeight() + 0x40;
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(0x7700 - w, 0x4300 - h, w, text);
    return YgFont_GetEhPckt();
}
