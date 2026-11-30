// @range 0x088370A4-0x08837B28
/* Drawing entry points: each primitive is available inside a display list (flushing the dirty
   matrices first) and as an immediate call that closes the current sub-list, draws and reopens
   it; plus the view-frustum test of a bounding sphere and the matrix dirty flags. */
#include "psp.h"
#include "libc.h"

typedef struct DrawSphere {
    float pos[4];
    float radius;                      /* +0x10 */
    float fovy;                        /* +0x14 */
    float near;                        /* +0x18 */
    float far;                         /* +0x1C */
} DrawSphere;

extern int mtx_dirty[4];               /* 0x089050C0 */
extern int cur_matrix;               /* 0x08905104 */

void *EhPckt_GetCurType(void);
void EhPckt_Close(void *p);
void *EhPckt_Open(void *layer, unsigned int *size);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void *_EhGum_CheckUpdate(void *list);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuDrawArrayN(void *list, int a, int b, int c, int d, int e, int f);
void *EhPckt_GuDrawBezier(void *list, int a, int b, int c, int d, int e);
void *EhPckt_GuDrawSpline(void *list, int a, int b, int c, int d, int e, int f, int g);
void EhGum_MatrixMode(int mode);
void EhGum_StoreMatrix(float *m);
void sceVfpuMatrix4Mul(float *out, float *a, float *b);
void sceVfpuMatrix4Transform(float *out, float *m, float *v);
float sceVfpuScalarTan(float x);

void EhGum_DrawArray(int prim, int vtype, int count, void *indices, void *verts)
{
    void *layer;
    void *base;
    int n;
    void *layer2;
    void *list;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhPckt_GuDrawArray(_EhGum_CheckUpdate(EhPckt_Open(layer, 0)), prim, vtype, count, indices, verts);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

void *EhGumPckt_DrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts)
{
    return EhPckt_GuDrawArray(_EhGum_CheckUpdate(list), prim, vtype, count, indices, verts);
}

void EhGum_DrawArrayN(int a, int b, int c, int d, int e, int f)
{
    void *layer;
    void *base;
    int n;
    void *layer2;
    void *list;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhPckt_GuDrawArrayN(_EhGum_CheckUpdate(EhPckt_Open(layer, 0)), a, b, c, d, e, f);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

void *EhGumPckt_DrawArrayN(void *list, int a, int b, int c, int d, int e, int f)
{
    return EhPckt_GuDrawArrayN(_EhGum_CheckUpdate(list), a, b, c, d, e, f);
}

void EhGum_DrawBezier(int a, int b, int c, int d, int e)
{
    void *layer;
    void *base;
    int n;
    void *layer2;
    void *list;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhPckt_GuDrawBezier(_EhGum_CheckUpdate(EhPckt_Open(layer, 0)), a, b, c, d, e);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

void *EhGumPckt_DrawBezier(void *list, int a, int b, int c, int d, int e)
{
    return EhPckt_GuDrawBezier(_EhGum_CheckUpdate(list), a, b, c, d, e);
}

void EhGum_DrawSpline(int a, int b, int c, int d, int e, int f, int g)
{
    void *layer;
    void *base;
    int n;
    void *layer2;
    void *list;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhPckt_GuDrawSpline(_EhGum_CheckUpdate(EhPckt_Open(layer, 0)), a, b, c, d, e, f, g);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

void *EhGumPckt_DrawSpline(void *list, int a, int b, int c, int d, int e, int f, int g)
{
    return EhPckt_GuDrawSpline(_EhGum_CheckUpdate(list), a, b, c, d, e, f, g);
}

/* Do asm, com os flags do original (bit 8 = passou em todos os planos; o resto é calculado e descartado).
   Para bater: c[5] relido por ponteiro volatile no 2º teste, e as fases 2 e 3 escritas com a expressão
   inteira (c[1] * (c[2] * v[1]), c[2] * v[0]) em vez de ky/kx (o CSE reaproveita os registradores). */
/* 1 when the sphere is inside the view frustum of the current projection and view matrices. */
int EhGum_CheckInView(DrawSphere *s)
{
    float c[10];
    float pv[18];
    float v[4];
    float view[16];
    float proj[16];
    char *p;
    float cot;
    float d;
    float z;
    float kx;
    int n;
    unsigned int flags;
    float q;
    float ky;
    float r2;

    flags = 0;
    p = (char *)c;
    n = sizeof(c);
    if (p)
        do {
            *p++ = 0;
        } while (--n);
    c[0] = 1.0f;
    c[1] = 1.0f;
    c[3] = 480.0f;
    c[4] = 272.0f;
    cot = sceVfpuScalarTan(s->fovy / 2.0f);
    c[2] = 0.5f * (c[4] / cot);
    c[5] = s->near;
    c[6] = s->far;
    c[7] = 4186116.0f + c[2] * c[2];
    c[8] = c[3] * c[3] / 4.0f + c[2] * c[2];
    c[9] = c[4] * c[4] / 4.0f + c[2] * c[2];
    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(proj);
    EhGum_MatrixMode(2);
    EhGum_StoreMatrix(view);
    sceVfpuMatrix4Mul(pv, proj, view);
    sceVfpuMatrix4Transform(v, pv, s->pos);
    v[2] *= -1.0f;
    do {
        if (c[5] > v[2] + s->radius) {
            flags = 1;
            break;
        }
        if (((volatile float *)c)[5] > v[2] - s->radius)
            flags |= 3;
        if (c[6] < v[2] - s->radius) {
            flags = 1;
            break;
        }
        if (c[6] < v[2] + s->radius)
            flags |= 1;
        r2 = s->radius * s->radius;
        z = 2046.0f * v[2];
        ky = c[1] * (c[2] * v[1]);
        d = z - ky;
        q = d * d / c[7];
        if (d < 0.0f) {
            if (q >= r2) {
                flags = 1;
                break;
            }
            flags |= 5;
        } else if (q <= r2) {
            flags |= 5;
        }
        d = z + ky;
        q = d * d / c[7];
        if (d < 0.0f) {
            if (q >= r2) {
                flags = 1;
                break;
            }
            flags |= 5;
        } else if (q <= r2) {
            flags |= 5;
        }
        kx = c[2] * v[0];
        d = z - kx;
        q = d * d / c[7];
        if (d < 0.0f) {
            if (q >= r2) {
                flags = 1;
                break;
            }
            flags |= 5;
        } else if (q <= r2) {
            flags |= 5;
        }
        d = z + kx;
        q = d * d / c[7];
        if (d < 0.0f) {
            if (q >= r2) {
                flags = 1;
                break;
            }
            flags |= 5;
        } else if (q <= r2) {
            flags |= 5;
        }
        z = 0.5f * (v[2] * c[4]);
        d = z - c[1] * (c[2] * v[1]);
        q = d * d / c[9];
        if (d < 0.0f) {
            if (q >= r2) {
                flags |= 4;
                break;
            }
            flags |= 4;
        } else if (q <= r2) {
            flags |= 4;
        }
        d = z + c[1] * (c[2] * v[1]);
        q = d * d / c[9];
        if (d < 0.0f) {
            if (q >= r2) {
                flags |= 4;
                break;
            }
            flags |= 4;
        } else if (q <= r2) {
            flags |= 4;
        }
        z = 0.5f * (v[2] * c[3]);
        d = z - c[2] * v[0];
        q = d * d / c[8];
        if (d < 0.0f) {
            if (q >= r2) {
                flags |= 4;
                break;
            }
            flags |= 4;
        } else if (q <= r2) {
            flags |= 4;
        }
        d = z + c[2] * v[0];
        q = d * d / c[8];
        if (d < 0.0f) {
            if (q >= r2) {
                flags |= 4;
                break;
            }
            flags |= 4;
        } else if (q <= r2) {
            flags |= 4;
        }
        flags |= 8;
    } while (0);
    return (flags & 8) != 0;
}

void EhGum_TouchMatrix(void)
{
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_UntouchAllMatrix(void)
{
    mtx_dirty[3] = 0;
    mtx_dirty[2] = 0;
    mtx_dirty[1] = 0;
    mtx_dirty[0] = 0;
}
