// @range 0x0882B238-0x0882B7C8
// @data 0x0883DBC0-0x0883DCA8
/* Stencil marker of the rooms (fmrk): a prism drawn into the stencil buffer over the target spot
   and a pulsing full-screen color where the stencil is set. */
#include "libfield.h"

void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClear(void *list, unsigned int flags);
void *EhPckt_GuFrontFace(void *list, int cw);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
int fld_bg_id(void);
void EhGum_Translate(Vec4 *v);
void EhGum_RotateY(float a);
void EhGum_MultMatrix(Mat4 *m);
void EhGum_Scale(Vec4 *s);

extern FieldVtx8 fmrk_side[15];
extern FieldVtx8 fmrk_cap[6];

void *fmrk_begin(void *list)
{
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClear(list, 2);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuDepthMask(list, 1);
    list = EhPckt_GuEnable(list, 3);
    list = EhPckt_GuStencilFunc(list, 1, 0, 0xFF);
    list = EhPckt_GuEnable(list, 5);
    return EhPckt_GuPixelMask(list, 0xFFFFFF);
}

typedef struct FmrkVec {
    float v[4];
} FmrkVec;

FmrkVec fmrk_top = { { 0.0f, 0.5f, 0.0f, 0.0f } };

void *fmrk_volume(void *list, Vec4 *pos)
{
    FmrkVec top;
    float size[4] = { 0.25f, 0.25f, 0.25f, 0.0f };
    float scale[4] = { 1.1f, 2.0f, 1.1f, 0.0f };
    float off[4] = { 0.0f, 0.65f, 0.0f, 0.0f };
    float m[16];

    top = fmrk_top;
    switch (fld_bg_id()) {
    case 0x0D:
    case 0x0E:
    case 0x0F:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x26:
        if ((int)(pos->x / 0.5f) == 12 && (int)(pos->z / 0.5f) == 5)
            scale[2] -= 0.1f;
        break;
    case 3:
        scale[0] = 1.75f;
        scale[2] = 4.8f;
        break;
    }
    sceVfpuMatrix4Unit((Mat4 *)m);
    m[5] = -1.0f;
    m[10] = -1.0f;
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Translate(pos);
    EhGum_Translate((Vec4 *)off);
    if (fld_bg_id() == 3)
        EhGum_RotateY(-0.39269909f);
    EhGum_MultMatrix((Mat4 *)m);
    EhGum_Scale((Vec4 *)scale);
    EhGum_Translate((Vec4 *)&top);
    EhGum_Scale((Vec4 *)size);
    list = EhPckt_GuStencilOp(list, 0, 0, 4);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhGumPckt_DrawArray(list, 4, 0xA1, 15, 0, fmrk_side);
    list = EhGumPckt_DrawArray(list, 3, 0xA1, 6, 0, fmrk_cap);
    list = EhPckt_GuStencilOp(list, 0, 0, 5);
    list = EhPckt_GuFrontFace(list, 0);
    list = EhGumPckt_DrawArray(list, 4, 0xA1, 15, 0, fmrk_side);
    list = EhGumPckt_DrawArray(list, 3, 0xA1, 6, 0, fmrk_cap);
    EhGum_PopMatrix();
    return list;
}

/* prism of the marker: 15 strip vertices for the sides, 6 for the caps */
FieldVtx8 fmrk_side[15] = {
    { 127, 255, 52, -51, 104, 127, -126, 127 },
    { 127, 255, 52, -51, 104, 127, -126, 127 },
    { 127, 255, 85, -84, -41, 127, -126, -126 },
    { 0, 255, -84, -84, 42, -126, -126, 127 },
    { 127, 255, 85, -84, -41, 127, -126, -126 },
    { 0, 255, -51, -51, -103, -126, -126, -126 },
    { 127, 254, 52, 52, -103, 127, 127, -126 },
    { 0, 254, -84, 85, -41, -126, 127, -126 },
    { 127, 127, 85, 85, 42, 127, 127, 127 },
    { 0, 127, -51, 52, 104, -126, 127, 127 },
    { 127, 0, 52, -51, 104, 127, -126, 127 },
    { 0, 127, -51, 52, 104, -126, 127, 127 },
    { 0, 0, -84, -84, 42, -126, -126, 127 },
    { 0, 127, -84, 85, -41, -126, 127, -126 },
    { 0, 0, -51, -51, -103, -126, -126, -126 },
};
FieldVtx8 fmrk_cap[6] = {
    { 127, 0, 52, -51, 104, 127, -126, 127 },
    { 254, 0, 85, -84, -41, 127, -126, -126 },
    { 127, 127, 85, 85, 42, 127, 127, 127 },
    { 254, 0, 85, -84, -41, 127, -126, -126 },
    { 254, 127, 52, 52, -103, 127, 127, -126 },
    { 127, 127, 85, 85, 42, 127, 127, 127 },
};

void *fmrk_fill(void *list)
{
    float t = sceVfpuScalarAbs((int)(EhGe_GetInfo()[0] % 40 - 20) / 20.0f);

    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuDepthMask(list, 0);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuStencilOp(list, 0, 0, 0);
    list = EhPckt_GuPixelMask(list, 0);
    list = EhPckt_GuEnable(list, 3);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuStencilFunc(list, 4, 0, 0xFF);
    list = EhPckt_GuStencilOp(list, 0, 0, 0);
    list = EhPckt_GuColor(list, (unsigned int)(32.0f + 32.0f * t) << 24 | 0x8080FF);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x1E0, 0x110);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 1);
    return EhPckt_GuColor(list, 0xFFFFFFFF);
}
