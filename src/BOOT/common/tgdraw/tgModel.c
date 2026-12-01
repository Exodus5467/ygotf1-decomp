// @range 0x0882C414-0x0882D91C
// @data 0x088ED7D0-0x088ED858
/* original file: common\tgdraw\tgModel.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of tms.c, model.c and toon.c up to the dynamic toon texture */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
typedef struct TmsTex {                /* 0x28 */
    char *name;
    void *gim;                         /* +0x04 */
    short pad8;
    signed char func;                  /* +0x0A */
    signed char rgba;                  /* +0x0B */
    unsigned int env;                  /* +0x0C */
    signed char wrap_u;                /* +0x10 */
    signed char wrap_v;                /* +0x11 */
    short pad12;
    float off_u;                       /* +0x14 */
    float off_v;                       /* +0x18 */
    float scale_u;                     /* +0x1C */
    float scale_v;                     /* +0x20 */
    int alt;                           /* +0x24 index in the hook's set, -1 none */
} TmsTex;
typedef unsigned int *(*TmsLayerFn)(unsigned int *list, int after);
typedef struct TmsLayer {              /* 0x20 */
    unsigned int flags;                /* 1 on, 2 lit, 4 alpha test, 8 blend, 0x10 depth write, 0x20 pixel mask */
    TmsTex *tex;                       /* +0x04 */
    TmsLayerFn fn;                     /* +0x08 */
    unsigned int color;                /* +0x0C */
    signed char atest_func;            /* +0x10 */
    unsigned char atest_ref;           /* +0x11 */
    unsigned char atest_mask;          /* +0x12 */
    signed char depth_func;            /* +0x13 */
    signed char blend_op;              /* +0x14 */
    signed char blend_src;             /* +0x15 */
    signed char blend_dst;             /* +0x16 */
    signed char pad17;
    unsigned int fixa;                 /* +0x18 */
    unsigned int fixb;                 /* +0x1C */
} TmsLayer;
typedef struct TmsMat {                /* 0xA4 */
    unsigned int flags;                /* 1 opaque pass, 2 no cull, 4 replaceable, 8 maskable */
    unsigned int ambient;              /* +0x04 */
    unsigned int diffuse;              /* +0x08 */
    unsigned int specular;             /* +0x0C */
    unsigned int emissive;             /* +0x10 */
    float spec_power;                  /* +0x14 */
    TmsLayer layer[4];                 /* +0x18 */
    int alt;                           /* +0x98 */
    unsigned short nprims;             /* +0x9C */
    unsigned short prim;               /* +0x9E */
    unsigned char mask_bit;            /* +0xA0 */
    unsigned char padA1[3];
} TmsMat;
typedef struct TmsPrim {               /* 0x18 */
    unsigned short bone[8];
    int vtype;                         /* +0x10 */
    unsigned short ndraws;             /* +0x14 */
    unsigned short draw;               /* +0x16 */
} TmsPrim;
typedef struct TmsDraw {               /* 0x0C */
    int prim;
    int count;                         /* +0x04 */
    int offset;                        /* +0x08 */
} TmsDraw;
typedef struct Tms {
    unsigned int magic;                /* "TGMS" */
    TmsDraw *draws;                    /* +0x04 */
    char *verts;                       /* +0x08 */
    TmsMat *mats;                      /* +0x0C */
    TmsTex *texs;                      /* +0x10 */
    TmsPrim *prims;                    /* +0x14 */
    void *unk18;                       /* +0x18 */
    void *unk1c;                       /* +0x1C */
    Mat4 *mtx;                         /* +0x20 */
    char *names;                       /* +0x24 */
    int nmats;                         /* +0x28 */
    int pad2c[2];
    int ntexs;                         /* +0x34 */
    int pad38;
    int nbones;                        /* +0x3C */
    int pad40;
    float bmin[3];                     /* +0x44 */
    float bmax[3];                     /* +0x50 */
    unsigned int flags;                /* +0x5C 1 relocated */
} Tms;
typedef struct TmsHooks {
    int (*tex)(unsigned int **list, Tms *t, int mat, int layer, void *arg);
    int (*draw)(unsigned int **list, Tms *t, int mat, int layer, int after, void *arg);
    TmsMat *mats;                      /* +0x08 replacements for materials with flag 4 */
    TmsTex *texs;                      /* +0x0C replacements for textures with alt >= 0 */
    unsigned int mask;                 /* +0x10 bits of the hidden materials */
} TmsHooks;
typedef struct TmsCull {
    int pad[9];
    int on;                            /* +0x24 */
} TmsCull;
typedef struct Light {
    int type;
    unsigned int ambient;
    unsigned int diffuse;
    unsigned int specular;
    float pos[3];
    float dir[3];
    float spot[2];
    float att[3];
} Light;
typedef struct LightState {
    unsigned char lighting : 1;
    unsigned char on : 4;
    Light l[4];
    unsigned int ambient;
} LightState;
typedef struct Camera {
    Vec4 pos;
    Vec4 target;
    Vec4 up;
    Vec4 dir;
    Mat4 view;
    Vec4 right;                        /* +0x80 */
    Vec4 up2;                          /* +0x90 */
} Camera;
extern void *(*g_fnTexBindCB)(char *name);
extern unsigned short g_anCurBoneIdx[8]; /* 0x089033B4 */
extern void *g_pTexEnvmap;               /* 0x089033A8 */
extern void *g_pTexToon;               /* 0x089033AC */
extern LightState g_LightG;
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int rgba);
unsigned int *EhPckt_GuTexEnvColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
unsigned int *dl_tex_scale(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int a, unsigned int d, unsigned int s, unsigned int e);
unsigned int *dl_specular_power(float p, unsigned int *list);
unsigned int *EhPckt_GuAlphaFunc(unsigned int *list, int func, int ref, int mask);
unsigned int *EhPckt_GuDepthFunc(unsigned int *list, int func);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
unsigned int *EhPckt_GuDepthMask(unsigned int *list, int mask);
unsigned int *EhPckt_GuPixelMask(unsigned int *list, unsigned int mask);
unsigned int *EhPckt_GuBoneMatrix(unsigned int *list, int index, float *m);
unsigned int *EhPckt_GuTexMapMode(unsigned int *list, int mode, int a, int b);
unsigned int *EhPckt_GuLight(unsigned int *list, int n, int type, int comp, float *pos);
unsigned int *EhGumPckt_DrawArray(unsigned int *list, int prim, int vtype, int count, void *indices, void *vertices);
unsigned int *EhGimPckt_SetTextureFrame(unsigned int *list, void *gim, int frame);
void EhGum_PushMatrix(void);
Camera *tgCamera_GetCamera(void);
float *sceVfpuVector3Neg(float *out, float *v);
unsigned int *tgMesh_MtrlSP_Envmap(unsigned int *list, int after);
unsigned int *tgMesh_MtrlSP_Toon(unsigned int *list, int after);
int tgMesh_Draw_CheckInView(Tms *t);
unsigned int *l_tgMesh_DrawPolyGrps(unsigned int *list, Tms *t, float *bones, TmsMat *m);
float sqrtf(float x);
void *heap_malloc_cur(int align, unsigned int size);
void free(void *p);

void *l_tgModel_Malloc16(unsigned int size)
{
    return heap_malloc_cur(0x10, size);
}

void l_tgModel_Free16(void *p)
{
    free(p);
}

typedef struct Tgmt Tgmt;
typedef struct TmsCore {               /* the parts of Tms used here (see tms.c) */
    unsigned int magic;
    void *draws;
    char *verts;
    unsigned int *mats;                /* +0x0C TmsMat (0xA4) */
    int *texs;                         /* +0x10 TmsTex (0x28) */
    void *prims;
    void *unk18;
    Mat4 *inv;                         /* +0x1C inverse bind matrices */
    Mat4 *mtx;
    char *names;
    int nmats;                         /* +0x28 */
    int nmats2;                        /* +0x2C materials with copies */
    int pad30;
    int ntexs;                         /* +0x34 */
    int ntexs2;                        /* +0x38 textures with copies */
    int nbones;                        /* +0x3C */
} TmsCore;
typedef struct MatRows {
    float a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p;
} __attribute__((aligned(16))) MatRows;
typedef struct MatWords {
    unsigned int w[41];
} MatWords;
typedef struct TexWords {
    int w[10];
} TexWords;
typedef struct TgmtCore {
    unsigned int magic;
    int pad[11];
    unsigned int nframes;              /* +0x30 */
} TgmtCore;
typedef struct TgmaCore {
    int pad[7];
    unsigned int len;                  /* +0x1C */
} TgmaCore;
typedef struct Model {                 /* 0x68 */
    TmsCore *tms;
    void **anims;                      /* +0x04 animation data list, -1 terminated */
    int nanims;                        /* +0x08 */
    Mat4 *bones;                       /* +0x0C */
    Mat4 *skin;                        /* +0x10 bones times inverse bind */
    TgmtCore *cur;                     /* +0x14 */
    TgmtCore *prev;                    /* +0x18 */
    int index;                         /* +0x1C */
    float frame;                       /* +0x20 */
    int prev_index;                    /* +0x24 */
    float prev_frame;                  /* +0x28 */
    void *mats;                        /* +0x2C */
    void *texs;                        /* +0x30 */
    TgmaCore *tgma;                    /* +0x34 */
    float tgma_time;                   /* +0x38 */
    unsigned int flags;                /* +0x3C 1 blending, 2 loop */
    int buf_size;                      /* +0x40 */
    void *buf[2];                      /* +0x44 inflated animations */
    int len[2];                        /* +0x4C */
    TmsHooks hooks;                    /* +0x54 */
} Model;
typedef struct ModelDraw {             /* 0x089033C4 default */
    int layer[2];                      /* display list layers of the two passes */
    char outline : 1;                  /* +0x08 */
    char pad8[27];
    int cull;                          /* +0x24 */
    char stencil : 1;                  /* +0x28 */
} ModelDraw;
extern float model_blend_rate[10];     /* 0x08874FC0 1/n for animations shorter than 10 frames */
extern ModelDraw model_draw_def;       /* 0x089033C4 */
void *l_tgModel_Malloc16(unsigned int size);
void l_tgModel_Free16(void *p);
TmsCore *tgMesh_Setup(void *p);
unsigned int *tgMesh_Draw(unsigned int *list, TmsCore *t, Mat4 *bones, unsigned int mode, TmsHooks *h, ModelDraw *c);
TgmtCore *tgMotion_Setup(void *p);
int sceGzipIsValid(const void *p);
int sceGzipDecompress(void *dst, int dst_len, const void *src, int *out_size);
void sceVfpuMatrix4Mul(Mat4 *out, Mat4 *a, Mat4 *b);
#ifdef __MWERKS__
void anim_eval(TgmtCore *a, TmsCore *t, Mat4 *bones, float *dt, float frame);
#else
void anim_eval(TgmtCore *a, TmsCore *t, Mat4 *bones, float frame, float *dt);
#define anim_eval(a, t, bones, dt, frame) anim_eval(a, t, bones, frame, dt) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
void anim_blend(TgmtCore *a, TmsCore *t, Mat4 *bones, TgmtCore *prev, float *dt, float frame, float prev_frame, float w);
#else
void anim_blend(TgmtCore *a, TmsCore *t, Mat4 *bones, float frame, TgmtCore *prev, float prev_frame, float w, float *dt);
#define anim_blend(a, t, bones, prev, dt, frame, prev_frame, w) anim_blend(a, t, bones, frame, prev, prev_frame, w, dt) /* port: argument order of the definition */
#endif
void tgMtrlAnim_Evaluate(TgmaCore *anim, TmsCore *model, void *mats, void *uv, float t);
void EhGum_TouchMatrix(void);
unsigned int *EhPckt_GuStencilFunc(unsigned int *list, int fail, int zfail, int zpass);
unsigned int *EhPckt_GuStencilOp(unsigned int *list, int func, int ref, int mask);
struct ToonModel;
struct ToonDraw;
/* defined below (the toon part) with its own view of Model and ModelDraw */
unsigned int *ltgModel_Draw_DynamicToonTexUse_Pre(unsigned int *list, struct ToonModel *m, struct ToonDraw *c);
unsigned int *ltgModel_Draw_DynamicToonTexUse_Post(unsigned int *list, struct ToonModel *m);
int tgModel_GetCurrentFrameEnd(Model *m);
int tgModel_ChangeGzipMotionBufferSize(Model *m, int size);
void tgModel_Free(Model *m);
void ltgModel_TouchCurGumMatrix(void);
unsigned int *ltgModel_Draw_DrawOutline_Pre(unsigned int *list);
unsigned int *ltgModel_Draw_DrawOutline_Post(unsigned int *list);

/* Current animation from raw TGMT data, or inflated into the buffer not holding the previous one. */
void l_tgModel_SetCurMotion(Model *m, void *data)
{
    int k;
    int size;

    if (data == 0) {
        m->cur = 0;
        return;
    }
    if (*(unsigned int *)data == 0x544D4754) {
        m->cur = data;
        return;
    }
    if (sceGzipIsValid(data) == 0) {
        return;
    }
    if (m->buf_size == 0) {
        tgModel_ChangeGzipMotionBufferSize(m, 0x18000);
    }
    k = m->buf[0] == m->prev;
    m->cur = m->buf[k];
    m->len[k] = sceGzipDecompress(m->cur, m->buf_size, data, &size);
    m->cur = tgMotion_Setup(m->cur);
}

void *(*l_tgModel_AllocFunc)(unsigned int size) = l_tgModel_Malloc16;
void (*l_tgModel_FreeFunc)(void *p) = l_tgModel_Free16;

void tgModel_SetAllocFunc(void *(*alloc)(unsigned int size), void (*freefn)(void *p))
{
    if (alloc == 0) {
        l_tgModel_AllocFunc = l_tgModel_Malloc16;
        l_tgModel_FreeFunc = l_tgModel_Free16;
    } else {
        l_tgModel_AllocFunc = alloc;
        l_tgModel_FreeFunc = freefn;
    }
}

/* Model of a TGMS file with the animation list `anims` (-1 terminated) or none. */
Model *tgModel_Create(void *data, void **anims)
{
    TmsCore *t = tgMesh_Setup(data);
    Model *m;
    int i;

    if (t == 0) {
        return 0;
    }
    m = l_tgModel_AllocFunc(0x68);
    if (m == 0) {
        return 0;
    }
    memset(m, 0, 0x68);
    m->tms = t;
    if (t->nbones > 0) {
        MatRows id = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

        m->bones = l_tgModel_AllocFunc(t->nbones << 6);
        if (m->bones == 0) {
            goto fail;
        }
        m->skin = l_tgModel_AllocFunc(t->nbones << 6);
        if (m->skin == 0) {
            goto fail;
        }
        for (i = 0; i < t->nbones; i++) {
            *(MatRows *)&m->bones[i] = id;
            *(MatRows *)&m->skin[i] = id;
        }
    }
    if (t->nmats2 > 0) {
        m->mats = l_tgModel_AllocFunc(t->nmats2 * 0xA4);
        if (m->mats == 0) {
            goto fail;
        }
        for (i = 0; i < t->nmats; i++) {
            unsigned int *s = &t->mats[i * 41];

            if (s[0] & 4) {
                MatWords *d = (MatWords *)((char *)m->mats + s[38] * 0xA4);

                *d = *(MatWords *)s;
            }
        }
    }
    if (t->ntexs2 > 0) {
        m->texs = l_tgModel_AllocFunc(t->ntexs2 * 0x28);
        if (m->texs == 0) {
            goto fail;
        }
        for (i = 0; i < t->ntexs; i++) {
            int *s = &t->texs[i * 10];

            if (s[9] != -1) {
                TexWords *d = (TexWords *)((char *)m->texs + s[9] * 0x28);

                *d = *(TexWords *)s;
            }
        }
    }
    if (anims == 0) {
        m->anims = 0;
        m->nanims = 0;
        m->cur = 0;
        m->index = -1;
        m->frame = 0.0f;
        m->prev_index = -1;
        m->prev_frame = 0.0f;
    } else {
        void **p;

        m->anims = anims;
        m->nanims = 0;
        i = 0;
        p = anims;
        while (1) {
            if (*(int *)p == -1) {
                break;
            }
            p++;
            i++;
        }
        m->nanims = i;
        l_tgModel_SetCurMotion(m, anims[0]);
        m->index = 0;
        m->frame = 0.0f;
        m->prev_index = 0;
        m->prev_frame = 0.0f;
    }
    m->hooks.mats = m->mats;
    m->hooks.texs = m->texs;
    return m;
fail:
    if (m != 0) {
        tgModel_Free(m);
    }
    return 0;
}

void tgModel_Free(Model *m)
{
    if (m != 0) {
        if (m->buf[0] != 0) {
            l_tgModel_FreeFunc(m->buf[0]);
        }
        if (m->buf[1] != 0) {
            l_tgModel_FreeFunc(m->buf[1]);
        }
        if (m->bones != 0) {
            l_tgModel_FreeFunc(m->bones);
        }
        if (m->skin != 0) {
            l_tgModel_FreeFunc(m->skin);
        }
        if (m->mats != 0) {
            l_tgModel_FreeFunc(m->mats);
        }
        if (m->texs != 0) {
            l_tgModel_FreeFunc(m->texs);
        }
        l_tgModel_FreeFunc(m);
    }
}

/* Starts animation n of the list; flag 1 cross-fades from the current one, 2 loops. */
int tgModel_SetCurrentMotion(Model *m, int n, unsigned int flags)
{
    void *data;

    if (m->anims == 0) {
        return -1;
    }
    data = m->anims[n];
    if (n < 0 || n >= m->nanims || data == 0) {
        return -1;
    }
    if (flags & 1) {
        m->prev = m->cur;
        m->prev_index = m->index;
        m->prev_frame = m->frame;
    }
    m->flags = flags;
    l_tgModel_SetCurMotion(m, data);
    m->index = n;
    m->frame = 0.0f;
    return 0;
}

int tgModel_GetCurrentMotion(Model *m)
{
    return m->index;
}

/* Single animation from data (none when null). */
void tgModel_SetUniqueMotion(Model *m, void *data)
{
    if (data == 0) {
        m->anims = 0;
        m->cur = 0;
        m->index = -1;
    } else {
        m->nanims = 1;
        m->prev_index = 0;
        m->prev_frame = 0.0f;
        m->anims = (void **)&m->cur;
        l_tgModel_SetCurMotion(m, data);
        m->index = 0;
        m->frame = 0.0f;
    }
}

void tgModel_SetCurrentMaterialAnimation(Model *m, TgmaCore *a)
{
    m->tgma = a;
    m->tgma_time = 0.0f;
}

/* Advances the animations by *dt frames (1 when null) and rebuilds the skin matrices. */
void tgModel_Animate(Model *m, float *dt)
{
    TmsCore *t = m->tms;
    TgmtCore *a = m->cur;
    TgmaCore *ma = m->tgma;
    float d;

    if (t == 0) {
        return;
    }
    if (dt != 0) {
        d = *dt;
    } else {
        d = 1.0f;
    }
    if (a != 0) {
        int n = tgModel_GetCurrentFrameEnd(m);
        int i;

        m->frame += d;
        if (m->flags & 2) {
            float f = n;

            while (m->frame >= f) {
                m->frame -= f;
                m->flags &= ~1;
            }
        } else if (m->frame > (float)n) {
            m->frame = n;
        }
        if ((m->flags & 1) == 0) {
            anim_eval(a, t, m->bones, dt, m->frame);
        } else {
            float k;

            if (a->nframes >= 10) {
                k = 0.1f;
            } else {
                k = model_blend_rate[a->nframes];
            }
            if (m->frame * k >= 1.0f) {
                m->flags &= ~1;
                anim_eval(a, t, m->bones, dt, m->frame);
            } else {
                anim_blend(a, t, m->bones, m->prev, dt, m->frame, m->prev_frame, m->frame * k);
            }
        }
        for (i = 0; i < m->tms->nbones; i++) {
            sceVfpuMatrix4Mul(&m->skin[i], &m->bones[i], &t->inv[i]);
        }
    }
    if (ma != 0) {
        m->tgma_time += d;
        while (m->tgma_time > (float)ma->len) {
            m->tgma_time -= (float)ma->len;
        }
        tgMtrlAnim_Evaluate(ma, t, m->mats, m->texs, m->tgma_time);
    }
}

/* Opaque pass on layer[0], translucent pass on layer[1]. */
void tgModel_Draw(Model *m, ModelDraw *c)
{
    unsigned int *list;

    if (m->tms == 0) {
        return;
    }
    if (c == 0) {
        c = &model_draw_def;
    }
    if (c->cull != 0 && tgMesh_Draw_CheckInView((Tms *)m->tms) == 0) {
        return;
    }
    list = (unsigned int *)EhPckt_Open(c->layer[0], 0);
    if (c->outline) {
        list = ltgModel_Draw_DynamicToonTexUse_Pre(list, (struct ToonModel *)m, (struct ToonDraw *)c);
    }
    if (c->stencil) {
        list = ltgModel_Draw_DrawOutline_Pre(list);
    }
    list = tgMesh_Draw(list, m->tms, m->skin, 1, &m->hooks, c);
    if (c->stencil) {
        list = ltgModel_Draw_DrawOutline_Post(list);
    }
    if (c->outline) {
        list = ltgModel_Draw_DynamicToonTexUse_Post(list, (struct ToonModel *)m);
    }
    EhPckt_Close(list);
    ltgModel_TouchCurGumMatrix();
    list = (unsigned int *)EhPckt_Open(c->layer[1], 0);
    if (c->outline) {
        list = ltgModel_Draw_DynamicToonTexUse_Pre(list, (struct ToonModel *)m, (struct ToonDraw *)c);
    }
    if (c->stencil) {
        list = ltgModel_Draw_DrawOutline_Pre(list);
    }
    list = tgMesh_Draw(list, m->tms, m->skin, 2, &m->hooks, c);
    if (c->stencil) {
        list = ltgModel_Draw_DrawOutline_Post(list);
    }
    if (c->outline) {
        list = ltgModel_Draw_DynamicToonTexUse_Post(list, (struct ToonModel *)m);
    }
    EhPckt_Close(list);
}

void tgModel_GetCoordinateL2W(void *model, Mat4 *out, int i)
{
    memcpy(out, &((Model *)model)->bones[i], 0x40);
}

float tgModel_GetCurrentFrame(Model *m)
{
    if (m == 0) {
        return -1.0f;
    }
    return m->frame;
}

int tgModel_GetCurrentFrameEnd(Model *m)
{
    if (m == 0) {
        return -1;
    }
    if (m->cur == 0) {
        return -2;
    }
    return m->cur->nframes - ((m->flags & 2) != 0);
}

void tgModel_SetOptionModelVisible(Model *m, unsigned int mask)
{
    m->hooks.mask = mask;
}

unsigned int tgModel_GetOptionModelVisible(Model *m)
{
    return m->hooks.mask;
}

/* Reallocates the two animation buffers. */
int tgModel_ChangeGzipMotionBufferSize(Model *m, int size)
{
    int i;

    if (m->buf_size == size) {
        return 1;
    }
    for (i = 0; i < 2; i++) {
        void *p = l_tgModel_AllocFunc(size);

        memcpy(p, m->buf[i], m->len[i]);
        if (m->cur == m->buf[i]) {
            m->cur = p;
        }
        if (m->prev == m->buf[i]) {
            m->prev = p;
        }
        if (m->buf[i] != 0) {
            l_tgModel_FreeFunc(m->buf[i]);
        }
        m->buf[i] = p;
    }
    m->buf_size = size;
    return 1;
}

/* Texture (0) or draw (1) hook; v != -1 sets it. Returns the previous one. */
void *tgModel_SetUserCallBack(Model *m, int which, void *v)
{
    void *old;

    switch (which) {
    default:
        return 0;
    case 0:
        old = m->hooks.tex;
        if (v != (void *)-1)
            m->hooks.tex = v;
        return old;
    case 1:
        old = m->hooks.draw;
        if (v != (void *)-1)
            m->hooks.draw = v;
        return old;
    }
}

void ltgModel_TouchCurGumMatrix(void)
{
    EhGum_TouchMatrix();
}

unsigned int *ltgModel_Draw_DrawOutline_Pre(unsigned int *list)
{
    list = EhPckt_GuStencilFunc(list, 1, 0xFF, 0xFF);
    list = EhPckt_GuStencilOp(list, 0, 0, 2);
    return EhPckt_GuEnable(list, 3);
}

unsigned int *ltgModel_Draw_DrawOutline_Post(unsigned int *list)
{
    return EhPckt_GuDisable(list, 3);
}

typedef struct RampVtx {               /* vertex type 0x800110 / 0x800118 (through mode) */
    short c;
    short x;
    short y;
    short z;
} RampVtx;
typedef struct ToonDraw {              /* ModelDraw (see model.c) */
    int layer[2];
    char flags8;
    char pad9[3];
    float *pos0;                       /* +0x0C step positions 0..1 */
    unsigned char *val0;               /* +0x10 step intensities (high nibble) */
    int n0;                            /* +0x14 */
    float *pos1;                       /* +0x18 */
    unsigned char *val1;               /* +0x1C */
    int n1;                            /* +0x20 */
} ToonDraw;
typedef struct ToonModel {
    char pad[0x54];
    void *tex_hook;                    /* +0x54 */
} ToonModel;
typedef struct TmsLayerFnPart {
    int pad[2];
    void *fn;                          /* +0x08 */
} TmsLayerFnPart;
typedef struct TgmtHdr {
    unsigned int magic;
    void *p1;
    int *tracks;                       /* +0x08 */
    char *keys;                        /* +0x0C */
    void *p4;
    void *p5;
    void *p6;
    int pad1c;
    unsigned int ntracks;              /* +0x20 */
    int pad24[4];
    unsigned int flags;                /* +0x34 */
} TgmtHdr;
void *EhPckt_GetCurType(void);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void *sceGuGetMemory(int size);
void *EhGe_StartRenderBuffer(void *list, int addr, int a, int w, int h, int fmt);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhGe_FinishRenderBuffer(void *list);
void *EhPckt_GuTexSync(void *list);
void *EhPckt_GuTexFlush(void *list);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexImage(void *list, int mip, int w, int h, int stride, const void *data);
unsigned int *tgMesh_MtrlSP_Toon2(unsigned int *list, int after);
int ltgModel_Draw_DynamicToonTexUse_SetTexture(unsigned int **list, int *t, int mat, int layer, void *arg);
/* Memory inside the current list for n bytes (a sceGu sublist skipped over by a jump). */
static inline unsigned int *toon_alloc(unsigned int *list, RampVtx **p, int n)
{
    unsigned int size;
    void *base;
    void *cur;
    void *layer = EhPckt_GetCurType();

    EhPckt_Close(list);
    EhPckt_SetPtr(list = EhPckt_Open((int)layer, &size));
    sceGuStart(2, list, size);
    *p = sceGuGetMemory(n);
    cur = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    EhPckt_Close((unsigned int *)((char *)base + sceGuFinish() - 8));
    return EhPckt_Open((int)cur, 0);
}

unsigned int *ltgModel_Draw_DynamicToonTexUse_Pre(unsigned int *list, ToonModel *m, ToonDraw *c)
{
    RampVtx *v;
    int n;
    int i;

    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuDisable(list, 3);
    if (c->n0 < 2) {
        n = 4;
        list = toon_alloc(list, &v, 0x20);
        {
            RampVtx t = { -1, 0, 0, 0 };
            v[0] = t;
        }
        {
            RampVtx t = { -1, 0, 32, 0 };
            v[1] = t;
        }
        {
            RampVtx t = { -1, 64, 0, 0 };
            v[2] = t;
        }
        {
            RampVtx t = { -1, 64, 32, 0 };
            v[3] = t;
        }
    } else {
        RampVtx *p;

        n = c->n0 * 2;
        list = toon_alloc(list, &v, n * sizeof(RampVtx));
        i = 0;
        if (i < c->n0) {
            p = v;
            do {
                short col = (unsigned char)((c->val0[i] & 0xF0) >> 4) << 12;
                short x;
    
                p[1].c = col;
                p[0].c = col;
                x = c->pos0[i] * 64.0f;
                p[0].x = x;
                p[0].y = 0;
                p[0].z = 0;
                p[1].x = x;
                p[1].y = 32;
                p[1].z = 0;
            } while (i++, p += 2, i < c->n0);
        }
    }
    list = EhGe_StartRenderBuffer(list, 0x1F0000, -2, 0x40, 0x20, 0);
    list = EhPckt_GuDrawArray(list, 4, 0x800110, n, 0, v);
    list = EhGe_FinishRenderBuffer(list);
    if (c->n1 < 2) {
        n = 4;
        list = toon_alloc(list, &v, 0x20);
        {
            RampVtx t;
            char *d = (char *)&t;
            int k = sizeof(RampVtx);

            if (d)
                do {
                    *d++ = 0;
                } while (--k);
            v[0] = t;
        }
        {
            RampVtx t = { 0, 0, 32, 0 };
            v[1] = t;
        }
        {
            RampVtx t = { 0, 64, 0, 0 };
            v[2] = t;
        }
        {
            RampVtx t = { 0, 64, 32, 0 };
            v[3] = t;
        }
    } else {
        RampVtx *p;

        n = c->n1 * 2;
        list = toon_alloc(list, &v, n * sizeof(RampVtx));
        i = 0;
        if (i < c->n1) {
            p = v;
            do {
                unsigned char k = (unsigned char)((c->val1[i] & 0xF0) >> 4);
                short col = k + (k << 4) + (k << 8);
                short x;
    
                p[1].c = col;
                p[0].c = col;
                x = c->pos1[i] * 64.0f;
                p[0].x = x;
                p[0].y = 0;
                p[0].z = 0;
                p[1].x = x;
                p[1].y = 32;
                p[1].z = 0;
            } while (i++, p += 2, i < c->n1);
        }
    }
    list = EhGe_StartRenderBuffer(list, 0x1F0000, -2, 0x40, 0x20, 2);
    list = EhPckt_GuDrawArray(list, 4, 0x800118, n, 0, v);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexSync(list);
    list = EhPckt_GuTexFlush(list);
    m->tex_hook = ltgModel_Draw_DynamicToonTexUse_SetTexture;
    return list;
}

unsigned int *ltgModel_Draw_DynamicToonTexUse_Post(unsigned int *list, ToonModel *m)
{
    m->tex_hook = 0;
    return list;
}

/* Texture hook: layers using the light-0 projection sample the ramp instead of their texture. */
int ltgModel_Draw_DynamicToonTexUse_SetTexture(unsigned int **list, int *t, int mat, int layer, void *arg)
{
    TmsLayerFnPart *l = (TmsLayerFnPart *)(t[3] + mat * 0xA4 + layer * 0x20 + 0x18);
    unsigned int *dl = *list;

    if (l->fn == tgMesh_MtrlSP_Toon) {
        l->fn = tgMesh_MtrlSP_Toon2;
    } else if (l->fn != tgMesh_MtrlSP_Toon2) {
        return 0;
    }
    dl = EhPckt_GuEnable(dl, 9);
    dl = EhPckt_GuTexMode(dl, 2, 0, 0, 0);
    dl = EhPckt_GuTexImage(dl, 0, 0x40, 0x20, 0x40, (char *)sceGeEdramGetAddr() + 0x1F0000);
    dl = EhPckt_GuTexFunc(dl, 3, 1);
    dl = EhPckt_GuTexWrap(dl, 1, 1);
    dl = dl_tex_offset(dl, 0.0f, 0.0f);
    dl = dl_tex_scale(dl, 1.0f, 1.0f);
    *list = dl;
    return 1;
}
