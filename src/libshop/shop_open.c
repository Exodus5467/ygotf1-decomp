// @range 0x088117B8-0x08812C60
// @rodata 0x0881C284-0x0881C29C
// @data 0x088203A0-0x08820410
/* Opening the bought packs one after the other: the pack model flies in and turns, it bursts, the
   cards fly out and turn over one by one (names drawn under them, gold for the rare ones), and the
   cards are added to the bought list (copies of the same card are counted) before the list opens. */
#include "libshop.h"
unsigned short YgSys_GetAssignButton(int flag);
void *sceVfpuMatrix4Copy(void *out, void *m);
void shop_gfx_open(void);
void shop_gfx_cards(void);

typedef struct ModelDrawOpts {  /* BOOT tgModel_Draw options, 0x34 */
    int layer[2];
    int pad[11];
} ModelDrawOpts;

typedef struct CardListCfg {    /* BOOT YgSys_CardDetail_Init argument, 0x24 */
    void *gim_icons;
    void *gim_digits;
    void *ehf;
    void *file_tbl;
    void *spelltrap;
    int pad[2];
    void *cip;                  /* +0x1C */
    int pad20;
} CardListCfg;

/* positions of the flying pack (templates of shop_result_input, copied to the stack) */
Vec4 shop_open_v3 = { -9.0f, -1.0f, -5.0f, 1.0f };      /* resting place after the fly-in */
Vec4 shop_open_v2 = { 0.0f, -20.0f, -70.0f, 1.0f };     /* fly-in: start */
Vec4 shop_open_v1 = { -9.0f, -1.0f, -5.0f, 1.0f };      /* fly-in: control point */
Vec4 shop_open_v0 = { -12.0f, 20.0f, -20.0f, 1.0f };    /* fly-in: end */
Vec4 shop_open_v5 = { -8.0f, -20.0f, 0.0f, 1.0f };      /* leaving: target */
Vec4 shop_open_v4 = { -9.0f, -1.0f, -5.0f, 1.0f };      /* leaving: origin */
Vec4 shop_open_v6 = { -9.0f, -1.0f, -5.0f, 1.0f };      /* leaving: base the offset is added to */

void YgSys_CardDetail_Init(CardListCfg *cfg);
void *malloc(unsigned int n);
void free(void *p);
int YgSys_GetRentalCount(void);
int YgSys_GetRentalCard(int i);
int YgSys_GetTrunk(unsigned short id);
int YgSys_GetMark(unsigned short id);
void EhGum_StoreMatrix(Mat4 *m);
void EhGum_LoadMatrix(Mat4 *m);
void tgModel_Animate(Model *m, float *dt);
void tgModel_Draw(Model *m, ModelDrawOpts *o);
void tgModel_SetUserCallBack(Model *m, int which, void *fn);
Mat4 *sceVfpuMatrix4Transfer(Mat4 *out, Mat4 *m, Vec4 *v);
Mat4 *mat4_mul_rot_y(Mat4 *out, Mat4 *m, float a);
Mat4 *mat4_mul_rot_x(Mat4 *out, Mat4 *m, float a);
void sceVfpuMatrix4Mul(Mat4 *r, Mat4 *a, Mat4 *b);
void sceVfpuVector4Copy(Vec4 *out, Vec4 *v);
void sceVfpuVector4Sub(Vec4 *out, Vec4 *a, Vec4 *b);
void sceVfpuVector4Scale(Vec4 *out, Vec4 *v, float s);
void sceVfpuVector4AddXYZ(Vec4 *out, Vec4 *a, Vec4 *b);
int YgSysCIP_GetCardStatus(void *c, unsigned short id, int alt);
int YgSys_GetCardOffset(unsigned short id);
unsigned short *CARD_GetCardName(unsigned short id);
int CARD_GetRarity(unsigned short id);
unsigned short shop_pack_n_cards(unsigned short pack);
unsigned short shop_ui_sort_key(unsigned short id, unsigned short *tab);
void shop_pack_open(int pack, unsigned short *out);
int YgFont_PrintLineFit64(int x, int y, int w, unsigned short *text);
void *sceGeEdramGetAddr(void);
void shop_open_layout(void);
void shop_open_fly(Vec4 *out, Vec4 *a, Vec4 *b, Vec4 *c, float t);
#ifdef __MWERKS__
int shop_open_cards_done(unsigned short speed); /* the original's caller masks speed (andi before the switch) */
#else
int shop_open_cards_done(int speed);
#endif
int shop_card_tex_hook();
int shop_card_glow(int a, Mat4 *m, int rarity, int speed, void *vram);

void shop_open_next(void);
int shop_open_next_kind(int kind);
void shop_open_add(void);
int shop_items_grow(int n);
void shop_item_refresh(ShopItem *it);
void shop_open_draw_bg(void);
void shop_open_setup(void);
void shop_open_draw_pack(ShopOpenPack *p);
void shop_open_draw_card(ShopOpenCard *c);

void shop_open_start(void)
{
    CardListCfg cfg;

    shop_open = EhHeap_Alloc(shop.heap, sizeof(ShopOpen));
    memset(shop_open, 0, sizeof(ShopOpen));
    memset(&cfg, 0, sizeof(cfg));
    cfg.gim_icons = shop_res_get(0x2023);
    cfg.gim_digits = shop_res_get(0x2025);
    cfg.ehf = shop_ehf_get(0x4010);
    cfg.file_tbl = shop_res_get(0x2031);
    cfg.spelltrap = shop_res_get(0x2030);
    cfg.cip = shop.cip;
    YgSys_CardDetail_Init(&cfg);
    memset(&shop.sel_id, 0, 0x1C);
    shop.sel_id = -1;
    shop_open_layout();
    shop_open->pack.kind = shop_open_next_kind(-1);
    YgFade_FadeIn(1, 0xFF000000, 16);
}

/* the opening, step by step; 1 once START (skip) was pressed or all packs are open */
int shop_result_input(void)
{
    PadState *pad = EhPad_Get();
    int speed = 1;
    int i;
    int all;
    int k;
    Vec4 d;
    Vec4 e;
    Vec4 c1;
    Vec4 b1;
    Vec4 a1;
    Vec4 b5;
    Vec4 a5;
    Vec4 c5;

    if (pad->b.trig & YgSys_GetAssignButton(0))
        return 1;
    if (pad->b.down & YgSys_GetAssignButton(1))
        speed += 2;
    shop_open->speed = speed;
    switch (shop_open->step) {
    case 0:
        shop_open_next();
        shop_open_setup();
        shop_open->step++;
        shop_open->timer = 0;
        YgSys_SndPlaySE(0x6268);
        break;
    case 1:
        shop_open->timer += speed;
        if (shop_open->timer >= 24) {
            e = shop_open_v3;
            sceVfpuVector4Copy(&shop_open->pack.pos, &e);
            shop_open->pack.rot = 0.0f;
            for (i = 0; i < shop_open->n_cards; i++) {
                ShopOpenCard *c = &shop_open->cards[i];
                sceVfpuVector4Copy(&c->pos, &shop_open->card_from);
                sceVfpuMatrix4Copy(&c->rot, &shop_open->card_rot);
                c->state = 0;
                c->timer = 0;
            }
            shop_open->timer = 0;
            shop_open->step = 2;
            YgSys_SndPlaySE(0x6269);
        } else {
            a1 = shop_open_v0;
            b1 = shop_open_v1;
            c1 = shop_open_v2;
            shop_open_fly(&shop_open->pack.pos, &c1, &b1, &a1, shop_open->timer / 24.0f);
            shop_open->pack.rot = shop_open->timer * 12.566371f / 24.0f;
        }
        break;
    case 2:
        shop_open->pack.speed = speed;
        break;
    case 3:
        all = 1;
        for (k = 0; k < shop_open->n_cards; k++) {
            int id = shop_open->cards[k].id;
            if (YgSysCIP_GetCardStatus(shop.cip, id, YgSys_GetCardOffset(id)))
                all = 0;
        }
        if (all) {
            shop_open->cards[0].state = 1;
            YgSys_SndPlaySE(0x6267);
            shop_open->step = 4;
        }
        break;
    case 4:
        if (shop_open_cards_done(speed)) {
            shop_open->step = 5;
            shop_open->timer = 0;
        }
        break;
    case 5:
        shop_open->timer += speed;
        if (shop_open->timer >= 12) {
            if (shop_open->opened >= shop.bought[shop_open->pack.kind]) {
                k = shop_open_next_kind(shop_open->pack.kind);
                if (k < 0)
                    return 1;
                shop_open->pack.kind = k;
                shop_open->opened = 0;
                shop_model_set_box(0x8004, shop_open->pack.kind);
            }
            shop_open->step = 0;
            shop_open->timer = 0;
        } else {
            a5 = shop_open_v4;
            b5 = shop_open_v5;
            sceVfpuVector4Sub(&d, &b5, &a5);
            sceVfpuVector4Scale(&d, &d, shop_open->timer / 12.0f);
            c5 = shop_open_v6;
            sceVfpuVector4AddXYZ(&shop_open->pack.pos, &c5, &d);
        }
        break;
    }
    return 0;
}


/* the 3D pack and cards, the names of the cards shown and the "skip" hint; the names loop is a guarded
   do/while (k = 0 in the delay slot of the guard, off = 0 inside it) */
void shop_draw_open(void)
{
    unsigned short *name;
    unsigned int *list;
    int x;
    int w;
    unsigned int color;
    int off;
    int k;
    unsigned short *hint;

    shop_gfx_open();
    EhGum_MatrixMode(2);
    shop_open_draw_bg();
    shop_gfx_cards();
    EhGum_MatrixMode(2);
    shop_open_draw_pack(&shop_open->pack);
    for (x = 0; x < shop_open->n_cards; x++) {
        ShopOpenCard *c = &shop_open->cards[x];
        if (c->state != 0 && c->state != 5)
            shop_open_draw_card(c);
    }
    list = EhPckt_Open(4, 0);
    list = shop_dl_2d(list);
    YgFont_SetEhPckt(list);
    YgFont_SetShadowFlg(0);
    k = 0;
    if (k < shop_open->n_cards) {
        off = 0;
        do {
            ShopOpenCard *c = ((ShopOpen *)((char *)shop_open + off))->cards;
            name = CARD_GetCardName(c->id);
            YgFont_SetSize(18, 18);
            if (c->state == 3) {
                w = YgFont_GetStrWidth(name);
                x = (0x7800 - w) / 2;
            } else if (c->state == 4) {
                w = YgFont_GetStrWidth(name);
                x = (0x7800 - w) / 2;
                { int t = x + w; x -= t * c->timer / 14; }
            } else if (c->state == 2) {
                w = YgFont_GetStrWidth(name);
                x = 0x7800 - (0x7800 - (0x7800 - w) / 2) * c->timer / 16;
            } else {
                continue;
            }
            color = 0xFFFFFFFF;
            YgFont_SetDefaultColor(0xFF000000);
            switch (CARD_GetRarity(c->id)) {
            case 3:
            case 4:
                YgFont_SetDefaultColor(0xFF008080);
                color = 0xFF00FFFF;
                break;
            }
            YgFont_PrintLineFit64(x & ~0x3F, 0x3840, w << 6, name);
            YgFont_PrintLineFit64(((x >> 6) + 2) << 6, 0x3840, w << 6, name);
            YgFont_PrintLineFit64(((x >> 6) + 1) << 6, 0x3800, w << 6, name);
            YgFont_PrintLineFit64(((x >> 6) + 1) << 6, 0x3880, w << 6, name);
            YgFont_SetDefaultColor(color);
            YgFont_PrintLineFit64(((x >> 6) + 1) << 6, 0x3840, w << 6, name);
        } while (k++, off += sizeof(ShopOpenCard), k < shop_open->n_cards);
    }
    YgFont_SetShadowFlg(1);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(14, 14);
    hint = YgSys_GetStrFromResource(shop_str_get(0xC001), 0x1B);
    w = YgFont_GetStrWidth(hint) + 0x40;
    YgFont_PrintLine64(0x7700 - w, 0x4300 - YgFont_GetStrHeight(),
                   w, YgSys_GetStrFromResource(shop_str_get(0xC001), 0x1B));
    EhPckt_Close(YgFont_GetEhPckt());
}

/* opens the packs left (skip), builds the display order of the bought list, goes to the list */
void shop_result_update(void)
{
    unsigned short *kind = &shop_open->pack.kind;
    unsigned short n;
    int i;

    if (*kind < 48) {
        n = shop.bought[*kind];
        if (shop_open->opened < n) {
            while (shop_open->opened < n)
                shop_open_next();
            shop_open->opened = 0;
            (*kind)++;
        }
    }
    while (*kind < 48) {
        n = shop.bought[*kind];
        while (shop_open->opened < n)
            shop_open_next();
        shop_open->opened = 0;
        (*kind)++;
    }
    if (shop_open) {
        EhHeap_Free(shop.heap, shop_open);
        shop_open = 0;
    }
    shop.order = EhHeap_Alloc(shop.heap, shop.n_items * 2);
    shop.n_owned = 0;
    for (i = 0; i < shop.n_items; i++) {
        shop.order[i] = i;
        shop.n_owned += shop_item_at(i)->count;
    }
    shop_sel_update();
    shop.sort = 1;
    shop.order_dir = 0;
    for (i = 0; i < shop.n_items; i++)
        CARD_GetRarity(shop.items[i].id);
    shop.state = 9;
}

/* opens one pack of the current kind */
void shop_open_next(void)
{
    unsigned short ids[10];
    int i;

    shop_pack_open(shop_open->pack.kind, ids);
    shop_open->n_cards = shop_pack_n_cards(shop_open->pack.kind);
    for (i = 0; i < shop_open->n_cards; i++) {
        ShopOpenCard *c = &shop_open->cards[i];
        unsigned short *r = &c->id;
        r[0] = ids[i];
        r[1] = shop_ui_sort_key(ids[i], shop_str_get(0xC003));
        r[2] = shop_open->pack.kind;
        r[3] = 1;
        c->state = 0;
    }
    shop_open->opened++;
    shop_open_add();
}

/* next kind with packs bought after `kind`, -1 if none */
int shop_open_next_kind(int kind)
{
    int k;

    for (k = kind + 1; k < 48; k++) {
        if (shop.bought[k] > 0)
            return k;
    }
    return -1;
}

/* adds the cards of the opened pack to the bought list */
void shop_open_add(void)
{
    unsigned short n = 0;
    unsigned short kind = shop_open->pack.kind;
    unsigned short idx[10];
    int i;
    int k;
    int found;

    for (i = 0; i < shop_open->n_cards; i++) {
        unsigned short id = shop_open->cards[i].id;
        found = 0;
        k = shop.n_items - 1;
        if (k >= 0) {
            ShopItem *it = &shop.items[k];
            do {
                if (kind != it->pack)
                    break;
                if (id == it->id) {
                    found = 1;
                    if (it->count < 100)
                        it->count++;
                    break;
                }
                it--;
            } while (--k >= 0);
        }
        if (!found)
            idx[n++] = i;
    }
    if (n != 0 && shop_items_grow(n)) {
        for (i = 0; i < n; i++) {
            int j = idx[i];
            ShopItem *it = &shop.items[shop.n_items++];
            it->id = shop_open->cards[j].id;
            it->key = shop_open->cards[j].key;
            it->pack = kind;
            it->count = 1;
            shop_item_refresh(it);
        }
    }
}

/* room for n more lines in the bought list */
int shop_items_grow(int n)
{
    void *tmp;
    int from_heap = 1;

    tmp = malloc(shop.n_items * sizeof(ShopItem));
    if (tmp == 0) {
        from_heap = 0;
        tmp = EhHeap_Alloc(shop.heap, shop.n_items * sizeof(ShopItem));
        if (tmp == 0)
            return 0;
    }
    memcpy(tmp, shop.items, shop.n_items * sizeof(ShopItem));
    if (shop.items)
        EhHeap_Free(shop.heap, shop.items);
    shop.items = EhHeap_Alloc(shop.heap, (shop.n_items + n) * sizeof(ShopItem));
    memcpy(shop.items, tmp, shop.n_items * sizeof(ShopItem));
    if (from_heap) {
        free(tmp);
        return 1;
    }
    EhHeap_Free(shop.heap, tmp);
    return 1;
}

/* partner decks holding the card and copies owned */
void shop_item_refresh(ShopItem *it)
{
    unsigned short id = it->id;
    int i;

    it->partners = 0;
    for (i = 0; i < YgSys_GetRentalCount(); i++) {
        if (id == (unsigned short)YgSys_GetRentalCard(i))
            it->partners++;
    }
    it->owned = YgSys_GetTrunk(id);
}

/* the duel field behind the opening */
void shop_open_draw_bg(void)
{
    ModelDrawOpts o;
    Model *m;

    memset(&o, 0, sizeof(o));
    o.layer[0] = 2;
    o.layer[1] = 2;
    EhGum_LoadIdentity();
    m = shop_model_get(0x8005);
    tgModel_Animate(m, 0);
    tgModel_Draw(m, &o);
}

/* the pack turning in front of the camera; it bursts once its animation reaches frame 40 */
void shop_open_draw_pack(ShopOpenPack *p)
{
    Mat4 m __attribute__((aligned(16)));
    Vec4 v __attribute__((aligned(16)));
    ModelDrawOpts o;
    float dt[4];
    Model *mdl;

    memset(&o, 0, sizeof(o));
    o.layer[0] = 2;
    o.layer[1] = 2;
    EhGum_LoadIdentity();
    mdl = shop_model_get(0x8004);
    memset(dt, 0, sizeof(dt));
    dt[0] = p->speed;
    EhGum_StoreMatrix(&m);
    v.y = -6.0f;
    v.w = 1.0f;
    v.x = 0.0f;
    v.z = 0.0f;
    sceVfpuMatrix4Transfer(&m, &m, &v);
    mat4_mul_rot_x(&m, &m, p->rot);
    v.y *= -1.0f;
    sceVfpuMatrix4Transfer(&m, &m, &v);
    sceVfpuVector4Copy(&v, &p->pos);
    sceVfpuMatrix4Transfer(&m, &m, &v);
    EhGum_LoadMatrix(&m);
    tgModel_Animate(mdl, dt);
    tgModel_Draw(mdl, &o);
    if (dt[0] > 0.0f && mdl->frame >= 40.0f) {
        p->speed = 0.0f;
        shop_open->step = 3;
    }
}

/* one card: model with the card picture as texture, and its glow once shown */
void shop_open_draw_card(ShopOpenCard *c)
{
    Mat4 m __attribute__((aligned(16)));
    Vec4 v __attribute__((aligned(16)));
    ModelDrawOpts o;
    Model *mdl;

    memset(&o, 0, sizeof(o));
    o.layer[0] = 2;
    o.layer[1] = 2;
    EhGum_LoadIdentity();
    mdl = shop_model_get(0x8003);
    shop_open->cur = &c->id;
    tgModel_SetUserCallBack(mdl, 0, shop_card_tex_hook);
    EhGum_StoreMatrix(&m);
    sceVfpuMatrix4Mul(&m, &m, &c->rot);
    sceVfpuVector4Copy(&v, &c->pos);
    sceVfpuMatrix4Transfer(&m, &m, &v);
    EhGum_LoadMatrix(&m);
    tgModel_Animate(mdl, 0);
    tgModel_Draw(mdl, &o);
    if (c->state == 3 && CARD_GetRarity(c->id) != 0) {
        if (shop_card_glow(c->timer, &m, (unsigned short)CARD_GetRarity(c->id), shop_open->speed,
                           (char *)sceGeEdramGetAddr() + 0x160000)) {
            c->state++;
            c->timer = 0;
        }
    }
}
