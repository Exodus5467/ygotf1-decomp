// @range 0x0882AF90-0x0882AFF0
/* original file: common\tgdraw\tgDraw.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of camera.c */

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

unsigned int *tgLight_Init(unsigned int *list);

void tgMesh_RegisterTextureBindCB(void *(*fn)(char *name));

unsigned int *tgDraw_Init(unsigned int *list)
{
    unsigned int *r;

    tgCamera_Init();
    r = tgLight_Init(list);
    tgMesh_RegisterTextureBindCB(0);
    return r;
}

void tgDraw_Term(void)
{
    tgCamera_Term();
    tgMesh_RegisterTextureBindCB(0);
}
