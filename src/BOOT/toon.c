// @range 0x0882D208-0x0882D9F0
// @data 0x088ED820-0x088ED858
/* Toon shading for models: two 64x32 ramps drawn into VRAM at 0x1F0000 from the step tables of
   the draw context (light ramp in 5650, the second one in 4444), then layers lit by light 0
   sample the ramp; and the TGMT relocation. */
#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"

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

unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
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
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int rgba);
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
unsigned int *tgMesh_MtrlSP_Toon(unsigned int *list, int after);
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

TgmtHdr *tgMotion_Setup(TgmtHdr *a)
{
    unsigned int i;

    if (a == 0) {
        return 0;
    }
    if (a->magic != 0x544D4754) {
        return 0;
    }
    if (a->flags & 1) {
        return a;
    }
    a->flags |= 1;
    a->p1 = (char *)a + (int)a->p1;
    a->tracks = (int *)((char *)a + (int)a->tracks);
    a->keys = (char *)a + (int)a->keys;
    a->p4 = (char *)a + (int)a->p4;
    a->p5 = (char *)a + (int)a->p5;
    a->p6 = (char *)a + (int)a->p6;
    for (i = 0; i < a->ntracks; i++) {
        a->tracks[i * 2 + 1] = (int)(a->keys + a->tracks[i * 2 + 1] * 0x10);
    }
    return a;
}
