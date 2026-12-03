// @range 0x0880D298-0x0880EF74
// @data 0x088202B4-0x088202E4
// @rodata 0x0881C1F0-0x0881C260
/* 3D part of the shelf (the pack model over the counter, the shelf of the chosen kind with its
   packs and the one flying to the counter), and the list of the cards that came out: five rows with
   picture, marks, name, icons, ATK/DEF and counters, the cursor frame, the header and the bubble that
   shows the sort key of the line under the cursor on the scroll bar. */
#include "libshop.h"
#include "region.h"
void shop_gfx_shelf(void);

void EhGum_Translate(float *v);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
void EhGum_LoadMatrix(Mat4 *m);
void EhGum_StoreMatrix(Mat4 *m);
Mat4 *sceVfpuMatrix4Unit(Mat4 *out);
void sceVfpuMatrix4Mul(Mat4 *r, Mat4 *a, Mat4 *b);
Mat4 *sceVfpuMatrix4Transfer(Mat4 *out, Mat4 *m, Vec4 *v);
void tgModel_Animate(Model *m, float *dt);
void tgModel_Draw(Model *m, ModelDraw *c);
void YgSys_PerfectDetail_Draw(void);
void *YgSys_CardDetail_DrawSimple(void *list, void *p);
int YgSys_IsVisible(unsigned short id);
int YgSys_GetMark(unsigned short id);
unsigned short YgSys_GetAssignButton(int flag);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *e, EhfOpts *o);
unsigned short *CARD_GetCardName(unsigned short id);
int CARD_GetFrame(unsigned short id);
int CARD_GetAttr(unsigned short id);
int CARD_IsMonster(unsigned short id);
int CARD_GetType(unsigned short id);
int CARD_GetLevel(unsigned short id);
int CARD_GetAtk2(unsigned short id);
int CARD_GetDef2(unsigned short id);
int CARD_GetIcon(unsigned short id);
int CARD_GetRarity(unsigned short id);
unsigned short CARD_GetTopCharCode(unsigned short id);
void YgFont_SetMatrixFontFlg(int on);
void YgFont_SetWordSeparateFlg(int on);
int YgFont_GetFontSizeFit64(int w, unsigned short *text);
unsigned short shop_pack_can_buy(int pack);
unsigned short *shop_pack_name(unsigned short pack);
unsigned short shop_items_count(unsigned short id);
int shop_item_key(ShopItem *it, unsigned short key);
unsigned int *shop_draw_sort_tab(unsigned int *list, int sort, int x, int y);
unsigned int *shop_draw_order_tab(unsigned int *list, int order, int x, int y);
unsigned int *shop_sort_draw(unsigned int *list);
unsigned int *shop_detail_draw(unsigned int *list);

void *shop_ui_draw_num_text(void *list, short x, short y, int value, int step, unsigned short n, int pad);
void *shop_ui_draw_frame(void *list, int x, int y, int w, int h, void *gim, int style);
void *shop_ui_draw_icon_a(void *list, UiPt pos, unsigned short id, void *gim);
void *shop_ui_draw_icon_b(void *list, UiPt pos, unsigned short id, void *gim);
void *shop_ui_draw_icon_c(void *list, UiPt pos, unsigned short id, void *gim);
void *shop_ui_draw_icon_d(void *list, UiPt pos, unsigned short id, void *gim);
void *shop_ui_draw_icon_e(void *list, UiPt pos, unsigned short id, void *gim);
void *shop_ui_draw_level(void *list, UiPt pos, unsigned short level, unsigned int color, void *gim);
void *shop_ui_draw_stat(void *list, unsigned int st, UiPt pos, unsigned short size, unsigned int color, void *gim);
void *shop_ui_draw_card_pict(void *list, int x, int y, int shadow, unsigned int color, UiEnt *e, void *gim, void *gim_alt, UiIdList *alt);
void *shop_ui_draw_card_marks(void *list, int x, int y, UiEnt *e, int show_count, int blink, int show_fixed, unsigned short rank, void *gim_digits, void *gim);
void *shop_ui_draw_flag_icon(void *list, UiPt pos, unsigned short kind, void *gim);
void *shop_ui_draw_counters(void *list, UiPt pos, UiCounter *c, void *gim_strip, void *gim);
void *shop_ui_draw_scrollbar(void *list, int x, int y, int h, int pos, int first, int total, int frame, void *gim);
void *shop_ui_draw_box(void *list, int x, int y, int w, int h, void *gim);
void *shop_ui_draw_help(void *list, int x, int y, int alt, unsigned int flags, void *gim, void *strtbl);
int shop_ui_kind_icon(unsigned short kind);

void shop_draw_shelf_pack(void);
void shop_draw_shelf_3d(void);
unsigned int *shop_dl_fade(unsigned int *list, int alpha);
unsigned int *shop_list_bg(unsigned int *list);
unsigned int *shop_list_header(unsigned int *list);
unsigned int *shop_list_rows(unsigned int *list);
unsigned int *shop_list_row(unsigned int *list, ShopItem *it, int row);
unsigned int *shop_draw_kind_frame(unsigned int *list, int x, int y, int kind);
unsigned int *shop_draw_rarity(unsigned int *list, int x, int y, int rarity);
unsigned int *shop_list_cursor(unsigned int *list);
unsigned int *shop_list_key_bubble(unsigned int *list);

void shop_draw_shelf_ui(void)
{
    shop_gfx_shelf();
    EhGum_MatrixMode(2);
    if (shop_pack_can_buy(shop.pack) != 0)
        shop_draw_shelf_pack();
    shop_draw_shelf_3d();
}

/* the pack of the kind under the cursor, turning in when it changes */
void shop_draw_shelf_pack(void)
{
    float pos[3];
    ModelDraw o;
    Model *m;

    memset(&o, 0, sizeof(o));
    o.layer[0] = 2;
    o.layer[1] = 2;
    EhGum_LoadIdentity();
    pos[0] = -18.5f;
    pos[1] = -1.2f;
    pos[2] = -4.0f;
    m = shop_model_get(0x8001);
    EhGum_Translate(pos);
    if (shop.slide[0] < 0.0f)
        EhGum_RotateX(3.1415927f * shop.slide[0] / 180.0f);
    if (shop.slide[1] < 0.0f)
        EhGum_RotateY(3.1415927f * shop.slide[1] / 180.0f);
    tgModel_Animate(m, 0);
    tgModel_Draw(m, &o);
}

/* the shelf of the chosen kind: the box, the packs left in both rows, the one flying to the counter (the
   state test is a switch whose default returns: no post-likely cleanup in the whole function) */
void shop_draw_shelf_3d(void)
{
    float pos[3];
    ModelDraw o;
    Mat4 base;
    Mat4 fly;
    Model *m;
    int side;
    int i;

    EhGum_LoadIdentity();
    switch (shop.state) {
    case 2:
    case 5:
        EhPckt_Close(shop_dl_fade(EhPckt_Open(2, 0), (unsigned char)(shop.timer * 0xA0 / 18)));
        pos[0] = 0.0f;
        pos[1] = -20.0f - -17.0f * shop.timer / 18.0f;
        pos[2] = -200.0f - -192.0f * shop.timer / 18.0f;
        EhGum_Translate(pos);
        EhGum_RotateX(0.7853982f);
        EhGum_RotateY(3.1415927f * (shop.rot + 360.0f * shop.timer / 18.0f) / 180.0f);
        break;
    case 3:
    case 4:
        EhPckt_Close(shop_dl_fade(EhPckt_Open(2, 0), 0xA0));
        pos[1] = -3.0f;
        pos[2] = -8.0f;
        pos[0] = 0.0f;
        EhGum_Translate(pos);
        EhGum_RotateX(0.7853982f);
        EhGum_RotateY(3.1415927f * shop.rot / 180.0f);
        break;
    default:
        return;
    }
    EhGum_StoreMatrix(&base);
    memset(&o, 0, sizeof(o));
    o.layer[0] = 2;
    o.layer[1] = 3;
    m = shop_model_get(0x8002);
    tgModel_Animate(m, 0);
    tgModel_Draw(m, &o);
    m = shop_model_get(0x8001);
    tgModel_Animate(m, 0);
    for (side = 0; side < 2; side++) {
        pos[0] = -3.0f + 6.0f * side;
        pos[2] = -1.4f;
        for (i = 0; i < (shop.stock[shop.pack] >> (side * 4) & 0xF); i++) {
            EhGum_LoadMatrix(&base);
            pos[1] = shop.lift[side][i];
            EhGum_Translate(pos);
            tgModel_Draw(m, &o);
            pos[2] += 0.3f;
        }
    }
    if (shop.taken) {
        sceVfpuMatrix4Unit(&fly);
        sceVfpuMatrix4Mul(&fly, &fly, &shop.rotm);
        sceVfpuMatrix4Transfer(&fly, &fly, &shop.pos);
        EhGum_LoadMatrix(&fly);
        tgModel_Draw(m, &o);
    }
}

/* darkens the screen behind the 3D shelf */
unsigned int *shop_dl_fade(unsigned int *list, int alpha)
{
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, (unsigned char)alpha << 24);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuEnable(list, 1);
    return EhPckt_GuDisable(list, 4);
}

void shop_draw_list(void)
{
    unsigned int *list;
    ShopItem *it;
    int y;

    if (shop.info_open) {
        YgSys_PerfectDetail_Draw();
        return;
    }
    list = EhPckt_Open(4, 0);
    list = shop_dl_2d(list);
    list = shop_list_bg(list);
    list = shop_list_header(list);
    list = YgSys_CardDetail_DrawSimple(list, &shop.sel_id);
    if (shop_item_id_at(shop.top + shop.cursor) != 0) {
        if (YgSys_IsVisible(shop_item_id_at(shop.top + shop.cursor)))
            list = shop_ui_draw_flag_icon(list, PT(0x7B, 0x87), 2, shop_res_get(0x2026));
    }
    list = shop_list_rows(list);
    list = shop_list_cursor(list);
    switch (shop.state) {
    case 10: {
        int y = shop.cursor >= 2 ? 0x36 : 0xA2;
        list = shop_ui_draw_help(list, VER(0xE8, 0xD0), y, 0, 0xF000, shop_res_get(0x202A), shop_str_get(0xC005));
        list = shop_list_key_bubble(list);
        break;
    }
    case 11: {
        int y = shop.cursor >= 2 ? 0x36 : 0xA2;
        list = shop_ui_draw_help(list, VER(0xE8, 0xD0), y, 1, VER(0xC000, YgSys_GetAssignButton(1) | 0x8000), shop_res_get(0x202A),
                                 shop_str_get(0xC005));
        break;
    }
    case 13:
        list = shop_detail_draw(list);
        break;
    case 12:
        list = shop_sort_draw(list);
        break;
    }
    EhPckt_Close(list);
}

unsigned int *shop_list_bg(unsigned int *list)
{
    void *e = shop_ehf_get(0x4005);
    EhfOpts o;

    if (e == 0)
        return list;
    memset(&o, 0, sizeof(o));
    o.time = EhGe_GetInfo()->frame;
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, e, &o);
    list = EhfDraw_SetupViewPost(list);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    return EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
}

/* x of the card count by language */
#if VERSION >= VERSION_US
short shop_count_x[6] = { 0x1CD, 0x1D7, 0x1D7, 0x1D7, 0x1D7, 0x1D7 };
#endif

/* tabs, sort and order, card count, page and scroll bar */
unsigned int *shop_list_header(unsigned int *list)
{
    void *gim = shop_res_get(0x2003);

    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuSpriteMode(list, 0xDC, 0x100, 0xDC, 0x100);
        list = EhPckt_GuDrawSprite(list, 0x94, 0x10, 0, 0, 0, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0x4C, 0x100, 0x4C, 0x100);
        list = EhPckt_GuDrawSprite(list, 0x170, 0x10, 0, 0x3C, 0, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0x24, 0x100, 0x24, 0x100);
        list = EhPckt_GuDrawSprite(list, 0x1BC, 0x10, 0, 0xDC, 0, 0, 0);
    }
    gim = shop_res_get(0x2004);
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuSpriteMode(list, 0x100, 0x20, 0x100, 0x20);
        list = EhPckt_GuDrawSprite(list, 0x94, 0, 0, 0, 0, 0, 0);
    }
    list = shop_draw_sort_tab(list, shop.sort, 0x97, 0xFD);
    list = shop_draw_order_tab(list, shop.order_dir, 0xA9, 0xFD);
    gim = shop_res_get(0x2002);
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuSpriteMode(list, 0x7C, 0x18, 0x7C, 0x18);
        list = EhPckt_GuDrawSprite(list, 0x166, 0, 0, 0x86, 0x90, 0, 0);
    }
    YgFont_SetSize(10, 12);
    YgFont_SetDefaultColor(0xFF000000);
    list = shop_ui_draw_num_text(list, VER(0x1CD, shop_count_x[YgSys_GetLang()]), 5, shop.n_items, 8, 4, 0);
    YgFont_SetSize(11, 12);
    list = shop_ui_draw_num_text(list, 0x116, 12, shop.n_owned, 8, 6, 0);
    return shop_ui_draw_scrollbar(list, 0x1D5, 0x23, 0xCF, shop.top, 5, shop.n_items, 2, shop_res_get(0x2023));
}

unsigned int *shop_list_rows(unsigned int *list)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (shop.top + i >= shop.n_items)
            break;
        list = shop_list_row(list, shop_item_at(shop.top + i), i);
    }
    return list;
}

/* counters of a row (c[] below is an initializer with runtime values: the template goes anonymous to .data,
   value written with lhu/and/or/sh, the 99 later with sb): copies that came out (icon 5), copies owned (icon 6,
   red over 99). The counters' x is 0xB3 + 0xC0 set in both branches of CARD_IsMonster (li/addiu in each one),
   the pack name's y a separate local sy = y + 0x1D (y + 0x1D + 3 is not folded) */
typedef struct UiCounterB {      /* UiCounter with value as a bitfield of the halfword at +8 */
    unsigned char icon;
    unsigned char pad01[3];
    unsigned int color;
    unsigned short value : 8;
} UiCounterB;

unsigned int *shop_list_row(unsigned int *list, ShopItem *it, int row)
{
    UiEnt e;
    unsigned short *name;
    unsigned short *pack;
    int y;
    int type;
    int attr;
    int kind;
    int level;
    int atk;
    int def;
    int rarity;
    int ty;
    int total, owned;
    int x;
    int sy;

    memset(&e, 0, sizeof(e));
    e.id = it->id;
    e.key = it->key;
    e.count = it->count;
    name = CARD_GetCardName(it->id);
    pack = shop_pack_name(it->pack);
    attr = CARD_GetFrame(it->id);
    kind = CARD_GetAttr(it->id);
    if (CARD_IsMonster(it->id)) {
        type = CARD_GetType(it->id);
        level = CARD_GetLevel(it->id);
        atk = CARD_GetAtk2(it->id) & 0xFFFF;
        def = CARD_GetDef2(it->id) & 0xFFFF;
    } else {
        type = CARD_GetIcon(it->id);
        level = 0;
        atk = 0;
        def = 0;
    }
    rarity = CARD_GetRarity(it->id);
    y = 0x1A;
    y += row * 0x2D;
    list = shop_ui_draw_card_pict(list, 0x97, y, 1, 0xFFFFFFFF, &e, shop_res_get(0x2020), shop_res_get(0x2021),
                                  shop_str_get(0xC004));
    list = shop_ui_draw_card_marks(list, 0x97, y, &e, 1, YgSys_GetMark(e.id) == 0, 0, 0, shop_res_get(0x2025),
                                   shop_res_get(0x2026));
    list = shop_draw_rarity(list, 0x98, y + 0x20, rarity);
    list = shop_draw_kind_frame(list, 0xAE, y, attr);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    if (YgSys_GetLang()) {
        YgFont_SetMatrixFontFlg(1);
#if VERSION >= VERSION_US
        YgFont_SetWordSeparateFlg(0);
#endif
    }
    YgFont_PrintLine64(0x2D00, (y + 2) << 6, 0x4100, name);
#if VERSION == VERSION_JP
    YgFont_SetMatrixFontFlg(0);
#else
    if (YgSys_GetLang()) {
        YgFont_SetMatrixFontFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
#endif
    list = YgFont_GetEhPckt();
    if (YgSys_IsVisible(it->id))
        list = shop_ui_draw_flag_icon(list, PT(0x1BC, y + 2), 2, shop_res_get(0x2026));
    ty = y + 0xE;
    list = shop_ui_draw_icon_c(list, PT(0xB3, ty), kind, shop_res_get(0x2023));
    if (CARD_IsMonster(it->id)) {
        list = shop_ui_draw_icon_a(list, PT(0xC4, ty), type, shop_res_get(0x2023));
        list = shop_ui_draw_level(list, PT(0xD7, ty + 2), level, 0xFF000000, shop_res_get(0x2025));
        list = shop_ui_draw_stat(list, PT(0, atk), PT(0xFB, ty + 2), 0xC0A, 0xFF000000, 0);
        list = shop_ui_draw_stat(list, PT(1, def), PT(0x137, ty + 2), 0xC0A, 0xFF000000, 0);
        x = 0xB3;
        x += 0xC0;
    } else {
        list = shop_ui_draw_icon_b(list, PT(0xC4, ty), type, shop_res_get(0x2023));
        x = 0xB3;
        x += 0xC0;
    }
    {
        UiCounterB c[3] = { { 0, { 0 }, 0, 0 }, { 5, { 0 }, 0xFF000000, it->partners },
                            { 6, { 0 }, 0xFF000000, it->owned } };

        total = shop_items_count(it->id);
        owned = it->owned;
        if (owned + total > 99) {
            c[2].color = 0xFF0000FF;
            if (owned > 99)
                c[2].value = 99;
        }
        list = shop_ui_draw_counters(list, PT(x, ty), (UiCounter *)c, shop_res_get(0x2022), shop_res_get(0x2026));
    }
    sy = y + 0x1D;
    if ((name = shop_res_get(0x2002)) != 0) {
        list = EhGimPckt_SetTextureSimple(list, name);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 10, 16, 10, 16);
        list = EhPckt_GuDrawSprite(list, 0xD7, sy, 0, 0x53, 0x91, 0, 0);
    }
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(0x38C0, (sy + 3) << 6, 0x3A80, pack);
    return YgFont_GetEhPckt();
}

/* the frame of the card kind behind a row */
unsigned int *shop_draw_kind_frame(unsigned int *list, int x, int y, int kind)
{
    void *gim = shop_res_get(0x2002);
    int k;
    int u, v;

    if (gim == 0)
        return list;
    k = shop_ui_kind_icon(kind);
    if (k < 0)
        return list;
    u = k / 3 * 0x80;
    v = k % 3 * 0x30;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x67, 0x30, 0x67, 0x30);
    list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x62, 0x30, 0x62, 0x30);
    list = EhPckt_GuDrawSprite(list, x + 0x67, y, 0, u + 5, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x58, 0x30, 0x58, 0x30);
    list = EhPckt_GuDrawSprite(list, x + 0xC9, y, 0, u + 5, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 0x30, 6, 0x30);
    return EhPckt_GuDrawSprite(list, x + 0x121, y, 0, u + 0x67, v, 0, 0);
}

/* rarity mark: ultra, super, rare */
unsigned int *shop_draw_rarity(unsigned int *list, int x, int y, int rarity)
{
    void *gim;
    int k;

    switch (rarity) {
    case 1:
        k = 2;
        break;
    case 3:
        k = 1;
        break;
    case 4:
        k = 0;
        break;
    default:
        return list;
    }
    gim = shop_res_get(0x2027);
    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x18, 12, 0x18, 12);
    return EhPckt_GuDrawSprite(list, x, y, 0, k * 0x18, 0x61, 0, 0);
}

unsigned int *shop_list_cursor(unsigned int *list)
{
    int y;
    void *gim;

    y = 0x1A;
    y += shop.cursor * 0x2D;
    gim = shop_res_get(0x2022);
    return shop_ui_draw_frame(list, 0x97, y, 0x13E, 0x2D, gim, EhGe_GetInfo()->frame);
}

/* the bubble next to the scroll bar with the sort key of the line under the cursor (as in the original,
   w/h stay uninitialised for sort 0) */
unsigned int *shop_list_key_bubble(unsigned int *list)
{
    int line = shop.top + shop.cursor;
    unsigned short s = shop.sort;
    unsigned char size;
    unsigned short ch[2];
    unsigned int key;
    int fw;
    int x, y;
    unsigned short sort;
    int w, h;

    if (line >= shop.n_items)
        return list;
    key = shop_item_key(shop_item_at(line), s);
    sort = s;
    switch (sort) {
    case 1:
        w = 0x4E;
        h = 0x14;
        break;
    case 2:
    case 4:
        w = 0x1A;
        h = 0x14;
        break;
    case 7:
        w = 0x27;
        h = 0x14;
        break;
    case 8:
    case 9:
        w = 0x30;
        h = 0x13;
        break;
    case 5:
        YgFont_SetSize(14, 14);
        fw = (YgFont_GetRepresentFontSize() >> 16 & 0xFFFF) >> 6;
        w = fw + 13;
        h = fw + 11;
        break;
    case 3:
        w = 0x1F;
        h = 0x16;
        break;
    case 6:
    case 10:
    case 11:
    case 12:
    case 13:
        w = 0x1B;
        h = 0x1B;
        break;
    }
    x = 0x1D5 - w;
    y = line * 0xCF / shop.n_items + 0x23 - h / 2;
    list = shop_ui_draw_box(list, x, y, w, h, shop_res_get(0x202A));
    if (key == 0xFFFFFFFE)
        return list;
    switch (sort) {
    case 0:
        break;
    case 1:
        YgFont_SetEhPckt(list);
        YgFont_SetSize(12, 12);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        {
            unsigned short *name = shop_pack_name(key);

            size = YgFont_GetFontSizeFit64((w - 11) << 6, name);
        }
        if (size < 8)
            size = 8;
        YgFont_SetSize(size, 12);
        YgFont_PrintLine64((x + 5) << 6, (y + 4) << 6, (w - 11) << 6, shop_pack_name(key));
        list = YgFont_GetEhPckt();
        break;
    case 2:
        if (key) {
            void *gim = shop_res_get(0x2026);
            list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
            list = EhPckt_GuTexFilter(list, 0, 0);
            list = EhGimPckt_SetTextureSimple(list, gim);
            list = EhPckt_GuSpriteMode(list, 0x11, 12, 0x11, 12);
            list = EhPckt_GuDrawSprite(list, x + 4, y + 5, 0, 0x25, 0x4C, 0, 0);
        }
        break;
    case 3:
        list = shop_draw_rarity(list, x + 5, y + 5, key);
        break;
    case 4:
        if (key)
            list = shop_ui_draw_flag_icon(list, PT(x + 6, y + 5), 2, shop_res_get(0x2026));
        break;
    case 5:
        YgFont_SetEhPckt(list);
        YgFont_SetSize(14, 14);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        {
            unsigned char *d = (unsigned char *)ch;
            int n = 4;

            if (d)
                do {
                    *d++ = 0;
                } while (--n);
        }
        ch[0] = CARD_GetTopCharCode((unsigned short)key);
        fw = YgFont_GetStrWidth(ch);
        YgFont_PrintLine64(((x + 4 + (w - 9) / 2) << 6) - fw / 2, (y + 4) << 6, w << 6, ch);
        list = YgFont_GetEhPckt();
        break;
    case 6:
        list = shop_ui_draw_icon_d(list, PT(x + 5, y + 5), shop_ui_kind_icon(key), shop_res_get(0x2026));
        break;
    case 13:
        list = shop_ui_draw_icon_e(list, PT(x + 5, y + 5), key, shop_res_get(0x2026));
        break;
    case 7:
        list = shop_ui_draw_level(list, PT(x + 5, y + 4), key, 0xFFFFFFFF, shop_res_get(0x2025));
        break;
    case 8:
        if ((int)key > 0)
            key = (int)key / 100 * 100;
        else if (key == 0xFFFFFFFF)
            key = 0xFFFF;
        list = shop_ui_draw_stat(list, (unsigned short)key << 16 | 2, PT(x + 5, y + 4), 0xA09, 0xFFFFFFFF, shop_res_get(0x2025));
        break;
    case 9:
        if ((int)key > 0)
            key = (int)key / 100 * 100;
        else if (key == 0xFFFFFFFF)
            key = 0xFFFF;
        list = shop_ui_draw_stat(list, (unsigned short)key << 16 | 3, PT(x + 5, y + 4), 0xA09, 0xFFFFFFFF, shop_res_get(0x2025));
        break;
    case 12:
        list = shop_ui_draw_icon_b(list, PT(x + 5, y + 5), key, shop_res_get(0x2023));
        break;
    case 10:
        list = shop_ui_draw_icon_a(list, PT(x + 5, y + 5), key, shop_res_get(0x2023));
        break;
    case 11:
        list = shop_ui_draw_icon_c(list, PT(x + 5, y + 5), key, shop_res_get(0x2023));
        break;
    }
    return list;
}
