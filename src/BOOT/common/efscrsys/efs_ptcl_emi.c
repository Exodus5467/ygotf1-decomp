// @range 0x088265CC-0x08828334
// @data 0x088ED3D0-0x088ED474
/* original file: common\efscrsys\efs_ptcl_emi.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was particle.c (from Efs_Ptcl_Emit_Basic),
   particle2.c and particle3.c (to Efs_Ptcl_EmitOpt_Vel_Radial_Var). EHF particle emitters: emission, position and velocity options. */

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
Vec4 ehf_ptcl_x = { 1.0f, 0.0f, 0.0f, 0.0f }; /* fallback cone axis (Efs_Ptcl_EmitOpt_Pos_Cone_Var) */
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

typedef struct EhfRing {               /* point on a ring in plane `axis`, angle by emission index */
    float center[3];
    int axis;                          /* +0x0C 0 yz, 1 xz, 2 xy */
    float r0;                          /* +0x10 */
    float r1;                          /* +0x14 */
    float height;                      /* +0x18 */
} EhfRing;
typedef struct EhfTetra {              /* random direction pulled toward one of four axes */
    float center[3];
    Vec3 dir[4];                       /* +0x0C */
    float r0;                          /* +0x3C */
    float r1;                          /* +0x40 */
    float pull;                        /* +0x44 */
    int count;                         /* +0x48 */
} EhfTetra;
typedef struct EhfShell {              /* random point between radii r0 and r1 */
    float center[3];
    float r0;                          /* +0x0C */
    float r1;                          /* +0x10 */
} EhfShell;
#ifdef __MWERKS__
float *vec3_scale(float s, float *out, float *a);
#else
float *vec3_scale(float *out, float *a, float s);
#define vec3_scale(s, out, a) vec3_scale(out, a, s) /* port: argument order of the definition */
#endif
float *sceVfpuVector3Normalize(float *out, float *a);
float *sceVfpuMatrix3Unit(float *m);
float *sceVfpuMatrix3Rot(float *out, float *m, float *v);
float *sceVfpuMatrix3Transform(float *out, float *m, float *v);
Vec4 *sceVfpuVector4Scale(Vec4 *out, Vec4 *a, float s);
float sceFpuSqrt(float x);
#define RAND15(s) ((int)((s) >> 16 & 0x7FFF))

/* Point on the ring: the angle steps by 2pi/n with the emitter's index in the pool. */
int lEfs_Ptcl_EmitOpt_Pos_Cylinder_Equal_Clbk(float *out, EhfEmitter *e, EhfRing *d)
{
    float ang;
    float r;
    float v[3];
    float h;
    float c;

    ang = (float)e->next / gpCurEfsPtcl_Particle_Work->n * 6.283185307179586;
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

/* 0x1F: positions on a ring (center, axis, r0, r1, height). */
int Efs_Ptcl_EmitOpt_Pos_Cylinder_Equal_Var(EhfRing *d, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x1C;
    case 2:
        e->pos = (void *)lEfs_Ptcl_EmitOpt_Pos_Cylinder_Equal_Clbk;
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

/* Random direction, every particle pulled toward the next of the four axes, at a random radius. */
int lEfs_Ptcl_EmitOpt_Pos_Sphere_Clbk(float *out, EhfEmitter *e, EhfTetra *t)
{
    float v[3];
    float d[3];
    int i;

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    rand3_seeds[gEhMath_nRandIndex][1] *= 0x15A4E35;
    rand3_seeds[gEhMath_nRandIndex][1] += 1;
    rand3_seeds[gEhMath_nRandIndex][2] *= 0x343FD;
    rand3_seeds[gEhMath_nRandIndex][2] += 1;
    v[0] = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f;
    v[1] = RAND15(rand3_seeds[gEhMath_nRandIndex][1]) / 32767.0f;
    v[2] = RAND15(rand3_seeds[gEhMath_nRandIndex][2]) / 32767.0f;
    v[0] = 2.0f * v[0] - 1.0f;
    v[1] = 2.0f * v[1] - 1.0f;
    v[2] = 2.0f * v[2] - 1.0f;
    i = t->count % 8;
    switch (i) {
    case 0:
    case 1:
    case 2:
    case 3:
        vec3_scale(t->pull, d, t->dir[i].v);
        sceVfpuVector3Add(v, v, d);
        break;
    }
    sceVfpuVector3Normalize(v, v);
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    vec3_scale(t->r0 + (t->r1 - t->r0) * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f), v, v);
    sceVfpuVector3Add(out, t->center, v);
    out[3] = 0.0f;
    t->count++;
    return 0;
}

/* 0x20: tetrahedral spread (center, r0, r1, pull); the axes get a random rotation. */
int Efs_Ptcl_EmitOpt_Pos_Sphere_Var(void *arg, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;
    EhfTetra *t = arg;

    switch (phase) {
    case 1:
        return 0x4C;
    case 2: {
        float a[3];
        float m[9];
        int i;

        if (e != 0) {
            e->pos = (void *)lEfs_Ptcl_EmitOpt_Pos_Sphere_Clbk;
            e->pos_arg = arg;
        }
        rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
        rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
        rand3_seeds[gEhMath_nRandIndex][1] *= 0x15A4E35;
        rand3_seeds[gEhMath_nRandIndex][1] += 1;
        rand3_seeds[gEhMath_nRandIndex][2] *= 0x343FD;
        rand3_seeds[gEhMath_nRandIndex][2] += 1;
        a[0] = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f;
        a[1] = RAND15(rand3_seeds[gEhMath_nRandIndex][1]) / 32767.0f;
        a[2] = RAND15(rand3_seeds[gEhMath_nRandIndex][2]) / 32767.0f;
        a[0] = (a[0] - 0.5f) * 6.283185307179586;
        a[1] = (a[1] - 0.5f) * 6.283185307179586;
        a[2] = 0.0f;
        sceVfpuMatrix3Rot(m, sceVfpuMatrix3Unit(m), a);
        t->dir[0] = (Vec3){ 1.0f, 1.0f, -1.0f };
        t->dir[1] = (Vec3){ 1.0f, -1.0f, 1.0f };
        t->dir[2] = (Vec3){ -1.0f, 1.0f, 1.0f };
        t->dir[3] = (Vec3){ -1.0f, -1.0f, -1.0f };
        for (i = 0; i < 4; i++) {
            sceVfpuMatrix3Transform(t->dir[i].v, m, t->dir[i].v);
        }
        t->count = 0;
        return 0x4C;
    }
    case 5: {
        void *out[4] = { t, &t->r0, &t->r1, &t->pull };
        char fmt[5] = "Ifff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}

/* Random point in the spherical shell (uniform direction). */
int lEfs_Ptcl_EmitOpt_Pos_Sphere2_Clbk(float *out, EhfEmitter *e, EhfShell *s)
{
    float r;
    float ang;
    float v[3];
    float c;

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    r = s->r0 + (s->r1 - s->r0) * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f);
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    ang = (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f - 0.5f) * 6.283185307179586;
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    v[1] = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f * 2.0f - 1.0f;
    c = sceFpuSqrt(1.0f - v[1] * v[1]);
    v[0] = c * sinf(ang);
    v[2] = c * cosf(ang);
    vec3_scale(r, v, v);
    sceVfpuVector3Add(out, s->center, v);
    out[3] = 0.0f;
    return 0;
}

/* 0x21: positions in a spherical shell (center, r0, r1). */
int Efs_Ptcl_EmitOpt_Pos_Sphere2_Var(EhfShell *s, EhfNode *node, EhfCmd *cmd, int phase)
{
    EhfEmitter *e = lgpPtclEmitWork;

    switch (phase) {
    case 1:
        return 0x14;
    case 2:
        e->pos = (void *)lEfs_Ptcl_EmitOpt_Pos_Sphere2_Clbk;
        e->pos_arg = s;
        return 0x14;
    case 5: {
        void *out[3] = { s, &s->r0, &s->r1 };
        char fmt[4] = "Iff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        return 0;
    }
    }
    return 0;
}

/* lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk fica neste arquivo (e não com o seu comando em particle3.c) porque só bate quando uma função
   anterior da mesma unidade de tradução já usou aritmética de double (ring e shell, `* 6.283185307179586`):
   na primeira função da unidade que chama __muldf3/__adddf3 o mwcc dá a0/a1 aos temporários do primeiro
   bloco; nas seguintes, t0/t1 (ver docs/matching.md, rodada 31). */
/* Random point in the cone, between radii r0 and r1. */
int lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk(float *out, EhfEmitter *e, EhfCone *c)
{
    Mat4 m;
    float ang;
    Vec4 v;
    float s;

    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    ang = RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f * 6.283185307179586;
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    v.y = c->cosang + (1.0f - c->cosang) * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f);
    s = sceFpuSqrt(1.0f - v.y * v.y);
    v.x = s * sinf(ang);
    v.z = s * cosf(ang);
    v.w = 0.0f;
    sceVfpuQuaternionToMatrix(&m, &c->q);
    sceVfpuMatrix4Transform(&v, &m, &v);
    rand3_seeds[gEhMath_nRandIndex][0] *= 0x41C64E6D;
    rand3_seeds[gEhMath_nRandIndex][0] += 0x3039;
    sceVfpuVector4Scale(&v, &v, c->r0 + (c->r1 - c->r0) * (RAND15(rand3_seeds[gEhMath_nRandIndex][0]) / 32767.0f));
    sceVfpuVector3Add(out, c->center, &v.x);
    out[3] = 0.0f;
    return 0;
}

struct EhfEmitter;
typedef void (*EhfPosFn)(Vec4 *out, struct EhfEmitter *e, void *arg);
typedef void (*EhfEmitPosFn)(EhfParticle *p, struct EhfEmitter *e, void *arg); /* type of EhfEmitter.pos */
typedef struct EhfLocal {              /* previous position callback, result moved to model space */
    EhfPosFn pos;
    void *arg;
} EhfLocal;
typedef struct EhfRadial {             /* velocity away from `center` with a random speed */
    Vec4 center;
    float v0;                          /* +0x10 */
    float v1;                          /* +0x14 */
} EhfRadial;
int rand_next(void);
float sceVfpuVector4InnerProductXYZ(Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Add(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Sub(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Normalize(Vec4 *out, Vec4 *a);
float sqrtf(float x);
float sceVfpuScalarSqrt(float x);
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
        e->pos = (EhfEmitPosFn)lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk;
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
        l->pos = (EhfPosFn)e->pos;
        l->arg = e->pos_arg;
        e->pos = (EhfEmitPosFn)lEfs_Ptcl_EmitOpt_PosEx_ToWorld_Clbk;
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
