// @range 0x0881FFB0-0x08820ED4
/* Full-screen effects drawn from the frame buffer through two 256x128 work textures in VRAM
   (0x1F0000 and 0x1E0000): a shrink, a darkened copy and additive blends of offset copies
   (blur/glow), and a threshold pass through a CLUT that keeps only the bright half. The vertex
   lists (sprite pairs) are in the data. */
#include "psp.h"

extern unsigned short postfx_vtx_088EB9E0[];
extern unsigned short postfx_vtx_088EBA00[];
extern unsigned short postfx_vtx_088EBB00[];
extern unsigned short postfx_vtx_088EBC00[];
extern unsigned short postfx_vtx_088EBC40[];
extern unsigned short postfx_vtx_088EBC60[];
extern unsigned short postfx_vtx_088EBD60[];
extern unsigned short postfx_vtx_088EC160[];
extern unsigned short postfx_vtx_088EC1E0[];
extern unsigned short postfx_vtx_088EC200[];
extern unsigned short postfx_vtx_088EC300[];
extern unsigned short postfx_vtx_088EC500[];
extern unsigned short postfx_vtx_088EC580[];
extern unsigned short postfx_vtx_088EC600[];
extern unsigned short postfx_vtx_088EC620[];
extern unsigned short postfx_vtx_088EC720[];
extern unsigned short postfx_vtx_088EC920[];
extern unsigned short postfx_vtx_088EC9A0[];
extern unsigned short postfx_vtx_088ECA20[];
extern unsigned short postfx_vtx_088ECA40[];
extern unsigned short postfx_vtx_088ECB40[];
extern unsigned short postfx_vtx_088ECC40[];
extern unsigned short postfx_vtx_088ECCC0[];
extern unsigned short postfx_vtx_088ECCE0[];
extern unsigned short postfx_vtx_088ECDE0[];
extern unsigned short postfx_vtx_088ECEE0[];
extern unsigned short postfx_vtx_088ECF60[];
extern unsigned short postfx_vtx_088ECF80[];
extern unsigned short postfx_vtx_088ED080[];
extern unsigned short postfx_vtx_088ED180[];
extern unsigned int postfx_clut_a[256];  /* 0x088F9800 */
extern unsigned int postfx_clut_b[256];  /* 0x088F9C00 */
extern int gEfsEfscr_pvOpenedPacket;                 /* 0x088FA000 */

void *sceGeEdramGetAddr(void);
unsigned int *EhGe_GetInfo(void);
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *EhPckt_GuTexSync(unsigned int *list);
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuDrawArray(unsigned int *list, int prim, unsigned int vtype, int count, void *indices, void *vertices);
unsigned int *EhPckt_GuClutMode(unsigned int *list, int psm, int shift, int mask, int start);
unsigned int *EhPckt_GuClutLoad(unsigned int *list, int n, void *clut);
unsigned int *EhPckt_GuStencilFunc(unsigned int *list, int fail, int zfail, int zpass);
unsigned int *EhPckt_GuStencilOp(unsigned int *list, int func, int ref, int mask);

void lEffect_Outline_DrawCore(unsigned int *list, int src, int dst, int w, void *v0, int n0, void *v1, int n1, void *v2, int n2, void *v3, int n3);

void Effect_Outline_Prepare(unsigned int *list)
{
    EhPckt_GuClear(EhPckt_GuClearStencil(list, 0), 0x12);
}

void Effect_Outline_Draw128(unsigned int *list)
{
    lEffect_Outline_DrawCore(list, 0x1F8000, 0x1F0000, 0x80, postfx_vtx_088EB9E0, 2, postfx_vtx_088EBA00, 16, postfx_vtx_088EBB00, 16, postfx_vtx_088EBC00, 4);
}

void Effect_Outline_Draw256(unsigned int *list)
{
    lEffect_Outline_DrawCore(list, 0x1F0000, 0x1E0000, 0x100, postfx_vtx_088EBC40, 2, postfx_vtx_088EBC60, 16, postfx_vtx_088EBD60, 64, postfx_vtx_088EC160, 8);
}

/* The vertex tables live in locals and the frame address is built as `frame = edram; frame += ...`
   (the original keeps both in $s; edram + fb in one expression is folded into the use). */
void Effect_Outline_InnerDraw256(unsigned int *list)
{
    unsigned short *v1e0;
    unsigned short *v200;
    unsigned short *v300;
    unsigned short *v580;
    char *frame;
    char *edram;
    unsigned int i;

    if (postfx_clut_a[1] == 0) {
        postfx_clut_a[0] = 0;
        for (i = 1; i < 0x40; i++) {
            postfx_clut_a[i] = 0xFFFFFFFF;
        }
        for (i = 0x40; i < 0x100; i++) {
            postfx_clut_a[i] = 0;
        }
    }
    v1e0 = postfx_vtx_088EC1E0;
    v200 = postfx_vtx_088EC200;
    v300 = postfx_vtx_088EC300;
    v580 = postfx_vtx_088EC580;
    edram = sceGeEdramGetAddr();
    frame = edram;
    frame += (*EhGe_GetInfo() & 1) ? 0 : 0x88000;
    list = EhGe_StartRenderBuffer(list, 0x1F0000, 0xFFFFFFFE, 0x100, 0x80, 0);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 4, 1);
    list = EhPckt_GuTexImage(list, 0, 0x200, 0x200, 0x200, frame);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 10, 0xFFFFFFFF, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 0x10, 0, v200);
    list = EhGe_FinishRenderBuffer(list);
    list = EhGe_StartRenderBuffer(list, 0x1E0000, 0xFFFFFFFE, 0x100, 0x80, 0);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 2, 0, v1e0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexMode(list, 0, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexImage(list, 0, 0x100, 0x80, 0x100, edram + 0x1F0000);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuBlendFunc(list, 0, 10, 10, 0xFBFBFBFB, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, postfx_vtx_088EC500);
    list = EhPckt_GuBlendFunc(list, 2, 10, 10, 0x3F3F3F3F, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 32, 0, v300);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexMode(list, 6, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x100, 0x80, 0x100, edram + 0x1E0000);
    list = EhPckt_GuTexFunc(list, 1, 0);
    list = EhPckt_GuClutMode(list, 3, 5, 0x3F, 0);
    list = EhPckt_GuClutLoad(list, 0x20, postfx_clut_a);
    list = EhPckt_GuBlendFunc(list, 2, 10, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, v580);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, v580);
    list = EhPckt_GuDisable(list, 9);
    EhPckt_GuDisable(list, 4);
}

void Effect_Outline_Inner2Draw256(unsigned int *list)
{
    unsigned short *v600;
    unsigned short *v620;
    unsigned short *v720;
    unsigned short *v9a0;
    char *frame;
    char *edram;
    unsigned int i;

    if (postfx_clut_b[1] == 0) {
        postfx_clut_b[0] = 0;
        for (i = 1; i < 0x40; i++) {
            postfx_clut_b[i] = 0xFFFFFFFF;
        }
        for (i = 0x40; i < 0x100; i++) {
            postfx_clut_b[i] = 0;
        }
    }
    v600 = postfx_vtx_088EC600;
    v620 = postfx_vtx_088EC620;
    v720 = postfx_vtx_088EC720;
    v9a0 = postfx_vtx_088EC9A0;
    edram = sceGeEdramGetAddr();
    frame = edram;
    frame += (*EhGe_GetInfo() & 1) ? 0 : 0x88000;
    list = EhGe_StartRenderBuffer(list, 0x1F0000, 0xFFFFFFFE, 0x100, 0x80, 0);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 4, 1);
    list = EhPckt_GuTexImage(list, 0, 0x200, 0x200, 0x200, frame);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 10, 0xFFFFFFFF, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 0x10, 0, v620);
    list = EhGe_FinishRenderBuffer(list);
    list = EhGe_StartRenderBuffer(list, 0x1E0000, 0xFFFFFFFE, 0x100, 0x80, 0);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 2, 0, v600);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexMode(list, 0, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexImage(list, 0, 0x100, 0x80, 0x100, edram + 0x1F0000);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuBlendFunc(list, 0, 10, 10, 0x3F3F3F3F, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 32, 0, v720);
    list = EhPckt_GuBlendFunc(list, 2, 10, 10, 0xFBFBFBFB, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, postfx_vtx_088EC920);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexMode(list, 6, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x100, 0x80, 0x100, edram + 0x1E0000);
    list = EhPckt_GuTexFunc(list, 1, 0);
    list = EhPckt_GuClutMode(list, 3, 5, 0x3F, 0);
    list = EhPckt_GuClutLoad(list, 0x20, postfx_clut_b);
    list = EhPckt_GuBlendFunc(list, 2, 10, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, v9a0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, 8, 0, v9a0);
    list = EhPckt_GuDisable(list, 9);
    EhPckt_GuDisable(list, 4);
}

void Effect_Outline_L_R(unsigned int *list)
{
    lEffect_Outline_DrawCore(list, 0x1F0000, 0x1E0000, 0x100, postfx_vtx_088ECA20, 2, postfx_vtx_088ECA40, 16, postfx_vtx_088ECB40, 16, postfx_vtx_088ECC40, 8);
}

void Effect_Outline_U_D(unsigned int *list)
{
    lEffect_Outline_DrawCore(list, 0x1F0000, 0x1E0000, 0x100, postfx_vtx_088ECCC0, 2, postfx_vtx_088ECCE0, 16, postfx_vtx_088ECDE0, 16, postfx_vtx_088ECEE0, 8);
}

void Effect_Outline_UL_DR(unsigned int *list)
{
    lEffect_Outline_DrawCore(list, 0x1F0000, 0x1E0000, 0x100, postfx_vtx_088ECF60, 2, postfx_vtx_088ECF80, 16, postfx_vtx_088ED080, 16, postfx_vtx_088ED180, 8);
}

/* Shrinks the frame buffer into `src` (v1), darkens `dst` (v0), adds `src` into `dst` (v2) and
   draws `dst` back through the stencil (v3). */
void lEffect_Outline_DrawCore(unsigned int *list, int src, int dst, int w, void *v0, int n0, void *v1, int n1, void *v2, int n2, void *v3, int n3)
{
    char *edram;
    char *frame;

    edram = sceGeEdramGetAddr();
    frame = edram;
    frame += (*EhGe_GetInfo() & 1) ? 0 : 0x88000;
    list = EhGe_StartRenderBuffer(list, src, 0xFFFFFFFE, w, 0x80, 0);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 4, 1);
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = EhPckt_GuTexImage(list, 0, 0x200, 0x200, 0x200, frame);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 6, 10, 0xFFFFFFFF, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, n1, 0, v1);
    list = EhGe_FinishRenderBuffer(list);
    list = EhGe_StartRenderBuffer(list, dst, 0xFFFFFFFE, w, 0x80, 0);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, n0, 0, v0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexMode(list, 0, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexImage(list, 0, w, 0x80, w, edram + src);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuBlendFunc(list, 0, 10, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, n2, 0, v2);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuStencilFunc(list, 3, 0xFF, 0xFF);
    list = EhPckt_GuStencilOp(list, 0, 0, 0);
    list = EhPckt_GuEnable(list, 3);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexImage(list, 0, w, 0x80, w, edram + dst);
    list = EhPckt_GuTexFunc(list, 1, 0);
    list = EhPckt_GuBlendFunc(list, 2, 10, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuDrawArray(list, 6, 0x800182, n3, 0, v3);
    list = EhPckt_GuDisable(list, 9);
    EhPckt_GuDisable(list, 4);
}

int EfsNode_GetPckt(void)
{
    return gEfsEfscr_pvOpenedPacket;
}

void EfsNode_SetPckt(int v)
{
    gEfsEfscr_pvOpenedPacket = v;
}
