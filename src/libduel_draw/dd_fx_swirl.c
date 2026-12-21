// @range 0x0884F3D0-0x0884FD60
// @rodata-eu 0x0886F62C-0x0886F640
/* Screen transitions of the duel: a swirl that twists the captured screen (a 31x21 grid turned
   more towards the centre, sound 0x6248) or, for id 5788, a plain fade to/from black. */
#include "libduel_draw.h"

void *memcpy(void *, const void *, unsigned int);
void *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(void *list);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
void *EhGumPckt_DrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
float sceVfpuScalarRound(float x);
void *sceVfpuMatrix3Unit(float *out);
void *sceVfpuMatrix3RotZ(float *out, float *m, float angle);
FxVec3 *sceVfpuMatrix3Transform(FxVec3 *out, float *m, FxVec3 *v);
FxVec3 *sceVfpuVector3Set(FxVec3 *out, float x, float y, float z);

float dd_ease_lin(int t, int len);
float dd_ease_lin_inv(int t, int len);
float dd_ease_sin(int t, int len, int n);
float dd_ease_cos_inv(int t, int len, int n);
int dd_anim_step(void);
int dd_scene_flags(int a, int b);
int dd_cue_se(int se, int t, int at, unsigned int *flags, unsigned int bit);
int dd_task_create(void *update, void *a, void *b, int size);
void *dd_task_mem(int task);
void *dd_depth_enable(void *list, int on, int mask);
void *dd_blend_enable(void *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *dd_tex_enable(void *list, int on, int min, int mag, int func, int comp, int wrapu, int wrapv);
void *dd_tex_fb_copy(void *list);

typedef struct FxVtxS {                /* GU_TEXTURE_16BIT | GU_VERTEX_16BIT, 2D */
    short u, v;
    short x, y, z;
} FxVtxS;

typedef struct DdFxSwirl {             /* 0x56C4 */
    int t;                             /* +0x0000 */
    int frame;                         /* +0x0004 */
    int out;                           /* +0x0008 1: untwist */
    unsigned int se;                   /* +0x000C */
    FxVtxS grid[21][31];               /* +0x0010 */
    FxVtxS buf[2][21][31];             /* +0x197E drawn copy, one per frame parity */
    unsigned char idx[62];             /* +0x4C5A strip of two rows */
    float twist[21][31];               /* +0x4C98 turn of each vertex */
} DdFxSwirl;

typedef struct DdFxBlack {             /* 0x0C */
    int t;
    int frame;
    int out;                           /* +0x08 0: to black */
} DdFxBlack;

int dd_fx_swirl_start(int out, void *a, void *b);
int dd_fx_swirl_update(int phase, DdFxSwirl *w);
int dd_fx_black_start(int out, void *a, void *b);
int dd_fx_black_update(int phase, DdFxBlack *w);

void dd_fx_transition(int out, int id, void *a, void *b)
{
    switch (id) {
    case 5788:
        dd_fx_black_start(out, a, b);
        break;
    default:
        dd_fx_swirl_start(out, a, b);
        break;
    }
}

int dd_fx_swirl_start(int out, void *a, void *b)
{
    int task = dd_task_create(dd_fx_swirl_update, a, b, sizeof(DdFxSwirl));

    if (task != -1)
        ((DdFxSwirl *)dd_task_mem(task))->out = out;
    return task;
}

int dd_fx_swirl_update(int phase, DdFxSwirl *w)
{
    int buf = w->frame % 2;
    int step = dd_anim_step();
    void *list;
    float k;
    float s;
    float y;
    float x;
    float d;
    float a;
    float cx;
    float cy;
    int tv;
    unsigned int alpha;
    float m[9];
    FxVec3 p;
    int i;
    int j;
    int ii;
    int jj;
#if VERSION >= VERSION_EU
    float u;
#endif

    if (w->out == 0)
        k = dd_ease_sin(w->t, 16, 1);
    else
        k = dd_ease_cos_inv(w->t, 16, 1);
    if (dd_scene_flags(8, -1) == 0)
        dd_cue_se(0x6248, w->t, 0, &w->se, 1);
    cx = 240.0f;
    cy = 136.0f;
    if (phase == 1) {
        for (i = 0; i < 21; i++) {
            y = ((float)i / 20.0f * 2.0f + -1.0f) * 136.0f;
            tv = sceVfpuScalarRound((float)i / 20.0f * 270.0f) + 1.0f;
            for (j = 0; j < 31; j++) {
                x = ((float)j / 30.0f * 2.0f + -1.0f) * 240.0f;
#if VERSION >= VERSION_EU
                u = sceVfpuScalarRound((float)j / 30.0f * 478.0f) + 1.0f;
                w->grid[i][j].u = u;
#else
                w->grid[i][j].u = sceVfpuScalarRound((float)j / 30.0f * 478.0f) + 1.0f;
#endif
                w->grid[i][j].v = tv;
                d = x * x + y * y;
                w->grid[i][j].x = sceVfpuScalarRound(x + cx);
                w->grid[i][j].y = sceVfpuScalarRound(y + cy);
                w->grid[i][j].z = 0;
                if (d > 76096.0f)
                    d = 76096.0f;
                w->twist[i][j] = (76096.0f - d) * 0.27925268f / 76096.0f + 0.017453292f;
            }
        }
        for (i = 0; i < 31; i++) {
            w->idx[i * 2] = i;
            w->idx[i * 2 + 1] = i + 31;
        }
    }
    list = EhPckt_Open(2, 0);
    list = dd_depth_enable(list, 0, 0);
    list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0);
    list = dd_tex_fb_copy(list);
    if (w->out == 0)
        s = k;
    else
        s = 1.0f - k;
    s = s * 0.6f + 0.4f;
    for (ii = 0; ii < 21; ii++) {
#if VERSION >= VERSION_EU
        y = ((float)ii / 20.0f * 2.0f + -1.0f) * 136.0f * s;
#endif
        for (jj = 0; jj < 31; jj++) {
            x = ((float)jj / 30.0f * 2.0f + -1.0f) * 240.0f * s;
            if (w->out == 0)
                a = w->twist[ii][jj] * 24.0f + (6.2831855f - w->twist[ii][jj] * 24.0f) * k;
            else
                a = w->twist[ii][jj] * 24.0f * k;
#if VERSION >= VERSION_EU
            sceVfpuVector3Set(&p, x, y, 0.0f);
#else
            sceVfpuVector3Set(&p, x, ((float)ii / 20.0f * 2.0f + -1.0f) * 136.0f * s, 0.0f);
#endif
            sceVfpuMatrix3Unit(m);
            sceVfpuMatrix3RotZ(m, m, a);
            sceVfpuMatrix3Transform(&p, m, &p);
            w->grid[ii][jj].x = sceVfpuScalarRound(p.x + cx);
            w->grid[ii][jj].y = sceVfpuScalarRound(p.y + cy);
        }
    }
    memcpy(w->buf[buf], w->grid, sizeof(w->grid));
    list = dd_tex_enable(list, 0, 1, 1, 0, 0, 1, 1);
    list = EhPckt_GuColor(list, 0xFF000000);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    if (w->out == 0)
        alpha = dd_ease_lin(w->t, 8) * 255.0f;
    else
        alpha = (1.0f - dd_ease_lin(w->t - 8, 8)) * 255.0f;
    list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
    list = EhPckt_GuColor(list, alpha << 24 | 0xFFFFFF);
    for (i = 0; i < 20; i++)
        list = EhGumPckt_DrawArray(list, 4, 0x800902, 62, w->idx, w->buf[buf][i]);
    EhPckt_Close(list);
    w->frame++;
    w->t += step;
    if (w->t < 16)
        return 2;
    return 4;
}

int dd_fx_black_start(int out, void *a, void *b)
{
    int task = dd_task_create(dd_fx_black_update, a, b, sizeof(DdFxBlack));

    if (task != -1)
        ((DdFxBlack *)dd_task_mem(task))->out = out;
    return task;
}

int dd_fx_black_update(int phase, DdFxBlack *w)
{
    int step = dd_anim_step();
    float a;
    void *list;
    int t;

    if (w->out == 0)
        a = dd_ease_lin_inv(w->t, 60);
    else
        a = dd_ease_lin(w->t, 60);
    list = EhPckt_Open(1, 0);
    list = dd_depth_enable(list, 0, 1);
    list = dd_tex_enable(list, 0, 1, 1, 0, 0, 1, 1);
    list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0xFFFFFFFF);
    list = EhPckt_GuColor(list, (unsigned int)(a * 255.0f) << 24);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    EhPckt_Close(list);
    w->frame++;
    t = w->t;
    w->t = t + step;
    if (t + step < 60)
        return 2;
    return 4;
}
