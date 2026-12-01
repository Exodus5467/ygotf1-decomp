// @range 0x0882AFF0-0x0882B650
// @data 0x088ED7A0-0x088ED7AC
/* original file: common\tgdraw\tgLight.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of camera.c */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
typedef struct Camera {                /* 0x089031F0 */
    Vec4 pos;
    Vec4 target;                       /* +0x10 */
    Vec4 up;                           /* +0x20 */
    Vec4 dir;                          /* +0x30 from the target to the eye */
    Mat4 view;                         /* +0x40 */
    float rot[12];                     /* +0x80 3x3 part of the view */
} Camera;
typedef struct Vec3 {
    float x, y, z;
} Vec3;
typedef struct Light {                 /* 0x3C */
    int type;                          /* 0 directional, 1 point, 2 spot */
    unsigned int ambient;              /* +0x04 */
    unsigned int diffuse;              /* +0x08 */
    unsigned int specular;             /* +0x0C */
    Vec3 pos;                          /* +0x10 */
    Vec3 dir;                          /* +0x1C */
    float spot_exp;                    /* +0x28 */
    float spot_cutoff;                 /* +0x2C */
    float att[3];                      /* +0x30 */
} Light;
typedef struct LightState {            /* 0x089032B0 */
    unsigned char lighting : 1;
    unsigned char on0 : 1;
    unsigned char on1 : 1;
    unsigned char on2 : 1;
    unsigned char on3 : 1;
    Light l[4];                        /* +0x04 */
    unsigned int ambient;              /* +0xF4 */
} LightState;
extern Camera *g_pCamera;             /* 0x089031E0 */
extern Camera g_Camera;             /* 0x089031F0 */
extern LightState g_LightG;         /* 0x089032B0 */
extern void *(*g_fnTexBindCB)(char *name); /* 0x089033B0 resolves TMS texture names (lEhFolder_TmsTexBindCB) */
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuLight(unsigned int *list, int n, int type, int comp, float *pos);
unsigned int *EhPckt_GuLightColor(unsigned int *list, int n, int comp, unsigned int color);
unsigned int *EhPckt_GuLightSpot(float exponent, float cutoff, unsigned int *list, int n, float *dir);
unsigned int *EhPckt_GuLightAtt(float a, float b, float c, unsigned int *list, int n);
unsigned int *EhPckt_GuLightMode(unsigned int *list, int mode);
unsigned int *EhPckt_GuAmbient(unsigned int *list, unsigned int color);
Vec4 *sceVfpuVector4SubXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
void sceVfpuCameraMatrix(Mat4 *out, Vec4 *pos, Vec4 *dir, Vec4 *up);
void sceVfpuMatrix4Inverse(float *out, Mat4 *m);
void EhGum_SaveViewDir(Vec4 *v);

/* Colors, position (and spot direction) and attenuation of light n. */
unsigned int *l_tgLight_Set_Uncache(unsigned int *list, int n, Light *l)
{
    list = EhPckt_GuLightColor(list, n, 1, l->ambient);
    list = EhPckt_GuLightColor(list, n, 2, l->diffuse);
    list = EhPckt_GuLightColor(list, n, 4, l->specular);
    switch (l->type) {
    case 0:
        list = EhPckt_GuLight(list, n, 0, 6, &l->pos.x);
        break;
    case 1:
        list = EhPckt_GuLight(list, n, 1, 6, &l->pos.x);
        break;
    case 2:
        list = EhPckt_GuLight(list, n, 2, 6, &l->pos.x);
        list = EhPckt_GuLightSpot(l->spot_exp, l->spot_cutoff, list, n, &l->dir.x);
        break;
    }
    list = EhPckt_GuLightAtt(l->att[0], l->att[1], l->att[2], list, n);
    return list;
}

unsigned int *tgLight_Set(unsigned int *list, int n, Light *l)
{
    g_LightG.l[n] = *l;
    return l_tgLight_Set_Uncache(list, n, l);
}

unsigned int *tgLight_EnableLighting(unsigned int *list)
{
    g_LightG.lighting = 1;
    return EhPckt_GuEnable(list, 10);
}

unsigned int *tgLight_DisableLighting(unsigned int *list)
{
    g_LightG.lighting = 0;
    return EhPckt_GuDisable(list, 10);
}

unsigned int *tgLight_Enable(unsigned int *list, int n)
{
    switch (n) {
    case 0:
        g_LightG.on0 = 1;
        list = EhPckt_GuEnable(list, 0xB);
        break;
    case 1:
        g_LightG.on1 = 1;
        list = EhPckt_GuEnable(list, 0xC);
        break;
    case 2:
        g_LightG.on2 = 1;
        list = EhPckt_GuEnable(list, 0xD);
        break;
    case 3:
        g_LightG.on3 = 1;
        list = EhPckt_GuEnable(list, 0xE);
        break;
    }
    return list;
}

unsigned int *tgLight_Disable(unsigned int *list, int n)
{
    switch (n) {
    case 0:
        g_LightG.on0 = 0;
        list = EhPckt_GuDisable(list, 0xB);
        break;
    case 1:
        g_LightG.on1 = 0;
        list = EhPckt_GuDisable(list, 0xC);
        break;
    case 2:
        g_LightG.on2 = 0;
        list = EhPckt_GuDisable(list, 0xD);
        break;
    case 3:
        g_LightG.on3 = 0;
        list = EhPckt_GuDisable(list, 0xE);
        break;
    }
    return list;
}

unsigned int *tgLight_Ambient(unsigned int *list, unsigned int color)
{
    g_LightG.ambient = color;
    return EhPckt_GuAmbient(list, color);
}

/* Emits the whole light state. */
unsigned int *tgLight_Restore(unsigned int *list)
{
    int i;

    if (g_LightG.lighting) {
        list = EhPckt_GuEnable(list, 10);
    } else {
        list = EhPckt_GuDisable(list, 10);
    }
    if (g_LightG.on0) {
        list = EhPckt_GuEnable(list, 0xB);
    } else {
        list = EhPckt_GuDisable(list, 0xB);
    }
    if (g_LightG.on1) {
        list = EhPckt_GuEnable(list, 0xC);
    } else {
        list = EhPckt_GuDisable(list, 0xC);
    }
    if (g_LightG.on2) {
        list = EhPckt_GuEnable(list, 0xD);
    } else {
        list = EhPckt_GuDisable(list, 0xD);
    }
    if (g_LightG.on3) {
        list = EhPckt_GuEnable(list, 0xE);
    } else {
        list = EhPckt_GuDisable(list, 0xE);
    }
    for (i = 0; i < 4; i++) {
        list = l_tgLight_Set_Uncache(list, i, &g_LightG.l[i]);
    }
    list = EhPckt_GuAmbient(list, g_LightG.ambient);
    return EhPckt_GuLightMode(list, 1);
}

/* Default lights: white directional lights along +z, all off; applied when a list is given. */
unsigned int *tgLight_Init(unsigned int *list)
{
    Light l;
    int i;

    memset(&g_LightG, 0, 0xF8);
    l.type = 0;
    l.ambient = 0xFF000000;
    l.diffuse = 0xFF000000;
    l.specular = 0xFF000000;
    l.pos = (Vec3){ 0.0f, 0.0f, 1.0f };
    l.att[0] = 1.0f;
    l.att[1] = 0.0f;
    l.att[2] = 0.0f;
    for (i = 0; i < 4; i++) {
        g_LightG.l[i] = l;
    }
    g_LightG.ambient = 0xFF000000;
    if (list == 0) {
        return list;
    }
    list = tgLight_Restore(list);
    return list;
}
