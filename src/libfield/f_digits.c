// @range 0x08814D94-0x08815FD8
// @rodata 0x08838AC4-0x08838AE0
/* Sprite digits and strings of digits of the HUD, the icons of the day parts and the hands of the
   clock (rotated quads, still in asm). */
#include "libfield.h"
#include "allegrex.h"
FieldStory *fld_story_get(void);

void *fld_clock_hand(float angle, void *list, int x, int y, int z, int u, int v, int w, int h);

extern const FieldHudCell field_hudbox_cells[2];   /* 0x08838A1C the plate and the per-unit bar */
extern const int field_hudbox_pos[9][2];           /* 0x08838A34 plate, bar, text, then (number, label) x 3 */
extern const int field_hudbox_icons[3][2];         /* 0x08838AAC */
void *fld_draw_cell1(void *list, int x, int y, int u, int v, int w, int h);

/* the counter n (clamped to 0..999) as three digits from the right, starting dx right of (px, py) */
#define FLD_HUD_COUNT(n, px, py, dx)                                                          \
    if ((n) >= 0) {                                                                            \
        int c = ALLEGREX_MIN(ALLEGREX_MAX((n), 0), 999);                                       \
        int x0 = (px);                                                                         \
        int y0 = (py);                                                                         \
                                                                                               \
        for (i = 0; i < 3; i++) {                                                              \
            buf[1] = 0;                                                                        \
            buf[0] = c % 10 + '0';                                                             \
            c /= 10;                                                                           \
            YgFont_SetEhPckt(list);                                                               \
            x = s->pos.x + (float)x0 + (float)((2 - i) * 12) dx;                                \
            YgFont_PrintLine64(x << 6, (int)(s->pos.y + (float)y0) << 6, (480 - x) << 6, buf);     \
            list = YgFont_GetEhPckt();                                                          \
        }                                                                                      \
    }

#define FLD_HUD_LABEL(n, k, e)                                                                 \
    if ((n) >= 0) {                                                                            \
        YgFont_SetEhPckt(list);                                                                   \
        text = YgSys_GetStrFromResource(fld_gim_get(5), e);                                             \
        YgFont_PrintLine64((int)(s->pos.x + (float)field_hudbox_pos[k][0]) << 6,                    \
                       (int)(s->pos.y + (float)field_hudbox_pos[k][1]) << 6,                    \
                       (480 - (int)(s->pos.x + (float)field_hudbox_pos[k][0])) << 6, text);     \
        list = YgFont_GetEhPckt();                                                              \
    }

/* the info box of the HUD (field_hud.boxw): its text, the three counters p[1..3] (with labels in the
   Japanese layout, icons otherwise), the plate and the bar of p[4] units */
void *fld_hud_draw_all(void *list)
{
    FieldHud *h = &field_hud;
    int *p = field_hud.p;
    FieldHudName *s = &field_hud.boxw;
    int i;
    int x;
    unsigned short *text;
    const FieldHudCell *c;
    const int (*q)[2];
    int n;
    unsigned short buf[256];

    fld_story_get();
    if (s->state == 0)
        return list;
    YgFont_SetSize(15, 15);
    YgFont_SetShadowFlg(1);
    YgFont_SetDefaultColor(0xFF000000);
    if (p[0] != 0) {
        YgFont_SetEhPckt(list);
#if VERSION == VERSION_JP
        {
            int x = s->pos.x + (float)field_hudbox_pos[2][0];

            YgFont_PrintLine64(x << 6, (int)(s->pos.y + (float)field_hudbox_pos[2][1]) << 6, (480 - x) << 6,
                               (unsigned short *)p[0]);
        }
#else
        YgFont_PrintLineFit64((int)(s->pos.x + (float)field_hudbox_pos[2][0]) << 6,
                        (int)(s->pos.y + (float)field_hudbox_pos[2][1]) << 6, 0x2580, (unsigned short *)p[0]);
#endif
        list = YgFont_GetEhPckt();
    }
    if (YgSys_GetSaleZone() == 0) {
        FLD_HUD_COUNT(p[1], field_hudbox_pos[3][0], field_hudbox_pos[3][1], )
        FLD_HUD_COUNT(p[2], field_hudbox_pos[5][0], field_hudbox_pos[5][1], )
        FLD_HUD_COUNT(p[3], field_hudbox_pos[7][0], field_hudbox_pos[7][1], )
        FLD_HUD_LABEL(p[1], 4, 15)
        FLD_HUD_LABEL(p[2], 6, 16)
        FLD_HUD_LABEL(p[3], 8, 17)
    } else {
        FLD_HUD_COUNT(p[1], field_hudbox_pos[3][0], field_hudbox_pos[3][1], + 15.0f)
        FLD_HUD_COUNT(p[2], field_hudbox_pos[5][0], field_hudbox_pos[5][1], + 15.0f)
        FLD_HUD_COUNT(p[3], field_hudbox_pos[7][0], field_hudbox_pos[7][1], + 15.0f)
        list = EhGimPckt_SetTextureSimple(list, h->gim19);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        if (p[1] >= 0)
            list = fld_draw_cell1(list, s->pos.x + (float)field_hudbox_pos[3][0], s->pos.y + (float)field_hudbox_pos[3][1] + 1.0f,
                                  field_hudbox_icons[0][0], field_hudbox_icons[0][1], 13, 13);
        if (p[2] >= 0)
            list = fld_draw_cell1(list, s->pos.x + (float)field_hudbox_pos[5][0], s->pos.y + (float)field_hudbox_pos[5][1] + 1.0f,
                                  field_hudbox_icons[1][0], field_hudbox_icons[1][1], 13, 13);
        if (p[3] >= 0)
            list = fld_draw_cell1(list, s->pos.x + (float)field_hudbox_pos[7][0], s->pos.y + (float)field_hudbox_pos[7][1] + 1.0f,
                                  field_hudbox_icons[2][0], field_hudbox_icons[2][1], 13, 13);
    }
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    c = field_hudbox_cells;
    q = field_hudbox_pos;
    if (p[0] != 0) {
        list = EhGimPckt_SetTextureSimple(list, *(void **)((char *)h + c[0].gim * 4 + 4)); /* (&h->gim0)[gim] */
        list = fld_draw_cell1(list, s->pos.x + (float)q[0][0], s->pos.y + (float)q[0][1],
                              c[0].u, c[0].v, c[0].w,
                              c[0].h);
    }
    n = p[4];
    if (n > 0) {
        list = EhGimPckt_SetTextureSimple(list, (&h->gim0)[field_hudbox_cells[1].gim]);
        list = fld_draw_cell1(list, s->pos.x + (float)field_hudbox_pos[1][0], s->pos.y + (float)field_hudbox_pos[1][1],
                              field_hudbox_cells[1].u, field_hudbox_cells[1].v, n * field_hudbox_cells[1].w,
                              field_hudbox_cells[1].h);
    }
    return list;
}

void fld_hud_draw_free(void)
{
}

void *fld_digit(void *list, int x, int y, int z, int u, int v, int w, int h, int frame, float scale)
{
    list = EhPckt_GuSpriteMode(list, w, h, (int)(w * scale), (int)(h * scale));
    return EhPckt_GuDrawSprite(list, x, y, z, u + w * frame, v, 0, 0);
}

void *fld_digits(void *list, char *s, int x, int y, int z, int u, int v, int w, int h, int gap,
                 float scale)
{
    int n = strlen(s) - 1;
    int i = n;
    float step;

    if (i >= 0) {
        step = gap + w * scale;
        do {
            list = fld_digit(list, (int)(x - step * (n - i)), y, z, u, v, w, h, s[i] - '0', scale);
        } while (--i >= 0);
    }
    return list;
}

void *fld_day_icon(void *list, int n, int x, int y, int z)
{
    int u;
    int v;

    switch (n) {
    case 0:
    case 1:
    case 2:
    case 3:
        u = 0;
        v = 0;
        break;
    case 4:
    case 5:
    case 6:
        u = 0;
        v = 16;
        n -= 4;
        break;
    }
    return fld_digit(list, x, y, z, u, v, 64, 16, n, 1.0f);
}

void *fld_clock_hands(void *list, int x, int y, int z, int h, int m)
{
    float a = 360.0f * (m / 60.0f);

    list = fld_clock_hand((3.1415927f * a) / 180.0f, list, x, y, z, 0xF8, 0x20, 3, 0x27);
    return fld_clock_hand((3.1415927f * (360.0f * (h / 12.0f) + a / 12.0f)) / 180.0f, list, x, y, z, 0xFC,
                          0x20, 3, 0x27);
}

void sceVfpuVector3Set(Vec3 *out, float x, float y, float z);
void sceVfpuMatrix3RotZ(float *out, float *m, float angle);
void *EhPckt_GuTexWrap(void *list, int u, int v);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);

/* a hand of the clock: the w x h cell (u, v) as a quad turned by angle around its centre, at
   (x, y) with depth z */
void *fld_clock_hand(float angle, void *list, int x, int y, int z, int u, int v, int w, int h)
{
    float m[9];
    Vec3 p0;
    Vec3 p1;
    Vec3 p2;
    Vec3 p3;
    float cw;
    float ch;
    FieldTexVtx *q;

    sceVfpuVector3Set(&p0, 0.0f, 0.0f, 0.0f);
    sceVfpuVector3Set(&p1, w, 0.0f, 0.0f);
    sceVfpuVector3Set(&p2, 0.0f, h, 0.0f);
    sceVfpuVector3Set(&p3, w, h, 0.0f);
    sceVfpuMatrix3Unit(m);
    sceVfpuMatrix3RotZ(m, m, angle);
    cw = 0.5f * w;
    ch = 0.5f * h;
    p0.x -= cw;
    p0.y -= ch;
    p1.x -= cw;
    p1.y -= ch;
    p2.x -= cw;
    p2.y -= ch;
    p3.x -= cw;
    p3.y -= ch;
    sceVfpuMatrix3Transform(&p0, m, &p0);
    sceVfpuMatrix3Transform(&p1, m, &p1);
    sceVfpuMatrix3Transform(&p2, m, &p2);
    sceVfpuMatrix3Transform(&p3, m, &p3);
    p0.x += cw;
    p0.y += ch;
    p1.x += cw;
    p1.y += ch;
    p2.x += cw;
    p2.y += ch;
    p3.x += cw;
    p3.y += ch;
    q = EhPckt_GuGetMemory(&list, sizeof(FieldTexVtx) * 4);
    q[0].u = u + w;
    q[0].v = v + h;
    q[0].color = 0xFFFFFFFF;
    q[0].x = p3.x + (float)x;
    q[0].y = p3.y + (float)y;
    q[0].z = z;
    q[1].u = u + w;
    q[1].v = v;
    q[1].color = 0xFFFFFFFF;
    q[1].x = p1.x + (float)x;
    q[1].y = p1.y + (float)y;
    q[1].z = z;
    q[2].u = u;
    q[2].v = v + h;
    q[2].color = 0xFFFFFFFF;
    q[2].x = p2.x + (float)x;
    q[2].y = p2.y + (float)y;
    q[2].z = z;
    q[3].u = u;
    q[3].v = v;
    q[3].color = 0xFFFFFFFF;
    q[3].x = p0.x + (float)x;
    q[3].y = p0.y + (float)y;
    q[3].z = z;
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = EhPckt_GuDrawArray(list, 4, 0x80011E, 4, 0, q);
    EhGum_PopMatrix();
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuTexWrap(list, 0, 0);
    return list;
}
