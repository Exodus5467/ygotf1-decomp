// @range 0x08814F58-0x08817DD4
// @rodata 0x0881C29C-0x0881C2B8
/* Shine of the rare cards when they turn to the camera in the opened pack: a light bar sweeping
   over the card (rare), and the larger effects of the super/ultra rares; GE state and matrix
   helpers of the effect. */
#include "libshop.h"

typedef struct ShopGlowVtx {    /* GE vertex: 8888 color, float xyz (0x99C with 8-bit indices) */
    unsigned int color;
    float x, y, z;
} ShopGlowVtx;

typedef struct ShopGlowBar {    /* shop_glow_bar 0x08F98C50 */
    ShopGlowVtx v[2][3];        /* +0x00 two columns: top, middle (alpha), bottom */
    unsigned char idx[2][2];    /* +0x60 strip indices 0, 1, 3, 4 */
    Vec4 corner[2];             /* +0x70 card corners, the scissor box */
} ShopGlowBar;

typedef struct ShopGlowRare {   /* shop_glow_rare_st 0x08F98C40 */
    int t;                      /* sweep time */
    int done;                   /* the sweep ended */
    int wait;                   /* time after the sweep */
} ShopGlowRare;

typedef struct ShopGlowUv {     /* GE vertex 0x183: float uv, float xyz */
    float u, v;
    float x, y, z;
} ShopGlowUv;

typedef struct ShopGlowFanVtx { /* GE vertex 0x19F: float uv, 8888 color, float xyz */
    float u, v;
    unsigned int color;
    float x, y, z;
} ShopGlowFanVtx;

typedef struct ShopGlowOrb {    /* light orb rising around the card */
    unsigned int flags;         /* 1 alive */
    int t;
    unsigned int alpha;
    float ang[2];               /* +0x0C angle of each of the two halves */
    float rad[2];               /* +0x14 radius wobble */
    Vec4 pos[2];                /* +0x20 */
} ShopGlowOrb;

typedef struct ShopGlowSpark {  /* spark left behind by an orb */
    unsigned int flags;         /* 1 alive */
    int t;
    unsigned int alpha;
    int kind;                   /* +0x0C sprite of the sheet */
    Vec4 pos;                   /* +0x10 */
    Vec4 vel;                   /* +0x20 */
} ShopGlowSpark;

typedef struct ShopGlowSparks {
    int next;                   /* ring cursor */
    ShopGlowSpark s[6];         /* +0x10 */
} ShopGlowSparks;

typedef struct ShopGlowSuper {  /* shop_glow_super_st 0x08F91170 */
    int t;
    int done;
    int wait;
    ShopGlowUv halo[4];         /* +0x0C card-sized quad, drawn 8 times scaled up */
    int next;                   /* +0x5C next orb */
    ShopGlowFanVtx fan[6];      /* +0x60 orb: triangle fan */
    ShopGlowOrb orb[24];        /* +0xF0 */
    ShopGlowUv spark_uv_a[8][2];        /* +0x6F0 sprite sheet 4 x 2 */
    ShopGlowSparks spark_a[24][2];      /* +0x830 */
    ShopGlowUv spark_uv_b[4][2];        /* +0x4130 sprite sheet 2 x 2 */
    ShopGlowSparks spark_b[24][2];      /* +0x41D0 */
} ShopGlowSuper;

typedef struct ShopGlowBurst {  /* burst of 16 sparks out of the card */
    unsigned int flags;         /* 1 alive */
    int t;
    int kind[16];               /* +0x08 sprite of the sheet */
    Vec4 dir[16];               /* +0x50 */
} ShopGlowBurst;

typedef struct ShopGlowRay {    /* fan of 16 light rays */
    unsigned int flags;         /* 1 alive */
    int t;
    int kind[16];               /* +0x08 */
    float ang[16];              /* +0x48 */
} ShopGlowRay;

typedef struct ShopGlowMaskVtx {        /* GE vertex 0x800100: s16 xyz, screen coordinates */
    short x, y;
    unsigned short z;
} ShopGlowMaskVtx;

typedef struct ShopGlowUltra {  /* shop_glow_ultra_st 0x08F8EF30 */
    int t;
    int done;
    int wait;
    ShopGlowUv halo[4];         /* +0x0C */
    ShopGlowFanVtx fan[6];      /* +0x5C flash at the card center */
    int next_burst;             /* +0xEC */
    ShopGlowUv spark_uv[8][2];  /* +0xF0 sprite sheet 4 x 2 */
    ShopGlowBurst burst[16];    /* +0x230 */
    ShopGlowMaskVtx mask[2];    /* +0x1730 card rectangle on screen */
    int next_ray;               /* +0x173C */
    ShopGlowUv ray_uv[8][4];    /* +0x1740 */
    ShopGlowRay ray[16];        /* +0x19C0 */
} ShopGlowUltra;

extern ShopGlowBar shop_glow_bar_st;
extern ShopGlowRare shop_glow_rare_st;
extern ShopGlowSuper shop_glow_super_st;
extern ShopGlowUltra shop_glow_ultra_st;

typedef struct RandSeed {       /* BOOT rand3_seeds entry, 12 bytes (variable imports, 0 in the relocated ELF) */
    unsigned int lcg;           /* x * 0x41C64E6D + 0x3039 */
    unsigned int b, c;
} RandSeed;
extern int gEhMath_nRandIndex;
extern RandSeed rand3_seeds[];
#define GLOW_RAND(r) ((r)->lcg *= 0x41C64E6D, (r)->lcg += 0x3039, (int)((r)->lcg >> 16 & 0x7FFF))

unsigned int *EhPckt_GuAmbient(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuDepthMask(unsigned int *list, int mask);
unsigned int *EhPckt_GuLightMode(unsigned int *list, int mode);
unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular);
unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int comps);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
unsigned int *dl_tex_scale(unsigned int *list, float u, float v); /* args in a0, f12, f13 either way */
#else
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
Mat4 *sceVfpuMatrix4Transpose(Mat4 *out, Mat4 *m);
Mat4 *sceVfpuMatrix4Copy(Mat4 *out, Mat4 *m);
void sceVfpuMatrix4Mul(Mat4 *r, Mat4 *a, Mat4 *b);
void EhGum_StoreMatrix(Mat4 *m);
Vec4 *sceVfpuVector4Set(Vec4 *out, float x, float y, float z, float w);
Mat4 *sceVfpuMatrix4Unit(Mat4 *out);
void sceVfpuMatrix4Transform(Vec4 *out, Mat4 *m, Vec4 *v);
unsigned int *EhPckt_GuTexMapMode(unsigned int *list, int mode, int a, int b);
unsigned int *EhGumPckt_DrawArray(unsigned int *list, int prim, int vtype, int count, void *indices, void *vertices);
void EhGum_Scale(float *v);
void EhGum_Translate(float *v);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadMatrix(Mat4 *m);
void EhGum_RotateZ(float a);
Mat4 *mat4_mul_rot_y(Mat4 *out, Mat4 *m, float a);
float cosf(float x);
float sinf(float x);
void EhGum_LoadIdentity(void);
void EhGum_MultMatrix(Mat4 *m);
Vec4 *sceVfpuVector4Copy(Vec4 *out, Vec4 *v);
Vec4 *sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4ScaleXYZ(Vec4 *out, Vec4 *a, float s);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
float sceVfpuScalarRound(float x);
float sceVfpuScalarSqrt(float x);
float sceVfpuScalarAtan2(float y, float x);

void shop_glow_view_rot(Mat4 *out);
void shop_glow_rot_only(Mat4 *out, Mat4 *m);
void shop_glow_mvp(Mat4 *out);
static float shop_glow_ratio(int t, int max);
static float shop_glow_ratio_inv(int t, int max);
void shop_glow_draw_bar(int first, Mat4 *m, int t, int max, int r, int g, int b, int a);
int shop_glow_rare(int t, Mat4 *m, unsigned short speed, void *vram);
int shop_glow_super(int t, Mat4 *m, unsigned short speed, void *vram);
int shop_glow_ultra(int t, Mat4 *m, unsigned short speed, void *vram);

void shop_glow_ge_state(int layer)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    list = EhPckt_GuEnable(list, 0);
    list = EhPckt_GuDisable(list, 2);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 5);
    list = EhPckt_GuDisable(list, 6);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuEnable(list, 10);
    list = EhPckt_GuDisable(list, 11);
    list = EhPckt_GuDisable(list, 12);
    list = EhPckt_GuDisable(list, 13);
    list = EhPckt_GuDisable(list, 14);
    list = EhPckt_GuDisable(list, 15);
    list = EhPckt_GuEnable(list, 16);
    list = EhPckt_GuDisable(list, 17);
    list = EhPckt_GuDisable(list, 18);
    list = EhPckt_GuDisable(list, 19);
    list = EhPckt_GuDisable(list, 20);
    list = EhPckt_GuDisable(list, 21);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuLightMode(list, 0);
    list = EhPckt_GuAmbient(list, 0);
    list = EhPckt_GuModelColor(list, 0, 0, 0, 0);
    list = EhPckt_GuColorMaterial(list, 7);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuTexMapMode(list, 0, 0, 0);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(list, 1.0f, 1.0f);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDepthFunc(list, 7);
    EhPckt_Close(list);
}

unsigned int *shop_glow_tex(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFilter(list, min, mag);
        list = EhPckt_GuTexFunc(list, func, comp);
        list = EhPckt_GuTexWrap(list, wrap_u, wrap_v);
        return dl_tex_offset(list, 0.0f, 0.0f);
    }
    return EhPckt_GuDisable(list, 9);
}

unsigned int *shop_glow_depth(unsigned int *list, int on, int mask)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 1);
        return EhPckt_GuDepthMask(list, mask);
    }
    return EhPckt_GuDisable(list, 1);
}

unsigned int *shop_glow_blend(unsigned int *list, int on, int op, int src, int dst, unsigned int sfix, unsigned int dfix)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 4);
        return EhPckt_GuBlendFunc(list, op, src, dst, sfix, dfix);
    }
    return EhPckt_GuDisable(list, 4);
}

void *shop_glow_set_res(unsigned int *list, int id)
{
    return EhGimPckt_SetTextureSimple(list, shop_res_get(id));
}

/* rotation part of the view matrix, inverted */
void shop_glow_view_rot(Mat4 *out)
{
    Mat4 m, view;

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&view);
    EhGum_MatrixMode(2);
    sceVfpuMatrix4Transpose(&m, &view);
    shop_glow_rot_only(&m, &m);
    sceVfpuMatrix4Copy(out, &m);
}

void shop_glow_scale(float x, float y, float z)
{
    Vec3 v = { 0 };

    v.x = x;
    v.y = y;
    v.z = z;
    EhGum_Scale(&v.x);
}

void shop_glow_translate(float x, float y, float z)
{
    Vec3 v = { 0 };

    v.x = x;
    v.y = y;
    v.z = z;
    EhGum_Translate(&v.x);
}

/* projection * view * model */
void shop_glow_mvp(Mat4 *out)
{
    Mat4 model, view, proj, r;

    EhGum_MatrixMode(2);
    EhGum_StoreMatrix(&model);
    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&view);
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(&proj);
    sceVfpuMatrix4Mul(&r, &view, &model);
    sceVfpuMatrix4Mul(&r, &proj, &r);
    EhGum_MatrixMode(2);
    sceVfpuMatrix4Copy(out, &r);
}

/* drops the translation */
void shop_glow_rot_only(Mat4 *out, Mat4 *m)
{
    Mat4 t;

    sceVfpuMatrix4Copy(&t, m);
    sceVfpuVector4Set((Vec4 *)&t.m[12], 0.0f, 0.0f, 0.0f, 1.0f);
    t.m[3] = 0.0f;
    t.m[7] = 0.0f;
    t.m[11] = 0.0f;
    sceVfpuMatrix4Copy(out, &t);
}

static float shop_glow_ratio(int t, int max)
{
    if (t < 0)
        t = 0;
    if (t > max)
        t = max;
    return (float)t / (float)max;
}

static float shop_glow_ratio_inv(int t, int max)
{
    return 1.0f - shop_glow_ratio(t, max);
}

float shop_glow_ease(int t, int max, int n)
{
    float f;
    int i;

    if (t < 0)
        t = 0;
    if (t > max)
        t = max;
    f = 1.0f - (float)t / (float)max;
    for (i = 0; i < n; i++)
        f = cosf((1.0f - f) * 1.5707964f);
    return f;
}

/* 0 common, 1-2 rare, 3 super rare, 4-6 ultra/ultimate/secret; 1 once the effect is over */
int shop_card_glow(int t, Mat4 *m, unsigned short rarity, unsigned short speed, void *vram)
{
    int r;

    switch (rarity) {
    case 0:
        r = 1;
        break;
    case 1:
    case 2:
        return shop_glow_rare(t, m, speed, vram);
    case 3:
        r = shop_glow_super(t, m, speed, vram);
        break;
    case 4:
    case 5:
    case 6:
        r = shop_glow_ultra(t, m, speed, vram);
        break;
    default:
        r = 1;
        break;
    }
    return r;
}

/* the light bar sweeping over the card */
void shop_glow_draw_bar(int first, Mat4 *m, int t, int max, int r, int g, int b, int a)
{
    ShopGlowBar *bar = &shop_glow_bar_st;
    float w = 5.378f;           /* card size */
    float h = 7.634f;
    float one = 1.0f;
    unsigned int *list;
    Vec4 scr[2];
    Mat4 mvp;
    float ang, len;
    int i, j, k;

    if (t > max)
        t = max;
    if (first == 1) {
        unsigned int c, ca;
        float x;

        memset(bar, 0, sizeof(ShopGlowBar));
        ca = r | (g << 8 | (a << 24 | b << 16));
        c = r | (b << 16 | g << 8);
        for (i = 0; i < 2; i++) {
            x = -h + h * 2.0f * i;
            bar->v[i][0].color = c;
            bar->v[i][0].x = x;
            bar->v[i][0].y = one;
            bar->v[i][0].z = 0.0f;
            bar->v[i][1].color = ca;
            bar->v[i][1].x = x;
            bar->v[i][1].y = 0.5f * -one;
            bar->v[i][1].z = 0.0f;
            bar->v[i][2].color = c;
            bar->v[i][2].x = x;
            bar->v[i][2].y = -one;
            bar->v[i][2].z = 0.0f;
            bar->idx[i][0] = i * 3;
            bar->idx[i][1] = i * 3 + 1;
        }
        sceVfpuVector4Set(&bar->corner[0], -(w / 2.0f), h / 2.0f, 0.0f, one);
        sceVfpuVector4Set(&bar->corner[1], w / 2.0f, -(h / 2.0f), 0.0f, one);
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 0, 1, 1, 0, 1, 1, 1);
    list = shop_glow_depth(list, 0, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(m);
    shop_glow_mvp(&mvp);
    for (j = 0; j < 2; j++) {
        sceVfpuMatrix4Transform(&scr[j], &mvp, &bar->corner[j]);
        scr[j].x = sceVfpuScalarRound(2048.0f + 240.0f * scr[j].x / scr[j].w - 1808.0f);
        scr[j].y = sceVfpuScalarRound(2048.0f + -136.0f * scr[j].y / scr[j].w - 1912.0f);
    }
    list = EhPckt_GuScissor(list, scr[0].x, scr[0].y, scr[1].x - scr[0].x, scr[1].y - scr[0].y);
    list = EhPckt_GuEnable(list, 2);
    ang = 1.5707964f - sceVfpuScalarAtan2(h, w);
    len = (sceVfpuScalarSqrt(h * h + w * w) / 2.0f + 1.0f) * (-1.0f + 2.0f * shop_glow_ratio(t, max));
    EhGum_RotateZ(ang);
    shop_glow_translate(0.0f, len, 0.0f);
    list = EhPckt_GuAmbient(list, -1);
    for (k = 0; k < 2; k++)
        list = EhGumPckt_DrawArray(list, 4, 0x99C, 4, bar->idx, &bar->v[0][k]);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuDisable(list, 2);
    EhGum_PopMatrix();
    EhPckt_Close(list);
}

/* rare: one sweep, then a short wait */
int shop_glow_rare(int t, Mat4 *m, unsigned short speed, void *vram)
{
    ShopGlowRare *g = &shop_glow_rare_st;
    int first = t == 0;
    Mat4 view, rot;

    if (first == 1)
        memset(g, 0, sizeof(ShopGlowRare));
    if (g->done == 1) {
        g->wait += speed;
        return g->wait >= 24;
    }
    shop_glow_ge_state(3);
    shop_glow_view_rot(&view);
    shop_glow_ratio(g->t, 8);
    shop_glow_ratio_inv(g->t - 7, 1);
    sceVfpuMatrix4Unit(&rot);
    mat4_mul_rot_y(&rot, &rot, 3.14159274f);
    sceVfpuMatrix4Mul(&rot, m, &rot);
    shop_glow_draw_bar(first, &rot, g->t, 8, 0xFF, 0xE1, 0xCD, 200);
    g->t += speed;
    if (g->t >= 8)
        g->done = 1;
    return 0;
}

/* super rare: halo pulsing out of the card, the light bar, orbs rising around the card that leave
   two kinds of sparks */
int shop_glow_super(int t, Mat4 *m, unsigned short speed, void *vram)
{
    int lp8;
    int lp0, lp1, lp2, lp3, lp4, lp5, lp6, lp7;
    ShopGlowSuper *g = &shop_glow_super_st;
    int first = t == 0;
    Mat4 view, rot;
    Vec4 a, b, c;
    float fade_in, fade_out, k, y, ph, f;
    unsigned int *list;
    RandSeed *r;
    int i, j, n;

    if (first == 1)
        memset(g, 0, sizeof(ShopGlowSuper));
    if (g->done == 1) {
        g->wait += speed;
        return g->wait >= 24;
    }
    shop_glow_ge_state(3);
    shop_glow_view_rot(&view);
    fade_in = shop_glow_ratio(g->t, 8);
    fade_out = shop_glow_ratio_inv(g->t - 34, 16);
    sceVfpuMatrix4Unit(&rot);
    mat4_mul_rot_y(&rot, &rot, 3.14159274f);
    sceVfpuMatrix4Mul(&rot, m, &rot);

    /* halo */
    if (first == 1) {
        float w = 2.689f, h = 3.817f;

        g->halo[0].u = 0.0f;
        g->halo[0].v = 0.0f;
        g->halo[0].x = -w;
        g->halo[0].y = h;
        g->halo[0].z = 0.0f;
        g->halo[1].u = 0.0f;
        g->halo[1].v = 0.6015625f;
        g->halo[1].x = -w;
        g->halo[1].y = -h;
        g->halo[1].z = 0.0f;
        g->halo[2].u = 0.84375f;
        g->halo[2].v = 0.0f;
        g->halo[2].x = w;
        g->halo[2].y = h;
        g->halo[2].z = 0.0f;
        g->halo[3].u = 0.84375f;
        g->halo[3].v = 0.6015625f;
        g->halo[3].x = w;
        g->halo[3].y = -h;
        g->halo[3].z = 0.0f;
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 0, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = EhPckt_GuTexImage(list, 0, 128, 256, 128, vram);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&rot);
    list = EhPckt_GuAmbient(list, (unsigned int)(255.0f * fade_in * fade_out) << 24 | 0xFFFFFF);
    for (i = 0; i < 8; i++) {
        k = 1.0f + 0.3f * i / 8.0f;
        EhGum_PushMatrix();
        shop_glow_scale(k, k, 0.0f);
        list = EhPckt_GuColor(list, (8 - i) * 100 / 8 << 24 | 0xFFBE82);
        list = EhGumPckt_DrawArray(list, 4, 0x183, 4, 0, g->halo);
        EhGum_PopMatrix();
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    shop_glow_draw_bar(first, &rot, g->t, 8, 0x82, 0xBE, 0xFF, 200);

    /* orbs */
    if (first == 1) {
        float one = 1.0f;

        g->fan[0].u = 0.5f;
        g->fan[0].v = 0.5f;
        g->fan[0].color = 0xFFFFBE82;
        g->fan[0].x = 0.0f;
        g->fan[0].y = 0.0f;
        g->fan[0].z = 0.0f;
        g->fan[1].u = 0.0f;
        g->fan[1].v = 0.0f;
        g->fan[1].color = 0xFFBE82;
        g->fan[1].x = -one;
        g->fan[1].y = one;
        g->fan[1].z = 0.0f;
        g->fan[2].u = one;
        g->fan[2].v = 0.0f;
        g->fan[2].color = 0xFFBE82;
        g->fan[2].x = one;
        g->fan[2].y = one;
        g->fan[2].z = 0.0f;
        g->fan[3].u = one;
        g->fan[3].v = one;
        g->fan[3].color = 0xFFBE82;
        g->fan[3].x = one;
        g->fan[3].y = -one;
        g->fan[3].z = 0.0f;
        g->fan[4].u = 0.0f;
        g->fan[4].v = one;
        g->fan[4].color = 0xFFBE82;
        g->fan[4].x = -one;
        g->fan[4].y = -one;
        g->fan[4].z = 0.0f;
        g->fan[5] = g->fan[1];
    }
    for (i = 0; i < speed; i++) {
        ShopGlowOrb *o = &g->orb[g->next];

        o->flags |= 1;
        o->t = 0;
        j = 0;
        do {
            r = &rand3_seeds[gEhMath_nRandIndex];
            o->ang[j] = 6.2831855f * ((float)GLOW_RAND(r) / 32767.0f);
            o->rad[j] = 1.5f * ((float)GLOW_RAND(r) / 32767.0f);
        } while (++j < 2);
        if (g->next < 23)
            g->next++;
        else
            g->next = 0;
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 1, 1, 1);
    list = shop_glow_depth(list, 1, 1);
    list = shop_glow_blend(list, 1, 0, 6, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2041);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    for (i = 0; i < 24; i++) {
        ShopGlowOrb *o = &g->orb[i];
        int jb;
        float f;
        unsigned int al;

        if (!(o->flags & 1) == 1)
            continue;
        f = o->t / 24.0f;
        al = fade_out * (fade_in * (255.0f * shop_glow_ratio(o->t, 4) * shop_glow_ratio_inv(o->t - 20, 4)));
        list = EhPckt_GuAmbient(list, al << 24 | 0xFFFFFF);
        ph = 3.14159274f * f;
        o->alpha = al;
        y = 11.0f * f - 5.5f;
        for (jb = 0; jb < 2; jb++) {
            float an = o->ang[jb] + 0.13962634f * o->t;
            float rr = 3.0f + o->rad[jb] * sinf(ph);

            sceVfpuVector4Set(&o->pos[jb], rr * sinf(an), y, 0.5f * (rr * cosf(an)), 1.0f);
            sceVfpuMatrix4Transform(&a, &rot, &o->pos[jb]);
            EhGum_PushMatrix();
            shop_glow_translate(a.x, a.y, a.z);
            EhGum_MultMatrix(&view);
            list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, g->fan);
            EhGum_PopMatrix();
        }
        o->t += speed;
        if (o->t >= 24)
            o->flags &= ~1;
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* small sparks */
    if (first == 1) {
        for (lp0 = 0; lp0 < 8; lp0++) {
            float du = 0.25f, dv = 0.5f, k = 0.3f, u = lp0 % 4 * du, v = lp0 / 4 * dv;

            g->spark_uv_a[lp0][0].u = u;
            g->spark_uv_a[lp0][0].v = v;
            g->spark_uv_a[lp0][0].x = -k;
            g->spark_uv_a[lp0][0].y = k;
            g->spark_uv_a[lp0][0].z = 0.0f;
            g->spark_uv_a[lp0][1].u = u + du;
            g->spark_uv_a[lp0][1].v = v + dv;
            g->spark_uv_a[lp0][1].x = k;
            g->spark_uv_a[lp0][1].y = -k;
            g->spark_uv_a[lp0][1].z = 0.0f;
        }
    }
    for (lp1 = 0; lp1 < 24; lp1++) {
        ShopGlowOrb *o = &g->orb[lp1];
        int jb;

        if (!(o->flags & 1) == 1)
            continue;
        for (jb = 0; jb < 2; jb++) {
            ShopGlowSparks *q = &g->spark_a[lp1][jb];
            ShopGlowSpark *s = &q->s[q->next];
            float an;

            s->flags |= 1;
            s->t = 0;
            s->alpha = o->alpha;
            sceVfpuVector4Copy(&s->pos, &o->pos[jb]);
            r = &rand3_seeds[gEhMath_nRandIndex];
            an = 6.2831855f * ((float)GLOW_RAND(r) / 32767.0f);
            s->kind = GLOW_RAND(r) % 8;
            sceVfpuVector4Set(&s->vel, 0.2f * sinf(an), -1.5f, 0.2f * cosf(an), 1.0f);
            if (q->next < 5)
                q->next++;
            else
                q->next = 0;
        }
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 1, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2040);
    list = EhPckt_GuColor(list, 0xFFFFBE82);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    for (lp2 = 0; lp2 < 24; lp2++) {
        for (lp3 = 0; lp3 < 2; lp3++) {
            ShopGlowSparks *q = &g->spark_a[lp2][lp3];

            for (lp4 = 0; lp4 < 6; lp4++) {
                ShopGlowSpark *s = &q->s[lp4];

                if (!(s->flags & 1) == 1)
                    continue;
                f = s->t / 6.0f;
                list = EhPckt_GuAmbient(list, (unsigned int)(fade_out * (fade_in * ((float)s->alpha * shop_glow_ease(s->t, 6, 1)))) << 24 | 0xFFFFFF);
                sceVfpuVector4Set(&b, s->vel.x, s->vel.y * f, s->vel.z, 1.0f);
                sceVfpuVector4AddXYZ(&b, &b, &s->pos);
                sceVfpuMatrix4Transform(&b, &rot, &b);
                EhGum_PushMatrix();
                shop_glow_translate(b.x, b.y, b.z);
                EhGum_MultMatrix(&view);
                list = EhGumPckt_DrawArray(list, 6, 0x183, 2, 0, g->spark_uv_a[s->kind]);
                EhGum_PopMatrix();
                s->t += speed;
                if (s->t >= 6)
                    s->flags &= ~1;
            }
        }
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* large sparks */
    if (first == 1) {
        for (lp5 = 0; lp5 < 4; lp5++) {
            float du = 0.5f, dv = 0.5f, k = 0.6f, u = lp5 % 2 * du, v = lp5 / 2 * dv;

            g->spark_uv_b[lp5][0].u = u;
            g->spark_uv_b[lp5][0].v = v;
            g->spark_uv_b[lp5][0].x = -k;
            g->spark_uv_b[lp5][0].y = k;
            g->spark_uv_b[lp5][0].z = 0.0f;
            g->spark_uv_b[lp5][1].u = u + du;
            g->spark_uv_b[lp5][1].v = v + dv;
            g->spark_uv_b[lp5][1].x = k;
            g->spark_uv_b[lp5][1].y = -k;
            g->spark_uv_b[lp5][1].z = 0.0f;
        }
    }
    for (lp6 = 0; lp6 < 24; lp6++) {
        ShopGlowOrb *o = &g->orb[lp6];
        int jb;

        if (!(o->flags & 1) == 1)
            continue;
        for (jb = 0; jb < 2; jb++) {
            ShopGlowSparks *q = &g->spark_b[lp6][jb];
            ShopGlowSpark *s = &q->s[q->next];
            float an;

            s->flags |= 1;
            s->t = 0;
            s->alpha = o->alpha;
            sceVfpuVector4Copy(&s->pos, &o->pos[jb]);
            r = &rand3_seeds[gEhMath_nRandIndex];
            an = 6.2831855f * ((float)GLOW_RAND(r) / 32767.0f);
            s->kind = GLOW_RAND(r) % 4;
            sceVfpuVector4Set(&s->vel, 0.3f * sinf(an), -1.5f, 0.3f * cosf(an), 1.0f);
            if (q->next < 5)
                q->next++;
            else
                q->next = 0;
        }
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 1, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2042);
    list = EhPckt_GuColor(list, 0xC8FFBE82);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    for (lp7 = 0; lp7 < 24; lp7++) {
        for (lp8 = 0; lp8 < 2; lp8++) {
            ShopGlowSparks *q = &g->spark_b[lp7][lp8];

            for (n = 0; n < 6; n++) {
                ShopGlowSpark *s = &q->s[n];

                if (!(s->flags & 1) == 1)
                    continue;
                f = s->t / 6.0f;
                list = EhPckt_GuAmbient(list, (unsigned int)(fade_out * (fade_in * ((float)s->alpha * shop_glow_ease(s->t, 6, 1)))) << 24 | 0xFFFFFF);
                sceVfpuVector4Set(&c, s->vel.x, s->vel.y * f, s->vel.z, 1.0f);
                sceVfpuVector4AddXYZ(&c, &c, &s->pos);
                sceVfpuMatrix4Transform(&c, &rot, &c);
                EhGum_PushMatrix();
                shop_glow_translate(c.x, c.y, c.z);
                EhGum_MultMatrix(&view);
                list = EhGumPckt_DrawArray(list, 6, 0x183, 2, 0, g->spark_uv_b[s->kind]);
                EhGum_PopMatrix();
                s->t += speed;
                if (s->t >= 6)
                    s->flags &= ~1;
            }
        }
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    g->t += speed;
    if (g->t >= 50)
        g->done = 1;
    return 0;
}

/* ultra/ultimate/secret rare: halo, light bar, a flash at the card center, bursts of sparks out of
   the card (masked to its rectangle) and fans of rays */
int shop_glow_ultra(int t, Mat4 *m, unsigned short speed, void *vram)
{
    int lp5, lp6;                  /* one counter per loop: the original keeps each in its own $s */
    int lp0, lp1, lp2, lp3, lp4;
    ShopGlowUltra *g = &shop_glow_ultra_st;
    int first = t == 0;
    Mat4 view, rot;
    Vec4 a;
    float fade_in, fade_out, k;
    unsigned int *list;
    unsigned int al;
    RandSeed *r;
    int i, j;

    if (first == 1)
        memset(g, 0, sizeof(ShopGlowUltra));
    if (g->done == 1) {
        g->wait += speed;
        return g->wait >= 24;
    }
    shop_glow_ge_state(3);
    shop_glow_view_rot(&view);
    fade_in = shop_glow_ratio(g->t, 16);
    fade_out = shop_glow_ratio_inv(g->t - 18, 32);
    sceVfpuMatrix4Unit(&rot);
    mat4_mul_rot_y(&rot, &rot, 3.14159274f);
    sceVfpuMatrix4Mul(&rot, m, &rot);

    /* halo */
    if (first == 1) {
        float w = 2.689f, h = 3.817f;

        g->halo[0].u = 0.0f;
        g->halo[0].v = 0.0f;
        g->halo[0].x = -w;
        g->halo[0].y = h;
        g->halo[0].z = 0.0f;
        g->halo[1].u = 0.0f;
        g->halo[1].v = 0.6015625f;
        g->halo[1].x = -w;
        g->halo[1].y = -h;
        g->halo[1].z = 0.0f;
        g->halo[2].u = 0.84375f;
        g->halo[2].v = 0.0f;
        g->halo[2].x = w;
        g->halo[2].y = h;
        g->halo[2].z = 0.0f;
        g->halo[3].u = 0.84375f;
        g->halo[3].v = 0.6015625f;
        g->halo[3].x = w;
        g->halo[3].y = -h;
        g->halo[3].z = 0.0f;
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 0, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = EhPckt_GuTexImage(list, 0, 128, 256, 128, vram);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&rot);
    al = (unsigned int)(255.0f * fade_in * fade_out) << 24 | 0xFFFFFF;
    list = EhPckt_GuAmbient(list, al);
    for (lp0 = 0; lp0 < 8; lp0++) {
        k = 1.0f + 0.3f * lp0 / 8.0f;
        EhGum_PushMatrix();
        shop_glow_scale(k, k, 0.0f);
        list = EhPckt_GuColor(list, (8 - lp0) * 100 / 8 << 24 | 0x6ED2FF);
        list = EhGumPckt_DrawArray(list, 4, 0x183, 4, 0, g->halo);
        EhGum_PopMatrix();
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    shop_glow_draw_bar(first, &rot, g->t, 8, 0xFF, 0xD2, 0x6E, 0xFF);

    /* flash */
    if (first == 1) {
        float six = 6.0f;

        g->fan[0].u = 0.5f;
        g->fan[0].v = 0.5f;
        g->fan[0].color = 0xFF6ED2FF;
        g->fan[0].x = 0.0f;
        g->fan[0].y = 0.0f;
        g->fan[0].z = 0.0f;
        g->fan[1].u = 0.0f;
        g->fan[1].v = 0.0f;
        g->fan[1].color = 0x6ED2FF;
        g->fan[1].x = -six;
        g->fan[1].y = six;
        g->fan[1].z = 0.0f;
        g->fan[2].u = 1.0f;
        g->fan[2].v = 0.0f;
        g->fan[2].color = 0x6ED2FF;
        g->fan[2].x = six;
        g->fan[2].y = six;
        g->fan[2].z = 0.0f;
        g->fan[3].u = 1.0f;
        g->fan[3].v = 1.0f;
        g->fan[3].color = 0x6ED2FF;
        g->fan[3].x = six;
        g->fan[3].y = -six;
        g->fan[3].z = 0.0f;
        g->fan[4].u = 0.0f;
        g->fan[4].v = 1.0f;
        g->fan[4].color = 0x6ED2FF;
        g->fan[4].x = -six;
        g->fan[4].y = -six;
        g->fan[4].z = 0.0f;
        g->fan[5] = g->fan[1];
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 1, 1, 1);
    list = shop_glow_depth(list, 0, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2041);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    shop_glow_translate(rot.m[12], rot.m[13], rot.m[14]);
    EhGum_MultMatrix(&view);
    list = EhPckt_GuAmbient(list, al);
    list = EhGumPckt_DrawArray(list, 5, 0x19F, 6, 0, g->fan);
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* bursts */
    if (first == 1) {
        for (lp1 = 0; lp1 < 8; lp1++) {
            float du = 0.25f, dv = 0.5f, k = 0.3f, u = lp1 % 4 * du, v = lp1 / 4 * dv;

            g->spark_uv[lp1][0].u = u;
            g->spark_uv[lp1][0].v = v;
            g->spark_uv[lp1][0].x = -k;
            g->spark_uv[lp1][0].y = k;
            g->spark_uv[lp1][0].z = 0.0f;
            g->spark_uv[lp1][1].u = u + du;
            g->spark_uv[lp1][1].v = v + dv;
            g->spark_uv[lp1][1].x = k;
            g->spark_uv[lp1][1].y = -k;
            g->spark_uv[lp1][1].z = 0.0f;
        }
    }
    for (lp5 = 0; lp5 < speed; lp5++) {
        ShopGlowBurst *b = &g->burst[g->next_burst];

        b->flags |= 1;
        b->t = 0;
        for (lp2 = 0; lp2 < 16; lp2++) {
            float an, len;

            r = &rand3_seeds[gEhMath_nRandIndex];
            an = 6.2831855f * ((float)GLOW_RAND(r) / 32767.0f);
            len = 1.0f + 5.0f * ((float)GLOW_RAND(r) / 32767.0f);
            b->kind[lp2] = GLOW_RAND(r) % 8;
            sceVfpuVector4Set(&b->dir[lp2], len * sinf(an), len * cosf(an), 0.0f, 1.0f);
        }
        if (g->next_burst < 15)
            g->next_burst++;
        else
            g->next_burst = 0;
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 0, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2040);
    list = EhPckt_GuColor(list, 0xFF6ED2FF);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    for (i = 0; i < 16; i++) {
        ShopGlowBurst *b = &g->burst[i];
        unsigned int ba;
        float sc;

        if (!(b->flags & 1) == 1)
            continue;
        ba = fade_out * (fade_in * (255.0f * sinf(3.14159274f * b->t / 16.0f)));
        sc = 0.7f + 0.3f * shop_glow_ratio(b->t, 16);
        list = EhPckt_GuAmbient(list, ba << 24 | 0xFFFFFF);
        for (j = 0; j < 16; j++) {
            sceVfpuVector4ScaleXYZ(&a, &b->dir[j], sc);
            sceVfpuMatrix4Transform(&a, &rot, &a);
            EhGum_PushMatrix();
            shop_glow_translate(a.x, a.y, a.z);
            EhGum_MultMatrix(&view);
            list = EhGumPckt_DrawArray(list, 6, 0x183, 2, 0, g->spark_uv[b->kind[j]]);
            EhGum_PopMatrix();
        }
        b->t += speed;
        if (b->t >= 16)
            b->flags &= ~1;
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);

    /* the sparks only show over the card: depth mask of its rectangle */
    if (first == 1) {
        float w = 2.689f, h = 3.817f;
        Vec4 scr[2];
        Mat4 mvp __attribute__((aligned(16)));

        sceVfpuVector4Set(&scr[0], -w, h, 0.0f, 1.0f);
        sceVfpuVector4Set(&scr[1], w, -h, 0.0f, 1.0f);
        shop_glow_mvp(&mvp);
        for (lp3 = 0; lp3 < 2; lp3++) {
            sceVfpuMatrix4Transform(&scr[lp3], &mvp, (Vec4 *)((char *)scr + lp3 * 16));
            scr[lp3].x = 2048.0f + 240.0f * scr[lp3].x / scr[lp3].w - 1808.0f;
            scr[lp3].y = 2048.0f + -136.0f * scr[lp3].y / scr[lp3].w - 1912.0f;
            g->mask[lp3].x = scr[lp3].x;
            g->mask[lp3].y = scr[lp3].y;
            g->mask[lp3].z = -1;
        }
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 0, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 1, 0);
    list = shop_glow_blend(list, 1, 0, 2, 3, 0, 0);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuAlphaFunc(list, 7, 0, 0xFF);
    list = EhGumPckt_DrawArray(list, 6, 0x800100, 2, 0, g->mask);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    EhPckt_Close(list);

    /* rays */
    if (first == 1) {
        for (lp4 = 0; lp4 < 8; lp4++) {
            float du = 0.25f, dv = 0.5f, k = 0.3f, z = 10.0f, u = lp4 % 4 * du, v = lp4 / 4 * dv;

            g->ray_uv[lp4][0].u = u;
            g->ray_uv[lp4][0].v = v;
            g->ray_uv[lp4][0].x = -k;
            g->ray_uv[lp4][0].y = 2.0f;
            g->ray_uv[lp4][0].z = -z;
            g->ray_uv[lp4][1].u = u;
            g->ray_uv[lp4][1].v = v + dv;
            g->ray_uv[lp4][1].x = -k;
            g->ray_uv[lp4][1].y = 2.0f;
            g->ray_uv[lp4][1].z = z;
            g->ray_uv[lp4][2].u = u + du;
            g->ray_uv[lp4][2].v = v;
            g->ray_uv[lp4][2].x = k;
            g->ray_uv[lp4][2].y = 2.0f;
            g->ray_uv[lp4][2].z = -z;
            g->ray_uv[lp4][3].u = u + du;
            g->ray_uv[lp4][3].v = v + dv;
            g->ray_uv[lp4][3].x = k;
            g->ray_uv[lp4][3].y = 2.0f;
            g->ray_uv[lp4][3].z = z;
        }
    }
    for (i = 0; i < speed; i++) {
        ShopGlowRay *y = &g->ray[g->next_ray];
        RandSeed *r2;

        y->flags |= 1;
        y->t = 0;
        j = 0;
        do {
            r = &rand3_seeds[gEhMath_nRandIndex];
            y->kind[j] = GLOW_RAND(r) % 8;
            r2 = &rand3_seeds[gEhMath_nRandIndex];
            y->ang[j] = 6.2831855f * ((float)GLOW_RAND(r2) / 32767.0f);
        } while (++j < 16);
        if (g->next_ray < 15)
            g->next_ray++;
        else
            g->next_ray = 0;
    }
    list = EhPckt_Open(3, 0);
    list = shop_glow_tex(list, 1, 1, 1, 0, 0, 1, 1);
    list = shop_glow_depth(list, 1, 1);
    list = shop_glow_blend(list, 1, 0, 2, 10, 0, -1);
    list = shop_glow_set_res(list, 0x2040);
    list = EhPckt_GuColor(list, 0xFF6ED2FF);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(&rot);
    for (i = 0; i < 16; i++) {
        ShopGlowRay *y = &g->ray[i];
        unsigned int ya;

        if (!(y->flags & 1) == 1)
            continue;
        ya = fade_out * (fade_in * (255.0f * shop_glow_ratio(y->t, 4)));
        k = 20.0f * y->t / 16.0f;
        list = EhPckt_GuAmbient(list, ya << 24 | 0xFFFFFF);
        EhGum_PushMatrix();
        shop_glow_translate(0.0f, 0.0f, k);
        for (lp6 = 0; lp6 < 16; lp6++) {
            EhGum_PushMatrix();
            EhGum_RotateZ(y->ang[lp6]);
            list = EhGumPckt_DrawArray(list, 4, 0x183, 4, 0, g->ray_uv[y->kind[lp6]]);
            EhGum_PopMatrix();
        }
        EhGum_PopMatrix();
        y->t += speed;
        if (y->t >= 16)
            y->flags &= ~1;
    }
    EhGum_PopMatrix();
    EhPckt_Close(list);
    g->t += speed;
    if (g->t >= 50)
        g->done = 1;
    return 0;
}
