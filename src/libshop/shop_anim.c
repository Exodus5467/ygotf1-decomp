// @range 0x08812C60-0x08813808
// @data 0x08820410-0x08820480
/* Animation of the opened pack: its model placed and the card pictures requested, the cards moving
   through their steps (in the pack, rising, turning to the camera, shown, leaving) along curves, the
   card picture rendered into VRAM as the texture of the card model, and the curve points. */
#include "libshop.h"
void shop_gfx_cards(void);

void tgModel_Animate(Model *m, float *dt);
Vec4 *sceVfpuVector4Copy(Vec4 *out, Vec4 *v);
Vec4 *sceVfpuVector4Set(Vec4 *out, float x, float y, float z, float w);
Vec4 *sceVfpuVector4Sub(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *sceVfpuVector4Scale(Vec4 *out, Vec4 *a, float s);
Vec4 *sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
Mat4 *sceVfpuMatrix4Copy(Mat4 *out, Mat4 *m);
Mat4 *sceVfpuMatrix4Unit(Mat4 *out);
Mat4 *mat4_mul_rot_y(Mat4 *out, Mat4 *m, float a);
Mat4 *sceVfpuMatrix4Transpose(Mat4 *out, Mat4 *m);
void EhGum_StoreMatrix(Mat4 *m);
void *YgSysCIP_GetGimImage(void *h, int id, int variant);
int YgSys_GetCardOffset(unsigned short id);
int CARD_GetRarity(unsigned short id);
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
void *YgSys_CardDetail_Raw_DrawCardBack(void *list, int x, int y);
unsigned int *YgSys_CardDetail_DrawSimpleFace(void *list, int x, int y, unsigned int id);
void *sceGeEdramGetAddr(void);

Vec4 *shop_open_fly(Vec4 *out, Vec4 *a, Vec4 *b, Vec4 *c, float t);
void shop_open_card_move(ShopOpenCard *c, int i);

Vec4 shop_pack_start = { 0.0f, -20.0f, -70.0f, 1.0f };

/* frames of each card step */
unsigned short shop_card_steps[8] = { 0, 12, 16, 24, 14, 0, 0, 0 };

/* places the pack of the kind being opened and starts reading the pictures of its cards */
void shop_open_setup(void)
{
    Model *m = shop_model_get(0x8004);
    int i;

    shop_model_set_box(0x8004, shop_open->pack.kind);
    m->frame = 0.0f;
    {
        Vec4 v = shop_pack_start;
        sceVfpuVector4Copy(&shop_open->pack.pos, &v);
    }
    shop_open->pack.rot = 0.0f;
    shop_open->pack.speed = 0.0f;
    for (i = 0; i < shop_open->n_cards; i++) {
        unsigned short id = shop_open->cards[i].id;
        YgSysCIP_GetGimImage(shop.cip, id, YgSys_GetCardOffset(id));
    }
}

/* advances the cards; the next one starts when the previous is shown; 1 once the last one left */
int shop_open_cards_done(int speed)
{
    int i;
    ShopOpenCard *c;
    unsigned short st;
    unsigned short len;

    for (i = 0; i < shop_open->n_cards; i++) {
        c = &shop_open->cards[i];
        st = c->state;
        len = shop_card_steps[st];
        switch (st) {
        case 0:
        case 5:
            continue;
        case 3:
            if (CARD_GetRarity(c->id))
                len = 0;
            break;
        }
        c->timer = c->timer + speed;
        if (len > 0 && c->timer >= len) {
            c->state++;
            c->timer = 0;
        }
        if (st == 2 && c->state == 3) {
            switch (CARD_GetRarity(c->id)) {
            case 1:
                YgSys_SndPlaySE(0x626C);
                break;
            case 3:
                YgSys_SndPlaySE(0x626B);
                break;
            case 4:
                YgSys_SndPlaySE(0x626A);
                break;
            }
        }
        if (i < shop_open->n_cards - 1 && c->state > 3 && shop_open->cards[i + 1].state <= 0 && i < shop_open->n_cards - 1) {
            shop_open->cards[i + 1].state = 1;
            YgSys_SndPlaySE(0x6267);
            shop_open->cards[i + 1].timer = 0;
        }
        shop_open_card_move(c, i);
    }
    return shop_open->cards[shop_open->n_cards - 1].state == 5;
}

/* position and rotation of a card for its step */
void shop_open_card_move(ShopOpenCard *c, int i)
{
    unsigned short len = shop_card_steps[c->state];
    Vec4 *ctrl = 0;
    float t;
    Vec4 a, b, d;

    if (len == 0)
        t = 0.0f;
    else if (c->timer > len)
        t = 1.0f;
    else
        t = (float)c->timer / (float)len;
    switch (c->state) {
    case 0:
        sceVfpuMatrix4Copy(&c->rot, &shop_open->card_rot);
        sceVfpuVector4Copy(&a, &shop_open->card_from);
        sceVfpuVector4Copy(&b, &a);
        t = 0.0f;
        break;
    case 1:
        sceVfpuMatrix4Copy(&c->rot, &shop_open->card_rot);
        sceVfpuVector4Copy(&a, &shop_open->card_from);
        sceVfpuVector4Copy(&b, &shop_open->card_up);
        break;
    case 2:
        mat4_mul_rot_y(&c->rot, &shop_open->card_face, t * 6.2831855f);
        sceVfpuVector4Copy(&a, &shop_open->card_up);
        sceVfpuVector4Copy(&b, &shop_open->card_show);
        ctrl = &shop_open->card_ctrl2;
        break;
    case 3:
        sceVfpuMatrix4Copy(&c->rot, &shop_open->card_face);
        sceVfpuVector4Copy(&a, &shop_open->card_show);
        sceVfpuVector4Copy(&b, &a);
        t = 0.0f;
        break;
    case 4:
        mat4_mul_rot_y(&c->rot, &shop_open->card_face, t * 6.2831855f);
        sceVfpuVector4Copy(&a, &shop_open->card_show);
        sceVfpuVector4Copy(&b, &shop_open->card_out);
        ctrl = &shop_open->card_ctrl3;
        break;
    default:
        return;
    }
    if (ctrl == 0) {
        sceVfpuVector4Sub(&d, &b, &a);
        sceVfpuVector4Scale(&d, &d, t);
        sceVfpuVector4AddXYZ(&c->pos, &a, &d);
    } else {
        shop_open_fly(&c->pos, &a, &b, ctrl, t);
    }
}

/* texture hook of the card model: renders the card (back or picture) into VRAM and uses it */
int shop_card_tex_hook(unsigned int **plist, int a1, int which)
{
    unsigned int *list;

    if (which != 0) {
        if (which != 1)
            return 0;
        list = *plist;
    } else {
        list = *plist;
    }
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 3, 1);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFlush(list);
    list = EhGe_StartRenderBuffer(list, 0x160000, -1, 0x80, 0x100, 3);
    if (which == 0)
        list = YgSys_CardDetail_Raw_DrawCardBack(list, 0, 0);
    else
        list = YgSys_CardDetail_DrawSimpleFace(list, 0, 0, *shop_open->cur);
    list = EhGe_FinishRenderBuffer(list);
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, (char *)sceGeEdramGetAddr() + 0x160000);
    list = EhPckt_GuTexFunc(list, 3, 0);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = dl_tex_offset(0.0f, 0.6015625f, list);
    list = dl_tex_scale(0.84375f, -0.6015625f, list);
    *plist = EhPckt_GuEnable(list, 1);
    return 1;
}

Vec4 shop_card_from = { -9.0f, -1.0f, -5.0f, 1.0f };
Vec4 shop_card_up = { -9.0f, -1.0f, -5.0f, 1.0f };
Vec4 shop_card_mid = { -9.0f, -1.0f, -5.0f, 1.0f };
Vec4 shop_card_mid_off = { 2.0f, 7.0f, 7.0f, 1.0f };
Vec4 shop_card_v500 = { 0.0f, 0.0f, 0.0f, 1.0f };

/* curve points of the cards, in the space of the card camera */
void shop_open_layout(void)
{
    Vec4 v0, v1, v2, v3, v4;
    Vec4 *p;
    Mat4 *m;

    shop_gfx_cards();
    m = &shop_open->card_rot;
    sceVfpuMatrix4Unit(m);
    mat4_mul_rot_y(m, m, 3.1415927f);
    p = &shop_open->card_from;
    v0 = shop_card_from;
    sceVfpuVector4Copy(p, &v0);
    p->y += 6.0f;
    p = &shop_open->card_up;
    v1 = shop_card_up;
    sceVfpuVector4Copy(p, &v1);
    p->y += 18.0f;
    p = &shop_open->card_mid;
    v2 = shop_card_mid;
    sceVfpuVector4Copy(p, &v2);
    v3 = shop_card_mid_off;
    sceVfpuVector4AddXYZ(p, p, &v3);
    m = &shop_open->card_face;
    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(m);
    v4 = shop_card_v500;
    *(Vec4 *)&m->m[12] = *(Vec4 *)&v4;
    mat4_mul_rot_y(m, m, 3.1415927f);
    sceVfpuMatrix4Transpose(m, m);
    sceVfpuVector4Set(&shop_open->card_show, -0.2f, 11.3f, 4.6f, 1.0f);
    sceVfpuVector4Set(&shop_open->card_out, 24.0f, -2.0f, 2.0f, 1.0f);
    /* the redundant (float) casts keep the two loads ahead of the sums (z before x), as in the original */
    sceVfpuVector4Set(&shop_open->card_ctrl1, (float)shop_open->card_mid.x + 2.0f, shop_open->card_up.y + 6.0f,
             (float)shop_open->card_up.z + 2.0f, 1.0f);
    sceVfpuVector4Set(&shop_open->card_ctrl2, shop_open->card_show.x - 1.0f, shop_open->card_show.y + 10.0f,
             shop_open->card_up.z + 4.0f, 1.0f);
    sceVfpuVector4Set(&shop_open->card_ctrl3, shop_open->card_out.x - 10.0f, shop_open->card_show.y + 5.0f,
             shop_open->card_out.z + 1.0f, 1.0f);
}

/* quadratic bezier a -> b with control point c */
Vec4 *shop_open_fly(Vec4 *out, Vec4 *a, Vec4 *b, Vec4 *c, float t)
{
    float u = 1.0f - t;
    Vec4 s, p, q, r;

    sceVfpuVector4Scale(&p, a, u * u);
    sceVfpuVector4Scale(&q, c, 2.0f * t * u);
    sceVfpuVector4Scale(&r, b, t * t);
    sceVfpuVector4AddXYZ(&s, &p, &q);
    sceVfpuVector4AddXYZ(&s, &s, &r);
    sceVfpuVector4Copy(out, &s);
    return out;
}
