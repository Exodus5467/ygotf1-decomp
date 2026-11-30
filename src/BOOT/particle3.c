// @range 0x08827D98-0x08828590
// @data 0x088ED434-0x088ED474
/* EHF particles, part 3: positions in a cone around a direction, emitter positions moved into the
   current model space, velocity generators (constant, radial from a center) and the per-frame
   motion commands (integration, acceleration, drag). */
#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"

typedef struct EhfParticle {
    Vec4 pos;                          /* w: age (0 free) */
    Vec4 vel;                          /* +0x10 w: lifetime */
    Vec4 unk20;
} EhfParticle;

typedef struct EhfPool {
    EhfParticle *p;
    int n;
} EhfPool;

struct EhfEmitter;
typedef void (*EhfPosFn)(Vec4 *out, struct EhfEmitter *e, void *arg);

typedef struct EhfEmitter {
    EhfPosFn pos;
    void *pos_arg;                     /* +0x04 */
    void *vel;
    void *vel_arg;                     /* +0x0C */
    int bursts;                        /* +0x10 */
    float accum;                       /* +0x14 */
    int next;                          /* +0x18 */
} EhfEmitter;

typedef struct EhfLocal {              /* previous position callback, result moved to model space */
    EhfPosFn pos;
    void *arg;
} EhfLocal;

typedef struct EhfRadial {             /* velocity away from `center` with a random speed */
    Vec4 center;
    float v0;                          /* +0x10 */
    float v1;                          /* +0x14 */
} EhfRadial;

typedef struct GfxState {
    unsigned int frame;
    int fps;
} GfxState;

extern EhfPool *gpCurEfsPtcl_Particle_Work;
extern EhfEmitter *lgpPtclEmitWork;
extern Vec4 ehf_ptcl_x;               /* 0x088ED3D0 (1, 0, 0, 0) */
extern int gEhMath_nRandIndex;
extern unsigned int rand3_seeds[][3];

GfxState *EhGe_GetInfo(void);
int rand_next(void);
void sceVfpuVector3Add(float *out, float *a, float *b);
float *vec3_scale(float *out, float *a, float s);
float sceVfpuVector4InnerProductXYZ(Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Add(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Sub(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Scale(Vec4 *out, Vec4 *a, float s);
Vec4 *sceVfpuVector4Normalize(Vec4 *out, Vec4 *a);
float sqrtf(float x);
float sceFpuSqrt(float x);
float sceVfpuScalarSqrt(float x);
float sinf(float x);
float cosf(float x);

int lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk(float *out, EhfEmitter *e, EhfCone *c); /* particle2.c */

Vec4 ehf_ptcl_up = { 0.0f, 1.0f, 0.0f, 0.0f };

/* 0x22: positions in a cone (center, direction, half angle, r0, r1). */
int Efs_Ptcl_EmitOpt_Pos_Cone_Var(EhfCone *c, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x30;
    case 2:
        e->pos = (EhfPosFn)lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk;
        e->pos_arg = c;
        return 0x30;
    case 5: {
        Vec4 dir;
        Vec4 axis;
        float ang;
        void *out[5] = { c->center, &dir, &ang, &c->r0, &c->r1 };
        char fmt[6] = "IIfff";
        float d;
        float w;

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        dir.w = 0.0f;
        sceVfpuVector4Normalize(&dir, &dir);
        c->cosang = cosf(ang);
        sceVfpuVector4OuterProductXYZ(&axis, &ehf_ptcl_up, &dir);
        if (sceVfpuVector4InnerProductXYZ(&axis, &axis) < 1e-05f) {
            Vec4 x = ehf_ptcl_x;

            sceVfpuVector4Add(&x, &x, &dir);
            sceVfpuVector4OuterProductXYZ(&axis, &ehf_ptcl_up, &x);
        }
        axis.w = 0.0f;
        sceVfpuVector4Normalize(&axis, &axis);
        d = sceVfpuVector4InnerProductXYZ(&ehf_ptcl_up, &dir);
        w = sqrtf(0.5f * (1.0f + d));
        sceVfpuVector4Scale(&c->q, &axis, sqrtf(0.5f * (1.0f - d)));
        c->q.w = w;
        c->cosang = cosf(ang);
        return 0;
    }
    }
    return 0;
}

/* Position of the previous callback (origin without one) moved to the current model space. */
void lEfs_Ptcl_EmitOpt_PosEx_ToWorld_Clbk(Vec4 *out, EhfEmitter *e, EhfLocal *l)
{
    Mat4 m;

    if (l->pos != 0) {
        l->pos(out, e, l->arg);
    } else {
        Vec4 z = { 0 };

        *out = z;
    }
    out->w = 1.0f;
    EhGum_StoreMatrix(&m);
    sceVfpuMatrix4Transform(out, &m, out);
}

/* 0x16: positions of the generator set before are relative to the current model matrix. */
int Efs_Ptcl_EmitOpt_PosEx_ToWorld(EhfLocal *l, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 8;
    case 2:
        l->pos = e->pos;
        l->arg = e->pos_arg;
        e->pos = (EhfPosFn)lEfs_Ptcl_EmitOpt_PosEx_ToWorld_Clbk;
        e->pos_arg = l;
        return 8;
    }
    return 0;
}

/* Constant velocity. */
void lPtcl_EmitOpt_Vel_Const_Clbk(Vec4 *v, EhfParticle *p, EhfEmitter *e, float *c)
{
    v->x = c[0];
    v->y = c[1];
    v->z = c[2];
}

/* 0x15: constant velocity (vector). */
int Efs_Ptcl_EmitOpt_Vel_ConstVar(float *c, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0xC;
    case 2:
        e->vel = (void *)lPtcl_EmitOpt_Vel_Const_Clbk;
        e->vel_arg = c;
        return 0xC;
    case 5: {
        void *out[1] = { c };
        char fmt[2] = "I";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}

/* Velocity away from the center (+x at the center), speed between v0 and v1. */
void lPtcl_EmitOpt_Vel_Radial_Clbk(Vec4 *v, EhfParticle *p, EhfEmitter *e, EhfRadial *r)
{
    Vec4 d;
    float len;

    sceVfpuVector4Sub(&d, &p->pos, &r->center);
    len = sceVfpuScalarSqrt(sceVfpuVector4InnerProductXYZ(&d, &d));
    if (len > 1e-06f) {
        sceVfpuVector4Scale(&d, &d, 1.0f / len);
    } else {
        d = (Vec4){ 1.0f, 0.0f, 0.0f, 0.0f };
    }
    sceVfpuVector4Scale(v, &d, r->v0 + (r->v1 - r->v0) * rand_next() / 2147483648.0f);
    v->w = 0.0f;
}

/* 0x29: radial velocity (center, v0, v1). */
int Efs_Ptcl_EmitOpt_Vel_Radial_Var(EhfRadial *r, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x20;
    case 2:
        e->vel = (void *)lPtcl_EmitOpt_Vel_Radial_Clbk;
        e->vel_arg = r;
        return 0x20;
    case 5: {
        void *out[3] = { r, &r->v0, &r->v1 };
        char fmt[3] = "Iff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}

/* 0x10: moves the live particles of the current pool by their velocity. */
int Efs_Ptcl_Loc_Uniform(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 5: {
        int fps = EhGe_GetInfo()->fps;
        float dt = node->unk4 * (1.0f / fps);
        EhfParticle *p;
        EhfParticle *end;

        for (p = pool->p, end = p + pool->n; p < end; p++) {
            if (p->pos.w != 0.0f) {
                p->pos.x += p->vel.x * dt;
                p->pos.y += p->vel.y * dt;
                p->pos.z += p->vel.z * dt;
            }
        }
        return 0;
    }
    }
    return 0;
}


/* 0xD0017: adds the vector argument to the velocity of the live particles. */
int Efs_Ptcl_Act_Gravity(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 5: {
        float *acc = cmd->a.f;
        EhfParticle *p;
        EhfParticle *end;

        EhGe_GetInfo();
        for (p = pool->p, end = p + pool->n; p < end; p++) {
            if (p->pos.w != 0.0f) {
                sceVfpuVector3Add(&p->vel.x, &p->vel.x, acc);
            }
        }
        return 0;
    }
    }
    return 0;
}

/* 0x28: drag: velocities scaled by 1 - arg0 * frames. */
int Efs_Ptcl_Act_Drag(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfPool *pool = gpCurEfsPtcl_Particle_Work;

    switch (phase) {
    case 5: {
        float n = node->unk4;
        float k = 1.0f - cmd->a.f[0] * n;
        EhfParticle *p;
        EhfParticle *end;

        for (p = pool->p, end = p + pool->n; p < end; p++) {
            if (p->pos.w != 0.0f) {
                vec3_scale(&p->vel.x, &p->vel.x, k);
            }
        }
        return 0;
    }
    }
    return 0;
}
