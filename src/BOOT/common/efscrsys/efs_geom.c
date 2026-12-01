// @range 0x088231D0-0x088245CC
// @data 0x088ED200-0x088ED2E0
/* original file: common\efscrsys\efs_geom.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was ehf_cmd.c (from Efs_GeomStatic),
   ehf_cmd2.c, ehf_cmd3.c and the first function of ehf_cmd4.c: the geometry (node transform) commands. */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
extern unsigned int *gEfsEfscr_pvOpenedPacket;     /* 0x088FA000 list saved by command 0xA */

/* 8: translate (3 args) or rotate + translate (6 args). */
int Efs_GeomStatic(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 t;
    Vec4 r;
    float *a;

    switch (phase) {
    case 5:
        a = cmd->a.f;
        EhGum_PushMatrix();
        switch (cmd->argc) {
        case 6:
            t.x = a[0];
            t.y = a[1];
            t.z = a[2];
            t.w = 1.0f;
            r.x = a[3];
            r.y = a[4];
            r.z = a[5];
            r.w = 0.0f;
            EhGum_RotateXYZ(&r);
            EhGum_Translate(&t);
            break;
        case 3:
            t.x = a[0];
            t.y = a[1];
            t.z = a[2];
            t.w = 1.0f;
            EhGum_Translate(&t);
            break;
        }
        return 2;
    }
    return 0;
}

/* 9: translation, rotation and scale from 1 to 3 typed vectors. */
int Efs_GeomStaticVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 t;
    Vec4 r;
    Vec4 s;
    Mat4 m;
    void *out[3] = { &t, &r, &s };
    char fmt[4] = "III";
    int n;

    if (phase != 5) {
        return 0;
    }
    n = EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    t.w = 1.0f;
    s.w = 1.0f;
    r.w = 0.0f;
    switch (n) {
    case 1:
        sceVfpuMatrix4Unit(&m);
        sceVfpuMatrix4Transfer(&m, &m, &t);
        break;
    case 2:
        sceVfpuMatrix4Unit(&m);
        if (&r != 0) {
            sceVfpuMatrix4Rot(&m, &m, &r);
        }
        sceVfpuMatrix4Transfer(&m, &m, &t);
        break;
    case 3:
        sceVfpuMatrix4Unit(&m);
        m.m[0] = s.x;
        m.m[5] = s.y;
        m.m[10] = s.z;
        if (&r != 0) {
            sceVfpuMatrix4Rot(&m, &m, &r);
        }
        sceVfpuMatrix4Transfer(&m, &m, &t);
        break;
    default:
        return 0;
    }
    EhGum_PushMatrix();
    EhGum_MultMatrix(&m);
    return 2;
}

/* 0x10001: identity. */
int Efs_GeomUnitMatrix(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    if (phase != 5) {
        return 0;
    }
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    return 2;
}

/* 0x10002: multiplies by the matrix in the arguments. */
int Efs_GeomMatrix(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int *a = cmd->a.i;
    Mat4 m;

    if (phase != 5) {
        return 0;
    }
    memcpy(&m, a, 0x40);
    EhGum_PushMatrix();
    EhGum_MultMatrix(&m);
    return 2;
}

/* 0x10003: matrix set from outside (messages 0x101..0x105), for the node with id arg0. The state
   arrives as void * like the other handlers; the typed copy declared after argc/a keeps the move to
   $s0 in the delay slot of the first branch. */
int Efs_GeomMatrix_Event(void *ctx, int *msg, EhfCmd *cmd, int phase)
{
    int argc = cmd->argc;
    int *a = cmd->a.i;
    EhfMtxState *st = ctx;
    Mat4 *ref;

    switch (phase) {
    case 5:
        if (st->kind == 0) {
            return 0;
        }
        EhGum_PushMatrix();
        switch (st->kind) {
        case 1:
            EhGum_MultMatrix(&st->m);
            break;
        case 2:
            EhGum_MultMatrix(st->ref);
            break;
        case 3:
            EhGum_LoadMatrix(&st->m);
            break;
        }
        return 2;
    case 0x101:
        if (msg[0] != 0) {
            memcpy(&st->m, (void *)msg[0], 0x40);
            st->kind = 1;
        } else {
            st->kind = 0;
        }
        return 0;
    case 0x102:
        ref = (Mat4 *)msg[0];
        st->ref = ref;
        if (ref != 0) {
            st->kind = 2;
        } else {
            st->kind = 0;
        }
        return 0;
    case 0x104:
        ref = (Mat4 *)((int *)msg[0])[1];
        if (st->id == *(int *)msg[0]) {
            st->ref = ref;
            if (ref != 0) {
                st->kind = 2;
            } else {
                st->kind = 0;
            }
        }
        return 0;
    case 0x103:
        ref = (Mat4 *)((int *)msg[0])[1];
        if (st->id == *(int *)msg[0]) {
            if (ref != 0) {
                memcpy(&st->m, ref, 0x40);
                st->kind = 1;
            } else {
                st->kind = 0;
            }
        }
        return 0;
    case 0x105:
        if (msg[0] != 0) {
            memcpy(&st->m, (void *)msg[0], 0x40);
            st->kind = 3;
        } else {
            st->kind = 0;
        }
        return 0;
    case 2:
        st->kind = 0;
        st->id = 0;
        if (argc > 0) {
            int id = a[0];

            if (id >= 0x4000 && id < 0xC001) {
                st->id = id;
            }
        }
        return 0x50;
    case 1:
        return 0x50;
    }
    return 0;
}

/* 0x10004: translate + rotate, then skips the children when the sphere (center, radius) is out of
   view. */
int Efs_GeomClipStatic(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 t = { a[0], a[1], a[2], 1.0f };
    Vec4 r = { a[3], a[4], a[5] };
    DrawSphere s;

    if (phase != 5) {
        return 0;
    }
    EhGum_PushMatrix();
    EhGum_RotateXYZ(&r);
    EhGum_Translate(&t);
    s.pos.x = a[6];
    s.pos.y = a[7];
    s.pos.z = a[8];
    s.pos.w = 1.0f;
    s.radius = a[9];
    EhGum_GetPerspectiveParams(&s.fovy, 0, &s.near, &s.far);
    if (EhGum_CheckInView(&s) == 0) {
        EhGum_PopMatrix();
        return 1;
    }
    return 2;
}

/* 0x10005: same with typed arguments. */
int Efs_GeomClipStaticVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 t;
    float radius;
    Vec4 r;
    Vec4 c;
    DrawSphere s;
    void *out[4] = { &t, &r, &c, &radius };
    char fmt[5] = "IIIf";

    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    t.w = 1.0f;
    c.w = 1.0f;
    r.w = 0.0f;
    EhGum_PushMatrix();
    EhGum_RotateXYZ(&r);
    EhGum_Translate(&t);
    s.pos = c;
    s.radius = radius;
    EhGum_GetPerspectiveParams(&s.fovy, 0, &s.near, &s.far);
    if (EhGum_CheckInView(&s) == 0) {
        EhGum_PopMatrix();
        return 1;
    }
    return 2;
}

/* 0x10006: translation oscillating as amp * sin(phase + speed * time). */
int Efs_GeomCircleVelocity(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 t;

    if (phase != 5) {
        return 0;
    }
    t.x = a[0] * msl_sinf(a[6] + a[3] * node->time);
    t.y = a[1] * msl_sinf(a[7] + a[4] * node->time);
    t.z = a[2] * msl_sinf(a[8] + a[5] * node->time);
    t.w = 1.0f;
    EhGum_PushMatrix();
    EhGum_Translate(&t);
    return 2;
}

/* 0x10007: rotation start + speed * time. */
int Efs_GeomRotateVelocity(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 r;

    if (phase != 5) {
        return 0;
    }
    r.x = a[3] + a[0] * node->time;
    r.y = a[4] + a[1] * node->time;
    r.z = a[5] + a[2] * node->time;
    r.w = 0.0f;
    EhGum_PushMatrix();
    EhGum_RotateXYZ(&r);
    return 2;
}

/* 0x10008: rotation from a typed vector. */
int Efs_GeomRotateStaticVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 r;
    void *out[1] = { &r };
    char fmt[2] = "I";

    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    r.w = 0.0f;
    EhGum_PushMatrix();
    EhGum_RotateXYZ(&r);
    return 2;
}

/* 0x10009: rotation start + (speed + accel * time) * time. */
int Efs_GeomRotateAccel(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 r;
    float time;
    float vx, vy, vz;

    if (phase != 5) {
        return 0;
    }
    time = node->time;
    vx = a[0] + a[6] * time;
    vy = a[1] + a[7] * time;
    vz = a[2] + a[8] * time;
    r.x = a[3] + vx * time;
    r.y = a[4] + vy * time;
    r.z = a[5] + vz * time;
    EhGum_PushMatrix();
    EhGum_RotateXYZ(&r);
    return 2;
}

/* 0x1000A: rotation by a quaternion. */
int Efs_GeomRotateQuatStatic(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Mat4 m;
    Vec4 q;

    if (phase != 5) {
        return 0;
    }
    q.x = a[0];
    q.y = a[1];
    q.z = a[2];
    q.w = a[3];
    EhGum_PushMatrix();
    sceVfpuQuaternionToMatrix(&m, &q);
    EhGum_MultMatrix(&m);
    return 2;
}

Mat4 ehf_billboard_basis = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
unsigned char ehf_fmt_ii[4] = "II";
unsigned char ehf_fmt_i[4] = "I";

/* Loads a matrix at `pos` (in the current space) whose z axis is `dir` and whose y axis faces the
   camera. The constant column is read word by word from the template (an initializer list makes
   mwcc copy the whole template first). */
int l_EfsGeom_GeomLineBillboardStatic(Vec4 *pos, Vec4 *dir)
{
    Vec4 p;
    Vec4 z;
    Vec4 y;
    Vec4 x;
    Vec4 view;
    Mat4 cur;

    p = *pos;
    z = *dir;
    EhGum_StoreMatrix(&cur);
    sceVfpuMatrix4Transform(&p, &cur, &p);
    EhGum_GetViewDir(&view);
    sceVfpuVector4NormalizeXYZ(&z, &z);
    sceVfpuVector4OuterProductXYZ(&x, &z, &view);
    sceVfpuVector4NormalizeXYZ(&x, &x);
    sceVfpuVector4OuterProductXYZ(&y, &x, &z);
    sceVfpuVector4NormalizeXYZ(&y, &y);
    {
        Mat4 m;

        m.m[0] = x.x;
        m.m[1] = x.y;
        m.m[2] = x.z;
        m.m[3] = ehf_billboard_basis.m[3];
        m.m[4] = z.x;
        m.m[5] = z.y;
        m.m[6] = z.z;
        m.m[7] = ehf_billboard_basis.m[7];
        m.m[8] = y.x;
        m.m[9] = y.y;
        m.m[10] = y.z;
        m.m[11] = ehf_billboard_basis.m[11];
        m.m[12] = p.x;
        m.m[13] = p.y;
        m.m[14] = p.z;
        m.m[15] = ehf_billboard_basis.m[15];
        cur = m;
    }
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&cur);
    return 2;
}

/* 0x1000C: axis billboard from float arguments (position, direction). */
int Efs_GeomLineBillboardStatic(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 pos;
    Vec4 dir;

    if (phase != 5) {
        return 0;
    }
    memcpy(&pos, &a[0], 0xC);
    pos.w = 1.0f;
    memcpy(&dir, &a[3], 0xC);
    dir.w = 0.0f;
    return l_EfsGeom_GeomLineBillboardStatic(&pos, &dir);
}

/* 0x1000E: same with typed arguments. */
int Efs_GeomLineBillboardStaticVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 pos;
    Vec4 dir;
    void *out[2] = { &pos, &dir };
    unsigned char fmt[3];
    char *f;

    f = (char *)fmt;
    fmt[0] = ehf_fmt_ii[0];
    fmt[1] = ehf_fmt_ii[1];
    fmt[2] = ehf_fmt_ii[2];
    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, f);
    pos.w = 1.0f;
    dir.w = 0.0f;
    return l_EfsGeom_GeomLineBillboardStatic(&pos, &dir);
}

/* Loads a matrix at `pos` with the rotation of the view undone (screen-facing billboard). */
int l_EfsGeom_GeomPointBillboardStatic(Vec4 *pos)
{
    Vec4 p;
    Mat4 cur;
    Mat4 m;

    p = *pos;
    EhGum_StoreMatrix(&cur);
    sceVfpuMatrix4Transform(&p, &cur, &p);
    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&m);
    EhGum_MatrixMode(2);
    m.m[15] = 1.0f;
    m.m[3] = 0.0f;
    m.m[7] = 0.0f;
    m.m[11] = 0.0f;
    m.m[12] = 0.0f;
    m.m[13] = 0.0f;
    m.m[14] = 0.0f;
    sceVfpuMatrix4Transpose(&m, &m);
    m.m[12] = p.x;
    m.m[13] = p.y;
    m.m[14] = p.z;
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&m);
    return 2;
}

/* 0x1000B: billboard at the float argument position. */
int Efs_GeomPointBillboardStatic(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    float *a = cmd->a.f;
    Vec4 pos;

    if (phase != 5) {
        return 0;
    }
    memcpy(&pos, &a[0], 0xC);
    pos.w = 1.0f;
    return l_EfsGeom_GeomPointBillboardStatic(&pos);
}

/* 0x1000D: same with a typed argument. */
int Efs_GeomPointBillboardStaticVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 pos;
    void *out[1] = { &pos };
    unsigned char fmt[2];
    char *f;

    f = (char *)fmt;
    fmt[0] = ehf_fmt_i[0];
    fmt[1] = ehf_fmt_i[1];
    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, f);
    pos.w = 1.0f;
    return l_EfsGeom_GeomPointBillboardStatic(&pos);
}

/* 0x1000F: multiplies by bone arg1 of the model *arg0. */
int Efs_GeomStatic_tgModelBone(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int *a = cmd->a.i;
    Mat4 m;

    if (phase != 5) {
        return 0;
    }
    EhGum_PushMatrix();
    tgModel_GetCoordinateL2W(*(void **)a[0], &m, a[1]);
    EhGum_MultMatrix(&m);
    return 2;
}

int rand_next(void);

/* 0x10010: multiplies by bone `idx` of `model`. */
int Efs_GeomStatic_tgModelBoneVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int idx;
    Vec4 model;
    Mat4 m;
    void *out[2] = { &model, &idx };
    char fmt[3] = "nn";

    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    EhGum_PushMatrix();
    tgModel_GetCoordinateL2W(*(void **)&model, &m, idx);
    EhGum_MultMatrix(&m);
    return 2;
}

/* 0x10011: scale. */
int Efs_GeomScaleVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 s;
    Mat4 m;
    void *out[1] = { &s };
    char fmt[2] = "I";

    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    s.w = 1.0f;
    EhGum_PushMatrix();
    sceVfpuMatrix4Unit(&m);
    m.m[0] = s.x;
    m.m[5] = s.y;
    m.m[10] = s.z;
    EhGum_MultMatrix(&m);
    return 2;
}

/* 0x10012: translation by a random offset within +-range, renewed every `period` seconds (state:
   the offset and, in w, the time it was drawn). */
int Efs_GeomRandPosVar(Vec4 *st, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 range;
    float period;
    float dt;
    Vec4 pos;

    switch (phase) {
    case 1:
        return 0x10;
    case 2:
        st->w = -9999.0f;
        return 0x10;
    default:
        return 0;
    case 5: {
        void *out[2] = { &range, &period };
        char fmt[3] = "If";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        dt = node->time - st->w;
        if (st->w < 0.0f || dt < 0.0f || dt >= period * 60.0f) {
            st->x = range.x * (float)rand_next() * 2.0f / 2147483648.0f - range.x;
            rand_next();
            rand_next();
            st->y = range.y * (float)rand_next() * 2.0f / 2147483648.0f - range.y;
            rand_next();
            rand_next();
            rand_next();
            rand_next();
            st->z = range.z * (float)rand_next() * 2.0f / 2147483648.0f - range.z;
            rand_next();
            rand_next();
            rand_next();
            st->w = node->time;
        }
        pos = *st;
        pos.w = 1.0f;
        EhGum_PushMatrix();
        EhGum_Translate(&pos);
        return 2;
    }
    }
}

#include "allegrex.h"
typedef struct EhfTrailCh {
    int max;                           /* capacity */
    int n;                             /* points stored */
    int start;                         /* oldest point when the ring is full */
    int head;                          /* next slot */
    Vec4 *pts;                         /* +0x10 */
    Vec4 *d;                           /* +0x14 spline terms, or 0 */
    unsigned char kind;                /* +0x18 1 or 2 channels */
    unsigned char spline : 1;          /* +0x19 */
    unsigned char ring : 1;
    unsigned char pad1a[6];
} EhfTrailCh;
typedef struct EhfTrail {              /* state of command 0x10301, followed by the buffers */
    EhfTrailCh a;
    EhfTrailCh b;                      /* +0x20 second channel (kind 2) */
} EhfTrail;
typedef struct EhfKey {
    int frame;
    float v[4];
} EhfKey;
unsigned char ehf_fmt_ii2[4] = "II";
Vec4 ehf_up = { 0.0f, 1.0f, 0.0f, 1.0f };
Mat4 ehf_billboard_basis2 = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
extern EhfTrail *gpEfs_MiscHistoryHeader;            /* 0x088FA004 trail of the command being drawn */
int EhMath_Spline_Prepare_RingBuffer(Vec4 *d, Vec4 *p, int start, int ring, int n);
Vec4 *sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4SubXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4ScaleXYZ(Vec4 *out, Vec4 *a, float s);
#ifdef __MWERKS__
void vec4_lerp(float t, Vec4 *out, Vec4 *a, Vec4 *b);
#else
void vec4_lerp(Vec4 *out, Vec4 *a, Vec4 *b, float t);
#define vec4_lerp(t, out, a, b) vec4_lerp(out, a, b, t) /* port: argument order of the definition */
#endif

/* 0x10013: billboard at `pos` whose y axis is `dir`, its z axis facing the up vector. */
int Efs_GeomStatic_DirVar(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    Vec4 pos;
    Vec4 y;
    Vec4 dir;
    Vec4 x;
    Mat4 cur;
    Vec4 z;
    void *out[2] = { &pos, &dir };
    char fmt[3];

    {
        typedef struct { char c[3]; } F3;

        *(F3 *)fmt = *(F3 *)ehf_fmt_ii2;
    }
    if (phase != 5) {
        return 0;
    }
    EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
    EhGum_StoreMatrix(&cur);
    sceVfpuMatrix4Transform(&pos, &cur, &pos);
    sceVfpuVector4NormalizeXYZ(&dir, &dir);
    {
        Vec4 *u = &z;

        *u = ehf_up;
        sceVfpuVector4OuterProductXYZ(&x, &dir, u);
    }
    sceVfpuVector4NormalizeXYZ(&x, &x);
    sceVfpuVector4OuterProductXYZ(&y, &x, &dir);
    sceVfpuVector4NormalizeXYZ(&y, &y);
    {
        Mat4 m;

        m.m[0] = x.x;
        m.m[1] = x.y;
        m.m[2] = x.z;
        m.m[3] = ehf_billboard_basis2.m[3];
        m.m[4] = y.x;
        m.m[5] = y.y;
        m.m[6] = y.z;
        m.m[7] = ehf_billboard_basis2.m[7];
        m.m[8] = dir.x;
        m.m[9] = dir.y;
        m.m[10] = dir.z;
        m.m[11] = ehf_billboard_basis2.m[11];
        m.m[12] = pos.x;
        m.m[13] = pos.y;
        m.m[14] = pos.z;
        m.m[15] = ehf_billboard_basis2.m[15];

        cur = m;
    }
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&cur);
    return 2;
}
