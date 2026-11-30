// @range 0x08828590-0x0882923C
// @data 0x088ED474-0x088ED4D0
/* EHF particles, part 4: drawing the current pool as camera-facing quads (two triangles of a
   strip per particle, uv rectangle and size from the sprite state), particle colors (constant
   or interpolated over the age by color keys) and the sprite texture, size and uv commands. */
#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"

typedef struct EhfParticle {
    Vec4 pos;                          /* w: age (0 free) */
    Vec4 vel;                          /* +0x10 w: lifetime */
    unsigned int color;                /* +0x20 ABGR */
    float pad[3];
} EhfParticle;

typedef struct EhfPool {
    EhfParticle *p;
    int n;
} EhfPool;

typedef struct Vec2 {
    float u, v;
} Vec2;

typedef struct EhfSprite {             /* instance memory of command 0x14 */
    Vec2 uv0;                          /* uv rectangle */
    Vec2 uv1;                          /* +0x08 */
    float size;                        /* +0x10 */
} EhfSprite;

typedef struct EhfSpriteVtx {          /* vertex type 0x19F */
    float u, v;
    unsigned int color;                /* +0x08 */
    float x, y, z;                     /* +0x0C */
} EhfSpriteVtx;

typedef struct EhfColorKey {
    unsigned int color;
    float t;                           /* +0x04 age */
} EhfColorKey;

typedef struct EhfNodeCtx {
    int pad[2];
    void *ehp;                         /* +0x08 archive of the EHF file */
} EhfNodeCtx;

typedef struct EhfNodeX {              /* EhfNode with its owner */
    int frame;
    int unk4;
    float time;
    EhfNodeCtx *ctx;                   /* +0x0C */
} EhfNodeX;

extern EhfPool *gpCurEfsPtcl_Particle_Work;
extern EhfSprite *pPtclShaderWork;          /* 0x088FA028 */
extern void *_binary_dummy_gim_bin;          /* 0x088745B0: an embedded GIM file whose first word is read as the
                                          texture pointer */

unsigned int *EfsNode_GetPckt(void);
void EfsNode_SetPckt(unsigned int *list);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuModelColor(unsigned int *list, int a, int b, int c, int d);
unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int mode);
unsigned int *EhPckt_GuAmbient(unsigned int *list, int color);
unsigned int *EhPckt_GuColor(unsigned int *list, int color);
unsigned int *EhPckt_GuTexEnvColor(unsigned int *list, int color);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int rgba);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
void *EhPckt_GuGetMemory(unsigned int **list, int size);
unsigned int *EhGumPckt_DrawArray(unsigned int *list, int prim, int vtype, int count, void *indices, void *vertices);
unsigned int *EhGumPckt_UpdateMatrix(unsigned int *list);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *gim);
unsigned int *EhGimPckt_SetTextureFrame(unsigned int *list, void *gim, int frame);
void *EhFolder_SearchFile(void *ehp, void *name, int flags);
void sceVfpuMatrix4Mul(Mat4 *out, Mat4 *a, Mat4 *b);
Vec4 *sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4ScaleXYZ(Vec4 *out, Vec4 *a, float s);

Vec4 ehf_sprite_corner[4] = {
    { -0.5f, 0.5f, 0.0f, 1.0f },
    { 0.5f, 0.5f, 0.0f, 1.0f },
    { -0.5f, -0.5f, 0.0f, 1.0f },
    { 0.5f, -0.5f, 0.0f, 1.0f },
};

void lEfsPtcl_Shad_SetVtxFmt(EhfSpriteVtx *v, Vec2 *uv, Vec4 *pos, unsigned int color);

/* 0x14: sprite state for the commands below; at the end of the node, the live particles of the
   current pool are drawn as quads in view space. */
int Efs_Ptcl_Shad_Basic(EhfSprite *s, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec2 uv[4] = { 0 };
    unsigned int *list;
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 1:
        return 0x14;
    case 2:
        memset(s, 0, 0x14);
        s->size = 50.0f;
        s->uv0 = (Vec2){ 0 };
        s->uv1 = (Vec2){ 1.0f, 1.0f };
        return 0x14;
    case 5:
        list = EfsNode_GetPckt();
        list = EhPckt_GuDisable(list, 0);
        list = EhPckt_GuDisable(list, 3);
        list = EhPckt_GuDisable(list, 0x11);
        list = EhPckt_GuDisable(list, 4);
        list = EhPckt_GuDisable(list, 10);
        list = EhPckt_GuDisable(list, 0xB);
        list = EhPckt_GuDisable(list, 0xC);
        list = EhPckt_GuDisable(list, 0xD);
        list = EhPckt_GuDisable(list, 0xE);
        list = EhPckt_GuDisable(list, 9);
        list = EhPckt_GuModelColor(list, -1, -1, -1, -1);
        list = EhPckt_GuColorMaterial(list, 7);
        list = EhPckt_GuAmbient(list, -1);
        list = EhPckt_GuColor(list, -1);
        list = EhPckt_GuTexEnvColor(list, -1);
        EfsNode_SetPckt(list);
        pPtclShaderWork = s;
        return 0x80000000;
    case 6: {
        Mat4 view;
        Mat4 world;
        Mat4 mv;
        Vec4 c;
        Vec4 q;
        EhfSpriteVtx *base;
        EhfSpriteVtx *v;
        int count;
        int i;

        pPtclShaderWork = 0;
        list = EfsNode_GetPckt();
        EhGum_MatrixMode(1);
        EhGum_StoreMatrix(&world);
        EhGum_LoadIdentity();
        EhGum_MatrixMode(2);
        EhGum_StoreMatrix(&view);
        EhGum_LoadIdentity();
        list = EhGumPckt_UpdateMatrix(list);
        sceVfpuMatrix4Mul(&mv, &world, &view);
        base = v = EhPckt_GuGetMemory(&list, pool->n * 6 * sizeof(EhfSpriteVtx));
        uv[0] = s->uv0;
        uv[1].u = s->uv1.u;
        uv[1].v = s->uv0.v;
        uv[2].u = s->uv0.u;
        uv[2].v = s->uv1.v;
        uv[3] = s->uv1;
        count = 0;
        for (i = 0; i < pool->n; i++) {
            EhfParticle *p = &pool->p[i];

            if (p->pos.w != 0.0f) {
                unsigned int color = p->color;

                c = p->pos;
                c.w = 1.0f;
                sceVfpuMatrix4Transform(&c, &mv, &c);
                sceVfpuVector4ScaleXYZ(&q, &ehf_sprite_corner[0], s->size);
                sceVfpuVector4AddXYZ(&q, &q, &c);
                lEfsPtcl_Shad_SetVtxFmt(&v[0], &uv[0], &q, color);
                lEfsPtcl_Shad_SetVtxFmt(&v[1], &uv[0], &q, color);
                sceVfpuVector4ScaleXYZ(&q, &ehf_sprite_corner[1], s->size);
                sceVfpuVector4AddXYZ(&q, &q, &c);
                lEfsPtcl_Shad_SetVtxFmt(&v[2], &uv[1], &q, color);
                sceVfpuVector4ScaleXYZ(&q, &ehf_sprite_corner[2], s->size);
                sceVfpuVector4AddXYZ(&q, &q, &c);
                lEfsPtcl_Shad_SetVtxFmt(&v[3], &uv[2], &q, color);
                sceVfpuVector4ScaleXYZ(&q, &ehf_sprite_corner[3], s->size);
                sceVfpuVector4AddXYZ(&q, &q, &c);
                lEfsPtcl_Shad_SetVtxFmt(&v[4], &uv[3], &q, color);
                lEfsPtcl_Shad_SetVtxFmt(&v[5], &uv[3], &q, color);
                v += 6;
                count += 6;
            }
        }
        list = EhGumPckt_DrawArray(list, 4, 0x19F, count, 0, base);
        EhGum_MatrixMode(1);
        EhGum_LoadMatrix(&world);
        EhGum_MatrixMode(2);
        EhGum_LoadMatrix(&view);
        list = EhGumPckt_UpdateMatrix(list);
        EfsNode_SetPckt(list);
        return 0;
    }
    }
    return 0;
}

/* 0x11: color (ABGR) of every particle of the pool. */
int Efs_Ptcl_ShadCol_ConstVar(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 5: {
        unsigned int color;
        void *out[1] = { &color };
        char fmt[2] = "n";
        EhfParticle *p;
        EhfParticle *end;

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        for (p = pool->p, end = p + pool->n; p < end; p++) {
            p->color = color;
        }
        return 0;
    }
    }
    return 0;
}

/* 0x1D: color keys (color, age)...: particle colors interpolated over their age. */
int Efs_Ptcl_ShadCol_Life(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 5: {
        int n;
        EhfColorKey *k;
        EhfParticle *p;
        EhfParticle *end;

        if ((cmd->argc & 1) || cmd->argc < 2) {
            return 0;
        }
        k = (EhfColorKey *)cmd->a.i;
        n = (unsigned int)cmd->argc >> 1;
        for (p = pool->p, end = p + pool->n; p < end; p++) {
            float age = p->pos.w;
            int i;
            EhfColorKey *a;
            EhfColorKey *b;
            float t;
            float u;
            float ca;
            float cb;

            if (age == 0.0f) {
                continue;
            }
            if (age <= k[0].t) {
                p->color = k[0].color;
                continue;
            }
            if (age >= k[n - 1].t) {
                p->color = k[n - 1].color;
                continue;
            }
            for (i = 1; i < n; i++) {
                if (age < k[i].t) {
                    break;
                }
            }
            b = &k[i];
            a = b - 1;
            t = (b->t - age) / (b->t - a->t);
            u = 1.0f - t;
            p->color = 0;
            ca = a->color >> 24 & 0xFF;
            cb = b->color >> 24 & 0xFF;
            p->color |= ((unsigned int)(ca * t + cb * u) & 0xFF) << 24;
            ca = a->color >> 16 & 0xFF;
            cb = b->color >> 16 & 0xFF;
            p->color |= ((unsigned int)(ca * t + cb * u) & 0xFF) << 16;
            ca = a->color >> 8 & 0xFF;
            cb = b->color >> 8 & 0xFF;
            p->color |= ((unsigned int)(ca * t + cb * u) & 0xFF) << 8;
            ca = a->color >> 0 & 0xFF;
            cb = b->color >> 0 & 0xFF;
            p->color |= ((unsigned int)(ca * t + cb * u) & 0xFF) << 0;
        }
        return 0;
    }
    }
    return 0;
}

/* 0x12: sprite texture by name in the EHF's archive (none: texturing off). */
int Efs_Ptcl_ShadTex_FileConst(void *inst, EhfNodeX *node, EhfCmd *cmd, int phase)
{
    switch (phase) {
    case 5: {
        void *tex = EhFolder_SearchFile(node->ctx->ehp, cmd->a.p[0], 0);
        unsigned int *list = EfsNode_GetPckt();

        if (tex == 0) {
            list = EhPckt_GuDisable(list, 9);
        } else {
            list = EhPckt_GuEnable(list, 9);
            list = EhGimPckt_SetTextureSimple(list, tex);
        }
        EfsNode_SetPckt(list);
        return 0;
    }
    }
    return 0;
}

/* 0x13: sprite size. */
int Efs_Ptcl_ShadSize_ConstVar(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    switch (phase) {
    case 5: {
        float size;
        void *out[1] = { &size };
        char fmt[2] = "f";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        pPtclShaderWork->size = size;
        return 0;
    }
    }
    return 0;
}

/* 0x1B: sprite uv rectangle (u0, v0, u1, v1). */
int Efs_Ptcl_ShadTex_UvRect(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    switch (phase) {
    case 5:
        memcpy(pPtclShaderWork, cmd->a.f, 0x10);
        return 0;
    }
    return 0;
}

void lEfsPtcl_Shad_SetVtxFmt(EhfSpriteVtx *v, Vec2 *uv, Vec4 *pos, unsigned int color)
{
    v->u = uv->u;
    v->v = uv->v;
    v->color = color;
    v->x = pos->x;
    v->y = pos->y;
    v->z = pos->z;
}

/* 0x101: texture (name resolved to the GIM at load, none: the default), frame, function and wrap. */
int Efs_Tex_Setup(void *inst, EhfNodeX *node, EhfCmd *cmd, int phase)
{
    void **a = cmd->a.p;

    void *tex;
    unsigned int *list;

    switch (phase) {
    case 0:
        tex = a[0];
        a[0] = EhFolder_SearchFile(node->ctx->ehp, tex, 0);
        return 0;
    case 5: {
        tex = a[0];
        if (tex == 0) {
            tex = _binary_dummy_gim_bin;
        }
        list = EfsNode_GetPckt();
        list = EhGimPckt_SetTextureFrame(list, tex, (int)a[1]);
        list = EhPckt_GuTexFunc(list, (int)a[2], (int)a[3]);
        list = EhPckt_GuTexWrap(list, (int)a[4], (int)a[5]);
        EfsNode_SetPckt(list);
        return 0;
    }
    }
    return 0;
}
