// @range 0x08810758-0x08811718
// @pool-eu 0x0886E600
/* ATK/DEF of the monsters drawn over the field (animated when they change, blue when they rise,
   red when they fall), the selection count marker over a card, and small helpers. */
#include "dd_d1.h"

void EhGum_MatrixMode(int mode);
void EhGum_StoreMatrix(DdMtx *m);
void sceVfpuMatrix4Transform(DdXyzw *out, DdMtx *m, DdXyzw *v);
void sceVfpuMatrix4Mul(DdMtx *out, DdMtx *a, DdMtx *b);
void sceVfpuMatrix4Unit(DdMtx *m);
void sceVfpuMatrix4Transfer(DdMtx *out, DdMtx *m, DdXyzw *v);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);

void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuTexFunc(void *list, int func, int comp);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
int YgSys_wcslen(const unsigned short *s);
unsigned short *YgSys_itow10(int v, unsigned short *out);
void YgFont_SetSize(int w, int h);
unsigned int YgFont_SetDefaultColor(unsigned int c);
int YgFont_GetStrWidth(unsigned short *text);
int YgFont_PrintLine64(int x, int y, int w, unsigned short *text);
float dd_stack_y(int n);
void YgFont_SetEhPckt(void *list);
void *YgFont_GetEhPckt(void);
void dv_field_stats(int player, int zone, int *out);

typedef struct DdRgba {
    unsigned int r : 8;
    unsigned int g : 8;
    unsigned int b : 8;
    unsigned int a : 8;
} DdRgba;
extern DdXyzw dd_counter_off;          /* 0x08874F80 */
extern DdRgba dd_counter_col[4];       /* 0x08874F90 atk, def colours (f15 set: [0], [1]; clear: [3], [2]) */

static inline DdRgba dd_rgba(DdRgba *c)
{
    DdRgba t;

    t.r = c->r;
    t.g = c->g;
    t.b = c->b;
    t.a = c->a;
    return t;
}

/* the original multiplies by 1.0f too (conversions kept, the product folded): a macro, not an inline */
#define DD_DIM(c, kr, kg, kb) ((c).r = (c).r * (kr), (c).g = (c).g * (kg), (c).b = (c).b * (kb))

typedef struct DdI2 {
    int v[2];
} DdI2;

/* both colours as 0xAABBGGRR words */
static inline DdI2 dd_rgba_words(DdRgba *a, DdRgba *b)
{
    DdI2 w = { { a->r | a->g << 8 | a->b << 16 | (unsigned int)a->a << 24,
                 b->r | b->g << 8 | b->b << 16 | (unsigned int)b->a << 24 } };

    return w;
}

#ifdef __MWERKS__
#pragma opt_decomposeaggregates off /* the original copies the aggregates as words */
#endif
/* ATK and DEF of the monster at `at`, projected above its card at pos */
void *dd_counter_draw(void *list, DdPos at, DdXyzw *pos)
{
    DdZoneAnim *za;
    DdXyzw p;
    DdMtx vp;
    DdXyzw s;
    DdMtx view;
    DdMtx proj;
    DdCobjs *b = &dd_cobjs;
    DdXyzw off;
    DdMtx m;
    unsigned short txt[16];
    DdI2 val;
    DdI2 col;
    DdRgba ca;
    DdRgba cb;
    int changed;
    unsigned short *c;
    int x;
    int k;
    int y;
    int ty;

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&view);
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(&proj);
    sceVfpuMatrix4Mul(&vp, &proj, &view);
    EhGum_MatrixMode(2);
    off = dd_counter_off;
    if (pos->z < 0.0f)
        off.z *= -1.0f;
    sceVfpuMatrix4Unit(&m);
    sceVfpuMatrix4Transfer(&m, &m, pos);
    sceVfpuMatrix4Transform(&p, &m, &off);
    sceVfpuMatrix4Transform(&s, &vp, &p);
    s.x = s.x * 480.0f / s.w;
    s.y = s.y * -272.0f / s.w;
    s.x += 2122.0f;
    s.y += 2044.0f;
    s.x -= 1808.0f;
    s.y -= 1912.0f;
    {
        int w = 7;
        int h = 9;

        changed = 0;
        za = &b->za[at.player][at.zone];
        val = (DdI2){ { za->a, za->b } };

        if (at.f15) {
            ca = dd_rgba(&dd_counter_col[0]);
            cb = dd_rgba(&dd_counter_col[1]);
        } else {
            cb = dd_rgba(&dd_counter_col[2]);
            ca = dd_rgba(&dd_counter_col[3]);
        }
        if (za->a < za->a1) {
            DD_DIM(ca, 0.5f, 0.5f, 1.0f);
            changed = 1;
        }
        if (za->b < za->b1) {
            DD_DIM(cb, 0.5f, 0.5f, 1.0f);
            changed = 1;
        }
        if (za->a1 < za->a) {
            DD_DIM(ca, 1.0f, 0.5f, 0.5f);
            changed = 1;
        }
        if (za->b1 < za->b) {
            DD_DIM(cb, 1.0f, 0.5f, 0.5f);
            changed = 1;
        }
        col = dd_rgba_words(&ca, &cb);
        if (changed) {
            w = 8;
            h = 10;
        }
        if (pos->z >= 0.0f)
            y = (int)(s.y + 9.0f - (float)h);
        else
            y = (int)(s.y - 9.0f - (float)h);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFilter(list, 0, 0);
        for (k = 0; k < 2; k++) {
            c = YgSys_itow10(val.v[k], txt);
            x = (int)(s.x - (float)(w * YgSys_wcslen(c) / 2));
            ty = y + k * h;
            list = EhPckt_GuAmbientColor(list, col.v[k]);
#if VERSION >= VERSION_EU
            for (; *c; x += w, c++) {
#else
            for (; *c; c++, x += w) {
#endif
                list = EhPckt_GuSpriteMode(list, 7, 9, w, h);
                list = EhPckt_GuDrawSprite(list, x, ty, 0, (*c - '0') * 7, 0, 0, 0);
            }
        }
    }
    return EhPckt_GuTexFilter(list, 1, 1);
}
#ifdef __MWERKS__
#pragma opt_decomposeaggregates reset
#endif

/* advances the ATK/DEF animations */
void dd_counter_tick(float dt)
{
    DdCobjs *b = &dd_cobjs;
    int p;
    DdZone z;
    DdZoneAnim *za;
    float k;

    for (p = 0; p < 2; p++) {
        for (z = 0; z <= 4; z++) {
            za = &b->za[p][z];
            if (!(za->t >= za->dur)) {
                za->t += dt;
                if (za->t >= za->dur) {
                    za->a = za->a1;
                    za->b = za->b1;
                } else {
                    k = za->t / za->dur;
                    za->a = (float)za->a0 * (1.0f - k) + (float)za->a1 * k;
                    za->b = (float)za->b0 * (1.0f - k) + (float)za->b1 * k;
                }
            }
        }
    }
}

/* marker with the selection count n over the card at pos */
void dd_counter_sel(DdXyzw *pos, int stack, int n)
{
    unsigned short txt[16];
    DdMtx vp;
    DdXyzw s;
    DdMtx view;
    DdMtx proj;
    DdXyzw p;
    void *list;
    void *gim;
    int w;

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&view);
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(&proj);
    EhGum_MatrixMode(2);
    sceVfpuMatrix4Mul(&vp, &proj, &view);
    p = *pos;
    p.y += dd_stack_y(stack);
    p.y += 0.1f;
    p.z -= 44.0f;
    p.w = 1.0f;
    sceVfpuMatrix4Transform(&s, &vp, &p);
    s.x = s.x * 480.0f / s.w;
    s.y = s.y * -272.0f / s.w;
    s.x += 2122.0f;
    s.y += 2044.0f;
    s.x -= 1808.0f;
    s.y -= 1912.0f;
    list = EhPckt_Open(4, 0);
    list = EhPckt_GuDisable(list, 1);
    gim = dd_gim_get(0x4001E);
    if (gim)
        list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x34, 0x36, 0x1C, 0xE);
    list = EhPckt_GuDrawSprite(list, (int)s.x - 0xE, (int)s.y, 0, 0x2E, 0x48, 0, 0);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgSys_itow10(n, txt);
    w = YgFont_GetStrWidth(txt);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64((int)s.x * 64 - w / 2, (int)s.y << 6, 0x8000, txt);
    list = YgFont_GetEhPckt();
    list = EhPckt_GuEnable(list, 1);
    EhPckt_Close(list);
}

/* takes the ATK/DEF of the monster at (p, z) from the engine without animation */
void dd_counter_reset(int p, int z)
{
    DdCobjs *b = &dd_cobjs;
    DdZoneAnim *za;
    int st[11];

    if (z < 0 || z > 4)
        return;
    za = &b->za[p][z];
    memset(za, 0, sizeof(DdZoneAnim));
    dv_field_stats(p, z, st);
    za->a = st[5];
    za->b = st[6];
    za->a0 = za->a1 = za->a;
    za->b0 = za->b1 = za->b;
}

/* sprite (u, v) of a 2D table entry at x, y */
void *dd_sprite_at(void *list, int x, int y, unsigned short *uv)
{
    return EhPckt_GuDrawSprite(EhPckt_GuSpriteMode(list, uv[2], uv[3], uv[2], uv[3]), x, y, 0, uv[0], uv[1], 0, 0);
}

void dd_lpp_clear(void)
{
    memset(&dd_lpp, 0, sizeof(DdLpp));
}

void dd_lpp_free(void)
{
}
