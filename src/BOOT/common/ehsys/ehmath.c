// @range 0x088390C4-0x08839A8C
// @data 0x088EE010-0x088EE050
// @pool-eu 0x08872FB8
/* original file: common\ehsys\ehmath.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was transform.c */
/* Cubic splines through key positions: the second-derivative terms of a natural spline (a
   tridiagonal system solved forward into a work buffer and back into `d`), open or cyclic over a
   ring of `ring` keys, and the evaluation of the curve at a fractional key index. Vectors keep
   w = 1. */
#include "psp.h"
#include "allegrex.h"

typedef struct Vec4 {
    float x, y, z, w;
} Vec4;

extern Vec4 lEhMath_SplineWork[64];          /* 0x08905110: gamma[32], then delta[32] */

/* Diagonal and numerator of the tridiagonal system (one pair per solver), copied into the loop locals. */
Vec4 spline_four = { 4.0f, 4.0f, 4.0f, 0.0f };
Vec4 spline_one = { 1.0f, 1.0f, 1.0f, 0.0f };
Vec4 spline_ring_four = { 4.0f, 4.0f, 4.0f, 0.0f };
Vec4 spline_ring_one = { 1.0f, 1.0f, 1.0f, 0.0f };

void sceVfpuVector3PositiveZero(Vec4 *v);
void sceVfpuVector4PositiveZero(Vec4 *v);
Vec4 *sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4SubXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4MulXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4DivXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4ScaleXYZ(Vec4 *out, Vec4 *a, float s);
#ifdef __MWERKS__
Vec4 *vec3_lerp_w(float t, Vec4 *out, Vec4 *a, Vec4 *b);
#else
Vec4 *vec3_lerp_w(Vec4 *out, Vec4 *a, Vec4 *b, float t);
#define vec3_lerp_w(t, out, a, b) vec3_lerp_w(out, a, b, t) /* port: argument order of the definition */
#endif

/* Second-derivative terms `d` of the spline through the `n` keys `p`. Returns n (0 when n < 0). The
   byte-offset forms of the work-buffer addresses give the original's separate induction pointers. */
int EhMath_Spline_Prepare(Vec4 *d, Vec4 *p, int n)
{
    Vec4 v;
    Vec4 t;
    Vec4 b;
    Vec4 *w = lEhMath_SplineWork;
    int i;

    if (n < 3) {
        switch (n) {
        case 1:
            sceVfpuVector3PositiveZero(d);
            d[0].w = 1.0f;
            return 1;
        case 2:
            sceVfpuVector3PositiveZero(d);
            sceVfpuVector3PositiveZero(d + 1);
            d[0].w = 1.0f;
            d[1].w = 1.0f;
            return 2;
        default:
            return 0;
        }
    }
    sceVfpuVector4PositiveZero(&w[0]);
    sceVfpuVector4PositiveZero(&w[32]);
    for (i = 1; i < n - 1; i++) {
        Vec4 four = spline_four;

        sceVfpuVector4SubXYZ(&t, &four, &w[i - 1]);
        {
            Vec4 one = spline_one;

            sceVfpuVector4DivXYZ(&w[i], &one, &t);
        }
        sceVfpuVector4ScaleXYZ(&v, &p[i], 2.0f);
        sceVfpuVector4SubXYZ(&v, &p[i + 1], &v);
        sceVfpuVector4AddXYZ(&v, &v, &p[i - 1]);
        sceVfpuVector4ScaleXYZ(&v, &v, 3.0f);
        sceVfpuVector4SubXYZ(&v, &v, (Vec4 *)((char *)w + ((i - 1) << 4) + 512));
        sceVfpuVector4MulXYZ(&w[i] + 32, &v, (Vec4 *)((char *)w + (i << 4)));
    }
    sceVfpuVector4PositiveZero(&d[n - 1]);
    d[n - 1].w = 1.0f;
    for (i = n - 2; i >= 0; i--) {
        sceVfpuVector4MulXYZ(&b, &w[i], &d[i + 1]);
        sceVfpuVector4SubXYZ(&d[i], (Vec4 *)((char *)w + (i << 4) + 512), &b);
        d[i].w = 1.0f;
    }
    return n;
}

/* Point of the spline at key index `t` (clamped to the last segment). */
void EhMath_Spline_Interp(float t, Vec4 *out, Vec4 *p, Vec4 *d, int n)
{
    Vec4 c;
    Vec4 b;
    Vec4 a;
    int k;
    float f2;
    float f;

    if (n < 3) {
        switch (n) {
        case 1:
            *out = *p;
            break;
        case 2:
            vec3_lerp_w(t, out, p, p + 1);
            out->w = 1.0f;
            break;
        default:
            sceVfpuVector4PositiveZero(out);
            out->w = 1.0f;
            break;
        }
    } else {
        k = ALLEGREX_MIN((int)t, n - 1);
        f = t - k;
        f2 = f * f;
        sceVfpuVector4ScaleXYZ(&c, &d[k], 2.0f);
        sceVfpuVector4AddXYZ(&c, &c, &d[k + 1]);
        sceVfpuVector4ScaleXYZ(&c, &c, 1.0f / 3.0f);
        sceVfpuVector4SubXYZ(&c, &p[k + 1], &c);
        sceVfpuVector4SubXYZ(&b, &c, &p[k]);
        sceVfpuVector4SubXYZ(&c, &d[k + 1], &d[k]);
        sceVfpuVector4ScaleXYZ(&a, &c, 1.0f / 3.0f);
        sceVfpuVector4ScaleXYZ(&b, &b, f);
        sceVfpuVector4ScaleXYZ(&c, &d[k], f2);
        sceVfpuVector4ScaleXYZ(&a, &a, f2 * f);
        sceVfpuVector4AddXYZ(out, &p[k], &b);
        sceVfpuVector4AddXYZ(out, out, &c);
        sceVfpuVector4AddXYZ(out, out, &a);
        out->w = 1.0f;
    }
}

/* EhMath_Spline_Prepare over `n` keys of a ring of `ring`, starting at key `start`. The byte-offset forms of the
   work-buffer addresses keep mwcc from sharing w + i*16 between the calls, as the original does. */
int EhMath_Spline_Prepare_RingBuffer(Vec4 *d, Vec4 *p, int start, int ring, int n)
{
    Vec4 v;
    Vec4 t;
    Vec4 b;
    Vec4 *w = lEhMath_SplineWork;
    int i;
    int k;
    int prev;
    int cur;
    int next;

    start %= ring;
    if (n < 3) {
        switch (n) {
        case 1:
            sceVfpuVector3PositiveZero(&d[start]);
            d[start].w = 1.0f;
            return 1;
        case 2:
            k = (start + 1) % ring;
            sceVfpuVector3PositiveZero(&d[start]);
            sceVfpuVector3PositiveZero(&d[k]);
            d[start].w = 1.0f;
            d[k].w = 1.0f;
            return 2;
        default:
            return 0;
        }
    }
    {
        Vec4 *ws = &w[start];

        sceVfpuVector4PositiveZero(ws);
        sceVfpuVector4PositiveZero(ws + 32);
    }
    for (i = 1; i < n - 1; i++) {
        k = start + i;
        cur = k % ring;
        next = (k + 1) % ring;
        prev = (k - 1) % ring;
        {
            Vec4 four;

            four = spline_ring_four;
            sceVfpuVector4SubXYZ(&t, &four, &w[prev]);
        }
        {
            Vec4 one;

            one = spline_ring_one;
            sceVfpuVector4DivXYZ(&w[cur], &one, &t);
        }
        sceVfpuVector4ScaleXYZ(&v, &p[cur], 2.0f);
        sceVfpuVector4SubXYZ(&v, &p[next], &v);
        sceVfpuVector4AddXYZ(&v, &v, &p[prev]);
        sceVfpuVector4ScaleXYZ(&v, &v, 3.0f);
        sceVfpuVector4SubXYZ(&v, &v, (Vec4 *)((char *)w + (prev << 4) + 512));
        sceVfpuVector4MulXYZ(&w[cur] + 32, &v, (Vec4 *)((char *)w + (cur << 4)));
    }
    k = (start + ring + n - 1) % ring;
    sceVfpuVector4PositiveZero(&d[k]);
    d[k].w = 1.0f;
    for (i = n - 2; i >= 0; i--) {
        cur = (start + i) % ring;
        next = (start + i + 1) % ring;
        sceVfpuVector4MulXYZ(&b, &w[cur], &d[next]);
        sceVfpuVector4SubXYZ(&d[cur], (Vec4 *)((char *)w + (cur << 4) + 512), &b);
        d[cur].w = 1.0f;
    }
    return n;
}

/* EhMath_Spline_Interp over a ring of `ring` keys starting at `start`. */
void EhMath_Spline_Interp_RingBuffer(float t, Vec4 *out, Vec4 *p, Vec4 *d, int start, int ring, int n)
{
    Vec4 c;
    Vec4 b;
    Vec4 a;
    int k;
    int k1;
    float f2;
    float f;

    start %= ring;
    if (n < 3) {
        switch (n) {
        case 1:
            *out = *p;
            break;
        case 2:
            k = (start + 1) % ring;
            vec3_lerp_w(t, out, &p[start], &p[k]);
            out->w = 1.0f;
            break;
        default:
            sceVfpuVector4PositiveZero(out);
            out->w = 1.0f;
            break;
        }
    } else {
        k = ALLEGREX_MIN((int)t, n - 1);
        k1 = (start + k + 1) % ring;
        f = t - k;
        f2 = f * f;
        ring = (start + k) % ring;
        sceVfpuVector4ScaleXYZ(&c, &d[ring], 2.0f);
        sceVfpuVector4AddXYZ(&c, &c, &d[k1]);
        sceVfpuVector4ScaleXYZ(&c, &c, 1.0f / 3.0f);
        sceVfpuVector4SubXYZ(&c, &p[k1], &c);
        sceVfpuVector4SubXYZ(&b, &c, &p[ring]);
        sceVfpuVector4SubXYZ(&c, &d[k1], &d[ring]);
        sceVfpuVector4ScaleXYZ(&a, &c, 1.0f / 3.0f);
        sceVfpuVector4ScaleXYZ(&b, &b, f);
        sceVfpuVector4ScaleXYZ(&c, &d[ring], f2);
        sceVfpuVector4ScaleXYZ(&a, &a, f2 * f);
        sceVfpuVector4AddXYZ(out, &p[ring], &b);
        sceVfpuVector4AddXYZ(out, out, &c);
        sceVfpuVector4AddXYZ(out, out, &a);
        out->w = 1.0f;
    }
}
