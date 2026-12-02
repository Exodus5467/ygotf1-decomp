// @range 0x088052F8-0x08805AB4
// @data 0x0881C890-0x0881C900
/* The lit layer of the pack opening and the card layer (light, projection, cameras), the GE state they
   share, and helpers over the bought list (card under the cursor, adding the cards to the collection,
   copies of a card) and the shelf boxes. */
#include "libshop.h"

extern Light shop_light;
extern Vec4 shop_cam2_pos, shop_cam2_target, shop_cam2_up;
extern Vec4 shop_cam3_pos, shop_cam3_target, shop_cam3_up;



/* lit 3D layer: the pack opening */
void shop_gfx_open(void)
{
    unsigned int *list;

    list = EhPckt_Open(2, 0);
    memset(&shop_light, 0, sizeof(shop_light));
    shop_light.type = 0;
    shop_light.ambient = 0xFF000000;
    shop_light.diffuse = 0xFFFFFFFF;
    shop_light.specular = 0;
    shop_light.pos = (Vec3){ 0.0f, -0.227982432f, 0.973665237f };
    shop_light.att[0] = 1.0f;
    list = tgLight_EnableLighting(list);
    list = tgLight_Enable(list, 0);
    list = tgLight_Ambient(list, 0xFF4C4C4C);
    list = shop_ge_state(list);
    list = EhPckt_GuFog(0.0f, 30.0f, list, 0x330019);
    list = EhPckt_GuEnable(list, 7);
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(1.55479038f, 1.7647059f, 1.0f, 20.0f);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(1);
    {
        Vec4 pos, target, up;
        up = shop_cam2_up;
        target = shop_cam2_target;
        pos = shop_cam2_pos;
        tgCamera_SetParams(&pos, &target, &up);
    }
    tgCamera_SetCurMatrix();
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhPckt_Close(list);
}

Vec4 shop_cam2_pos = { 1.53244734f, 3.12566876f, 6.26977777f, 1.0f };
Vec4 shop_cam2_target = { -21.3451767f, -66.1514969f, -62.1209259f, 1.0f };
Vec4 shop_cam2_up = { -0.283192217f, 0.719516993f, -0.634111583f, 0.0f };

/* unlit 3D layer: the cards coming out */
void shop_gfx_cards(void)
{
    unsigned int *list;

    list = EhPckt_Open(2, 0);
    list = tgLight_DisableLighting(list);
    list = shop_ge_state(list);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(0.696166515f, 1.7647059f, 1.0f, 100.0f);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(1);
    {
        Vec4 pos, target, up;
        up = shop_cam3_up;
        target = shop_cam3_target;
        pos = shop_cam3_pos;
        tgCamera_SetParams(&pos, &target, &up);
    }
    tgCamera_SetCurMatrix();
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhPckt_Close(list);
}

Vec4 shop_cam3_pos = { -2.26097107f, 17.3653641f, 17.779047f, 1.0f };
Vec4 shop_cam3_target = { 11.4001017f, -27.6475983f, -70.4661179f, 1.0f };
Vec4 shop_cam3_up = { 0.0688634515f, 0.892963231f, -0.444830865f, 0.0f };

/* GE state shared by the 3D layers */
unsigned int *shop_ge_state(unsigned int *list)
{
    list = EhPckt_GuOffset(list, 0x710, 0x778);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    list = EhPckt_GuDepthRange(list, 0xFFFF, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuEnable(list, 2);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDepthFunc(list, 7);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x14);
    return EhPckt_GuColor(list, 0xFF0000FF);
}

/* the card under the cursor; restarts the info timer when it changes */
void shop_sel_update(void)
{
    ShopItem *it = shop_cur_item();
    int id;

    if (it == 0) {
        shop.sel_id = -1;
    } else if ((id = it->id) == 0) {
        shop.sel_id = -1;
    } else if (shop.sel_id != id) {
        shop.sel_id = id;
        shop.sel_timer = 0;
    }
}

/* mode 1: waits for the deck pack, then mode 2 */
void shop_wait_deck_pack(void)
{
    switch (shop.mode) {
    case 1:
        if (shop_load_deck_pack())
            shop.mode = 2;
        break;
    }
}

/* adds the bought cards to the collection */
void shop_items_commit(void)
{
    int i;
    int j;

    for (i = 0; i < shop.n_items; i++) {
        unsigned short n = shop.items[i].count;
        unsigned short id = shop.items[i].id;
        for (j = 0; j < n; j++)
            YgSys_UpdateTrunk(id, 1);
    }
}

/* a pack on the shelf with its picture and name */
#if VERSION >= VERSION_EU
unsigned int *shop_draw_box(void *list, ShopBox *b, int x, int y, int w)
#else
unsigned int *shop_draw_box(void *list, ShopBox *b, int x, int y)
#endif
{
    UiIconText p;

    memset(&p, 0, sizeof(p));
    p.w = 0x11;
    p.h = 0x11;
    p.u = b->x;
    p.v = b->y;
    p.gim = shop_res_get(b->gim);
    p.text = YgSys_GetStrFromResource(shop_str_get(0xC001), b->name);
#if VERSION >= VERSION_EU
    return shop_ui_draw_icon_text(list, &p, x, y, w);
#else
    return shop_ui_draw_icon_text(list, &p, x, y);
#endif
}

/* copies of card `id` in the bought list */
unsigned short shop_items_count(unsigned short id)
{
    unsigned short n = 0;
    int i;

    for (i = 0; i < shop.n_items; i++) {
        if (id == shop.items[i].id)
            n += shop.items[i].count;
    }
    return n;
}
