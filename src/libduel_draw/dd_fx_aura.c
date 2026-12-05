// @range 0x0884AE24-0x0884BA1C
// @pool-eu 0x0886F4E0 0x0886F508 0x0886F504 0x0886F464 0x0886F468 0x0886F46C 0x0886F470 0x0886F474 0x0886F478 0x0886F47C 0x0886F480 0x0886F484 0x0886F490 0x0886F4F8 0x0886F500 0x0886F4D0
// @data 0x08876CF0-0x08876D00
/* Parts of the card effect "aura" (dd_fx_aura task): a pulsing yellow and blue halo around the
   character's bone 38 while it is the attacking monster, and a spell circle of 24 blades
   (lens_aP8A.gim) on bone 40/41 started by the animation events 8-10 of the character. */
#include "libduel_draw.h"
#include "region.h"

void *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(void *list);
void *EhPckt_GuAmbient(void *list, unsigned int color);
void *EhGumPckt_DrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadMatrix(FxMat4 *m);
void EhGum_Translate(FxVec3 *v);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
FxMat4 *sceVfpuMatrix4Transfer(FxMat4 *out, FxMat4 *m, FxVec4 *v);
FxVec4 *sceVfpuMatrix4Transform(FxVec4 *out, FxMat4 *m, FxVec4 *v);
FxVec3 *sceVfpuVector3Set(FxVec3 *out, float x, float y, float z);
float sinf(float x);
float cosf(float x);

float dd_ease_lin(int t, int len);
float dd_ease_cos(int t, int len, int n);
void dd_mtx_push_cam(void);
void dd_mtx_pop_all(void);
void dd_mtx_strip(FxMat4 *out, FxMat4 *m);
int dd_cue_se(int se, int t, int at, unsigned int *flags, unsigned int bit);
int dd_chr_part_hidden(int who, int ev);

typedef struct DdFxArgC {             /* DdFxArg with the character slot */
    int pad00;
    int run;
    int pad08[2];
    int id;
    int chr;                           /* +0x14 */
} DdFxArgC;
void *dd_depth_enable(void *list, int on, int mask);
void *dd_blend_enable(void *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *dd_tex_pack(void *list, int tex);
void *dd_tex_enable(void *list, int on, int min, int mag, int func, int comp, int wrapu, int wrapv);
void dd_chara_bone_mtx(void *out, int bone);
int dd_chara_get_08813FBC(void);

/* the halo starts lit except for the ids 247-289 */
static inline int aura_on(int id)
{
    if (id >= FXID(248) && id <= FXID(290))
        return 0;
    return 1;
}

int dd_fx_aura_halo(int phase, DdFxHalo *w, DdFxArg *arg)
{
    int j;
    void *list;
    float s;
    float r;
    float ang;
    int a;
    int i;
    int run;

    run = arg->run;
    if (phase == 1) {
        int on;

        on = aura_on(arg->id);
        if (!on)
            w->alpha = 0.0f;
        else
            w->alpha = 1.0f;
        switch (((int *)arg)[2]) {
        case 12:
        case 13:
        case 15:
        case 16:
        case 28:
            w->visible = 0;
            break;
        default:
            w->visible = 1;
            break;
        }
    }
    if (w->visible != 0) {
        dd_mtx_push_cam();
        dd_chara_bone_mtx(&w->mtx, 38);
        if (phase == 1) {
            switch (((int *)arg)[2]) {
            case 9:
                s = 0.8f;
                a = 255;
                break;
            default:
                s = 1.0f;
                a = 255;
                break;
            }
            r = 5.0f * s;
            w->yellow[0].color = a << 24 | 0xFFFF00;
            w->yellow[0].x = 0.0f;
            w->yellow[0].y = 0.0f;
            w->yellow[0].z = 0.0f;
            for (i = 0; i < 17; i++) {
                ang = 6.2831855f * (float)i / 16.0f;
                w->yellow[i + 1].color = 0xFFFF00;
                w->yellow[i + 1].x = r * sinf(ang);
                w->yellow[i + 1].y = -0.25f;
                w->yellow[i + 1].z = r * cosf(ang);
            }
            w->blue[0].color = (unsigned int)a << 24 | 0xFF;
            w->blue[0].x = 0.0f;
            w->blue[0].y = 0.0f;
            w->blue[0].z = 0.0f;
            for (j = 0; j < 17; j++) {
                ang = 6.2831855f * (float)j / 16.0f;
                w->blue[j + 1].color = 0xFF;
                w->blue[j + 1].x = r * sinf(ang);
                w->blue[j + 1].y = -0.25f;
                w->blue[j + 1].z = r * cosf(ang);
            }
        }
        list = EhPckt_Open(7, 0);
        list = dd_tex_enable(list, 0, 1, 1, 0, 1, 1, 1);
        list = dd_depth_enable(list, 1, 1);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadMatrix(&w->mtx);
        list = EhPckt_GuAmbient(list, (unsigned int)(w->alpha * (255.0f * (sinf((float)w->frame * 0.08726647f) * 0.2f + 0.8f))) << 24 | 0xFFFFFF);
        list = dd_blend_enable(list, 1, 2, 2, 10, 0, 0xFFFFFFFF);
        list = EhGumPckt_DrawArray(list, 5, 0x19C, 18, 0, w->yellow);
        list = dd_blend_enable(list, 1, 0, 6, 10, 0, 0xFFFFFFFF);
        list = EhGumPckt_DrawArray(list, 5, 0x19C, 18, 0, w->blue);
        EhGum_PopMatrix();
        EhPckt_Close(list);
        dd_mtx_pop_all();
        if (dd_chara_get_08813FBC() == 1)
            w->alpha = 1.0f;
        else
            w->alpha = 0.0f;
    }
    w->frame++;
    if (run == 1)
        w->t++;
    return 2;
}

int dd_fx_aura_circle(int phase, DdFxCircle *w, DdFxArg *arg)
{
    int run = arg->run;
    void *list;
    float in;
    float k;
    float ang;
    float d;
    float r;
    float z0;
    float z1;
    unsigned int c;
    FxMat4 rot;
    FxVec3 p;
    int go;
    DdFxArgC *ac = (DdFxArgC *)arg;
    int q;
    int i;

    if (phase == 1) {
        if (arg->id == 51)
            w->bone = 41;
        else if (arg->id >= 91 && arg->id < 102)
            w->bone = 40;
        else if (arg->id >= 118 && arg->id < 129)
            w->bone = 40;
        else
            w->bone = -1;
        switch (arg->id) {
        case 100:
        case 101:
        case 127:
        case 128:
            w->bone = -1;
            break;
        }
    }
    if (w->bone == -1)
        return 2;
    if (w->started == 0) {
        go = 0;
        if (w->bone == 41) {
            if (dd_chr_part_hidden(ac->chr, 8) == 1)
                go = 1;
        } else if (dd_chr_part_hidden(ac->chr, 9) == 1 || dd_chr_part_hidden(ac->chr, 10) == 1) {
            go = 1;
        }
        phase = 1;
        if (go == 1)
            w->started = 1;
        else
            return 2;
    }
    dd_cue_se(0x6227, w->t, 0, &w->se, 1);
    dd_mtx_push_cam();
    dd_chara_bone_mtx(&w->mtx, w->bone);
    {
        FxVec4 up = { 0.0f, 1.0f, 0.0f, 1.0f };

        dd_mtx_strip(&rot, &w->mtx);
        sceVfpuMatrix4Transform(&up, &rot, &up);
        sceVfpuMatrix4Transfer(&w->mtx, &w->mtx, &up);
    }
    in = dd_ease_lin(w->t, 4) * 0.5f + 0.5f;
    k = dd_ease_cos(w->t, 16, 1);
    if (phase == 1) {
        r = 15.0f;
        w->ring[0].u = 0.5f; w->ring[0].v = 0.5f; w->ring[0].color = 0xFF00AAFF;
        w->ring[0].x = 0.0f; w->ring[0].y = 0.09555846f; w->ring[0].z = 0.0f;
        w->ring[1].u = 0.0f; w->ring[1].v = 0.0f; w->ring[1].color = 0xAAFF;
        w->ring[1].x = -r; w->ring[1].y = 0.09555846f; w->ring[1].z = r;
        w->ring[2].u = 1.0f; w->ring[2].v = 0.0f; w->ring[2].color = 0xAAFF;
        w->ring[2].x = r; w->ring[2].y = 0.09555846f; w->ring[2].z = r;
        w->ring[3].u = 1.0f; w->ring[3].v = 1.0f; w->ring[3].color = 0xAAFF;
        w->ring[3].x = r; w->ring[3].y = 0.09555846f; w->ring[3].z = -r;
        w->ring[4].u = 0.0f; w->ring[4].v = 1.0f; w->ring[4].color = 0xAAFF;
        w->ring[4].x = -r; w->ring[4].y = 0.09555846f; w->ring[4].z = -r;
        w->ring[5] = w->ring[1];
    }
    list = EhPckt_Open(7, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 1, 1, 1);
    list = dd_depth_enable(list, 1, 1);
    list = dd_blend_enable(list, 1, 0, 6, 10, 0, 0xFFFFFFFF);
    list = dd_tex_pack(list, 3);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&w->mtx);
    c = (unsigned int)(in * 255.0f * k) << 24 | 0xFFFFFF;
    list = EhPckt_GuAmbient(list, c);
    EhGum_PushMatrix();
    EhGum_RotateY((float)w->t * 0.017453292f);
    list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, w->ring);
    EhGum_PopMatrix();
    EhGum_PopMatrix();
    EhPckt_Close(list);
    if (phase == 1) {
        r = 6.0f;
        z1 = 14.4000006f;
        z0 = 3.6000001f;
        w->blade[0].u = 0.5f; w->blade[0].v = 0.5f; w->blade[0].color = 0xC800AAFF;
        w->blade[0].x = 0.0f; w->blade[0].y = 0.0f; w->blade[0].z = 0.0f;
        w->blade[1].u = 0.0f; w->blade[1].v = 0.0f; w->blade[1].color = 0xAAFF;
        w->blade[1].x = -r; w->blade[1].y = 0.0f; w->blade[1].z = -z1;
        w->blade[2].u = 1.0f; w->blade[2].v = 0.0f; w->blade[2].color = 0xAAFF;
        w->blade[2].x = r; w->blade[2].y = 0.0f; w->blade[2].z = -z1;
        w->blade[3].u = 1.0f; w->blade[3].v = 1.0f; w->blade[3].color = 0xAAFF;
        w->blade[3].x = r; w->blade[3].y = 0.0f; w->blade[3].z = z0;
        w->blade[4].u = 0.0f; w->blade[4].v = 1.0f; w->blade[4].color = 0xAAFF;
        w->blade[4].x = -r; w->blade[4].y = 0.0f; w->blade[4].z = z0;
        w->blade[5].u = 0.0f; w->blade[5].v = 0.0f; w->blade[5].color = 0xAAFF;
        w->blade[5].x = -r; w->blade[5].y = 0.0f; w->blade[5].z = -z1;
    }
    list = EhPckt_Open(7, 0);
    list = dd_tex_enable(list, 1, 1, 1, 0, 1, 1, 1);
    list = dd_depth_enable(list, 1, 1);
    list = dd_blend_enable(list, 1, 0, 2, 10, 0, 0xFFFFFFFF);
    list = dd_tex_pack(list, 3);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&w->mtx);
    list = EhPckt_GuAmbient(list, c);
    for (i = 0; i < 24; i++) {
        q = i % 4;
        ang = (float)(i / 4) * 6.2831855f / 6.0f + -0.08726647f + (float)q * 0.62831855f / 4.0f +
              ((float)(3 - q) * 0.0017453294f + 0.008726646f) * (float)w->t;
        d = ((float)q * 0.7f / 3.0f + 0.3f) * -4.777923f;
        sceVfpuVector3Set(&p, d * sinf(ang), 0.09555846f, d * cosf(ang));
        EhGum_PushMatrix();
        EhGum_Translate(&p);
        EhGum_RotateY(ang);
        EhGum_RotateX(0.34906587f);
        list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, w->blade);
        EhGum_PopMatrix();
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    dd_mtx_pop_all();
    w->frame++;
    if (run == 1 && w->t < 16)
        w->t++;
    return 2;
}
