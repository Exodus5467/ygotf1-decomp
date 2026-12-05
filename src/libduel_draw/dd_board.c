// @range 0x0880E45C-0x0880FCFC
// @rodata 0x0886FE64-0x0886FE80
// @pool-eu 0x0886E600 0x0886E5F8 0x0886E5FC
// @data 0x08874EA0-0x08874F70
/* Drawing of the field and of the card objects: the layer setup, the field sheet model, the
   deck/extra/graveyard piles (a pile model with the top card on it and the count), every card
   object with its picture (models with texture hooks), the counters of the monster zones. */
#include "dd_d1.h"

void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_StoreMatrix(DdMtx *m);
void EhGum_LoadIdentity(void);
void EhGum_Translate(DdXyzw *v);
void EhGum_Scale(float *v);
void EhGum_MultMatrix(DdMtx *m);
void EhGum_Perspective(float fovy, float aspect, float near, float far);
DdXyzw *sceVfpuVector4PositiveZero(DdXyzw *out);
void sceVfpuMatrix4Transform(DdXyzw *out, DdMtx *m, DdXyzw *v);
void sceVfpuMatrix4Mul(DdMtx *out, DdMtx *a, DdMtx *b);
void sceVfpuQuaternionToMatrix(DdMtx *out, DdXyzw *q);
void tgCamera_SetParams(void *pos, void *target, void *up);
void tgCamera_SetCurMatrix(void);
unsigned int *tgLight_DisableLighting(unsigned int *list);
int tgModel_SetCurrentMotion(Model *m, int n, unsigned int flags);
void tgModel_Animate(Model *m, float *dt);
void tgModel_Draw(void *m, void *params);
void *tgModel_SetUserCallBack(Model *m, int which, void *fn);
unsigned int *EhGe_GetInfo(void);
unsigned int *EhGumPckt_UpdateMatrix(unsigned int *list);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuViewport(unsigned int *list, int cx, int cy, int w, int h);
unsigned int *EhPckt_GuAmbient(unsigned int *list, unsigned int color);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuTexFunc(void *list, int func, int comp);
void *EhPckt_GuDepthFunc(void *list, int func);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
unsigned int *dl_tex_scale(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
int YgSys_wcslen(const unsigned short *s);
unsigned short *YgSys_itow10(int v, unsigned short *out);
void *dd_card_texture(void *list, int id);
float dd_count_scale(int k, int v);
int dd_hl_count(int p, int zone);
void zone_view_save(int a);
int dv_must_answer(int player);
int dv_08835924(void);
unsigned int dv_08835AEC(int player, int zone, int index);
int dv_zone_pos(int player, int zone, int index);
int dv_zone_faceup(int player, int zone, int index);
int dv_zone_card_uid(int player, int zone, int index);
int sel_active(void);
float sel_progress(int player);
float dd_stack_y(int n);
int dd_cobj_counter_shown(DdCobj *o, DdPos at);
void *dd_counter_draw(void *list, DdPos at, DdXyzw *pos);
void dd_counter_sel(DdXyzw *pos, int stack, int n);
void *dd_lpp_phase_draw(void *list);
void dd_cursor_get(DdLoc *cur);
void *dd_cursor_draw_model(void *list, DdLoc at, int on);

extern int dd_board_hilite;            /* 0x08C3D930 the zone drawn is highlighted */
extern int dd_board_card;              /* 0x08C3D934 card on top of the pile drawn, <0 none */

/* flag 0x40 of the scene: player 0 chooses a card on the field */
void dd_board_choose_flag(void)
{
    if (dv_must_answer(0)) {
        switch (dv_08835924()) {
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            dd_scene_flags(0x40, 1);
            return;
        }
    }
    dd_scene_flags(0x40, 0);
}

/* layer 3: stencil cleared, perspective and camera of the card objects */
void dd_board_begin(void)
{
    void *list = EhPckt_GuClear(EhPckt_GuClearDepth(EhPckt_Open(3, 0), 0), 0x14);

    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(1.23972404f, 480.0f / 272.0f, 100.0f, 10000.0f);
    EhGum_MatrixMode(1);
    tgCamera_SetParams(&(DdXyz){ 0.0f, 680.0f, 700.0f }, &(DdXyz){ 0 }, &(DdXyz){ 0.0f, 1.0f, 0.0f });
    tgCamera_SetCurMatrix();
    zone_view_save(1);
    list = EhPckt_GuViewport(list, 0x84A, 0x7FC, 0x3C0, 0x220);
    list = tgLight_DisableLighting(list);
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhPckt_Close(list);
}

void dd_board_end(void)
{
    EhPckt_Close(EhPckt_GuViewport(EhPckt_Open(6, 0), 0x800, 0x800, 480, 272));
}

/* the field sheet */
void dd_board_sheet(void)
{
    int params[13];

    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    memset(params, 0, sizeof(params));
    params[0] = 3;
    params[1] = 3;
    tgModel_Draw(dd_model_get(0x10002), params);
    EhGum_PopMatrix();
}

/* layer 3: 2D overlays, then the big viewport for the cards */
void dd_board_overlay(void)
{
    void *list = EhPckt_GuViewport(EhPckt_Open(3, 0), 0x800, 0x800, 480, 272);

    list = dd_lpp_phase_draw(list);
    list = EhPckt_GuViewport(list, 0x84A, 0x7FC, 0x3C0, 0x220);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuAmbient(list, 0xFFFFFFFF);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 10);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x14);
    EhPckt_Close(list);
}

int dd_board_piles_z[4] = { 12, 13, 14, 15 };
int dd_board_zones[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
DdXyzw dd_board_zaxis = { 0.0f, 0.0f, 1.0f, 0.0f };

void dd_board_pile(float scale, DdXyzw *pos, DdXyzw *rot, int n, int card);
void dd_board_pile_count(int n);
int dd_board_pile_tex(void **list, int unused, int which);
int dd_board_pile_color(void **list);
void dd_board_card_face(unsigned short card, float scale);

/* the piles (side deck, deck, graveyard, banished) of both players */
typedef struct { int z[4]; } DdZones4;

void dd_board_piles(void)
{
    DdCobjs *b = &dd_cobjs;
    DdZones4 zones = *(DdZones4 *)dd_board_piles_z;
    int p;
    int k;
    int zone;
    int n;
    int card;
    float scale;
    DdCobj *head;
    DdCobj *o;
    DdCobj *first;
    DdXyzw pos;
    DdXyzw rot;
    int hl;

    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    for (p = 0; p < 2; p++) {
        for (k = 0; (unsigned int)k < 4; k++) {
            zone = zones.z[k];
            scale = 1.0f;
            card = 0;
            if (zone == 13 && b->en[p] == 0)
                continue;
            n = 0;
            head = dd_zone_list(p, zone);
            first = head->next;
            if (first != head) {
                for (o = first; o != head; o = o->next) {
                    if (o->t >= o->dur && !o->b4) {
                        card = o->card;
                        n++;
                    }
                }
            }
            switch (zone) {
            case 12:
            case 13:
                if (first == head)
                    break;
                card = first->card;
                if (!(first->t < first->dur)) {
                    if (first->b5)
                        break;
                    if (dv_zone_faceup(p, zone, 0) && first->uid == dv_zone_card_uid(p, zone, 0))
                        break;
                }
                card = 0;
                break;
            case 14:
            case 15:
                if (!dv_zone_faceup(p, zone, n - 1))
                    card = 0;
                break;
            }
            hl = 0;
            if (dd_scene_flags(0x40, -1) == 0 || (dv_08835AEC(p, zone, 0) & ~2) == 0) {
            } else {
                hl = 1;
            }
            dd_board_hilite = hl;
            {
                DdLoc at = { p, zone };

                dd_slot_xform(&pos, &rot, *(DdPos *)&at);
            }
            pos.y = 0.0f;
            if ((unsigned int)(zone - 12) < 2 && sel_active()) {
                scale = pos.x >= 0.0f ? 100.0f : -100.0f;
                pos.x += scale * sel_progress(p);
                scale = 1.0f - sel_progress(p);
            }
            dd_board_pile(scale, &pos, &rot, n, card);
            if (dd_scene_flags(0x80, -1) && n > 0)
                dd_board_pile_count(n);
            if (b->sel[p][zone] > 0)
                dd_counter_sel(&pos, n, b->sel[p][zone]);
        }
    }
    EhGum_PopMatrix();
}

int dd_board_card_draw(DdCobj *o, int p, int zone, int i);

typedef struct DdZones16 {
    int v[16];
} DdZones16;

/* every card object, the one under the cursor last; highlights of the zones to choose */
void dd_board_cards(void)
{
    DdZones16 zones = *(DdZones16 *)dd_board_zones;
    DdPos at = { 0 };
    unsigned int drawn[2] = { 0 };
    DdLoc cur;
    DdLoc cur2;
    int p;
    int k;
    DdCobj *head;
    DdCobj *o;
    DdCobj *cur_o;
    int i;
    int zone;
    DdZone z;
    void *list;
    DdXyzw pos;
    DdXyzw rot;
    DdMtx m;

    list = EhPckt_Open(4, 0);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuDisable(list, 0x15);
    list = EhPckt_GuDisable(list, 10);
    list = EhPckt_GuTexFunc(list, 0, 0);
    EhPckt_Close(list);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    for (p = 0; p < 2; p++) {
        at.player = p;
        for (k = 0; (unsigned int)k < 16; k++) {
            at.zone = zones.v[k];
            cur_o = 0;
            head = dd_zone_list(at.player, at.zone);
            o = head->next;
            if (o == head)
                continue;
            for (i = 0; o != head; o = o->next, i++) {
                zone = at.zone;
                switch (zone) {
                case 12:
                case 13:
                case 14:
                case 15:
                    if (o->t >= o->dur)
                        continue;
                }
                if (o->b4)
                    continue;
                if (zone == 11) {
                    DdLoc t;

                    dd_cursor_get(&t);
                    *(short *)&cur = *(short *)&t;
                    if (cur.player == p && cur.zone == 11 && cur.idx == i) {
                        cur_o = o;
                        continue;
                    }
                }
                list = EhPckt_GuEnable(EhPckt_Open(4, 0), 1);
                if (at.zone != 11)
                    list = EhPckt_GuDepthFunc(list, 7);
                else
                    list = EhPckt_GuDepthFunc(list, 1);
                EhPckt_Close(list);
                if (dd_board_card_draw(o, p, at.zone, i))
                    drawn[p] |= 1 << at.zone;
                list = EhPckt_Open(4, 0);
                EhPckt_GuDepthFunc(list, 7);
                EhPckt_Close(list);
            }
            if (cur_o) {
                DdLoc t;

                dd_cursor_get(&t);
                *(short *)&cur2 = *(short *)&t;
                EhPckt_Close(EhPckt_GuDepthFunc(EhPckt_GuEnable(EhPckt_Open(4, 0), 1), 1));
                if (dd_board_card_draw(cur_o, p, 11, cur2.idx))
                    drawn[p] |= 0x800;
                list = EhPckt_Open(4, 0);
                EhPckt_GuDepthFunc(list, 7);
                EhPckt_Close(list);
            }
        }
    }
    for (p = 0; p < 2; p++) {
        for (z = 0; z < 16; z++) {
            if (!(drawn[p] & 1 << z) && dd_scene_flags(0x40, -1) &&
                (dv_08835AEC(p, z, 0) & ~0x402) != 0) {
                drawn[p] |= 1 << z;
                at.player = p;
                at.zone = z;
                at.idx = 0;
                at.f14 = 0;
                at.f15 = 0;
                dd_slot_xform(&pos, &rot, at);
                EhGum_LoadIdentity();
                EhGum_Translate(&pos);
                sceVfpuQuaternionToMatrix(&m, &rot);
                EhGum_MultMatrix(&m);
                EhGum_MultMatrix(&m);
                list = EhPckt_Open(4, 0);
                {
                    DdLoc l = { p, z };

                    list = dd_cursor_draw_model(list, l, 1);
                }
                list = EhPckt_GuEnable(list, 5);
                EhPckt_Close(list);
            }
        }
    }
    list = EhPckt_GuTexFunc(EhPckt_Open(4, 0), 1, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    EhPckt_Close(list);
    EhGum_PopMatrix();
}


/* a scale vector the original builds and never uses (the scaling call is gone) */
static inline void dd_board_sc(float k)
{
    DdXyz sc = { 0 };

    sc.x = k;
    sc.y = k;
    sc.z = k;
}

/* one card object at place i of (p, zone); 1 when it is highlighted */
int dd_board_card_draw(DdCobj *o, int p, int zone, int i)
{
    DdCobjs *b = &dd_cobjs;
    int hilite = 0;
    int hl = 0;
    void *list = EhPckt_Open(4, 0);
    float scale;
    DdMtx m;

    if (dd_scene_flags(0x40, -1) && (dv_08835AEC(p, zone, i) & ~2) != 0)
        hilite = hl = 1;
    if (hl && ((*EhGe_GetInfo() >> 4) & 1)) {
        list = EhPckt_GuTexFunc(list, 4, 0);
        list = EhPckt_GuDisable(list, 10);
        list = EhPckt_GuAmbientColor(list, 0xFF404040);
    } else {
        list = EhPckt_GuTexFunc(list, 1, 0);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    }
    EhPckt_Close(list);
    scale = dd_count_scale(p, zone);
    EhGum_LoadIdentity();
    {
        DdXyzw off = { 0 };

        if (zone == 11 && sel_active()) {
            dd_board_sc(1.0f - sel_progress(p));
            if (o->pos.z >= 0.0f)
                off.y = -150.0f;
            else
                off.y = 250.0f;
            off.y *= sel_progress(p);
        }
        EhGum_Translate(&o->pos);
        EhGum_Translate(&off);
    }
    sceVfpuQuaternionToMatrix(&m, &o->rot);
    EhGum_MultMatrix(&m);
    dd_board_card_face(0, scale);
    {
        DdXyzw axis = dd_board_zaxis;

        sceVfpuQuaternionToMatrix(&m, &axis);
        EhGum_MultMatrix(&m);
    }
    dd_board_card_face(o->card, scale);
    if (hilite) {
        DdLoc at = { p, zone, i };

        list = dd_cursor_draw_model(EhPckt_Open(4, 0), at, 1);
        list = EhPckt_GuEnable(list, 5);
        EhPckt_Close(list);
    }
    if (b->sel[p][zone] > 0)
        dd_counter_sel(&o->pos, 0, b->sel[p][zone]);
    return hilite;
}

/* overlays of the cards on the field (attack/defense position markers...) */
void dd_board_marks(void)
{
    DdPos at = { 0 };
    void *list;
    void *gim;
    int p;
    int z;
    DdCobj *head;
    DdCobj *o;

    list = EhPckt_Open(6, 0);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    gim = dd_gim_get(0x40006);
    if (gim)
        list = EhGimPckt_SetTextureSimple(list, gim);
    for (p = 0; p < 2; p++) {
        at.player = p;
        for (z = 0; z <= 4; z++) {
            at.zone = z;
            at.idx = 0;
            at.f14 = dv_zone_faceup(p, z, 0);
            at.f15 = dv_zone_pos(p, z, 0);
            head = dd_zone_list(at.player, at.zone);
            o = head->next;
            if (o != head && dd_cobj_counter_shown(o, at))
                list = dd_counter_draw(list, at, &o->pos1);
        }
    }
    list = EhPckt_GuEnable(list, 1);
    EhPckt_Close(list);
}

/* the pile model with n cards and the top card */
void dd_board_pile(float scale, DdXyzw *pos, DdXyzw *rot, int n, int card)
{
    int params[13];
    float upd[4];
    float sc[3] = { scale, scale, scale };
    DdMtx m;
    Model *mdl;

    if (n <= 0)
        return;
    EhGum_LoadIdentity();
    EhGum_Translate(pos);
    sceVfpuQuaternionToMatrix(&m, rot);
    EhGum_MultMatrix(&m);
    EhGum_Scale(sc);
    mdl = dd_model_get(0x10003);
    memset(upd, 0, sizeof(upd));
    upd[0] = (float)n;
    tgModel_SetCurrentMotion(mdl, 0, 0);
    tgModel_Animate(mdl, upd);
    tgModel_SetUserCallBack(mdl, 0, dd_board_pile_tex);
    tgModel_SetUserCallBack(mdl, 1, dd_board_pile_color);
    dd_board_card = card;
    memset(params, 0, sizeof(params));
    params[0] = 4;
    params[1] = 4;
    tgModel_Draw(mdl, params);
}

/* the count of a pile, projected on screen above it */
void dd_board_pile_count(int n)
{
    unsigned short txt[16];
    DdMtx all;
    DdXyzw s;
    DdMtx vp;
    DdMtx view;
    DdMtx proj;
    DdMtx world;
    DdXyzw p;
    unsigned short *c;
    int x;
    int y;
    void *list;
    void *gim;

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(&view);
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(&proj);
    sceVfpuMatrix4Mul(&vp, &proj, &view);
    EhGum_MatrixMode(2);
    EhGum_StoreMatrix(&world);
    sceVfpuMatrix4Mul(&all, &vp, &world);
    sceVfpuVector4PositiveZero(&p);
    p.y = dd_stack_y(n);
    p.y += 0.1f;
    p.w = 1.0f;
    sceVfpuMatrix4Transform(&s, &all, &p);
    s.x = s.x * 480.0f / s.w;
    s.y = s.y * -272.0f / s.w;
    s.x += 2122.0f;
    s.y += 2044.0f;
    s.x -= 1808.0f;
    s.y -= 1912.0f;
    c = YgSys_itow10(n, txt);
    x = (int)(s.x - (float)(YgSys_wcslen(c) * 7 / 2));
    y = (int)(s.y - 4.0f);
    list = EhPckt_Open(4, 0);
    gim = dd_gim_get(0x40006);
    if (gim)
        list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    for (; *c; x += 7, c++) {
        list = EhPckt_GuSpriteMode(list, 7, 9, 7, 9);
        list = EhPckt_GuDrawSprite(list, x, y, 0, (*c - '0') * 7, 0, 0, 0);
    }
    list = EhPckt_GuTexFilter(list, 1, 1);
    list = EhPckt_GuEnable(list, 1);
    EhPckt_Close(list);
}

/* texture hook of the pile model: the top card picture */
int dd_board_pile_tex(void **list, int unused, int which)
{
    if (which != 1)
        return 0;
    if (dd_board_card < 0)
        return 0;
    *list = dl_tex_scale(dl_tex_offset(EhPckt_GuTexFunc(EhPckt_GuEnable(dd_card_texture(*list, dd_board_card), 9), 0, 0), 0.0f, 1.0f), 1.0f, -1.0f);
    return 1;
}

/* colour hook of the pile model: dimmed while it can be chosen (blinking) */
int dd_board_pile_color(void **list)
{
    void *l = *list;

    if (dd_board_hilite != 0 && (*EhGe_GetInfo() >> 4 & 1)) {
        l = EhPckt_GuTexFunc(l, 4, 0);
        l = EhPckt_GuDisable(l, 10);
        *list = EhPckt_GuAmbientColor(l, 0xFF404040);
    } else {
        l = EhPckt_GuTexFunc(l, 1, 0);
        *list = EhPckt_GuAmbientColor(l, 0xFFFFFFFF);
    }
    return 0;
}

typedef struct DdCardVtx {
    float u, v;
    float x, y, z;
} DdCardVtx;

DdCardVtx dd_board_card_quad[4] = {
    { -0.4921875f, -0.4921875f, -31.0f, 0.0f, -44.0f },
    { -0.4921875f, 0.4921875f, -31.0f, 0.0f, 44.0f },
    { 0.4921875f, -0.4921875f, 31.0f, 0.0f, -44.0f },
    { 0.4921875f, 0.4921875f, 31.0f, 0.0f, 44.0f },
};

/* one face of a card (picture `card`, 0 the back) scaled for its zone */
void dd_board_card_face(unsigned short card, float scale)
{
    void *list = EhPckt_Open(4, 0);
    float k;

    list = dl_tex_offset(list, 0.5f, 0.5f);
    k = scale / 64.0f + 1.0f;
    list = dl_tex_scale(list, k, k);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = dd_card_texture(list, card);
    list = EhGumPckt_UpdateMatrix(list);
    list = EhPckt_GuDrawArray(list, 4, 0x183, 4, 0, dd_board_card_quad);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(list, 1.0f, 1.0f);
    list = EhPckt_GuTexWrap(list, 0, 0);
    EhPckt_Close(list);
}
