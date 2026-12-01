// @range 0x08828334-0x08828590
/* original file: common\efscrsys\efs_ptcl_loc.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of particle3.c
   EHF particle placement and actions: uniform location, gravity, drag. */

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
