// @range 0x08807CAC-0x08808B44
// @rodata 0x0881C140-0x0881C15C
/* Shop setup (GE state, fonts, music, the message window, the menu), the reset after a pack was
   opened, the model allocator, the frame draw of every layer, and the clerk over the counter: her two
   EHF (eyes and mouth) animated by a small state machine, and her voice lines. */
#include "libshop.h"

void YgFont_SetJpnTabooFlg(int on);
void YgFont_SetChColorFlg(int on);
void YgFont_SetShadowFlg(int on);
void YgFont_SetWordSeparateFlg(int on);
void YgFont_SetLinePitch(int v);
void YgSys_SndUnLoadBGMAll(void);
void YgSys_SndLoadPack(int x);
unsigned int YgSys_SndGetPlayingInfo(int id);
void YgSys_SndPlaySE(int id);
int YgSys_rand(void);
int YgFade_Draw(void **list);
unsigned int *tgDraw_Init(unsigned int *list);
unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular);
unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int comps);
unsigned int *dl_specular_power(float p, unsigned int *list);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
unsigned int *EhPckt_GuBoneMatrix(unsigned int *list, int index, float *m);
Mat4 *sceVfpuMatrix4Unit(Mat4 *out);
GfxState *EhGe_GetInfo(void);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *e, EhfOpts *o);
int EhfDraw_GetCurrentFrame(void *e);
int EhfDraw_SetLoopRange(void *e, int target, int limit);
void YgSelWnd_Init(MenuWidget *w);

void shop_gfx_init(void);
void *shop_model_alloc(unsigned int size);
void shop_model_free(void *p);
void shop_clerk_init(int alt);
void shop_clerk_set(int state);
int shop_clerk_voice_busy(void);
void shop_packs_refresh(void);
void shop_msgwin_init(void *heap, int a1, int a2, int a3, int a4, int a5);
void shop_tabs_setup(int x, int y, int w, int h);
#ifdef __MWERKS__
void *shop_menu_draw(void *dl, int x, int y, int w, int h);
#else
unsigned int *shop_menu_draw(unsigned int *list, int x, int y); /* used as a MenuDrawRectFn, w/h not read */
#endif
int shop_pack_can_buy(int pack);
unsigned short shop_pack_rank(unsigned short pack);
int shop_bought_total(void);
void shop_draw_shelf(void);
void shop_draw_shelf_ui(void);
void shop_draw_counter(void);
void shop_draw_open(void);
void shop_draw_list(void);
unsigned int *shop_dialog_draw(unsigned int *list);

void shop_setup(int alt)
{
    MenuWidget *w;
    MenuItemDef *d;

    shop_gfx_init();
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    YgFont_SetLinePitch(0);
    YgSys_SndUnLoadBGMAll();
    YgSys_SndLoadPack(0x14F);
    shop_clerk_init(alt);
    shop_packs_refresh();
    shop_msgwin_init(shop.heap, 2, 0x1DC, 14, 0, 0);
    shop_msgwin_open();
    shop_tabs_setup(480, 2, 0x16A, 2);
    w = &shop.menu;
    d = &w->def;
    memset(w, 0, sizeof(MenuWidget));
    d->visible = 1;
    d->font_flag4 = 1;
    d->style = 2;
    d->x = 2;
    d->pad_l = 2;
    d->open_anim = 2;
    d->close_anim = 2;
    d->y = 0xBE;
    d->w = 0x1DC;
    d->h = 0x18;
    d->color = -1;
    w->heap = shop.heap;
    w->no_input = 1;
    w->style = 2;
    w->draw_all = (MenuDrawRectFn)shop_menu_draw;
    d->pad_t = 0;
    YgSelWnd_Init(w);
}

/* back from the pack opening: frees the card list, back to the shelf */
void shop_after_open(void)
{
    if (shop.items) {
        EhHeap_Free(shop.heap, shop.items);
        shop.items = 0;
    }
    if (shop.order) {
        EhHeap_Free(shop.heap, shop.order);
        shop.order = 0;
    }
    shop_packs_refresh();
    shop.pack = 0;
    shop.top = 0;
    shop.cursor = 0;
    shop.n_items = 0;
    memset(shop.bought, 0, sizeof(shop.bought));
    shop.spent = 0;
    shop_model_set_box(0x8002, shop.pack);
    shop_model_set_box(0x8001, shop.pack);
    shop_clerk_load();
    shop_msgwin_open();
    shop.state = 0;
}

/* GE state of the whole screen, the two lights, projection and the bone matrices */
void shop_gfx_init(void)
{
    unsigned int *list;
    Mat4 m;
    int i;

    list = EhPckt_Open(0, 0);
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
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 6);
    list = EhPckt_GuDisable(list, 0x12);
    list = EhPckt_GuDisable(list, 0x11);
    list = EhPckt_GuDisable(list, 0x15);
    list = EhPckt_GuColor(list, 0xFF0000FF);
    list = tgDraw_Init(list);
    tgModel_SetAllocFunc(shop_model_alloc, shop_model_free);
    list = tgLight_EnableLighting(list);
    list = tgLight_Enable(list, 0);
    list = tgLight_Enable(list, 1);
    list = tgLight_Ambient(list, 0xFF202020);
    list = EhPckt_GuModelColor(list, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
    list = EhPckt_GuColorMaterial(list, 7);
    list = dl_specular_power(10.0f, list);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(0.0f, 1.7647059f, 5.0f, 300.0f);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    list = EhPckt_GuClearColor(list, 0xFF770000);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(1.0f, -1.0f, list);
    list = EhPckt_GuEnable(list, 9);
    sceVfpuMatrix4Unit(&m);
    for (i = 0; i < 8; i++)
        list = EhPckt_GuBoneMatrix(list, i, m.m);
    EhPckt_Close(list);
}

void *shop_model_alloc(unsigned int size)
{
    return EhHeap_Alloc(shop.heap, size);
}

void shop_model_free(void *p)
{
    EhHeap_Free(shop.heap, p);
}

/* frame draw: clear, the scene of the state, the dialog, the fade */
void shop_draw_all(void)
{
    unsigned int *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    if (shop.state == 15)
        return;
    if (shop.state <= 6 || shop.state == 7) {
        shop_draw_shelf();
        shop_draw_shelf_ui();
        shop_draw_counter();
    } else if (shop.state == 8) {
        shop_draw_open();
    } else if (shop.state >= 9 && shop.state < 15) {
        list = EhPckt_Open(0, 0);
        list = EhPckt_GuClearColor(list, 0xFF000000);
        list = EhPckt_GuClearStencil(list, 0);
        list = EhPckt_GuClearDepth(list, 0);
        list = EhPckt_GuClear(list, 0x17);
        EhPckt_Close(list);
        shop_draw_list();
    }
    if (shop.hud) {
        list = EhPckt_Open(4, 0);
        list = shop_dialog_draw(list);
        EhPckt_Close(list);
    }
    list = EhPckt_Open(5, 0);
    list = EhPckt_GuDisable(list, 1);
    YgFade_Draw((void **)&list);
    EhPckt_Close(list);
}

void shop_clerk_init(int alt)
{
    memset(&shop_clerk, 0, sizeof(shop_clerk));
    shop_clerk.alt = alt;
    shop_clerk_set(0);
    if ((unsigned short)alt == 0)
        YgSys_SndLoadPack(0x149);
    else
        YgSys_SndLoadPack(0x148);
}

void shop_clerk_load(void)
{
    if (shop_clerk.alt == 0) {
        shop_clerk.eyes = shop_ehf_get(0x4001);
        shop_clerk.mouth = shop_ehf_get(0x4002);
    } else {
        shop_clerk.eyes = shop_ehf_get(0x4003);
        shop_clerk.mouth = shop_ehf_get(0x4004);
    }
    shop_clerk_set(1);
}

void shop_clerk_update(void)
{
    switch (shop_clerk.state) {
    case 1:
        if (shop_clerk.slide > 13)
            shop_clerk.slide -= 13;
        else
            shop_clerk_set(2);
        break;
    case 3:
        if (shop_msg_typing() == 0 && EhfDraw_GetCurrentFrame(shop_clerk.mouth) == 12) {
            shop_clerk.state = 2;
            EhfDraw_SetLoopRange(shop_clerk.mouth, 0, 1);
        }
    case 2:
        if (shop_clerk.count >= shop_clerk.timeout) {
            if (EhfDraw_GetCurrentFrame(shop_clerk.eyes) == 12) {
                shop_clerk.count = 0;
                shop_clerk.timeout = YgSys_rand() % 210 + 90;
                EhfDraw_SetLoopRange(shop_clerk.eyes, 0, 1);
            }
        } else {
            shop_clerk.count++;
            if (shop_clerk.count >= shop_clerk.timeout)
                EhfDraw_SetLoopRange(shop_clerk.eyes, 6, 13);
        }
        break;
    case 4:
        if (shop_clerk.count++ >= shop_clerk.timeout)
            shop_clerk_set(2);
        break;
    case 5:
        shop_clerk.slide += 13;
        if (shop_clerk.slide < 124)
            shop_clerk.state = 0;
        break;
    }
}

unsigned int *shop_clerk_draw(unsigned int *list)
{
    EhfOpts o;

    memset(&o, 0, sizeof(o));
    o.time = EhGe_GetInfo()->frame;
    if (shop_clerk.slide) {
        o.flags |= 0x10000;
        o.x = shop_clerk.slide;
    }
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, shop_clerk.eyes, &o);
    list = EhfDraw_DrawParam(list, shop_clerk.mouth, &o);
    return EhfDraw_SetupViewPost(list);
}

void shop_clerk_set(int state)
{
    switch (state) {
    case 1:
        shop_clerk.slide = 124;
        shop_clerk.count = 0;
        shop_clerk.timeout = 9;
        EhfDraw_SetLoopRange(shop_clerk.eyes, 0, 1);
        EhfDraw_SetLoopRange(shop_clerk.mouth, 0, 1);
        break;
    case 2:
        shop_clerk.slide = 0;
        shop_clerk.count = 0;
        shop_clerk.timeout = YgSys_rand() % 210 + 90;
        EhfDraw_SetLoopRange(shop_clerk.eyes, 0, 1);
        EhfDraw_SetLoopRange(shop_clerk.mouth, 0, 1);
        break;
    case 3:
        shop_clerk.slide = 0;
        EhfDraw_SetLoopRange(shop_clerk.mouth, 6, 13);
        break;
    case 4:
        shop_clerk.slide = 0;
        shop_clerk.count = 0;
        shop_clerk.timeout = 32;
        EhfDraw_SetLoopRange(shop_clerk.eyes, 15, 16);
        EhfDraw_SetLoopRange(shop_clerk.mouth, 15, 16);
        break;
    case 5:
        shop_clerk.slide = 0;
        shop_clerk.count = 0;
        shop_clerk.timeout = 9;
        EhfDraw_SetLoopRange(shop_clerk.eyes, 0, 1);
        EhfDraw_SetLoopRange(shop_clerk.mouth, 0, 1);
        break;
    }
    shop_clerk.state = state;
}

/* voice line of the clerk for an event (Japanese only) */
void shop_clerk_voice(unsigned short what)
{
    int pack = shop.pack;
    int se = -1;
    int r;

    if (YgSys_GetLang() != 0)
        return;
    if ((unsigned short)shop_pack_can_buy(shop.pack) != 2)
        pack = se;
    switch (what) {
    case 0:
        if (YgSys_rand() % 2)
            se = 0;
        else
            se = 1;
        break;
    case 1:
        se = 2;
        break;
    case 2:
        if (pack < 0)
            return;
        r = shop_pack_rank(pack);
        if (r >= 5)
            return;
        se = r + 3;
        break;
    case 3:
        r = shop_bought_total();
        if (r > 0 && r % 20 == 0)
            se = 11;
        else if (YgSys_rand() % 2)
            se = 8;
        else
            se = 9;
        break;
    case 4:
        se = 13;
        break;
    case 5:
        if (shop.mode == 0)
            se = 14;
        break;
    case 6:
        se = 10;
        break;
    }
    if (se >= 0 && shop_clerk_voice_busy() == 0) {
        if (shop_clerk.alt == 0)
            se += 0x61FF;
        else
            se += 0x61EC;
        YgSys_SndPlaySE(se);
    }
}

/* 1 while one of the clerk's voice lines plays */
int shop_clerk_voice_busy(void)
{
    int base;
    int i;

    if (shop_clerk.alt == 0)
        base = 0x61FF;
    else
        base = 0x61EC;
    for (i = 0; i <= 14; i++) {
        if (!(YgSys_SndGetPlayingInfo(base + i) & 0x21) == 0)
            return 1;
    }
    return 0;
}
