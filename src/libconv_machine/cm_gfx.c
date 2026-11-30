// @range 0x08805FF8-0x08806D4C
// @data 0x0880CC1C-0x0880CD20
/* 3D part of the machine: GE state, the two lights, the cameras (one per scene), the lid of the
   machine opening and closing, the cards flying into the slot and the card coming out (its face is
   rendered to a texture by the model's texture hook). */
#include "libconv_machine.h"

typedef struct Vec3 {
    float x, y, z;
} Vec3;

typedef struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec4;

typedef struct Light {         /* BOOT light, 0x3C */
    int type;
    unsigned int ambient;
    unsigned int diffuse;
    unsigned int specular;
    Vec3 pos;                  /* +0x10 */
    Vec3 dir;
    float spot_exp;
    float spot_cutoff;
    float att[3];
} Light;

typedef struct Mat4 {
    float m[16];
} __attribute__((aligned(16))) Mat4;

typedef struct CmCam {         /* 0x30 */
    Vec3 tr;                   /* projection offset */
    float fov;                 /* degrees */
    float near;
    float far;
    int pad[2];
    Vec4 pos;                  /* +0x20 */
} CmCam;

extern Light cm_light0, cm_light1;

unsigned int *EhPckt_GuOffset(unsigned int *list, int x, int y);
unsigned int *EhPckt_GuViewport(unsigned int *list, int cx, int cy, int w, int h);
unsigned int *EhPckt_GuDepthRange(unsigned int *list, int near, int far);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h);
unsigned int *EhPckt_GuAlphaFunc(unsigned int *list, int func, int ref, int mask);
unsigned int *EhPckt_GuDepthFunc(unsigned int *list, int func);
unsigned int *EhPckt_GuFrontFace(unsigned int *list, int cw);
unsigned int *EhPckt_GuShadeModel(unsigned int *list, int mode);
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color);
unsigned int *tgDraw_Init(unsigned int *list);
unsigned int *tgLight_EnableLighting(unsigned int *list);
unsigned int *tgLight_Enable(unsigned int *list, int n);
unsigned int *tgLight_Set(unsigned int *list, int n, Light *l);
unsigned int *tgLight_Ambient(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular);
unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int comps);
unsigned int *dl_specular_power(float p, unsigned int *list);
unsigned int *EhPckt_GuFog(float near, float far, unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
unsigned int *EhPckt_GuBoneMatrix(unsigned int *list, int index, float *m);
Mat4 *sceVfpuMatrix4Unit(Mat4 *out);
void EhGum_MatrixMode(int mode);
void EhGum_LoadIdentity(void);
void EhGum_Translate(Vec3 *v);
void EhGum_Perspective(float fovy, float aspect, float near, float far);
void tgCamera_SetParams(Vec4 *pos, Vec4 *target, Vec4 *up);
void tgCamera_SetCurMatrix(void);
unsigned int *tgLight_DisableLighting(unsigned int *list);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *YgSys_CardDetail_DrawSimpleFace(unsigned int *list, int x, int y, unsigned int id);
char *sceGeEdramGetAddr(void);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
void EhGum_RotateZ(float a);
void tgModel_SetAllocFunc(void *(*alloc)(unsigned int size), void (*freefn)(void *p));
void tgModel_Animate(Model *m, float *dt);
void tgModel_Draw(Model *m, ModelDraw *c);
void *tgModel_SetUserCallBack(Model *m, int which, void *v);
int tgModel_GetCurrentFrameEnd(Model *m);
int EhHeap_Free(void *h, void *p);

void *cm_model_alloc(unsigned int size);
void cm_model_free(void *p);
int cm_card_tex_hook(unsigned int **list, int a1, int tex);
void cm_camera_set(int i);
void cm_meter_set(int v);

/* GE state of the screen, lights and projection; light positions copied from local templates (0x0880CC1C) */
void cm_gfx_init(void)
{
    unsigned int *list;
    int i;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuOffset(list, 0x710, 0x778);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    list = EhPckt_GuDepthRange(list, 0xFFFF, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuEnable(list, 2);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDepthFunc(list, 7);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 6);
    list = EhPckt_GuDisable(list, 0x12);
    list = EhPckt_GuDisable(list, 0x11);
    list = EhPckt_GuDisable(list, 0x15);
    list = EhPckt_GuColor(list, 0xFF0000FF);
    list = tgDraw_Init(list);
    tgModel_SetAllocFunc(cm_model_alloc, cm_model_free);
    memset(&cm_light0, 0, sizeof(cm_light0));
    cm_light0.type = 0;
    cm_light0.ambient = 0xFF000000;
    cm_light0.diffuse = 0xFFFFFFFF;
    cm_light0.specular = 0;
    {
        Vec3 p0 = { 0.0f, 2.0f, 3.0f };
        cm_light0.pos = *(Vec3 *)&p0;
    }
    memset(&cm_light1, 0, sizeof(cm_light1));
    cm_light1.type = 0;
    cm_light1.ambient = 0xFF000000;
    cm_light1.diffuse = 0xFF404040;
    cm_light1.specular = 0;
    {
        Vec3 p1 = { 0.0f, 0.0f, -5.0f };
        cm_light1.pos = *(Vec3 *)&p1;
    }
    list = tgLight_EnableLighting(list);
    list = tgLight_Enable(list, 0);
    list = tgLight_Enable(list, 1);
    list = tgLight_Ambient(list, 0xFF000000);
    list = EhPckt_GuModelColor(list, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuColorMaterial(list, 7);
    list = dl_specular_power(10.0f, list);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(0.17453294f, 1.7647059f, 30.0f, 300.0f);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    list = EhPckt_GuClearColor(list, 0xFF770000);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(1.0f, -1.0f, list);
    list = EhPckt_GuEnable(list, 9);
    {
        Mat4 m;

        sceVfpuMatrix4Unit(&m);
        for (i = 0; i < 8; i++)
            list = EhPckt_GuBoneMatrix(list, i, m.m);
    }
    EhPckt_Close(list);
}

/* per frame: lit 3D layer with the main camera */
void cm_gfx_begin3d(void)
{
    unsigned int *list;

    list = EhPckt_Open(2, 0);
    list = tgLight_Set(list, 0, &cm_light0);
    list = tgLight_Set(list, 1, &cm_light1);
    list = tgLight_EnableLighting(list);
    list = tgLight_Enable(list, 0);
    list = tgLight_Enable(list, 1);
    list = tgLight_Ambient(list, 0xFF000000);
    list = EhPckt_GuOffset(list, 0x710, 0x778);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    list = EhPckt_GuDepthRange(list, 0xFFFF, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuEnable(list, 2);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDepthFunc(list, 7);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuColor(list, 0xFF0000FF);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhPckt_Close(list);
    cm_camera_set(0);
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
}

/* the lid: plays backwards while opening (cm.lid 1), forwards while closing (2) */
void cm_draw_lid(void)
{
    unsigned int *list;
    ModelDraw d;
    float dt[4];
    Model *m;

    list = EhPckt_Open(2, 0);
    list = tgLight_EnableLighting(list);
    EhPckt_Close(list);
    cm_camera_set(1);
    EhGum_MatrixMode(2);
    memset(&d, 0, sizeof(d));
    d.layer[0] = 2;
    d.layer[1] = 2;
    EhGum_LoadIdentity();
    m = cm_model_get(0x1020);
    memset(dt, 0, sizeof(dt));
    switch (cm.lid) {
    case 1:
        dt[0] = -1.0f;
        break;
    case 2:
        dt[0] = 1.0f;
        break;
    }
    tgModel_Animate(m, dt);
    switch (cm.lid) {
    case 1:
        if (m->frame < 0.0f) {
            m->frame = 0.0f;
            cm.lid = 0;
            cm.lid_done = 1;
        }
        break;
    case 2:
        if (m->frame >= tgModel_GetCurrentFrameEnd(m)) {
            m->frame = tgModel_GetCurrentFrameEnd(m);
            cm.lid = 0;
            cm.lid_done = 0;
        }
        break;
    }
    tgModel_Draw(m, &d);
}

/* a card flying into the slot, face down */
void cm_draw_card3d(CmCard *c)
{
    unsigned int *list;
    Vec3 v;
    ModelDraw d;
    Model *m;

    switch (c->state) {
    case 1:
        if (c->t < 0)
            return;
        break;
    default:
        return;
    }
    list = EhPckt_Open(2, 0);
    list = tgLight_DisableLighting(list);
    EhPckt_Close(list);
    cm_camera_set(2);
    EhGum_MatrixMode(2);
    memset(&d, 0, sizeof(d));
    d.layer[0] = 2;
    d.layer[1] = 3;
    EhGum_LoadIdentity();
    v.x = c->x;
    v.y = c->y;
    v.z = c->z;
    EhGum_Translate(&v);
    if (c->state == 1)
        EhGum_RotateX(3.3091445f);
    m = cm_model_get(0x1021);
    tgModel_SetUserCallBack(m, 0, 0);
    tgModel_Animate(m, 0);
    tgModel_Draw(m, &d);
}

/* the card coming out, with its face rendered by cm_card_tex_hook */
void cm_draw_result3d(void)
{
    unsigned int *list;
    Vec3 v;
    ModelDraw d;
    Model *m;
    CmOut *o = &cm.out;

    if (o->shown == 0)
        return;
    list = EhPckt_Open(2, 0);
    list = tgLight_DisableLighting(list);
    EhPckt_Close(list);
    cm_camera_set(3);
    EhGum_MatrixMode(2);
    memset(&d, 0, sizeof(d));
    d.layer[0] = 3;
    d.layer[1] = 3;
    EhGum_LoadIdentity();
    v.x = o->x;
    v.y = o->y;
    v.z = o->z;
    EhGum_Translate(&v);
    EhGum_RotateY(3.1415927f);
    EhGum_RotateX(3.1415927f * o->rx / 180.0f);
    EhGum_RotateZ(3.1415927f * (180.0f + o->rz) / 180.0f);
    m = cm_model_get(0x1021);
    tgModel_SetUserCallBack(m, 0, cm_card_tex_hook);
    tgModel_Animate(m, 0);
    tgModel_Draw(m, &d);
}

void *cm_model_alloc(unsigned int size)
{
    return EhHeap_Alloc(cm.heap, size);
}

void cm_model_free(void *p)
{
    EhHeap_Free(cm.heap, p);
}

/* texture hook of the card model: face (0) is cm.result rendered to VRAM 0x160000, back (1) the
   same texture */
int cm_card_tex_hook(unsigned int **list, int a1, int tex)
{
    unsigned int *l;

    switch (tex) {
    case 1:
    case 0:
        l = EhPckt_GuEnable(*list, 9);
        l = EhPckt_GuEnable(l, 4);
        l = EhPckt_GuTexFunc(l, 3, 1);
        l = EhPckt_GuBlendFunc(l, 0, 2, 3, 0, 0);
        l = EhPckt_GuDisable(l, 1);
        l = EhPckt_GuAmbientColor(l, 0xFFFFFFFF);
        l = EhPckt_GuTexFlush(l);
        l = EhGe_StartRenderBuffer(l, 0x160000, 0xFFFFFFFF, 0x80, 0x100, 3);
        if (tex == 0)
            l = YgSys_CardDetail_DrawSimpleFace(l, 0, 0, cm.result);
        l = EhGe_FinishRenderBuffer(l);
        l = EhPckt_GuTexFlush(l);
        l = EhPckt_GuEnable(l, 9);
        l = EhPckt_GuTexMode(l, 3, 0, 0, 0);
        l = EhPckt_GuTexImage(l, 0, 0x80, 0x100, 0x80, sceGeEdramGetAddr() + 0x160000);
        l = EhPckt_GuTexFunc(l, 3, 0);
        l = EhPckt_GuTexWrap(l, 1, 1);
        l = dl_tex_offset(l, 0.0f, 0.6015625f);
        l = dl_tex_scale(0.84375f, -0.6015625f, l);
        *list = EhPckt_GuEnable(l, 1);
        return 1;
    }
    return 0;
}

/* cameras: 0 machine, 1 lid, 2 cards flying in, 3 card coming out */
CmCam cm_cams[4] = {
    { { 0.0f, 0.0f, 0.0f }, 10.0f, 30.0f, 300.0f, { 0, 0 }, { 0.0f, 100.0f, 0.0f, 1.0f } },
    { { 0.705f, 0.0f, 0.0f }, 10.0f, 30.0f, 300.0f, { 0, 0 }, { 0.0f, 276.0f, 16.0f, 1.0f } },
    { { 0.705f, 0.0f, 0.0f }, 20.0f, 15.0f, 150.0f, { 0, 0 }, { 0.0f, 276.0f, 16.0f, 1.0f } },
    { { -0.705f, 0.0f, 0.0f }, 10.0f, 30.0f, 300.0f, { 0, 0 }, { 0.0f, 276.0f, 0.0f, 1.0f } },
};
Vec4 cm_cam_target = { 0.0f, 0.0f, 0.0f, 1.0f };
Vec4 cm_cam_up = { 0.0f, 0.0f, -1.0f, 0.0f };

void cm_camera_set(int i)
{
    CmCam *c = &cm_cams[i];

    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Translate(&c->tr);
    EhGum_Perspective(3.1415927f * c->fov / 180.0f, 1.7647059f, c->near, c->far);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    {
        Vec4 target, up;
        up = cm_cam_up;
        target = cm_cam_target;
        tgCamera_SetParams(&c->pos, &target, &up);
    }
    tgCamera_SetCurMatrix();
}

/* the lid shuts at once */
void cm_lid_close(void)
{
    Model *m;

    cm_meter_set(0x65);
    m = cm_model_get(0x1020);
    if (m)
        m->frame = tgModel_GetCurrentFrameEnd(m);
}
