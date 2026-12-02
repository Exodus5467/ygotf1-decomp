// @range 0x08804844-0x0880597C
// @rodata 0x0880B444-0x0880B460
/* Password screen drawing: background, monitor, message window (typed-out text, card name, the card
   image waving in), keypad and nixie digits (EHF animations), blinking text cursor. */
#include "region.h"
#include "libpassword.h"

typedef struct DrawOpts {              /* EhfOpts of BOOT ehf.c, 0x60 */
    int time;
    void *tex_cb;
    void *tex_arg;
    unsigned int flags;                /* +0x0C 0x10000: position */
    int angle;
    float x, y;                        /* +0x14 */
    int pad1c;
    float sx, sy;
    void *eval_cb;
    void *eval_arg;
    int mask[2];
    int pad38[2];
    int color[8];
} DrawOpts;

typedef struct LineVtx {               /* GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | through */
    float u, v;
    unsigned int color;
    float x, y, z;
} LineVtx;

extern unsigned int *EhPckt_Open(int layer, unsigned int *size);
extern unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
extern unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
extern unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
extern unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
extern int EhPckt_Close(unsigned int *list);
extern unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
extern unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
extern unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
extern unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
extern unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
extern unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
extern unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h);
extern unsigned int *EhPckt_GuTexFlush(unsigned int *list);
extern unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
extern unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
extern unsigned int *EhPckt_GuDrawArray(unsigned int *list, int prim, unsigned int vtype, int count, void *indices, void *vertices);
extern void *EhPckt_GuGetMemory(unsigned int **list, int bytes);
extern unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
extern unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
extern unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *gim);
extern unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
extern unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
extern unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
extern unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
extern unsigned int *EhGe_GetInfo(void);
extern unsigned int *YgSys_CardDetail_DrawSimpleFace(unsigned int *list, int x, int y, unsigned int id);
extern float sceVfpuScalarSin(float x);

unsigned int *draw_background(unsigned int *list);
unsigned int *draw_monitor(unsigned int *list);
unsigned int *draw_messages(unsigned int *list);
unsigned int *draw_keypad(unsigned int *list);
unsigned int *draw_digits(unsigned int *list);
void draw_card_help(int y);
unsigned int *draw_card_image(unsigned int *list, int x, int y, unsigned short id, unsigned short t, unsigned char alpha);

void password_draw(void)
{
    unsigned int *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    if (pw.scene != 0) {
        list = EhPckt_Open(4, 0);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuDisable(list, 1);
        list = draw_background(list);
        list = draw_monitor(list);
        list = draw_messages(list);
        list = draw_keypad(list);
        list = draw_digits(list);
        YgFade_Draw((void **)&list);
        EhPckt_Close(list);
    }
}

unsigned int *draw_background(unsigned int *list)
{
    void *gim;
    int i;

    gim = res_get(RES_BG);
    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x40, 0x100, 0x40, 0x100);
    for (i = 0; i < 7; i++)
        list = EhPckt_GuDrawSprite(list, i * 0x40, 0, 0, i * 0x40, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x20, 0x100, 0x20, 0x100);
    list = EhPckt_GuDrawSprite(list, i * 0x40, 0, 0, i * 0x40, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x10, 0x40, 0x40, 0x10);
    for (i = 0; i < 4; i++) {
        list = EhPckt_GuDrawSprite(list, 0x100 - (i + 1) * 0x40, 0x100, 0, 0x1E0, i * 0x40, 0, 3);
        list = EhPckt_GuDrawSprite(list, 0x200 - (i + 1) * 0x40, 0x100, 0, 0x1F0, i * 0x40, 0, 3);
    }
    return list;
}

/* message window: what is shown depends on the scene and its step; the text scrolls up as a scene
   ends (pw.timer frames out of 30) */
unsigned int *draw_messages(unsigned int *list)
{
    int cursor = 1;
    int y = 83;
    unsigned char alpha;
    unsigned char w;
    unsigned char fw, fh;
    unsigned int cx, h;
    unsigned int x, ty;
    unsigned short gw, gh;
    unsigned int gs;

    list = EhPckt_GuScissor(list, 25, 78, 280, 161);
    list = EhPckt_GuEnable(list, 2);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    switch (pw.scene) {
    case 1:
        YgFont_PrintBox64(0x780, 0x14C0, 0x4380, 0x25C0, pw.text, pw.text_pos);
        break;
    case 2:
        YgFont_PrintBox64(0x780, 0x14C0, 0x4380, 0x25C0, pw.text, -1);
        break;
    case 3:
        if (pw.step == 0) {
            cursor = 0;
            y -= pw.timer * 151 / 30;
        }
        YgFont_PrintBox64(0x780, y << 6, 0x4380, 0x25C0, pw.text, pw.text_pos);
        break;
    case 4:
        if (pw.step == 4) {
            list = draw_card_image(YgFont_GetEhPckt(), 111, y, pw.card_id, pw.timer, 0);
            YgFont_SetEhPckt(list);
            cursor = 0;
            break;
        } else if (pw.step == 5) {
            if (pw.timer < 60) {
                alpha = (60 - pw.timer) * 255 / 60 & 0xFF;
                if (alpha > 0) {
                    list = draw_card_image(YgFont_GetEhPckt(), 111, 83, pw.card_id, 120, alpha);
                    YgFont_SetEhPckt(list);
                }
                cursor = 0;
                break;
            }
            YgFont_SetDefaultColor(((pw.timer - 60) * 255 / 60 & 0xFF) << 24 | 0xFFFFFF);
        } else if (pw.step == 3) {
            if (pw.timer >= 30)
                YgFont_SetDefaultColor(((60 - pw.timer) * 255 / 30 & 0xFF) << 24 | 0xFFFFFF);
        }
        switch (pw.step) {
        case 0:
        case 8:
            cursor = 0;
            y -= pw.timer * 151 / 30;
            break;
        }
        if (pw.step < 4) {
            YgFont_PrintBox64(0x780, y << 6, 0x4380, (151 - (y - 83)) << 6, pw.text, pw.text_pos);
            y = (YgFont_GetNextDrawYPos() >> 6) + 16;
        }
        if (pw.step == 2) {
            w = YgFont_GetFontSizeFit64(0x4180, pw.name_full);
            YgFont_GetSize(&fw, &fh);
            YgFont_SetSize(w, fh);
            YgFont_PrintLine64(0x880, y << 6, 0x4180, pw.name_shown);
            YgFont_SetSize(fw, fh);
        } else if (pw.step > 2) {
            YgFont_PrintLineFit64(0x880, y << 6, 0x4180, pw.name_shown);
        }
        if (pw.step >= 6) {
            y = (YgFont_GetNextDrawYPos() >> 6) + 16;
            YgFont_PrintBox64(0x780, y << 6, 0x4380, (151 - (y - 83)) << 6, pw.text2, pw.text2_pos);
        }
        if (pw.step >= 7)
            draw_card_help((YgFont_GetNextDrawYPos() >> 6) + 4);
        break;
    case 5:
        switch (pw.step) {
        case 0:
        case 4:
            cursor = 0;
            y -= pw.timer * 151 / 30;
            break;
        }
        YgFont_PrintBox64(0x780, y << 6, 0x4380, 0x25C0, pw.text, pw.text_pos);
        if (pw.step >= 2) {
            y = (YgFont_GetNextDrawYPos() >> 6) + EUV(16, 12);
            YgFont_PrintBox64(0x780, y << 6, 0x4380, (151 - (y - 83)) << 6, pw.text2, pw.text2_pos);
        }
        if (pw.step >= 3)
            draw_card_help((YgFont_GetNextDrawYPos() >> 6) + 4);
        break;
    case 6:
        switch (pw.step) {
        case 0:
        case 3:
            cursor = 0;
            y -= pw.timer * 151 / 30;
            break;
        }
        YgFont_PrintBox64(0x780, y << 6, 0x4380, 0x25C0, pw.text, pw.text_pos);
        if (pw.step >= 2)
            draw_card_help((YgFont_GetNextDrawYPos() >> 6) + 4);
        break;
    }
    list = YgFont_GetEhPckt();
    if (cursor) {
        YgFont_SetSize(14, 14);
        if (pw.typing || (*EhGe_GetInfo() >> 3 & 1)) {
            cx = YgFont_GetNextDrawXPos();
            h = YgFont_GetStrHeight();
            h += YgFont_GetLinePitch();
            ty = (YgFont_GetNextDrawYPos() - h) >> 6;
            x = cx >> 6;
            gs = YgFont_GetRepresentFontSize();
            gw = (unsigned short)(gs >> 16) >> 6;
            gh = (unsigned short)gs >> 6;
            if (x + gw > 300) {
                x = 30;
                ty += YgFont_GetStrHeight() >> 6;
            }
            list = EhPckt_GuDisable(list, 9);
            list = EhPckt_GuTexFunc(list, 4, 0);
            list = EhPckt_GuAmbientColor(list, YgFont_GetDefaultColor());
            list = EhPckt_GuSpriteMode(list, 0, 0, gw - 2, gh);
            list = EhPckt_GuDrawSprite(list, x + 1, ty, 0, 0, 0, 0, 0);
            list = EhPckt_GuEnable(list, 9);
            list = EhPckt_GuTexFunc(list, 0, 1);
            list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        }
    }
    return EhPckt_GuDisable(list, 2);
}

unsigned int *draw_monitor(unsigned int *list)
{
    void *gim;

    gim = res_get(RES_MONITOR);
    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x80, 0x100, 0x118, 0x100);
    return EhPckt_GuDrawSprite(list, 25, 0, 0, 0, 0, 0, 0);
}

unsigned int *draw_keypad(unsigned int *list)
{
    void *ehf;
    DrawOpts opts;

    ehf = res_get(RES_KEYPAD);
    if (ehf == 0)
        return list;
    memset(&opts, 0, sizeof(opts));
    opts.time = *EhGe_GetInfo();
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, ehf, &opts);
    return EhfDraw_SetupViewPost(list);
}

unsigned int *draw_digits(unsigned int *list)
{
    int i;
    int x;
    void *ehf;
    DrawOpts opts;

    for (i = 0, x = 0; i < 8; i++, x += 35) {
        ehf = res_get(RES_DIGIT0 + i);
        if (ehf != 0) {
            memset(&opts, 0, sizeof(opts));
            opts.time = *EhGe_GetInfo();
            opts.flags = 0x10000;
            opts.x = x;
            list = EhfDraw_SetupViewPre(list);
            list = EhfDraw_DrawParam(list, ehf, &opts);
            list = EhfDraw_SetupViewPost(list);
        }
    }
    return list;
}

/* the four help lines under the card (string table entries 5-8), two columns */
void draw_card_help(int y)
{
    int x = 30;
    unsigned short *s;
    unsigned int w1, w2;

    s = YgSys_GetStrFromResource(res_get(RES_STRINGS), 5);
    w1 = YgFont_GetStrWidth(s);
    YgFont_PrintLine64(0x780, y << 6, 0x7080, s);
    s = YgSys_GetStrFromResource(res_get(RES_STRINGS), 6);
    w2 = YgFont_GetStrWidth(s);
    YgFont_PrintLine64(0x780, (y + 16) << 6, 0x7080, s);
    if (w1 < w2)
        w1 = w2;
    x += (w1 >> 6) + 2;
    s = YgSys_GetStrFromResource(res_get(RES_STRINGS), 7);
    YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) << 6, s);
    YgFont_PrintLine64(x << 6, (y + 16) << 6, (0x1E0 - x) << 6, YgSys_GetStrFromResource(res_get(RES_STRINGS), 8));
}

/* the found card, rendered to VRAM 0x160000 then drawn; while t < 120 it is drawn as 154 horizontal
   lines with a sine wobble that fades out */
unsigned int *draw_card_image(unsigned int *list, int x, int y, unsigned short id, unsigned short t, unsigned char alpha)
{
    int f;
    LineVtx *verts;
    LineVtx *v;
    int i;
    float amp;
    float phase;
    float s;
    float fx, fv, fy;
    unsigned int color;

    list = EhPckt_GuDisable(list, 2);
#if VERSION >= VERSION_US
    YgFont_SetLinePitch(0);
#endif
    list = EhPckt_GuTexFlush(list);
    list = EhGe_StartRenderBuffer(list, 0x160000, 0xFFFFFFFF, 0x80, 0x100, 3);
    list = YgSys_CardDetail_DrawSimpleFace(list, 0, 0, pw.card_id);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexFunc(list, 0, 0);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, (char *)sceGeEdramGetAddr() + 0x160000);
    f = t & 0xFFFF;
    if (f >= 120) {
        if (alpha > 0)
            list = EhPckt_GuAmbientColor(list, alpha << 24 | 0xFFFFFF);
        else
            list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuSpriteMode(list, 0x6C, 0x9A, 0x6C, 0x9A);
        list = EhPckt_GuDrawSprite(list, x, y, 0, 0, 0, 0, 0);
    } else {
        verts = EhPckt_GuGetMemory(&list, 0x3000);
        v = verts;
        phase = 0.1f * t;
        color = (f * 255 / 120 & 0xFF) << 24 | 0xFFFFFF;
        amp = (120 - f) * 24 / 120;
        memset(verts, 0, 0x3000);
        for (i = 0; i < 154; i++, v += 2) {
            s = amp * sceVfpuScalarSin(phase + 0.05f * i);
            v[0].u = 0;
            v[1].u = 108.0f;
            fv = 0.5f + i;
            v[0].v = fv;
            v[1].v = fv;
            v[0].color = color;
            v[1].color = color;
            fx = x + s;
            v[0].x = fx;
            v[1].x = 108.0f + fx;
            fy = y + i;
            v[0].y = fy;
            v[1].y = fy;
        }
        list = EhPckt_GuDrawArray(list, 1, 0x80019F, 308, 0, verts);
    }
    list = EhPckt_GuTexFunc(list, 0, 1);
#if VERSION >= VERSION_US
    YgFont_SetLinePitch(0x80);
#endif
    return list;
}
