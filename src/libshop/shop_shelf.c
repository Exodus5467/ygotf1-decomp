// @range 0x0880C238-0x0880D298
/* 2D layers of the shop: the counter (clerk, points, total spent, message window, the pack menu
   with completion, price and cards per pack), the shelf with the 48 pack icons in four rows, the
   blinking cursor, and the sold out / price tags of the pack under the cursor. */
#include "libshop.h"

void menu_draw(void **dl, MenuWidget *w);
unsigned short shop_pack_can_buy(int pack);
unsigned short shop_pack_price(int pack);
unsigned short shop_pack_n_cards(unsigned short pack);
unsigned short shop_pack_get_complete(unsigned short pack);
unsigned int *shop_draw_number(void *list, unsigned short x, unsigned short y, int value, unsigned short step,
                               unsigned short digits, int commas);
unsigned short *shop_pack_name(unsigned short pack);

unsigned int *shop_draw_spent(unsigned int *list);
unsigned int *shop_shelf_bg(unsigned int *list);
unsigned int *shop_shelf_icons(unsigned int *list);
unsigned int *shop_shelf_icon(unsigned int *list, int x, int y, int pack);
unsigned int *shop_shelf_pegs(unsigned int *list);
unsigned int *shop_shelf_cursor(unsigned int *list, int pack);
unsigned int *shop_shelf_closed(unsigned int *list);
unsigned int *shop_shelf_slide(unsigned int *list);
unsigned int *shop_shelf_tag(unsigned int *list);

void shop_draw_counter(void)
{
    unsigned int *list;

    list = EhPckt_Open(4, 0);
    list = shop_dl_2d(list);
    list = shop_clerk_draw(list);
    list = shop_pts_draw(list);
    list = shop_draw_spent(list);
    shop_msgwin_draw(&list);
    if (shop.state)
        menu_draw((void **)&list, &shop.menu);
    EhPckt_Close(list);
}

/* points spent this visit, under the counter */
unsigned int *shop_draw_spent(unsigned int *list)
{
    void *gim = shop_res_get(0x2002);

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x80, 0x40, 0x80, 0x40);
    list = EhPckt_GuDrawSprite(list, 0x160, 0x88, 0, 0x80, 0xC0, 0, 0);
    YgFont_SetSize(10, 12);
    YgFont_SetShadowFlg(0);
    YgFont_SetDefaultColor(0xFF0080FF);
    list = shop_draw_number(list, 0x1D5, 0x91, shop.spent, 8, 9, 1);
    if (shop.spent) {
        unsigned short minus[2] = { 0 };
        YgFont_SetEhPckt(list);
        minus[0] = '-';
        YgFont_PrintLine64(0x5F80, 0x2440, 0x1880, minus);
        list = YgFont_GetEhPckt();
    }
    YgFont_SetShadowFlg(1);
    return list;
}

/* the pack menu line: name, cards per pack, price in DP, completion in % */
unsigned int *shop_menu_draw(unsigned int *list, int x, int y)
{
    void *gim = shop_res_get(0x2002);
    unsigned short s[128];
    int px;
    int ty;
    int n;

    if (shop_pack_can_buy(shop.pack) == 0)
        return list;
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    s[0] = '%';
    s[1] = 0;
    px = x + 0x1CC;
    px -= YgFont_GetStrWidth(s) >> 6;
    ty = (y + 1) << 6;
    YgFont_PrintLine64((px + 1) << 6, ty, (480 - (px + 1)) << 6, s);
    YgFont_SetSize(12, 14);
    list = YgFont_GetEhPckt();
    list = shop_draw_number(list, px, y + 1, shop_pack_get_complete(shop.pack), 10, 3, 0);
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 12, 16, 12, 16);
        list = EhPckt_GuDrawSprite(list, px - 0x2B, y - 1, 0, 0x75, 0x91, 0, 0);
    }
    s[0] = 'D';
    s[1] = 'P';
    s[2] = 0;
    px -= 0x30;
    px -= (YgFont_GetStrWidth(s) >> 6) + 1;
    YgFont_SetDefaultColor(0xFF00FFFF);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(px << 6, ty, (480 - px) << 6, s);
    YgFont_SetSize(12, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    list = YgFont_GetEhPckt();
    list = shop_draw_number(list, px, y + 1, shop_pack_price(shop.pack), 10, 5, 0);
    n = shop_pack_n_cards(shop.pack);
    if (n >= 10) {
        list = shop_draw_number(list, px - 0x37, y + 1, n, 10, 2, 0);
        px -= 0x4D;
    } else {
        list = shop_draw_number(list, px - 0x37, y + 1, n, 10, 1, 0);
        px -= 0x43;
    }
    YgFont_SetSize(14, 14);
    s[0] = 'x';
    s[1] = 0;
    px -= (YgFont_GetStrWidth(s) >> 6) + 1;
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(px << 6, ty, (480 - px) << 6, s);
    list = YgFont_GetEhPckt();
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 10, 16, 10, 16);
        list = EhPckt_GuDrawSprite(list, px - 11, y, 0, 0x65, 0x91, 0, 0);
    }
    if (gim) {
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 10, 16, 10, 16);
        list = EhPckt_GuDrawSprite(list, x, y - 1, 0, 0x53, 0x91, 0, 0);
    }
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64((x + 12) << 6, ty, (px - 16 - (x + 12)) << 6, shop_pack_name(shop.pack));
    return YgFont_GetEhPckt();
}

void shop_draw_shelf(void)
{
    unsigned int *list;

    list = EhPckt_Open(1, 0);
    list = shop_dl_2d(list);
    list = shop_shelf_bg(list);
    list = shop_shelf_icons(list);
    list = shop_shelf_pegs(list);
    switch (shop.state) {
    case 2 ... 5:
        break;
    default:
        list = shop_shelf_cursor(list, shop.pack);
        break;
    }
    if (shop_pack_can_buy(shop.pack) == 0) {
        list = shop_shelf_closed(list);
    } else {
        list = shop_shelf_tag(list);
        list = shop_shelf_slide(list);
    }
    EhPckt_Close(list);
}

unsigned int *shop_shelf_bg(unsigned int *list)
{
    void *gim = shop_res_get(0x2001);
    unsigned int *p;
    int i;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    p = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    p = EhPckt_GuTexFilter(p, 0, 0);
    p = EhPckt_GuSpriteMode(p, 0x40, 0x100, 0x40, 0x100);
    for (i = 0; i < 7; i++)
        p = EhPckt_GuDrawSprite(p, i * 0x40, 0, 0, i * 0x40, 0, 0, 0);
    p = EhPckt_GuSpriteMode(p, 0x20, 0x100, 0x20, 0x100);
    p = EhPckt_GuDrawSprite(p, i * 0x40, 0, 0, i * 0x40, 0, 0, 0);
    p = EhPckt_GuSpriteMode(p, 0x10, 0x40, 0x40, 0x10);
    for (i = 0; i < 4; i++) {
        p = EhPckt_GuDrawSprite(p, 0x100 - (i + 1) * 0x40, 0x100, 0, 0x1E0, i * 0x40, 0, 3);
        p = EhPckt_GuDrawSprite(p, 0x200 - (i + 1) * 0x40, 0x100, 0, 0x1F0, i * 0x40, 0, 3);
    }
    return p;
}

unsigned int *shop_shelf_icons(unsigned int *list)
{
    int col;
    int row;
    unsigned int pack = 0;

    for (row = 0; row < 4; row++) {
        for (col = 0; col < 12; col++) {
            switch (shop_pack_can_buy((unsigned short)pack)) {
            case 0:
                pack++;
                continue;
            case 1:
                list = EhPckt_GuAmbientColor(list, 0xFF808080);
                break;
            default:
                list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
                break;
            }
            list = shop_shelf_icon(list, 0x56 + col * 0x16, 5 + row * 0x2F, pack);
            pack++;
        }
    }
    return list;
}

unsigned int *shop_shelf_icon(unsigned int *list, int x, int y, int pack)
{
    void *icons = shop_res_get(0x2006);
    void *panel = shop_res_get(0x2002);

    if (icons == 0 || panel == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, panel);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x18, 0x2C, 0x18, 0x2C);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x32, 0xA4, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, icons);
    list = EhPckt_GuSpriteMode(list, 0x14, 0x28, 0x14, 0x28);
    return EhPckt_GuDrawSprite(list, x, y, 0, pack % 12 * 0x14, pack / 12 * 0x28, 0, 0);
}

unsigned int *shop_shelf_pegs(unsigned int *list)
{
    void *gim = shop_res_get(0x2002);
    unsigned int *p;
    int col;
    int row;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    p = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    p = EhPckt_GuTexFilter(p, 0, 0);
    p = EhPckt_GuSpriteMode(p, 2, 8, 2, 8);
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 12; col++)
            p = EhPckt_GuDrawSprite(p, 0x5F + col * 0x16, 4 + row * 0x2F, 0, 0x83, 0x90, 0, 0);
    }
    return p;
}

/* four corners around the icon, breathing with the frame counter */
unsigned int *shop_shelf_cursor(unsigned int *list, int pack)
{
    int d;
    int x;
    int y;
    void *gim;
    int y0;
    int x0;

    x = pack % 12 * 0x16 + 0x56;
    y = pack / 12 * 0x2F + 5;
    d = EhGe_GetInfo()->frame >> 1 & 7;
    if (d > 4)
        d = 8 - d;
    gim = shop_res_get(0x2002);
    if (gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuSpriteMode(list, 12, 12, 12, 12);
    y0 = y - (d + 2);
    x0 = x - (d + 2);
    list = EhPckt_GuDrawSprite(list, x0, y0, 0, 0, 0xD6, 0, 0);
    x = (d + 2) + (x + 20) - 12U; /* unsigned: the original keeps the - 12 */
    list = EhPckt_GuDrawSprite(list, x, y0, 0, 0, 0xD6, 1, 0);
    y = (d + 2) + (y + 40) - 12U;
    list = EhPckt_GuDrawSprite(list, x0, y, 0, 0, 0xD6, 2, 0);
    return EhPckt_GuDrawSprite(list, x, y, 0, 0, 0xD6, 3, 0);
}

/* "now printing": the pack kind is not on sale yet */
unsigned int *shop_shelf_closed(unsigned int *list)
{
    void *gim = shop_res_get(0x2005);

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x4A, 0xA8, 0x4A, 0xA8);
    return EhPckt_GuDrawSprite(list, 1, -17, 0, 0, 0, 0, 0);
}

/* the pack picture sliding in from the left */
unsigned int *shop_shelf_slide(unsigned int *list)
{
    void *gim = shop_res_get(0x2002);
    int w;

    if (gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFilter(list, 1, 1);
    w = 0x48;
    if (shop.slide[1] < 0.0f)
        w -= (int)(shop.slide[1] * 3.0f) / 4;
    list = EhPckt_GuSpriteMode(list, 0x18, 0x2C, w, 0x8D);
    return EhPckt_GuDrawSprite(list, 7, 0x10, 0, 0x32, 0xA4, 0, 0);
}

/* price tag, or "sold out" */
unsigned int *shop_shelf_tag(unsigned int *list)
{
    void *gim = shop_res_get(0x2006);

    if (gim == 0)
        return list;
    switch (shop_pack_can_buy(shop.pack)) {
    case 0:
        break;
    case 1:
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0x45, 0x21, 0x45, 0x21);
        list = EhPckt_GuDrawSprite(list, 3, 0x9B, 0, 0, 0xDF, 0, 0);
        break;
    case 2:
        list = EhGimPckt_SetTextureSimple(list, gim);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0x45, 0x21, 0x45, 0x21);
        list = EhPckt_GuDrawSprite(list, 3, 0x9B, 0, 0, 0xBE, 0, 0);
        YgFont_SetSize(12, 15);
        YgFont_SetShadowFlg(0);
        YgFont_SetDefaultColor(0xFF7E0819);
        list = shop_draw_number(list, 0x34, 0xA4, shop_pack_price(shop.pack), 9, 5, 0);
        list = shop_draw_number(list, 0x35, 0xA4, shop_pack_price(shop.pack), 9, 5, 0);
        YgFont_SetShadowFlg(1);
        break;
    }
    return list;
}
