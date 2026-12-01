// @range 0x0882D91C-0x0882ECAC
// @data 0x088ED860-0x088ED900
/* original file: common\tgdraw\tgMotionFn.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of toon.c and anim.c */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
typedef struct RampVtx {               /* vertex type 0x800110 / 0x800118 (through mode) */
    short c;
    short x;
    short y;
    short z;
} RampVtx;
typedef struct ToonDraw {              /* ModelDraw (see model.c) */
    int layer[2];
    char flags8;
    char pad9[3];
    float *pos0;                       /* +0x0C step positions 0..1 */
    unsigned char *val0;               /* +0x10 step intensities (high nibble) */
    int n0;                            /* +0x14 */
    float *pos1;                       /* +0x18 */
    unsigned char *val1;               /* +0x1C */
    int n1;                            /* +0x20 */
} ToonDraw;
typedef struct ToonModel {
    char pad[0x54];
    void *tex_hook;                    /* +0x54 */
} ToonModel;
typedef struct TmsLayerFnPart {
    int pad[2];
    void *fn;                          /* +0x08 */
} TmsLayerFnPart;
typedef struct TgmtHdr {
    unsigned int magic;
    void *p1;
    int *tracks;                       /* +0x08 */
    char *keys;                        /* +0x0C */
    void *p4;
    void *p5;
    void *p6;
    int pad1c;
    unsigned int ntracks;              /* +0x20 */
    int pad24[4];
    unsigned int flags;                /* +0x34 */
} TgmtHdr;
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
void *EhPckt_GetCurType(void);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void *sceGuGetMemory(int size);
void *EhGe_StartRenderBuffer(void *list, int addr, int a, int w, int h, int fmt);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhGe_FinishRenderBuffer(void *list);
void *EhPckt_GuTexSync(void *list);
void *EhPckt_GuTexFlush(void *list);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexImage(void *list, int mip, int w, int h, int stride, const void *data);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int rgba);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
unsigned int *dl_tex_scale(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *tgMesh_MtrlSP_Toon(unsigned int *list, int after);
unsigned int *tgMesh_MtrlSP_Toon2(unsigned int *list, int after);
int ltgModel_Draw_DynamicToonTexUse_SetTexture(unsigned int **list, int *t, int mat, int layer, void *arg);

TgmtHdr *tgMotion_Setup(TgmtHdr *a)
{
    unsigned int i;

    if (a == 0) {
        return 0;
    }
    if (a->magic != 0x544D4754) {
        return 0;
    }
    if (a->flags & 1) {
        return a;
    }
    a->flags |= 1;
    a->p1 = (char *)a + (int)a->p1;
    a->tracks = (int *)((char *)a + (int)a->tracks);
    a->keys = (char *)a + (int)a->keys;
    a->p4 = (char *)a + (int)a->p4;
    a->p5 = (char *)a + (int)a->p5;
    a->p6 = (char *)a + (int)a->p6;
    for (i = 0; i < a->ntracks; i++) {
        a->tracks[i * 2 + 1] = (int)(a->keys + a->tracks[i * 2 + 1] * 0x10);
    }
    return a;
}

typedef struct MatF {                  /* Mat4 copied float by float */
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float x, y, z, w;
} __attribute__((aligned(16))) MatF;
typedef struct AnimKey {               /* 0x10 Bezier key */
    unsigned int t;
    float v;                           /* +0x04 */
    float out;                         /* +0x08 control after */
    float in;                          /* +0x0C control before the next key */
} AnimKey;
typedef struct AnimTrack {             /* 8 */
    int n;
    AnimKey *keys;                     /* +0x04 */
} AnimTrack;
typedef struct RotTrack {              /* 8 */
    int n;
    int first;                         /* +0x04 first key in the time and value arrays */
} RotTrack;
typedef struct Tgmt {
    unsigned int magic;                /* "TGMT" */
    unsigned short (*chan)[4];         /* +0x04 per bone: translation, rotation, scale tracks */
    AnimTrack *tracks;                 /* +0x08 */
    AnimKey *keys;                     /* +0x0C */
    RotTrack *rtracks;                 /* +0x10 */
    unsigned int *rtimes;              /* +0x14 */
    void *rvals;                       /* +0x18 Vec4, or 4 shorts with flag 4 */
    int pad1c;
    unsigned int ntracks;              /* +0x20 */
    int pad24[3];
    unsigned int nframes;              /* +0x30 */
    unsigned int flags;                /* +0x34 1 relocated, 2 bones not chained, 4 packed rotations */
} Tgmt;
typedef struct TmsSkel {
    int pad[6];
    unsigned short (*hier)[4];         /* +0x18 parent, first child, next sibling */
    int pad1c[9];
    unsigned short root;               /* +0x40 */
} TmsSkel;
typedef struct AnimUpd {               /* the dt argument of tgModel_Animate */
    float dt;
    void (*bone)(int bone, Mat4 *m, struct AnimUpd *u);
} AnimUpd;
void sceVfpuMatrix4Mul(Mat4 *out, Mat4 *a, Mat4 *b);
Vec4 *sceVfpuVector4ScaleXYZ(Vec4 *out, Vec4 *a, float s);
Vec4 *vec3_lerp_w(Vec4 *out, Vec4 *a, Vec4 *b, float t);
Vec4 *sceVfpuQuaternionUnit(Vec4 *q);
Vec4 *sceVfpuQuaternionSlerp(Vec4 *out, Vec4 *a, Vec4 *b, float t);
Vec4 *sceVfpuQuaternionNormalize(Vec4 *out, Vec4 *q);
float keyframe_eval(AnimTrack *tr, float t);
float l_tgChannel_EvaluateBezierCurve(float p0, float p1, float p2, float p3, float s);
void tgChanQuat_Evaluate(Vec4 *out, Tgmt *a, RotTrack *tr, float t);
void ltgChanQuat_EvaluateShort(float t, Vec4 *out, Tgmt *a, RotTrack *tr);

/* Bone matrices of animation a at frame `frame`. */
void anim_eval(Tgmt *a, TmsSkel *t, Mat4 *bones, float frame, AnimUpd *u)
{
    unsigned short b = t->root;
    MatF id = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

    while (b != 0xFFFF) {
        unsigned short *h = t->hier[b];
        unsigned short *ch = a->chan[b];
        Mat4 *parent;
        Mat4 *out = &bones[b];

        if (h[0] != 0xFFFF) {
            parent = &bones[h[0]];
        } else {
            parent = (Mat4 *)&id;
        }
        if ((a->flags & 2) == 2) {
            parent = (Mat4 *)&id;
        }
        if (ch[0] != 0xFFFF) {
            AnimTrack *tr = &a->tracks[ch[0]];
            MatF tm = id;
            float x = keyframe_eval(&tr[0], frame);
            float y = keyframe_eval(&tr[1], frame);

            tm.z = keyframe_eval(&tr[2], frame);
            tm.w = 1.0f;
            tm.x = x;
            tm.y = y;
            sceVfpuMatrix4Mul(out, parent, (Mat4 *)&tm);
        } else {
            *out = *parent;
        }
        if (ch[1] != 0xFFFF) {
            Vec4 q;
            Mat4 r;

            tgChanQuat_Evaluate(&q, a, &a->rtracks[ch[1]], frame);
            sceVfpuQuaternionToMatrix(&r, &q);
            sceVfpuMatrix4Mul(out, out, &r);
        }
        if (ch[2] != 0xFFFF) {
            AnimTrack *tr = &a->tracks[ch[2]];
            float sx = keyframe_eval(&tr[0], frame);
            float sy = keyframe_eval(&tr[1], frame);
            float sz = keyframe_eval(&tr[2], frame);

            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[0], (Vec4 *)&out->m[0], sx);
            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[4], (Vec4 *)&out->m[4], sy);
            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[8], (Vec4 *)&out->m[8], sz);
        }
        if (u != 0 && u->bone != 0) {
            u->bone(b, out, u);
        }
        if (h[1] != 0xFFFF) {
            b = h[1];
        } else if (h[2] != 0xFFFF) {
            b = h[2];
        } else {
            b = h[0];
            if (b != 0xFFFF) {
                while (b != 0xFFFF && t->hier[b][2] == 0xFFFF) {
                    b = t->hier[b][0];
                }
                if (b != 0xFFFF) {
                    b = t->hier[b][2];
                }
            } else {
                b = 0xFFFF;
            }
        }
    }
}

MatF anim_blend_id = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

/* Same blending animation p at frame `pframe` into a at `frame` by w. */
void anim_blend(Tgmt *a, TmsSkel *t, Mat4 *bones, float frame, Tgmt *p, float pframe, float w, AnimUpd *u)
{
    unsigned short b = t->root;
    MatF id = anim_blend_id;

    while (b != 0xFFFF) {
        unsigned short *h = t->hier[b];
        unsigned short *ch = a->chan[b];
        unsigned short *pch = p->chan[b];
        Mat4 *parent;
        Mat4 *out = &bones[b];
        Vec4 va;
        Vec4 vb;
        Vec4 v;
        MatF tm;
        Vec4 qa;
        Vec4 qb;
        Vec4 q;
        Mat4 r;

        if (h[0] != 0xFFFF) {
            parent = &bones[h[0]];
        } else {
            parent = (Mat4 *)&id;
        }
        if ((a->flags & 2) == 2) {
            parent = (Mat4 *)&id;
        }
        if (ch[0] != 0xFFFF) {
            AnimTrack *tr = &a->tracks[ch[0]];
            AnimTrack *ptr = &p->tracks[pch[0]];

            tm = id;
            va.x = keyframe_eval(&tr[0], frame);
            va.y = keyframe_eval(&tr[1], frame);
            va.z = keyframe_eval(&tr[2], frame);
            va.w = 1.0f;
            vb.x = keyframe_eval(&ptr[0], pframe);
            vb.y = keyframe_eval(&ptr[1], pframe);
            vb.z = keyframe_eval(&ptr[2], pframe);
            vb.w = 1.0f;
            vec3_lerp_w(&v, &vb, &va, w);
            tm.x = v.x;
            tm.y = v.y;
            tm.z = v.z;
            tm.w = v.w;
            sceVfpuMatrix4Mul(out, parent, (Mat4 *)&tm);
        } else {
            *out = *parent;
        }
        if (ch[1] == 0xFFFF) {
            sceVfpuQuaternionUnit(&qa);
        } else {
            tgChanQuat_Evaluate(&qa, a, &a->rtracks[ch[1]], frame);
        }
        if (pch[1] == 0xFFFF) {
            sceVfpuQuaternionUnit(&qb);
        } else {
            tgChanQuat_Evaluate(&qb, p, &p->rtracks[pch[1]], pframe);
        }
        sceVfpuQuaternionSlerp(&q, &qb, &qa, w);
        sceVfpuQuaternionToMatrix(&r, &q);
        sceVfpuMatrix4Mul(out, out, &r);
        if (ch[2] != 0xFFFF) {
            AnimTrack *tr = &a->tracks[ch[2]];
            AnimTrack *ptr = &p->tracks[pch[2]];
            Vec4 sa;
            Vec4 sb;
            Vec4 s;

            sa.x = keyframe_eval(&tr[0], frame);
            sa.y = keyframe_eval(&tr[1], frame);
            sa.z = keyframe_eval(&tr[2], frame);
            sb.x = keyframe_eval(&ptr[0], pframe);
            sb.y = keyframe_eval(&ptr[1], pframe);
            sb.z = keyframe_eval(&ptr[2], pframe);
            vec3_lerp_w(&s, &sb, &sa, w);
            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[0], (Vec4 *)&out->m[0], s.x);
            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[4], (Vec4 *)&out->m[4], s.y);
            sceVfpuVector4ScaleXYZ((Vec4 *)&out->m[8], (Vec4 *)&out->m[8], s.z);
        }
        if (u != 0 && u->bone != 0) {
            u->bone(b, out, u);
        }
        if (h[1] != 0xFFFF) {
            b = h[1];
        } else if (h[2] != 0xFFFF) {
            b = h[2];
        } else {
            b = h[0];
            if (b != 0xFFFF) {
                while (b != 0xFFFF && t->hier[b][2] == 0xFFFF) {
                    b = t->hier[b][0];
                }
                if (b != 0xFFFF) {
                    b = t->hier[b][2];
                }
            } else {
                b = 0xFFFF;
            }
        }
    }
}

float l_tgChannel_EvaluateBezierCurve(float p0, float p1, float p2, float p3, float s)
{
    float s2 = s * s;
    float r = 1.0f - s;
    float r2 = r * r;
    float r3 = r2 * r;
    float s3 = s2 * s;

    return s3 * p3 + (3.0f * r * s2 * p2 + (r3 * p0 + 3.0f * r2 * s * p1));
}

/* Cubic Bezier between keys a and b. */
float l_tgChannel_EvaluateBezierCurve_Key(float t, AnimKey *a, AnimKey *b)
{
    return l_tgChannel_EvaluateBezierCurve(a->v, a->out, a->in, b->v, (t - (float)a->t) / (float)(b->t - a->t));
}

float keyframe_eval(AnimTrack *tr, float t)
{
    AnimKey *k = tr->keys;
    int n = tr->n;
    int lo;
    int hi;

    if (n == 0) {
        return 0.0f;
    }
    if (n == 1) {
        return k[0].v;
    }
    if (t <= (float)k[0].t) {
        return k[0].v;
    }
    if (t >= (float)k[n - 1].t) {
        return k[n - 1].v;
    }
    lo = 0;
    hi = n - 1;
    while (hi - lo > 1) {
        int mid = lo + (hi - lo) / 2;

        if (t <= (float)k[mid].t) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    return l_tgChannel_EvaluateBezierCurve_Key(t, &k[lo], &k[hi]);
}

void tgChanQuat_Evaluate(Vec4 *out, Tgmt *a, RotTrack *tr, float t)
{
    unsigned int *times = &a->rtimes[tr->first];
    Vec4 *v = &((Vec4 *)a->rvals)[tr->first];
    int n;
    int lo;
    int hi;

    if ((a->flags & 4) == 4) {
        ltgChanQuat_EvaluateShort(t, out, a, tr);
        return;
    }
    n = tr->n;
    if (n == 0) {
        *out = (Vec4){ 0.0f, 0.0f, 0.0f, 1.0f };
        return;
    }
    if (n == 1) {
        *out = v[0];
        return;
    }
    if (t <= (float)times[0]) {
        *out = v[0];
        return;
    }
    if (t >= (float)times[n - 1]) {
        *out = v[n - 1];
        return;
    }
    lo = 0;
    hi = n - 1;
    while (hi - lo > 1) {
        int mid = lo + (hi - lo) / 2;

        if (t <= (float)times[mid]) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    sceVfpuQuaternionSlerp(out, &v[lo], &v[hi], (t - (float)times[lo]) / (float)(times[hi] - times[lo]));
    sceVfpuQuaternionNormalize(out, out);
}

Vec4 anim_quat_id = { 0.0f, 0.0f, 0.0f, 1.0f };

void ltgChanQuat_EvaluateShort(float t, Vec4 *out, Tgmt *a, RotTrack *tr)
{
    unsigned int *times = &a->rtimes[tr->first];
    short *v = &((short *)a->rvals)[tr->first * 4];
    int n = tr->n;
    int lo;
    int hi;
    Vec4 q0;
    Vec4 q1;
    Vec4 id;

    if (n == 0) {
        id = anim_quat_id;
        *out = id;
    } else if (n == 1) {
        out->x = v[0] / 32760.0f;
        out->y = v[1] / 32760.0f;
        out->z = v[2] / 32760.0f;
        out->w = v[3] / 32760.0f;
    } else if (t <= (float)times[0]) {
        out->x = v[0] / 32760.0f;
        out->y = v[1] / 32760.0f;
        out->z = v[2] / 32760.0f;
        out->w = v[3] / 32760.0f;
    } else if (t >= (float)times[n - 1]) {
        v += (n - 1) * 4;
        out->x = v[0] / 32760.0f;
        out->y = v[1] / 32760.0f;
        out->z = v[2] / 32760.0f;
        out->w = v[3] / 32760.0f;
    } else {
        float f;

        lo = 0;
        hi = n - 1;
        while (hi - lo > 1) {
            int mid = lo + (hi - lo) / 2;

            if (t <= (float)times[mid]) {
                hi = mid;
            } else {
                lo = mid;
            }
        }
        f = (t - (float)times[lo]) / (float)(times[hi] - times[lo]);
        q0.x = v[lo * 4 + 0] / 32760.0f;
        q0.y = v[lo * 4 + 1] / 32760.0f;
        q0.z = v[lo * 4 + 2] / 32760.0f;
        q0.w = v[lo * 4 + 3] / 32760.0f;
        q1.x = v[hi * 4 + 0] / 32760.0f;
        q1.y = v[hi * 4 + 1] / 32760.0f;
        q1.z = v[hi * 4 + 2] / 32760.0f;
        q1.w = v[hi * 4 + 3] / 32760.0f;
        sceVfpuQuaternionSlerp(out, &q0, &q1, f);
        sceVfpuQuaternionNormalize(out, out);
    }
}
