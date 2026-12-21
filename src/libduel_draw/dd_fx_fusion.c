// @range 0x088357B0-0x08837098
// @data 0x08876B30-0x08876B54
// @pool-eu 0x0886EAC4 0x0886EA54 0x0886EA2C 0x0886EA00 0x0886EA04 0x0886EA08 0x0886EA0C 0x0886EA10 0x0886EA3C 0x0886EA30 0x0886EAC0 0x0886EA14
/* Fusion: the material cards circle around the centre of the screen and spin into a whirlpool
   (a 33x33 polar mesh textured with what was drawn into VRAM) that closes, flashes and opens on
   the resulting card, with sparks drawn inwards; five stages of 8, 60, 60, 16 and 8 frames. */
#define DD_FX
#include "dd_d3.h"

typedef struct DdFusionPart {          /* 0x10 */
    int uv;
    float dir[3];
} DdFusionPart;

typedef struct DdFusionSpark {         /* 0x48 */
    unsigned int flags;
    int age;
    DdFusionPart p[4];
} DdFusionSpark;

typedef struct DdFxFusion {            /* 0xB5E8 + 4 * cards */
    int frame;                         /* +0x0000 */
    int tick;                          /* +0x0004 */
    int stage;                         /* +0x0008 0..4 */
    int card;                          /* +0x000C result */
    unsigned int se;                   /* +0x0010 */
    DdTexVert mesh[2][33][33];         /* +0x0014 double buffered */
    unsigned char idx[66];             /* +0xAA3C strip of two rings */
    unsigned char pad[2];
    DdFxVert flash[6];                 /* +0xAA80 behind the whirlpool */
    DdFxVert flash2[6];                /* +0xAB10 stage 2 */
    int next;                          /* +0xABA0 */
    DdTexVert spark_uv[8][2];          /* +0xABA4 */
    DdFusionSpark spark[32];           /* +0xACE4 */
    int n_cards;                       /* +0xB5E4 */
    int cards[1];                      /* +0xB5E8 */
} DdFxFusion;

void *memcpy(void *, const void *, size_t);
float *sceVfpuMatrix3RotZ(float *out, float *m, float a);
float *sceVfpuMatrix4Transform(FxVec4 *out, float *m, FxVec4 *v);
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *YgSys_CardDetail_DrawSimpleFace(void *list, int x, int y, unsigned int id);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhPckt_GuStencilFunc(unsigned int *list, int fail, int zfail, int zpass);
unsigned int *EhPckt_GuStencilOp(unsigned int *list, int func, int ref, int mask);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
void dd_cam_default(int layer, int ox, int oy);
void dd_cam_end(int layer);
void dd_mtx_mvp_cur(float *out);
void *dd_vram_addr(int offset);
float dd_ease_cos_inv(int t, int n, int k);

int dd_fx_fusion_update(int state, DdFxFusion *fx);

int dd_fx_fusion_start(int n, int *cards, int result, DdTaskTermFn term, void *arg)
{
    int id = dd_task_create((DdTaskUpdateFn)dd_fx_fusion_update, term, arg, n * 4 + 0xB5E8);
    DdFxFusion *fx;
    int i;

    if (id != -1) {
        fx = dd_task_mem(id);
        fx->n_cards = n;
        for (i = 0; i < n; i++)
            fx->cards[i] = cards[i];
        fx->card = result;
    }
    return id;
}

inline static void dd_fv(DdFxVert *v, float u, float tv, unsigned int c, float x, float y)
{
    v->u = u;
    v->v = tv;
    v->color = c;
    v->x = x;
    v->y = y;
    v->z = 0.0f;
}

#define DD_RAND3(r) ((r) = &rand3_seeds[gEhMath_nRandIndex], (r)->lcg *= 0x41C64E6D, (r)->lcg += 0x3039, \
                     (int)((r)->lcg >> 16 & 0x7FFF))

inline static void dd_tv(DdTexVert *v, float u, float tv, float x, float y)
{
    v->u = u;
    v->v = tv;
    v->x = x;
    v->y = y;
    v->z = 0.0f;
}

int dd_fx_fusion_update(int state, DdFxFusion *fx)
{
    DdRandSeed *r;
    int buf = fx->tick % 2;
    int step = dd_anim_step();
    float mvp[16] __attribute__((aligned(16)));
    float m3[9], p[3];
    unsigned int *list;
    unsigned int a;
    float in;
    float out;
    float k;
    float rad;
    float ang;
    float sc;
    int i;
    int j;
    int n;
    int n0;
    int n1;
    int n2;
    int n3;
    int n4;
    int n5;
    int n6;

    dd_cam_default(6, 0x13A, 0x84);
    in = fx->stage == 0 ? dd_ease_lin(fx->frame, 8) : 1.0f;
    out = fx->stage == 4 ? dd_ease_lin_inv(fx->frame, 8) : 1.0f;
    dd_cue_se(0x6246, fx->frame, 0, &fx->se, 1);

    /* glow behind */
    if (state == 1) {
        float w = 500.0f;

        dd_fv(&fx->flash[0], 0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
        dd_fv(&fx->flash[1], 1.0f, 0.0f, 0xFFFFFF, -w, w);
        dd_fv(&fx->flash[2], 0.0f, 0.0f, 0xFFFFFF, w, w);
        dd_fv(&fx->flash[3], 0.0f, 1.0f, 0xFFFFFF, w, -w);
        dd_fv(&fx->flash[4], 1.0f, 1.0f, 0xFFFFFF, -w, -w);
        dd_fv(&fx->flash[5], 1.0f, 0.0f, 0xFFFFFF, -w, w);
    }
    if (fx->stage < 3) {
        list = EhPckt_Open(6, 0);
        list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
        list = dd_depth_enable(list, 0, 1);
        list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
        list = dd_tex_pack(list, 18);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_RotateZ((float)fx->tick * -0.043633234f * (float)step);
        a = (unsigned int)(in * 255.0f);
        if (fx->stage == 2)
            a = (unsigned int)((float)a * dd_ease_lin_inv(fx->frame, 60));
        list = EhPckt_GuAmbient(list, (a << 24) | 0xFFFFFF);
        list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, fx->flash);
        EhGum_PopMatrix();
        EhPckt_Close(list);
    }

    /* the polar mesh: texture coordinates from the screen projection of each vertex */
    if (state == 1) {
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        dd_mtx_mvp_cur(mvp);
        for (i = 0; i < 33; i++) {
            rad = (float)i * 345.0f / 32.0f;
            for (j = 0; j < 33; j++) {
                ang = (float)j * 6.2831855f / 32.0f;
                {
                    FxVec4 v = { 0.0f, 0.0f, 0.0f, 1.0f };
                    float sy;

                    v.x = rad * sinf(ang);
                    v.y = rad * cosf(ang);
                    sceVfpuMatrix4Transform(&v, mvp, &v);
                    sy = v.y * -136.0f / v.w + 2048.0f - 136.0f + 132.0f - 1912.0f;
                    fx->mesh[0][i][j].u = (v.x * 240.0f / v.w + 2048.0f - 240.0f + 314.0f - 1808.0f) / 512.0f;
                    fx->mesh[0][i][j].v = sy / 512.0f;
                    fx->mesh[0][i][j].x = 0.0f;
                    fx->mesh[0][i][j].y = 0.0f;
                    fx->mesh[0][i][j].z = 0.0f;
                }
            }
        }
        memcpy(fx->mesh[1], fx->mesh[0], sizeof(fx->mesh[0]));
        EhGum_PopMatrix();
        for (j = 0; j < 33; j++) {
            fx->idx[j * 2] = j;
            fx->idx[j * 2 + 1] = j + 33;
        }
    }

    /* render the cards (or the result) into VRAM at 0x174000 */
    list = EhPckt_Open(6, 0);
    list = EhGe_StartRenderBuffer(list, 0x174000, 0xFFFFFFFF, 512, 512, 3);
    list = EhPckt_GuClearColor(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClear(list, 0x13);
    list = dd_depth_enable(list, 0, 1);
    list = EhPckt_GuEnable(list, 3);
    list = EhPckt_GuStencilFunc(list, 1, 0xFF, 0xFF);
    list = EhPckt_GuStencilOp(list, 2, 2, 2);
    list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
    list = EhPckt_GuAmbient(list, 0xFFFFFFFF);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuSpriteMode(list, 64, 64, 64, 90);
    ang = fx->n_cards < 3 ? 1.5707964f : 3.1415927f;
    switch (fx->stage) {
    default:
        rad = 0.0f;
        break;
    case 0:
        if (fx->n_cards == 1)
            rad = 0.0f;
        else
            rad = 75.0f;
        break;
    case 1:
        rad = fx->n_cards == 1 ? 0.0f : dd_ease_cos(fx->frame, 60, 1) * 75.0f;
        break;
    }
    if (fx->stage < 2) {
        for (i = 0; i < fx->n_cards; i++) {
            float an = ang + -6.2831855f * (float)i / (float)fx->n_cards;
            int x = 314.0f + rad * sinf(an) - 32.0f;
            int y = 132.0f + rad * cosf(an) - 45.419353f;

            list = dd_tex_card(list, fx->cards[i], 1);
            list = EhPckt_GuDrawSprite(list, x, y, 0, 0, 0, 0, 0);
        }
    } else {
        list = YgSys_CardDetail_DrawSimpleFace(list, 0x104, 0x37, fx->card);
    }
    list = EhPckt_GuDisable(list, 3);
    list = EhGe_FinishRenderBuffer(list);

    /* the whirlpool */
    {
        void *vram = dd_vram_addr(0x174000);

        list = EhPckt_GuTexFlush(list);
        list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
        list = EhPckt_GuTexImage(list, 0, 512, 512, 512, vram);
    }
    list = dd_depth_enable(list, 0, 1);
    list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0);
    list = dd_tex_enable(list, 1, 1, 1, 4, 1, 1, 1);
    switch (fx->stage) {
    case 1:
        k = dd_ease_cos_inv(fx->frame, 60, 1);
        break;
    case 2:
        k = dd_ease_sin_inv(fx->frame, 60, 1);
        break;
    default:
        k = 0.0f;
        break;
    }
    a = (unsigned int)(k * 255.0f);
    list = EhPckt_GuColor(list, a | (a << 16 | 0xFF000000 | a << 8));
    for (n0 = 0; n0 < 33; n0++) {
        rad = (float)n0 * 345.0f / 32.0f;
        switch (fx->stage) {
        case 1:
            k = (0.13962634f + 0.17453294f * (float)(32 - n0) / 32.0f) * (float)fx->frame
                    * dd_ease_cos_inv(fx->frame, 60, 1);
            break;
        case 2:
            k = 60.0f * (0.17453294f * (float)(32 - n0) / 32.0f);
            k += (18.849556f - k) * dd_ease_sin(fx->frame, 60, 1);
            break;
        default:
            k = 0.0f;
            break;
        }
        for (n1 = 0; n1 < 33; n1++) {
#if VERSION >= VERSION_EU
            DdTexVert *m;

            ang = (float)n1 * 6.2831855f / 32.0f + k;
            m = &fx->mesh[buf][n0][n1];
#else
            DdTexVert *m = &fx->mesh[buf][n0][n1];

            ang = (float)n1 * 6.2831855f / 32.0f + k;
#endif
            m->x = rad * sinf(ang);
            m->y = rad * cosf(ang);
        }
    }
    list = EhPckt_GuAmbient(list, ((unsigned int)(in * 255.0f * out) << 24) | 0xFFFFFF);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    switch (fx->stage) {
    case 1:
        sc = 0.3f + 0.7f * dd_ease_cos(fx->frame, 60, 3);
        break;
    case 2:
        sc = dd_ease_sin(fx->frame, 60, 3);
        break;
    default:
        sc = 1.0f;
        break;
    }
    dd_scale3(sc, sc, 0.0f);
    for (n2 = 0; n2 < 32; n2++)
        list = EhGumPckt_DrawArray(list, 4, 0x983, 66, fx->idx, fx->mesh[buf][n2]);
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* the flash of stage 2 */
    if (state == 1) {
        float w = 400.0f;

        dd_fv(&fx->flash2[0], 0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
        dd_fv(&fx->flash2[1], 1.0f, 0.0f, 0xFFFFFF, -w, -w);
        dd_fv(&fx->flash2[2], 0.0f, 0.0f, 0xFFFFFF, w, -w);
        dd_fv(&fx->flash2[3], 0.0f, 1.0f, 0xFFFFFF, w, w);
        dd_fv(&fx->flash2[4], 1.0f, 1.0f, 0xFFFFFF, -w, w);
        dd_fv(&fx->flash2[5], 1.0f, 0.0f, 0xFFFFFF, -w, -w);
    }
    if (fx->stage == 2) {
        list = EhPckt_Open(6, 0);
        list = dd_tex_enable(list, 1, 1, 1, 0, 1, 1, 1);
        list = dd_depth_enable(list, 0, 1);
        list = dd_blend_enable(list, 1, 0, 6, 10, 0, 0xFFFFFFFF);
        list = dd_tex_pack(list, 3);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        list = EhPckt_GuAmbient(list, ((unsigned int)(dd_ease_cos(fx->frame, 32, 1) * 255.0f) << 24) | 0xFFFFFF);
        list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, fx->flash2);
        EhGum_PopMatrix();
        EhPckt_Close(list);
    }

    /* sparks drawn in */
    if (state == 1) {
        float h = 30.0f;
        float du = 0.25f, dv = 0.5f;

        for (n3 = 0; n3 < 8; n3++) {
            float u = (float)(n3 % 4) * du;
            float tv = (float)(n3 / 4) * dv;

            dd_tv(&fx->spark_uv[n3][0], u, tv, -h, h);
            dd_tv(&fx->spark_uv[n3][1], u + du, tv + dv, h, -h);
        }
    }
    if (fx->stage == 0 || (fx->stage == 1 && fx->frame < 44)) {
        for (n = 0; n < step; n++) {
            DdFusionSpark *s = &fx->spark[fx->next];

            s->flags |= 1;
            s->age = 0;
            for (n6 = 0; n6 < 4; n6++) {
                DdFusionPart *q = &s->p[n6];
                float an = 6.2831855f * (DD_RAND3(r) / 32767.0f);

                q->uv = DD_RAND3(r) % 8;
                sceVfpuVector3Set(q->dir, 400.0f * sinf(an), 400.0f * cosf(an), 0.0f);
            }
            if (fx->next < 31)
                fx->next++;
            else
                fx->next = 0;
        }
    }
    if (fx->stage < 2) {
        list = EhPckt_Open(6, 0);
        list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
        list = dd_depth_enable(list, 0, 1);
        list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
        list = dd_tex_pack(list, 13);
        list = EhPckt_GuColor(list, 0xFFFFFFFF);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        in = fx->stage == 0 ? in : in * dd_ease_lin_inv(fx->frame - 44, 16);
        for (n4 = 0; n4 < 32; n4++) {
            DdFusionSpark *s = &fx->spark[n4];

            if (!(s->flags & 1) != 1) {
                float e = dd_ease_sin_inv(s->age, 32, 2);

                a = (unsigned int)(in * (dd_ease_sin(s->age, 8, 1) * 255.0f));
                k = (float)s->age * -0.08726647f;
                sceVfpuMatrix3Unit(m3);
                sceVfpuMatrix3RotZ(m3, m3, k);
                list = EhPckt_GuAmbient(list, (a << 24) | 0xFFFFFF);
                for (n5 = 0; n5 < 4; n5++) {
                    DdFusionPart *q = &s->p[n5];

                    EhGum_PushMatrix();
                    vec3_scale(p, q->dir, e);
                    sceVfpuMatrix3Transform(p, m3, p);
                    EhGum_Translate(p);
                    list = EhGumPckt_DrawArray(list, 6, 0x183, 2, 0, fx->spark_uv[q->uv]);
                    EhGum_PopMatrix();
                }
                s->age += step;
                if (s->age >= 32)
                    s->flags &= ~1;
            }
        }
        EhGum_PopMatrix();
        EhPckt_Close(list);
    }
    dd_cam_end(6);
    fx->tick++;
    {
        int len[5] = { 8, 60, 60, 16, 8 };
        int last = len[fx->stage] - 1;

        if (fx->frame < last) {
            fx->frame = dd_step_clamp(fx->frame, step, last);
        } else if (fx->stage < 4) {
            fx->stage++;
            fx->frame = 0;
        } else {
            return 4;
        }
    }
    return 2;
}
