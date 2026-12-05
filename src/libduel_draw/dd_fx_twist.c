// @range 0x0882F728-0x08830468
// @pool-eu 0x0886EAC0 0x0886EAC4 0x0886EA40
/* Effect: a card mesh (17x25 grid) twisted into a vortex that turns faster towards the middle,
   with a flash under it and sparks drawn in towards the centre; 32 frames. */
#define DD_FX
#include "dd_d3.h"

typedef struct DdTwistSpark {          /* 0x24 */
    int age;
    unsigned int flags;
    int uv;
    float from[3];
    float to[3];
} DdTwistSpark;

typedef struct DdFxTwist {             /* 0x7050 */
    int frame;                         /* +0x0000 */
    int tick;                          /* +0x0004 picks one of the two vertex copies */
    int card;                          /* +0x0008 */
    float pos[3];                      /* +0x000C */
    float rot[3];                      /* +0x0018 */
    float scale[3];                    /* +0x0024 */
    float t;                           /* +0x0030 texture zoom */
    unsigned int se;                   /* +0x0034 */
    DdTexVert grid[25][17];            /* +0x0038 */
    DdTexVert copy[2][25][17];         /* +0x216C copy handed to the GE (double buffered) */
    unsigned char idx[34];             /* +0x63D4 strip of two rows */
    float ang[25][17];                 /* +0x63F8 turn per frame of each vertex */
    DdFxVert flash[6];                 /* +0x6A9C */
    int next;                          /* +0x6B2C */
    DdTexVert spark_uv[4][2];          /* +0x6B30 */
    DdTwistSpark spark[32];            /* +0x6BD0 */
} DdFxTwist;

float *sceVfpuMatrix3RotY(float *out, float *m, float a);
void *memcpy(void *, const void *, size_t);

int dd_fx_twist_update(int state, DdFxTwist *fx);

int dd_fx_twist_start(float s, int card, float *pos, float *rot, DdTaskTermFn term, void *arg)
{
    int id = dd_task_create((DdTaskUpdateFn)dd_fx_twist_update, term, arg, sizeof(DdFxTwist));
    DdFxTwist *fx;

    if (id != -1) {
        fx = dd_task_mem(id);
        fx->card = card;
        sceVfpuVector3Copy(fx->pos, pos);
        sceVfpuVector3Copy(fx->rot, rot);
        sceVfpuVector3Set(fx->scale, s, s, s);
        fx->t = 0.0f;
    }
    return id;
}

int dd_fx_twist_start_t(int card, float *pos, float s, float t, float *rot, DdTaskTermFn term, void *arg)
{
    int id = dd_fx_twist_start(s, card, pos, rot, term, arg);

    if (id != -1)
        ((DdFxTwist *)dd_task_mem(id))->t = t;
    return id;
}

#define DD_RAND3(r) ((r) = &rand3_seeds[gEhMath_nRandIndex], (r)->lcg *= 0x41C64E6D, (r)->lcg += 0x3039, \
                     (int)((r)->lcg >> 16 & 0x7FFF))

inline static void dd_fvz(DdFxVert *v, float u, float tv, unsigned int c, float x, float z)
{
    v->u = u;
    v->v = tv;
    v->color = c;
    v->x = x;
    v->y = 0.0f;
    v->z = z;
}

inline static void dd_tv(DdTexVert *v, float u, float tv, float x, float y)
{
    v->u = u;
    v->v = tv;
    v->x = x;
    v->y = y;
    v->z = 0.0f;
}

int dd_fx_twist_update(int state, DdFxTwist *fx)
{
    DdRandSeed *r;
    int buf = fx->tick % 2;
    int step = dd_anim_step();
    float bb[18] __attribute__((aligned(16)));
    unsigned int *list;
    float fade, s, e, d2;
    int i8, i6, j5, i5, i3, j3;
    int i, j;

    dd_mtx_billboard_view(bb);
    fade = dd_ease_cos(fx->frame, 32, 3);
    dd_cue_se(0x6246, fx->frame, 0, &fx->se, 1);
    dd_cue_se(0x624A, fx->frame, 0, &fx->se, 2);
    if (state == 1) {
        float z0 = 44.0f, x0 = 31.0f;

        for (i = 0; i < 25; i++) {
            float z = -z0 + (float)i * 88.0f / 24.0f;
            float tv = (float)i * 0.984375f / 24.0f - 0.4921875f;

            for (j = 0; j < 17; j++) {
                fx->grid[i][j].u = (float)j * 0.984375f / 16.0f - 0.4921875f;
                fx->grid[i][j].v = tv;
                fx->grid[i][j].x = -x0 + (float)j * 62.0f / 16.0f;
                fx->grid[i][j].y = 0.0f;
                fx->grid[i][j].z = z;
            }
        }
        for (j = 0; j < 17; j++) {
            fx->idx[j * 2] = j;
            fx->idx[j * 2 + 1] = j + 17;
        }
        for (i3 = 0; i3 < 25; i3++) {
            for (j3 = 0; j3 < 17; j3++) {
                float p[3] = { fx->grid[i3][j3].x, 0.0f, fx->grid[i3][j3].z };

                d2 = p[0] * p[0] + p[2] * p[2];
                if (d2 > 2897.0f)
                    d2 = 2897.0f;
                fx->ang[i3][j3] = (float)step * (-0.13962634f + -0.13962634f * (2897.0f - d2) / 2897.0f);
            }
        }
    }

    /* the twisted card */
    list = EhPckt_Open(4, 0);
    list = dd_depth_enable(list, 1, 1);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Translate(fx->pos);
    EhGum_RotateZYX(fx->rot);
    EhGum_Scale(fx->scale);
    list = EhPckt_GuAmbient(list, ((unsigned int)(fade * 255.0f) << 24) | 0xFFFFFF);
    list = dd_tex_card(list, fx->card, 1);
    s = 1.0f + fx->t / 64.0f;
    list = dd_tex_enable_uv(list, 1, 1, 1, 0, 0, 1, 1, 0.5f, 0.5f, s, s);
    list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    memcpy(fx->copy[buf], fx->grid, sizeof(fx->grid));
    for (i5 = 0; i5 < 24; i5++)
        list = EhGumPckt_DrawArray(list, 4, 0x983, 34, fx->idx, fx->copy[buf][i5]);
    for (i5 = 0; i5 < 25; i5++) {
        for (j5 = 0; j5 < 17; j5++) {
            float m3b[9], v[3];

            sceVfpuVector3Set(v, fx->grid[i5][j5].x, 0.0f, fx->grid[i5][j5].z);
            sceVfpuMatrix3Unit(m3b);
            sceVfpuMatrix3RotY(m3b, m3b, fx->ang[i5][j5]);
            sceVfpuMatrix3Transform(v, m3b, v);
            fx->grid[i5][j5].x = v[0];
            fx->grid[i5][j5].z = v[2];
        }
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* the flash */
    if (state == 1) {
        float w = 80.0f;

        dd_fvz(&fx->flash[0], 0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
        dd_fvz(&fx->flash[1], 1.0f, 0.0f, 0xFFFFFF, -w, -w);
        dd_fvz(&fx->flash[2], 0.0f, 0.0f, 0xFFFFFF, w, -w);
        dd_fvz(&fx->flash[3], 0.0f, 1.0f, 0xFFFFFF, w, w);
        dd_fvz(&fx->flash[4], 1.0f, 1.0f, 0xFFFFFF, -w, w);
        dd_fvz(&fx->flash[5], 1.0f, 0.0f, 0xFFFFFF, -w, -w);
    }
    list = EhPckt_Open(4, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
    list = dd_depth_enable(list, 1, 1);
    list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
    list = dd_tex_pack(list, 18);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Translate(fx->pos);
    EhGum_RotateZYX(fx->rot);
    EhGum_Scale(fx->scale);
    EhGum_RotateY((float)fx->frame * -0.08726647f);
    list = EhPckt_GuAmbient(list, ((unsigned int)(fade * (255.0f * dd_ease_lin(fx->frame, 8))) << 24) | 0xFFFFFF);
    list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, fx->flash);
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* sparks drawn in */
    if (state == 1) {
        float h = 10.0f;
        float du = 0.25f, dv = 0.5f;

        for (i6 = 0; i6 < 4; i6++) {
            float u = du * (float)(i6 % 4);
            float tv = dv * (float)(i6 / 4);

            dd_tv(&fx->spark_uv[i6][0], u, tv, -h, h);
            dd_tv(&fx->spark_uv[i6][1], u + du, tv + dv, h, -h);
        }
    }
    if (fx->frame < 16) {
        int n;

        for (n = 0; n < step; n++) {
            int k;

            for (k = 0; k < 2; k++) {
                DdTwistSpark *sp = &fx->spark[fx->next];
                float an = 6.2831855f * ((float)DD_RAND3(r) / 32767.0f);
                float sa = sinf(an), ca = cosf(an);

                sp->age = 0;
                sp->uv = DD_RAND3(r) % 4;
                sp->flags |= 1;
                sceVfpuVector3Set(sp->from, sa * 130.0f, 10.0f, ca * 130.0f);
                sceVfpuVector3Set(sp->to, sa, 0.0f, ca);
                if (fx->next < 31)
                    fx->next++;
                else
                    fx->next = 0;
            }
        }
    }
    list = EhPckt_Open(4, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 0, 1, 1);
    list = dd_depth_enable(list, 1, 1);
    list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
    list = dd_tex_pack(list, 13);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Translate(fx->pos);
    EhGum_Scale(fx->scale);
    for (i8 = 0; i8 < 32; i8++) {
        DdTwistSpark *sp = &fx->spark[i8];

        if (!(sp->flags & 1) != 1) {
            float m3[9], a[3], b[3];
            unsigned int c;

            e = dd_ease_lin(sp->age, 16);
            c = fade * (255.0f * dd_ease_sin(sp->age, 16, 1));
            sceVfpuMatrix3Unit(m3);
            sceVfpuMatrix3RotY(m3, m3, (float)sp->age * -0.08726647f);
            sceVfpuMatrix3Rot(m3, m3, fx->rot);
            sceVfpuMatrix3Transform(a, m3, sp->from);
            sceVfpuMatrix3Transform(b, m3, sp->to);
            sceVfpuVector3Sub(b, b, a);
            vec3_scale(b, b, e);
            sceVfpuVector3Add(b, b, a);
            list = EhPckt_GuAmbient(list, (c << 24) | 0xFFFFFF);
            EhGum_PushMatrix();
            EhGum_Translate(b);
            EhGum_MultMatrix(bb);
            list = EhGumPckt_DrawArray(list, 6, 0x183, 2, 0, fx->spark_uv[sp->uv]);
            EhGum_PopMatrix();
            sp->age += step;
            if (sp->age >= 16)
                sp->flags &= ~1;
        }
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    fx->tick++;
    fx->frame += step;
    if (fx->frame < 32)
        return 2;
    return 4;
}
