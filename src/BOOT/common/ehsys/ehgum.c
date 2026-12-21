// @range 0x088362E8-0x08837B28
// @data 0x088EDFC4-0x088EDFD4
/* original file: common\ehsys\ehgum.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was mtx.c + draw.c */
/* Matrix stacks, one per GE matrix (0 projection, 1 world, 2 view, 3 texture), in a pool given at
   init. The current matrix of the current stack lives in the VFPU (M300) between calls: the
   transforms multiply it in place and mark the stack dirty, and _EhGum_CheckUpdate writes the dirty ones
   into the display list. Outside the PSP build the VFPU state is the C global `vfpu_m300`. */
#include "psp.h"
#include "libc.h"

typedef struct Mat4 {
    float m[16];                       /* column-major, as in the VFPU */
} Mat4;

typedef struct Vec4 {
    float x, y, z, w;
} Vec4;

typedef struct MtxSlot {               /* 0x089050D0 + mode * 12 */
    float *base;
    float *end;
    float *cur;                        /* saved top while another stack is current */
} MtxSlot;

typedef struct MtxState {              /* EhGum_StoreContext / EhGum_LoadContext */
    int mode;
    float *top;
    MtxSlot slots[4];                  /* +0x08 */
    int dirty[4];                      /* +0x38 */
} MtxState;

typedef struct MtxProj {
    float fovy;
    float aspect;
    float near;
    float far;
} MtxProj;

extern int mtx_dirty[4];               /* 0x089050C0 */
extern MtxSlot mat_stack[4];           /* 0x089050D0 */
extern float *cur_stack;           /* 0x08905100 */
extern int cur_matrix;               /* 0x08905104 */
extern Vec4 lEhGum_vecViewDir;              /* 0x089050B0 */

MtxProj mtx_proj = { 0.265115499f, 1.7647059f, 1.0f, 1000.0f };

unsigned int *EhPckt_GuSetMatrix(unsigned int *list, int type, float *m);
void *EhPckt_GetCurType(void);
void *EhPckt_GetPtr(void);
void EhPckt_Close(void *p);
void *EhPckt_Open(void *layer, unsigned int *size);
void EhPckt_SetPtr(void *p);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
float *sceVfpuVector3Sub(float *out, float *a, float *b);

void EhGum_LoadIdentity(void);
void EhGum_SaveViewDir(Vec4 *v);

#ifdef __MWERKS__
#define MTX_SAVE(p) asm { sv.q C300, 0(p); sv.q C310, 0x10(p); sv.q C320, 0x20(p); sv.q C330, 0x30(p) }
#define MTX_LOAD(p) asm { lv.q C300, 0(p); lv.q C310, 0x10(p); lv.q C320, 0x20(p); lv.q C330, 0x30(p) }
#else
float cosf(float x);
float sinf(float x);
float sqrtf(float x);

Mat4 vfpu_m300;
#define MTX_SAVE(p) (*(Mat4 *)(p) = vfpu_m300)
#define MTX_LOAD(p) (vfpu_m300 = *(Mat4 *)(p))

/* r = a * b (column-major) */
static void mtx_mat4_mul(Mat4 *r, Mat4 *a, Mat4 *b) /* port stand-in for the VFPU multiply */
{
    Mat4 t;
    int i;
    int j;
    int k;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            float s = 0.0f;

            for (k = 0; k < 4; k++) {
                s += a->m[k * 4 + j] * b->m[i * 4 + k];
            }
            t.m[i * 4 + j] = s;
        }
    }
    *r = t;
}

static void mtx_mul_cur(Mat4 *m)
{
    mtx_mat4_mul(&vfpu_m300, &vfpu_m300, m);
}

static void mat4_set_identity(Mat4 *m)
{
    int i;

    for (i = 0; i < 16; i++) {
        m->m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
}

/* Rotation by `a` radians about axis 0 (x), 1 (y) or 2 (z). */
static void mtx_rotate_axis(int axis, float a)
{
    Mat4 r;
    float c = cosf(a);
    float s = sinf(a);
    int u = (axis + 1) % 3;
    int v = (axis + 2) % 3;

    mat4_set_identity(&r);
    r.m[u * 4 + u] = c;
    r.m[u * 4 + v] = s;
    r.m[v * 4 + u] = -s;
    r.m[v * 4 + v] = c;
    mtx_mul_cur(&r);
}
#endif

/* Saves the current matrix and writes the matrix of stack `mode` (if it exists) into the list. */
unsigned int *_EhGum_SetMatrix(unsigned int *list, int mode)
{
    register float *p = cur_stack;

    MTX_SAVE(p);
    mat_stack[cur_matrix].cur = cur_stack;
    if (mat_stack[mode].cur != 0) {
        list = EhPckt_GuSetMatrix(list, mode, mat_stack[mode].cur);
    }
    return list;
}

unsigned int *_EhGum_CheckUpdate(unsigned int *list)
{
#if VERSION >= VERSION_EU
    int i;
    int *d;

    for (i = 0; i < 4; i++) {
        d = &mtx_dirty[i];
        if (*d != 0) {
            list = _EhGum_SetMatrix(list, i);
            *d = 0;
        }
    }
#else
    int i = 0;
    int *d = mtx_dirty;

    do {
        if (*d != 0) {
            list = _EhGum_SetMatrix(list, i);
            *d = 0;
        }
        i++;
        d++;
    } while (i < 4);
#endif
    return list;
}

/* Carves the stacks out of `pool` (n0..n3 matrices for projection, world, view and texture), each
   starting with an identity; the projection is always marked dirty. */
void EhGum_SetMatrixStack(Mat4 *pool, int n0, int n1, int n2, int n3)
{
    register float *p;

    cur_stack = 0;
    if (n3 != 0) {
        mat_stack[3].base = (float *)(pool + (n2 + (n0 + n1)));
        mat_stack[3].cur = (float *)(pool + (n2 + (n0 + n1)));
        mat_stack[3].end = (float *)(pool + (n3 + (n2 + (n0 + n1))));
        cur_stack = (float *)(pool + (n2 + (n0 + n1)));
        cur_matrix = 3;
        EhGum_LoadIdentity();
        p = cur_stack;
        MTX_SAVE(p);
        mtx_dirty[3] = 1;
    } else {
        mat_stack[3].base = 0;
        mat_stack[3].cur = 0;
        mat_stack[3].end = 0;
        mtx_dirty[3] = 0;
    }
    if (n2 != 0) {
        mat_stack[2].base = (float *)(pool + (n0 + n1));
        mat_stack[2].cur = (float *)(pool + (n0 + n1));
        mat_stack[2].end = (float *)(pool + (n2 + (n0 + n1)));
        cur_stack = (float *)(pool + (n0 + n1));
        cur_matrix = 2;
        EhGum_LoadIdentity();
        p = cur_stack;
        MTX_SAVE(p);
        mtx_dirty[2] = 1;
    } else {
        mat_stack[2].base = 0;
        mat_stack[2].cur = 0;
        mat_stack[2].end = 0;
        mtx_dirty[2] = 0;
    }
    if (n1 != 0) {
        mat_stack[1].base = (float *)(pool + n0);
        mat_stack[1].cur = (float *)(pool + n0);
        mat_stack[1].end = (float *)(pool + (n0 + n1));
        cur_stack = (float *)(pool + n0);
        cur_matrix = 1;
        EhGum_LoadIdentity();
        p = cur_stack;
        MTX_SAVE(p);
        mtx_dirty[1] = 1;
    } else {
        mat_stack[1].base = 0;
        mat_stack[1].cur = 0;
        mat_stack[1].end = 0;
        mtx_dirty[1] = 0;
    }
    if (n0 != 0) {
        mat_stack[0].base = (float *)pool;
        mat_stack[0].cur = (float *)pool;
        mat_stack[0].end = (float *)(pool + n0);
        cur_stack = (float *)pool;
        cur_matrix = 0;
        EhGum_LoadIdentity();
        p = cur_stack;
        MTX_SAVE(p);
        mtx_dirty[0] = 1;
    } else {
        mat_stack[0].base = 0;
        mat_stack[0].cur = 0;
        mat_stack[0].end = 0;
        mtx_dirty[0] = 1;
    }
    cur_matrix = 0;
}

/* Writes the current matrix into the GE list right away (outside the drawing code). */
void EhGum_SetCurMatrix(void)
{
    void *layer;
    void *base;
    int n;
    unsigned int *list;
    void *layer2;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = _EhGum_SetMatrix(EhPckt_Open(layer, 0), cur_matrix);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

unsigned int *EhGumPckt_SetCurMatrix(unsigned int *list)
{
    return _EhGum_SetMatrix(list, cur_matrix);
}

/* Same with every dirty matrix. */
void EhGum_UpdateMatrix(void)
{
    void *layer;
    void *base;
    int n;
    unsigned int *list;
    void *layer2;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = _EhGum_CheckUpdate(EhPckt_Open(layer, 0));
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

unsigned int *EhGumPckt_UpdateMatrix(unsigned int *list)
{
    return _EhGum_CheckUpdate(list);
}

void EhGum_StoreContext(MtxState *s)
{
    register float *p = cur_stack;
#if VERSION >= VERSION_EU
    int i;
#endif

    MTX_SAVE(p);
    s->mode = cur_matrix;
    s->top = cur_stack;
#if VERSION >= VERSION_EU
    for (i = 0; i < 4; i++) {
        s->slots[i].base = mat_stack[i].base;
        s->slots[i].end = mat_stack[i].end;
        s->slots[i].cur = mat_stack[i].cur;
        s->dirty[i] = mtx_dirty[i];
    }
#else
    s->slots[0].base = mat_stack[0].base;
    s->slots[0].end = mat_stack[0].end;
    s->slots[0].cur = mat_stack[0].cur;
    s->dirty[0] = mtx_dirty[0];
    s->slots[1].base = mat_stack[1].base;
    s->slots[1].end = mat_stack[1].end;
    s->slots[1].cur = mat_stack[1].cur;
    s->dirty[1] = mtx_dirty[1];
    s->slots[2].base = mat_stack[2].base;
    s->slots[2].end = mat_stack[2].end;
    s->slots[2].cur = mat_stack[2].cur;
    s->dirty[2] = mtx_dirty[2];
    s->slots[3].base = mat_stack[3].base;
    s->slots[3].end = mat_stack[3].end;
    s->slots[3].cur = mat_stack[3].cur;
    s->dirty[3] = mtx_dirty[3];
#endif
}

void EhGum_LoadContext(MtxState *s)
{
#if VERSION >= VERSION_EU
    int i;
#endif
    register float *p;

    cur_matrix = s->mode;
    cur_stack = p = s->top;
#if VERSION >= VERSION_EU
    for (i = 0; i < 4; i++) {
        mat_stack[i].base = s->slots[i].base;
        mat_stack[i].end = s->slots[i].end;
        mat_stack[i].cur = s->slots[i].cur;
        mtx_dirty[i] = s->dirty[i];
    }
#else
    mat_stack[0].base = s->slots[0].base;
    mat_stack[0].end = s->slots[0].end;
    mat_stack[0].cur = s->slots[0].cur;
    mtx_dirty[0] = s->dirty[0];
    mat_stack[1].base = s->slots[1].base;
    mat_stack[1].end = s->slots[1].end;
    mat_stack[1].cur = s->slots[1].cur;
    mtx_dirty[1] = s->dirty[1];
    mat_stack[2].base = s->slots[2].base;
    mat_stack[2].end = s->slots[2].end;
    mat_stack[2].cur = s->slots[2].cur;
    mtx_dirty[2] = s->dirty[2];
    mat_stack[3].base = s->slots[3].base;
    mat_stack[3].end = s->slots[3].end;
    mat_stack[3].cur = s->slots[3].cur;
    mtx_dirty[3] = s->dirty[3];
#endif
    MTX_LOAD(p);
}

void EhGum_LoadIdentity(void)
{
#ifdef __MWERKS__
    asm { vmidt.q E300 }
#else
    mat4_set_identity(&vfpu_m300);
#endif
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_RotateX(float a)
{
#ifdef __MWERKS__
    asm {
        mfc1 t0, $f12
        mtv t0, S100
        vcst.s S101, VFPU_2_PI
        vmul.s S100, S100, S101
        vidt.q C000
        vrot.q C010, S100, [0, c, s, 0]
        vrot.q C020, S100, [0, -s, c, 0]
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_rotate_axis(0, a);
#endif
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_RotateY(float a)
{
#ifdef __MWERKS__
    asm {
        mfc1 t0, $f12
        mtv t0, S100
        vcst.s S101, VFPU_2_PI
        vmul.s S100, S100, S101
        vrot.q C000, S100, [c, 0, -s, 0]
        vidt.q C010
        vrot.q C020, S100, [s, 0, c, 0]
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_rotate_axis(1, a);
#endif
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_RotateZ(float a)
{
#ifdef __MWERKS__
    asm {
        mfc1 t0, $f12
        mtv t0, S100
        vcst.s S101, VFPU_2_PI
        vmul.s S100, S100, S101
        vrot.q C000, S100, [c, s, 0, 0]
        vrot.q C010, S100, [-s, c, 0, 0]
        vidt.q C020
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_rotate_axis(2, a);
#endif
    mtx_dirty[cur_matrix] = 1;
}

/* Rotations about x, then y, then z by the angles in v. */
void EhGum_RotateXYZ(float *v)
{
#ifdef __MWERKS__
    asm {
        lv.s S100, 0(a0)
        lv.s S101, 4(a0)
        lv.s S102, 8(a0)
        vcst.s S110, VFPU_2_PI
        vscl.t C100, C100, S110
        vidt.q C000
        vrot.q C010, S100, [0, c, s, 0]
        vrot.q C020, S100, [0, -s, c, 0]
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vrot.q C000, S101, [c, 0, -s, 0]
        vidt.q C010
        vrot.q C020, S101, [s, 0, c, 0]
        vidt.q C030
        vmmul.q E300, E000, E200
        nop
        vrot.q C000, S102, [c, s, 0, 0]
        vrot.q C010, S102, [-s, c, 0, 0]
        vidt.q C020
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_rotate_axis(0, v[0]);
    mtx_rotate_axis(1, v[1]);
    mtx_rotate_axis(2, v[2]);
#endif
    mtx_dirty[cur_matrix] = 1;
}

/* Rotations about z, then y, then x. */
void EhGum_RotateZYX(float *v)
{
#ifdef __MWERKS__
    asm {
        lv.s S100, 0(a0)
        lv.s S101, 4(a0)
        lv.s S102, 8(a0)
        vcst.s S110, VFPU_2_PI
        vscl.t C100, C100, S110
        vrot.q C000, S102, [c, s, 0, 0]
        vrot.q C010, S102, [-s, c, 0, 0]
        vidt.q C020
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vrot.q C000, S101, [c, 0, -s, 0]
        vidt.q C010
        vrot.q C020, S101, [s, 0, c, 0]
        vidt.q C030
        vmmul.q E300, E000, E200
        vidt.q C000
        vrot.q C010, S100, [0, c, s, 0]
        vrot.q C020, S100, [0, -s, c, 0]
        vidt.q C030
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_rotate_axis(2, v[2]);
    mtx_rotate_axis(1, v[1]);
    mtx_rotate_axis(0, v[0]);
#endif
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_Translate(float *v)
{
#ifdef __MWERKS__
    asm {
        lv.s S000, 0(a0)
        lv.s S001, 4(a0)
        lv.s S002, 8(a0)
        vhtfm4.q C010, E300, C000
        vmov.q C330, C010
    }
#else
    int i;

    for (i = 0; i < 4; i++) {
        vfpu_m300.m[12 + i] += vfpu_m300.m[i] * v[0] + vfpu_m300.m[4 + i] * v[1] + vfpu_m300.m[8 + i] * v[2];
    }
#endif
    mtx_dirty[cur_matrix] = 1;
}

void EhGum_Scale(float *v)
{
#ifdef __MWERKS__
    asm {
        lv.s S000, 0(a0)
        lv.s S001, 4(a0)
        lv.s S002, 8(a0)
        vscl.t C300, C300, S000
        vscl.t C310, C310, S001
        vscl.t C320, C320, S002
    }
#else
    int i;

    for (i = 0; i < 3; i++) {
        vfpu_m300.m[i] *= v[0];
        vfpu_m300.m[4 + i] *= v[1];
        vfpu_m300.m[8 + i] *= v[2];
    }
#endif
    mtx_dirty[cur_matrix] = 1;
}

/* Multiplies the current matrix by m. */
void EhGum_MultMatrix(Mat4 *m)
{
#ifdef __MWERKS__
    asm {
        lv.q C000, 0(a0)
        lv.q C010, 0x10(a0)
        lv.q C020, 0x20(a0)
        lv.q C030, 0x30(a0)
        vmmul.q E200, E000, E300
        nop
        vmmov.q E300, E200
    }
#else
    mtx_mul_cur(m);
#endif
    mtx_dirty[cur_matrix] = 1;
}

/* Parameters of the last EhGum_Perspective. */
void EhGum_GetPerspectiveParams(float *fovy, float *aspect, float *near, float *far)
{
    if (fovy != 0) {
        *fovy = mtx_proj.fovy;
    }
    if (aspect != 0) {
        *aspect = mtx_proj.aspect;
    }
    if (near != 0) {
        *near = mtx_proj.near;
    }
    if (far != 0) {
        *far = mtx_proj.far;
    }
}

/* Multiplies by a perspective projection (fovy in radians) and remembers the parameters. */
void EhGum_Perspective(float fovy, float aspect, float near, float far)
{
#ifdef __MWERKS__
    asm {
        vmzero.q E100
        vcst.s S010, VFPU_1_PI
        mfc1 t0, $f12
        mfc1 t1, $f13
        mfc1 t2, $f14
        mfc1 t3, $f15
        mtv t0, S000
        mtv t1, S001
        mtv t2, S002
        mtv t3, S003
        vmul.s S000, S000, S010
        vrcp.s S001, S001
        vsub.s S010, S002, S003
        vadd.s S011, S002, S003
        vmul.s S012, S002, S003
        vrot.p C020, S000, [c, s]
        vrcp.s S021, S021
        vrcp.s S010, S010
        vmul.s S122, S010, S011
        vmul.s S013, S012, S010
        vadd.s S132, S013, S013
        vmul.s S111, S020, S021
        vmul.s S100, S111, S001
        vfim.s S123, -1.0
        vzero.s S133
        vmmul.q E200, E100, E300
        nop
        vmmov.q E300, E200
    }
#else
    Mat4 p;
    float ct = cosf(fovy * 0.5f) / sinf(fovy * 0.5f);

    memset(&p, 0, sizeof(p));
    p.m[0] = ct / aspect;
    p.m[5] = ct;
    p.m[10] = (far + near) / (near - far);
    p.m[11] = -1.0f;
    p.m[14] = 2.0f * far * near / (near - far);
    mtx_mul_cur(&p);
#endif
    mtx_proj.fovy = fovy;
    mtx_proj.aspect = aspect;
    mtx_proj.near = near;
    mtx_proj.far = far;
}

#ifdef __MWERKS__
asm void EhGum_Ortho(float left, float right, float bottom, float top, float near, float far)
{
    vmidt.q E100
    mfc1 t0, $f12
    mfc1 t1, $f13
    mfc1 t2, $f14
    mfc1 t3, $f15
    mfc1 t4, $f16
    mfc1 t5, $f17
    mtv t0, S000
    mtv t1, S001
    mtv t2, S002
    mtv t3, S003
    mtv t4, S010
    mtv t5, S011
    vfim.s S012, 2.0
    vbfy1.q C000, C000
    vbfy1.p C010, C010
    vrcp.s S001, S001
    vrcp.s S003, S003
    vrcp.s S011, S011
    vpfxs -X, X, X, X
    vmul.s S100, S012, S001
    vpfxs -X, X, X, X
    vmul.s S111, S012, S003
    vmul.s S122, S012, S011
    vmul.s S130, S000, S001
    vmul.s S131, S002, S003
    vmul.s S132, S010, S011
    vmmul.q E200, E100, E300
    jr ra
    vmmov.q E300, E200
}
#else
/* Note: no dirty mark, as in the original. */
void EhGum_Ortho(float left, float right, float bottom, float top, float near, float far)
{
    Mat4 o;

    mat4_set_identity(&o);
    o.m[0] = 2.0f / (right - left);
    o.m[5] = 2.0f / (top - bottom);
    o.m[10] = -2.0f / (far - near);
    o.m[12] = -(right + left) / (right - left);
    o.m[13] = -(top + bottom) / (top - bottom);
    o.m[14] = -(far + near) / (far - near);
    mtx_mul_cur(&o);
}
#endif

void EhGum_SaveViewDir(Vec4 *v)
{
    lEhGum_vecViewDir = *v;
}

void EhGum_GetViewDir(Vec4 *out)
{
    *out = lEhGum_vecViewDir;
}

/* Multiplies by a look-at view matrix and records the viewing direction (target - eye). */
void EhGum_LookAt(float *eye, float *target, float *up)
{
    register float *t = target;
    Vec4 dir;

#ifdef __MWERKS__
    asm {
        lv.s S000, 0(a0)
        lv.s S001, 4(a0)
        lv.s S002, 8(a0)
        lv.s S010, 0(t)
        lv.s S011, 4(t)
        lv.s S012, 8(t)
        lv.s S020, 0(a2)
        lv.s S021, 4(a2)
        lv.s S022, 8(a2)
        vsub.q R102, C000, C010
        vdot.t S200, R102, R102
        vzero.s S203
        vcmp.s ez, S200, S200
        nop
        vrsq.s S200, S200
        vcmovt.s S200, S203, 0
        .word 0xDE00003F
        vscl.t R102, R102, S200
        vcrsp.t R100, C020, R102
        vcrsp.t R101, R102, R100
        vdot.t S200, R100, R100
        vdot.t S201, R101, R101
        vcmp.p ez, C200, C200
        nop
        vrsq.p C200, C200
        vcmovt.s S200, S203, 0
        vcmovt.s S201, S203, 1
        .word 0xDE00003F
        vscl.t R100, R100, S200
        .word 0xDE00003F
        vscl.t R101, R101, S201
        vidt.q R103
        vzero.t C130
        vmmul.q E200, E100, E300
        nop
        vmmov.q E300, E200
        vneg.t C100, C000
        vhtfm4.q C110, E300, C100
        vmov.q C330, C110
    }
#else
    /* ponytail: plain gluLookAt math, check against the VFPU version in phase 5 */
    float f[3];
    float s[3];
    float u[3];
    float n;
    Mat4 m;
    int i;

    for (i = 0; i < 3; i++) {
        f[i] = eye[i] - t[i];
    }
    n = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (n != 0.0f) {
        for (i = 0; i < 3; i++) {
            f[i] /= n;
        }
    }
    s[0] = up[1] * f[2] - up[2] * f[1];
    s[1] = up[2] * f[0] - up[0] * f[2];
    s[2] = up[0] * f[1] - up[1] * f[0];
    u[0] = f[1] * s[2] - f[2] * s[1];
    u[1] = f[2] * s[0] - f[0] * s[2];
    u[2] = f[0] * s[1] - f[1] * s[0];
    n = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    if (n != 0.0f) {
        for (i = 0; i < 3; i++) {
            s[i] /= n;
        }
    }
    n = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    if (n != 0.0f) {
        for (i = 0; i < 3; i++) {
            u[i] /= n;
        }
    }
    mat4_set_identity(&m);
    for (i = 0; i < 3; i++) {
        m.m[i * 4 + 0] = s[i];
        m.m[i * 4 + 1] = u[i];
        m.m[i * 4 + 2] = f[i];
    }
    mtx_mul_cur(&m);
    for (i = 0; i < 4; i++) {
        vfpu_m300.m[12 + i] += -(vfpu_m300.m[i] * eye[0] + vfpu_m300.m[4 + i] * eye[1] + vfpu_m300.m[8 + i] * eye[2]);
    }
#endif
    sceVfpuVector3Sub(&dir.x, eye, t);
    dir.w = 0.0f;
    EhGum_SaveViewDir(&dir);
}

/* Makes stack `mode` current (its top goes into the VFPU); the current one keeps its top. */
void EhGum_MatrixMode(int mode)
{
    register float *p = cur_stack;

    MTX_SAVE(p);
    mat_stack[cur_matrix].cur = cur_stack;
    if (mat_stack[mode].cur != 0) {
        cur_matrix = mode;
        cur_stack = p = mat_stack[mode].cur;
        MTX_LOAD(p);
    }
}

void EhGum_PushMatrix(void)
{
    register float *p = cur_stack;

    if (p + 16 < mat_stack[cur_matrix].end) {
        MTX_SAVE(p);
        cur_stack += 16;
    }
}

void EhGum_PopMatrix(void)
{
    int mode = cur_matrix;
    register float *p = cur_stack;

    if (p != mat_stack[mode].base) {
        cur_stack = p = p - 16;
        MTX_LOAD(p);
        mtx_dirty[mode] = 1;
    }
}

void EhGum_LoadMatrix(Mat4 *m)
{
    register Mat4 *p = m;

    MTX_LOAD(p);
    mtx_dirty[cur_matrix] = 1;
}

#ifdef __MWERKS__
asm void EhGum_StoreMatrix(Mat4 *m)
{
    sv.q C300, 0(a0)
    sv.q C310, 0x10(a0)
    sv.q C320, 0x20(a0)
    jr ra
    sv.q C330, 0x30(a0)
}
#else
void EhGum_StoreMatrix(Mat4 *m)
{
    *m = vfpu_m300;
}
#endif

int EhGum_GetCurMatrixMode(void)
{
    return cur_matrix;
}

/* ---- drawing through the matrix stacks (was draw.c) */
/* Drawing entry points: each primitive is available inside a display list (flushing the dirty
   matrices first) and as an immediate call that closes the current sub-list, draws and reopens
   it; plus the view-frustum test of a bounding sphere and the matrix dirty flags. */
typedef struct DrawSphere {
    float pos[4];
    float radius;                      /* +0x10 */
    float fovy;                        /* +0x14 */
    float near;                        /* +0x18 */
    float far;                         /* +0x1C */
} DrawSphere;

extern int mtx_dirty[4];               /* 0x089050C0 */
extern int cur_matrix;               /* 0x08905104 */

void EhPckt_Close(void *p);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuDrawArrayN(void *list, int a, int b, int c, int d, int e, int f);
void *EhPckt_GuDrawBezier(void *list, int a, int b, int c, int d, int e);
void *EhPckt_GuDrawSpline(void *list, int a, int b, int c, int d, int e, int f, int g);
void EhGum_MatrixMode(int mode);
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

/* From the asm, with the original's flags (bit 8 = passed all the planes; the rest is computed and discarded).
   To match: c[5] reread through a volatile pointer in the 2nd test, and phases 2 and 3 written with the whole
   expression (c[1] * (c[2] * v[1]), c[2] * v[0]) instead of ky/kx (CSE reuses the registers). */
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
    EhGum_StoreMatrix((Mat4 *)proj);
    EhGum_MatrixMode(2);
    EhGum_StoreMatrix((Mat4 *)view);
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
