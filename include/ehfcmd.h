/* EHF command handlers: shared types (see src/BOOT/ehf_cmd.c). */
#ifndef EHFCMD_H
#define EHFCMD_H

typedef struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec4;

typedef struct Mat4 {
    float m[16];
} __attribute__((aligned(16))) Mat4;

typedef struct EhfNode {
    int frame;
    int unk4;
    float time;                        /* +0x08 */
} EhfNode;

typedef union EhfArg {
    int i;
    float f;
    void *p;
} EhfArg;

typedef struct EhfCmd {
    unsigned char pad0[3];
    unsigned char argc;                /* +0x03 */
    unsigned char pad4[0xC];
    union {
        int i[1];
        float f[1];
        void *p[1];
    } a;                               /* +0x10 */
} EhfCmd;

typedef struct EhfCone {               /* random direction within `cosang` of the axis rotated by q */
    Vec4 q;                            /* rotation from +y to the cone axis */
    float center[3];                   /* +0x10 */
    float cosang;                      /* +0x1C */
    float r0;                          /* +0x20 */
    float r1;                          /* +0x24 */
} EhfCone;

typedef struct DrawSphere {
    Vec4 pos;
    float radius;                      /* +0x10 */
    float fovy;                        /* +0x14 */
    float near;                        /* +0x18 */
    float far;                         /* +0x1C */
} DrawSphere;

typedef struct EhfMtxState {           /* instance state of command 0x10003 */
    Mat4 m;
    Mat4 *ref;                         /* +0x40 */
    int kind;                          /* +0x44 0 none, 1 multiply m, 2 multiply *ref, 3 load m */
    int id;                            /* +0x48 */
} EhfMtxState;


typedef struct EhfArgState {           /* what EfsNode_GetGeneralParam consumed */
    int n;                             /* outputs converted (also the return value) */
    int ntypes;                        /* source type letters */
    int nwords;                        /* value words after the type string pointer */
} EhfArgState;

int EfsNode_GetGeneralParam(EhfArgState *state, EhfCmd *cmd, int first, void **out, char *fmt);
unsigned int *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(unsigned int *list);
unsigned int *EfsNode_GetPckt(void);
void EfsNode_SetPckt(unsigned int *p);
float msl_sinf(float x);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Translate(Vec4 *v);
void EhGum_RotateXYZ(Vec4 *v);
void EhGum_MultMatrix(Mat4 *m);
void EhGum_LoadMatrix(Mat4 *m);
void EhGum_StoreMatrix(Mat4 *m);
void EhGum_MatrixMode(int mode);
void EhGum_GetPerspectiveParams(float *fovy, float *aspect, float *near, float *far);
void EhGum_GetViewDir(Vec4 *out);
int EhGum_CheckInView(DrawSphere *s);
void sceVfpuMatrix4Unit(Mat4 *m);
void sceVfpuMatrix4Rot(Mat4 *out, Mat4 *m, Vec4 *v);
void sceVfpuMatrix4Transfer(Mat4 *out, Mat4 *m, Vec4 *v);
void sceVfpuMatrix4Transform(Vec4 *out, Mat4 *m, Vec4 *v);
void sceVfpuMatrix4Transpose(Mat4 *out, Mat4 *m);
void sceVfpuQuaternionToMatrix(Mat4 *out, Vec4 *q);
void sceVfpuVector4NormalizeXYZ(Vec4 *out, Vec4 *v);
void sceVfpuVector4OuterProductXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
void tgModel_GetCoordinateL2W(void *model, Mat4 *out, int bone);

#define FRAME16(n) ((int)*(unsigned short *)&(n)->frame)

#endif
