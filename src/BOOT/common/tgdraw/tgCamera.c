// @range 0x0882AD90-0x0882AF90
// @data 0x088ED770-0x088ED7A0
/* original file: common\tgdraw\tgCamera.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of camera.c */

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

void l_tgCamera_Setup(Camera *cam)
{
    cam->up.w = 0.0f;
    sceVfpuVector4NormalizeXYZ(&cam->up, &cam->up);
    cam->dir.w = 0.0f;
    sceVfpuVector4SubXYZ(&cam->dir, &cam->pos, &cam->target);
    sceVfpuVector4NormalizeXYZ(&cam->dir, &cam->dir);
    sceVfpuCameraMatrix(&cam->view, &cam->pos, &cam->dir, &cam->up);
    sceVfpuMatrix4Inverse(cam->rot, &cam->view);
    EhGum_SaveViewDir(&cam->dir);
}

void tgCamera_SetParams(Vec4 *pos, Vec4 *target, Vec4 *up);
void tgCamera_Init(void);

Vec4 camera_def_pos = { 0.0f, 0.0f, 1.0f, 1.0f };
Vec4 camera_def_target = { 0.0f, 0.0f, 0.0f, 1.0f };
Vec4 camera_def_up = { 0.0f, 1.0f, 0.0f, 0.0f };

void tgCamera_Init(void)
{
    Vec4 pos;
    Vec4 target;
    Vec4 up;

    g_pCamera = &g_Camera;
    up = camera_def_up;
    target = camera_def_target;
    pos = camera_def_pos;
    tgCamera_SetParams(&pos, &target, &up);
}

void tgCamera_Term(void)
{
    g_pCamera = 0;
}

Camera *tgCamera_GetCamera(void)
{
    return g_pCamera;
}

void tgCamera_SetParams(Vec4 *pos, Vec4 *target, Vec4 *up)
{
    if (pos != 0) {
        g_pCamera->pos = *pos;
    }
    if (target != 0) {
        g_pCamera->target = *target;
    }
    if (up != 0) {
        g_pCamera->up = *up;
    }
    l_tgCamera_Setup(g_pCamera);
}

void tgCamera_SetCurMatrix(void)
{
    EhGum_LoadMatrix(&g_pCamera->view);
}
