// @range 0x0882644C-0x088265CC
/* original file: common\efscrsys\efs_ptcl.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of particle.c
   EHF particles: the pool command (0xE). */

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
