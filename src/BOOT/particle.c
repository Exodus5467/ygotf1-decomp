// @range 0x0882644C-0x08827030
// @data 0x088ED3D0-0x088ED3F0
/* EHF particles, part 1: the particle pool (aging and expiry), the emitter (spawns one particle
   every `period` seconds, position and velocity from callbacks set by the commands that follow),
   and position generators: random point in a box, in a box moving between two centers, on a disc. */
#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"

typedef struct EhfParticle {
    Vec4 pos;                          /* w: age (0 free) */
    Vec4 vel;                          /* +0x10 w: lifetime */
    Vec4 unk20;
} EhfParticle;

typedef struct EhfPool {               /* instance memory of command 0xE, followed by the particles */
    EhfParticle *p;
    int n;
    int pad[2];
} EhfPool;

typedef struct EhfEmitter {
    void (*pos)(EhfParticle *p, struct EhfEmitter *e, void *arg);
    void *pos_arg;                     /* +0x04 */
    void (*vel)(Vec4 *v, EhfParticle *p, struct EhfEmitter *e, void *arg);
    void *vel_arg;                     /* +0x0C */
    int bursts;                        /* +0x10 rounds of the pool left, < 0 forever */
    float accum;                       /* +0x14 */
    int next;                          /* +0x18 */
} EhfEmitter;

typedef struct EhfBox {                /* random point in center +- size/2 */
    float center[3];
    float size[3];                     /* +0x0C */
} EhfBox;

typedef struct Vec3 {
    float v[3];
} Vec3;

typedef struct EhfBoxLerp {            /* same, the center moving from c1 to c0 over `dt` */
    Vec3 c0;
    Vec3 size;                         /* +0x0C */
    Vec3 c1;                           /* +0x18 */
    float dt;                          /* +0x24 */
} EhfBoxLerp;

typedef struct EhfDisc {               /* random point on a disc in plane `axis` */
    float center[3];
    int axis;                          /* +0x0C 0 yz, 1 xz, 2 xy */
    float r0;                          /* +0x10 */
    float r1;                          /* +0x14 */
    float height;                      /* +0x18 */
} EhfDisc;

typedef struct GfxState {
    unsigned int frame;
    int fps;
} GfxState;

extern EhfPool *gpCurEfsPtcl_Particle_Work;              /* 0x088FA020 */
extern EhfEmitter *lgpPtclEmitWork;        /* 0x088FA024 */
extern int gEhMath_nRandIndex;
extern unsigned int rand3_seeds[][3];

Vec4 ehf_ptcl_x = { 1.0f, 0.0f, 0.0f, 0.0f }; /* fallback cone axis (particle3.c) */

GfxState *EhGe_GetInfo(void);
void sceVfpuVector3Add(float *out, float *a, float *b);
void sceVfpuVector3Mul(float *out, float *a, float *b);
#ifdef __MWERKS__
void vec3_lerp(float t, float *out, float *a, float *b);
#else
void vec3_lerp(float *out, float *a, float *b, float t);
#define vec3_lerp(t, out, a, b) vec3_lerp(out, a, b, t) /* port: argument order of the definition */
#endif
float sinf(float x);
float cosf(float x);

/* 0xE: pool of arg0 particles; drawn children see it as the current pool. */
int Efs_Particle(EhfPool *pool, EhfNode *node, EhfCmd *cmd, int phase)
{
    unsigned int flag = 0;
    int n;
    int size;

    switch (phase) {
    case 2:
        n = cmd->a.i[0];
        memset(pool, 0, 8);
        pool->n = n;
        pool->p = (EhfParticle *)(pool + 1);
        memset(pool->p, 0, n * sizeof(EhfParticle));
        gpCurEfsPtcl_Particle_Work = pool;
        flag = 0x80000000;
    case 1:
        size = cmd->a.i[0] * sizeof(EhfParticle) + 0x10;
        return size | flag;
    case 3:
        gpCurEfsPtcl_Particle_Work = 0;
        return 0;
    case 5:
        gpCurEfsPtcl_Particle_Work = pool;
        return 0x80000000;
    case 6: {
        int fps = EhGe_GetInfo()->fps;
        float dt = node->unk4 * (1.0f / fps);
        EhfParticle *p;
        EhfParticle *end;

        gpCurEfsPtcl_Particle_Work = 0;
        for (p = pool->p, end = p + pool->n; p < end; p++) {
            if (p->pos.w > 0.0f) {
                p->pos.w += dt;
                if (p->pos.w > p->vel.w) {
                    p->pos.w = 0.0f;
                }
            }
        }
        return 0;
    }
    }
    return 0;
}

/* 0x1C: emitter: every arg1 seconds a free particle of the current pool gets lifetime arg0, and
   arg2 rounds of the pool are emitted. */
int Efs_Ptcl_Emit_Basic(void *inst, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfArg *a = (EhfArg *)cmd->a.i;
    EhfEmitter *e = inst;

    switch (phase) {
    case 1:
        return 0x1C;
    case 2:
        e->pos = 0;
        e->pos_arg = 0;
        e->vel = 0;
        e->vel_arg = 0;
        e->bursts = a[2].i;
        e->accum = 0.0f;
        e->next = 0;
        lgpPtclEmitWork = e;
        return 0x8000001C;
    case 3:
        lgpPtclEmitWork = 0;
        return 0;
    case 5:
        lgpPtclEmitWork = e;
        return 0x80000000;
    case 6: {
        EhfPool *pool = gpCurEfsPtcl_Particle_Work;
        EhfParticle *base = pool->p;
        int fps = EhGe_GetInfo()->fps;
        float dt = node->unk4 * (1.0f / fps);
        EhfParticle *p;

        if (e->bursts != 0) {
        e->accum += dt;
        if (e->accum > a[1].f) {
            do {
                p = &base[e->next];
                if (p->pos.w != 0.0f) {
                    break;
                }
                if (e->pos != 0) {
                    e->pos(p, e, e->pos_arg);
                    p->pos.w = dt;
                } else {
                    Vec4 z = { 0 };

                    p->pos = z;
                    p->pos.w = dt;
                }
                if (e->vel != 0) {
                    e->vel(&p->vel, p, e, e->vel_arg);
                } else {
                    Vec4 z = { 0 };

                    p->vel = z;
                }
                p->vel.w = a[0].f;
                if (++e->next >= pool->n) {
                    if (e->bursts > 0) {
                        e->bursts--;
                    }
                    e->next = 0;
                }
                e->accum -= a[1].f;
            } while (e->accum > a[1].f);
        }
        }
        return 0;
    }
    }
    return 0;
}

#define RAND15(s) ((int)((s) >> 16 & 0x7FFF))

/* Random point in the box. */
void lPtcl_EmitOpt_Pos_Cube_Clbk(float *out, EhfEmitter *e, EhfBox *b)
{
    float v[3];

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    rand3_seeds[gEhMath_nRandIndex][1] *= 0x15A4E35;
    rand3_seeds[gEhMath_nRandIndex][1] += 1;
    rand3_seeds[gEhMath_nRandIndex][2] *= 0x343FD;
    rand3_seeds[gEhMath_nRandIndex][2] += 1;
    v[0] = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f;
    v[1] = RAND15(rand3_seeds[gEhMath_nRandIndex][1]) / 32767.0f;
    v[2] = RAND15(rand3_seeds[gEhMath_nRandIndex][2]) / 32767.0f;
    v[0] -= 0.5f;
    v[1] -= 0.5f;
    v[2] -= 0.5f;
    sceVfpuVector3Mul(v, v, b->size);
    sceVfpuVector3Add(out, v, b->center);
}

/* 0xF: positions in the box (center, size). */
int Efs_Ptcl_EmitOpt_Pos_CubeVar(EhfBox *b, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x18;
    case 2:
        e->pos = (void (*)(EhfParticle *, EhfEmitter *, void *))lPtcl_EmitOpt_Pos_Cube_Clbk;
        e->pos_arg = b;
        return 0x18;
    case 5: {
        void *out[2] = { b, b->size };
        char fmt[3] = "II";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}

/* Random point in the box moved along its path (the particle's age over `dt`). */
int lEfs_Ptcl_EmitOpt_Pos_Cube_TimeInterp_Clbk(float *out, EhfParticle *p, EhfBoxLerp *b)
{
    float v[3];
    float c[3];

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    rand3_seeds[gEhMath_nRandIndex][1] *= 0x15A4E35;
    rand3_seeds[gEhMath_nRandIndex][1] += 1;
    rand3_seeds[gEhMath_nRandIndex][2] *= 0x343FD;
    rand3_seeds[gEhMath_nRandIndex][2] += 1;
    v[0] = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f;
    v[1] = RAND15(rand3_seeds[gEhMath_nRandIndex][1]) / 32767.0f;
    v[2] = RAND15(rand3_seeds[gEhMath_nRandIndex][2]) / 32767.0f;
    v[0] -= 0.5f;
    v[1] -= 0.5f;
    v[2] -= 0.5f;
    sceVfpuVector3Mul(v, v, b->size.v);
    vec3_lerp(p->vel.y / b->dt, c, b->c1.v, b->c0.v);
    sceVfpuVector3Add(out, v, c);
    return 0;
}

/* 0x17: same moving with the node: the previous center is kept while the node time advances. */
int Efs_Ptcl_EmitOpt_Pos_Cube_TimeInterp_Var(EhfBoxLerp *b, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x28;
    case 2:
        e->pos = (void (*)(EhfParticle *, EhfEmitter *, void *))lEfs_Ptcl_EmitOpt_Pos_Cube_TimeInterp_Clbk;
        e->pos_arg = b;
        return 0x28;
    case 5: {
        void *out[2] = { b, &b->size };
        char fmt[3] = "II";
        float dt = (float)node->unk4 / EhGe_GetInfo()->fps;

        if (node->frame == 0) {
            EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
            b->c1 = b->c0;
        }
        if (dt > 1e-06f) {
            b->c1 = b->c0;
            b->dt = dt;
            EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        }
        return 0;
    }
    }
    return 0;
}

/* Random point on the disc: random angle, radius between r0 and r1, height +- height/2. */
int lEfs_Ptcl_EmitOpt_Pos_Cylinder_Clbk(float *out, EhfEmitter *e, EhfDisc *d)
{
    float ang;
    float r;
    float v[3];
    float h;
    float c;

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    ang = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f * 6.283185307179586;
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    r = d->r0 + (d->r1 - d->r0) * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f);
    v[0] = r * sinf(ang);
    v[2] = c = r * cosf(ang);
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    h = d->height * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f - 0.5f);
    v[1] = h;
    switch (d->axis) {
    case 0:
        c = v[0];
        v[0] = h;
        v[1] = c;
        break;
    case 2:
        v[2] = h;
        v[1] = c;
        break;
    }
    sceVfpuVector3Add(out, d->center, v);
    return 0;
}

/* 0x1E: positions on a disc (center, axis, r0, r1, height). */
int Efs_Ptcl_EmitOpt_Pos_Cylinder_Var(EhfDisc *d, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x1C;
    case 2:
        e->pos = (void (*)(EhfParticle *, EhfEmitter *, void *))lEfs_Ptcl_EmitOpt_Pos_Cylinder_Clbk;
        e->pos_arg = d;
        return 0x1C;
    case 5: {
        void *out[5] = { d, &d->axis, &d->r0, &d->r1, &d->height };
        char fmt[6] = "Infff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}
