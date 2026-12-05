// @range 0x0882C214-0x0882C7A0
// @pool-eu 0x0886EAA8 0x0886EAAC 0x0886EAB0 0x0886EAB4 0x0886EAB8 0x0886EABC 0x0886EAC0 0x0886EAC4
/* Effect: a card laid on the field fading in under 24 light rays turning around it (sprite fans
   of PT88_R.gim in four rings), 16 frames. */
#include "dd_d3.h"

typedef struct DdFxFlare {             /* 0xB8 */
    int frame;                         /* +0x00 */
    int card;                          /* +0x04 */
    float pos[3];                      /* +0x08 */
    float rot[3];                      /* +0x14 */
    unsigned int se;                   /* +0x20 sound cues played */
    float t;                           /* +0x24 texture zoom of the card */
    DdFxVert ray[6];                   /* +0x28 */
} DdFxFlare;

float *sceVfpuVector3Copy(float *out, float *v);
float *sceVfpuVector3Set(float *out, float x, float y, float z);
float sinf(float x);
float cosf(float x);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Translate(float *v);
void EhGum_RotateZYX(float *v);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
unsigned int *EhGumPckt_DrawArray(unsigned int *list, int prim, int vtype, int count, void *indices, void *verts);
unsigned int *dd_tex_pack(unsigned int *list, int i);
unsigned int *dd_tex_enable(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v);
unsigned int *dd_depth_enable(unsigned int *list, int on, int mask);
unsigned int *dd_blend_enable(unsigned int *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void dd_card_quad_draw1(int id, float *pos, float *rot, int alpha, float t);
void dd_translate3(float x, float y, float z);
float dd_ease_lin(int t, int n);
float dd_ease_cos(int t, int n, int k);
int dd_anim_step(void);
int dd_cue_se(int id, int now, int at, unsigned int *flags, unsigned int bit);

int dd_fx_rays_update(int state, DdFxFlare *fx);

int dd_fx_rays_start(float ry, int card, float *pos, DdTaskTermFn term, void *arg)
{
    int id = dd_task_create((DdTaskUpdateFn)dd_fx_rays_update, term, arg, sizeof(DdFxFlare));
    DdFxFlare *fx;

    if (id != -1) {
        fx = dd_task_mem(id);
        fx->card = card;
        sceVfpuVector3Copy(fx->pos, pos);
        sceVfpuVector3Set(fx->rot, 0.0f, ry, 0.0f);
        fx->t = 0.0f;
    }
    return id;
}

int dd_fx_rays_start_t(float ry, float t, int card, float *pos, DdTaskTermFn term, void *arg)
{
    int id = dd_fx_rays_start(ry, card, pos, term, arg);

    if (id != -1)
        ((DdFxFlare *)dd_task_mem(id))->t = t;
    return id;
}

int dd_fx_rays_update(int state, DdFxFlare *fx)
{
    int step = dd_anim_step();
    unsigned int *list;
    float v[3];
    float a, r;
    int i, k;
    float hw, len, back;

    dd_cue_se(0x6225, fx->frame, 0, &fx->se, 1);
    dd_card_quad_draw1(fx->card, fx->pos, fx->rot, (unsigned int)(dd_ease_lin(fx->frame, 16) * 255.0f), fx->t);
    if (state == 1) {
        hw = 50.0f;
        len = 150.0f;
        back = 30.0f;
        fx->ray[0].u = 0.5f;
        fx->ray[0].v = 0.5f;
        fx->ray[0].color = 0xC800AAFF;
        fx->ray[0].x = 0.0f;
        fx->ray[0].y = 0.0f;
        fx->ray[0].z = -back;
        fx->ray[1].u = 0.0f;
        fx->ray[1].v = 0.0f;
        fx->ray[1].color = 0xAAFF;
        fx->ray[1].x = -hw;
        fx->ray[1].y = 0.0f;
        fx->ray[1].z = -len;
        fx->ray[2].u = 1.0f;
        fx->ray[2].v = 0.0f;
        fx->ray[2].color = 0xAAFF;
        fx->ray[2].x = hw;
        fx->ray[2].y = 0.0f;
        fx->ray[2].z = -len;
        fx->ray[3].u = 1.0f;
        fx->ray[3].v = 1.0f;
        fx->ray[3].color = 0xAAFF;
        fx->ray[3].x = hw;
        fx->ray[3].y = 0.0f;
        fx->ray[3].z = 0.0f;
        fx->ray[4].u = 0.0f;
        fx->ray[4].v = 1.0f;
        fx->ray[4].color = 0xAAFF;
        fx->ray[4].x = -hw;
        fx->ray[4].y = 0.0f;
        fx->ray[4].z = 0.0f;
        fx->ray[5].u = 0.0f;
        fx->ray[5].v = 0.0f;
        fx->ray[5].color = 0xAAFF;
        fx->ray[5].x = -hw;
        fx->ray[5].y = 0.0f;
        fx->ray[5].z = -len;
    }
    list = EhPckt_Open(4, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 1, 0, 0);
    list = dd_depth_enable(list, 1, 1);
    list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
    list = dd_tex_pack(list, 3);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Translate(fx->pos);
    EhGum_RotateZYX(fx->rot);
    list = EhPckt_GuAmbient(list, ((unsigned int)((0.5f + 0.5f * dd_ease_lin(fx->frame, 4)) * 255.0f * dd_ease_cos(fx->frame, 16, 1)) << 24) | 0xFFFFFF);
    for (i = 0; i < 24; i++) {
        k = i % 4;
        a = (float)(i / 4) * 6.2831855f / 6.0f + -0.0872664675f + (float)k * 0.62831855f / 4.0f
            + ((float)(3 - k) * 0.0017453294f + 0.008726646f) * (float)fx->frame;
        r = (float)k * 0.6f / 3.0f + 0.2f;
        sceVfpuVector3Set(v, -31.0f * r * sinf(a), 0.0f, -44.0f * r * cosf(a));
        EhGum_PushMatrix();
        EhGum_Translate(v);
        EhGum_RotateY(a);
        dd_translate3(0.0f, 0.0f, 19.5f);
        EhGum_RotateX(0.34906587f);
        list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, fx->ray);
        EhGum_PopMatrix();
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    fx->frame += step;
    if (fx->frame < 16)
        return 2;
    return 4;
}
