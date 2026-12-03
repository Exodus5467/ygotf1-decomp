// @range 0x0880C8E8-0x0880F9C0
// @data 0x0881A774-0x0881B9B0
// @rodata 0x08819FF8-0x0881A0D0
/* Partner / versus panel of the start menu: who plays with and against whom (faces, names, decks),
   the slide-in animations of its EHF layers and the small text and sprite helpers it draws with. */
#include "libduel_mgr.h"
#include "game.h"

typedef struct DmgrSpr {               /* a sprite of the panel textures, 10 bytes */
    unsigned char file;                /* index into the gim names, 0 = by language */
    unsigned char pad;
    short r[4];                        /* u, v, w, h */
} DmgrSpr;

typedef struct DmgrXY { short x, y; } DmgrXY;
typedef struct DmgrXY4 { DmgrXY v[4]; } DmgrXY4;   /* position tables copied to the stack whole */
typedef struct DmgrXY2 { DmgrXY v[2]; } DmgrXY2;
typedef struct DmgrS4 { short v[4]; } DmgrS4;
typedef struct DmgrS2 { short v[2]; } DmgrS2;
typedef struct DmgrPtGims { char n[10][0x40]; } DmgrPtGims;
typedef struct DmgrPtSprs { DmgrSpr s[24]; } DmgrPtSprs;
typedef struct DmgrNoDeck { unsigned short v[16]; } DmgrNoDeck;

typedef struct DmgrPtView {           /* dmgr_pt from +0x10, as the panel draw code addresses it */
    unsigned char net;
    unsigned char mode;
    unsigned char pad[2];
    DmgrPtEnt ent[4];
} DmgrPtView;

typedef struct DmgrChr {               /* face sprites of a character, 0x18 */
    unsigned short id : 10;
    unsigned short grp : 3;
    unsigned short nvar : 2;
    unsigned short b15 : 1;
    unsigned short pad;
    const char *code[3];
    int face;                          /* +0x10 first face index, -1 none */
    int pad14;
} DmgrChr;

/* &dmgr_pt->ent[i]; written as pointer arithmetic, which adds the index first as the original does */
#define PT_ENT(i) ((DmgrPtEnt *)dmgr_pt->ent + (i))

/* BOOT */
int YgSys_GetLang(void);
void *EhFolder_SearchFile(void *pack, const char *name, int *size);
int EhfDraw_SetLoopRange(void *e, int target, int limit);
int EhfDraw_GetCurrentFrame(void *e);
int EhfDraw_SetLocation(void *e, int a, int b);
int YgFade_Draw(unsigned int **list);
void YgSys_SndPlaySE(int id);
void *YgSys_Recipe_GetNameFromID(int id);
SaveRec *YgSys_GetUserRecipePtr(int i);
void *YgSys_GetChrNameFromID(int set, int id);
void YgSys_GetDeckName(void *dst);
int YgSys_GetChrPatternID(unsigned short c, int a);
int YgSys_GetChrComponent(int c, unsigned char *out);
void *EhGe_GetInfo(void);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *e, void *opts);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *g);
unsigned int *EhGimPckt_SetTextureFrameLevel(unsigned int *list, void *g, int a, int b, int c, int d);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
void YgFont_SetSize(int w, int h);
void YgFont_SetShadowFlg(int on);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
int YgFont_GetStrWidth(void *text);
void YgFont_SetEhPckt(void *list);
unsigned int *YgFont_GetEhPckt(void);
int YgFont_PrintLineFit64(int x, int y, int w, void *text);
int YgFont_PrintLine64(int x, int y, int w, void *text);

/* this module */
void dmgr_pt_setup(int mode);
void dmgr_pt_fill(int mode);
void dmgr_pt_set(short i, int kind, int type2, int src, int deck);
void dmgr_pt_set_name(short i, int kind, int type2, int src, int deck, void *name);
void dmgr_pt_set_all(short i, int kind, int type2, int src, int deck, void *name, void *deckname);
void dmgr_pt_anim_start(int on, int len);
int dmgr_pt_flip(int mode, int i);
void dmgr_pt_load(int i, int mode, int from, int to);
void dmgr_pt_anim(int i, int mode, int from, int to);
int dmgr_pt_frame(int i);
int dmgr_pt_set_pos(int i, int a, int b);
unsigned int *dmgr_pt_draw_ehf(unsigned int *list, int i);
unsigned int *dmgr_pt_draw_faces(unsigned int *list, int mode);
unsigned int *dmgr_pt_draw_names(unsigned int *list, int mode);
unsigned int *dmgr_pt_draw_name(unsigned int *list, DmgrPtEnt *e, int x, int y, int w, int small);
unsigned int *dmgr_pt_draw_decks(unsigned int *list, int mode);
unsigned int *dmgr_pt_draw_deck(unsigned int *list, int i, DmgrPtEnt *e, int x, int y, int w);
unsigned int *dmgr_pt_draw_frames(unsigned int *list, int mode);
unsigned int *dmgr_pt_draw_face(unsigned int *list, int mode, unsigned short kind, unsigned short var, short x, short y);
unsigned int *dmgr_pt_draw_body(unsigned int *list, unsigned short kind, short x, short y);
int dmgr_pt_face_uv(int mode, unsigned short kind, unsigned short var, short *u, short *v);
unsigned int *dmgr_pt_sprite_def(unsigned int *list, int i, short x, short y);
unsigned int *dmgr_pt_gfx_setup(unsigned int *list, int unused);
unsigned int *dmgr_pt_sprite(unsigned int *list, int i, short x, short y, short w, short h, short u, short v,
                             short tw, short th);
void dmgr_anim_stop(DmgrAnim *a);
void dmgr_anim_start(DmgrAnim *a, int on, int len);
int dmgr_anim_step(DmgrAnim *a);
int dmgr_anim_get(DmgrAnim *a, short *cur, short *len);
unsigned int *dmgr_text_draw(unsigned int *list, int x, int y, int w, void *text, int align);
unsigned int *dmgr_text_wide(unsigned int *list, int x, int y, int w, void *text);
unsigned int *dmgr_text_sjis(unsigned int *list, int x, int y, int w, void *text);
unsigned int *dmgr_pt_draw_chr(unsigned int *list, unsigned short kind, int x, int y, int scale, void *face,
                               void *body);
DmgrChr *dmgr_chr_find(unsigned short id);
int dmgr_chr_face(unsigned short id, unsigned short var);
extern DmgrChr dmgr_chr_tab[41];

void dmgr_partner_init(void *heap, void *pack, int mode)
{
    DmgrPartner *p;

    p = dmgr_pt = EhHeap_Alloc(heap, sizeof *p);
    memset(p, 0, sizeof *p);
    p->heap = heap;
    p->pack = pack;
    dmgr_pt_setup(mode);
}

void dmgr_partner_free(void)
{
    EhHeap_Free(dmgr_pt->heap, dmgr_pt);
}

void dmgr_pt_setup(int mode)
{
    DmgrPartner *p = dmgr_pt;
    unsigned char *q = &p->net;
    int f1 = 0;
    int t1 = 0;
    int f2 = 0;
    int t2 = 0x1D;

    memset(q, 0, 0x44);
    q[1] = mode;
    q[0] = YgSys_IsNetActive();
    switch (p->mode) {
    case 0:
    case 1:
    case 5:
    case 8:
        t1 = t2;
        break;
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 9:
        f1 = 100;
        t1 = 0x81;
        break;
    case 10:
        break;
    }
    if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
        f2 = 100;
        t2 = 0x81;
    }
    switch (p->mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        p->state = 4;
        break;
    case 8:
    case 9:
        dmgr_pt_fill(p->mode);
        p->state = 2;
        if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
            dmgr_pt_load(3, 2, 100, 0x81);
        }
        dmgr_pt_load(1, 2, f1, t1);
        dmgr_pt_load(2, 2, f2, t2);
        dmgr_pt_load(0, 2, 0, 0);
        dmgr_pt_anim_start(1, 10);
        break;
    case 10:
        dmgr_pt_fill(p->mode);
        break;
    }
}

void dmgr_pt_fill(int mode)
{
    unsigned char *net = &dmgr_pt->net;
    DmgrGameHdr *gs = (DmgrGameHdr *)YgSys_GetDuelSettingPtr();
    PlayerSlot *s;
    int n = 4;
    int side;
    int kind;
    int i;
    int found;
    int j;
    int m;
    int k;

    *net = YgSys_IsNetActive();
    switch (mode) {
    case 5:
    case 8:
    case 10:
        if (*net == 0) {
            found = 0;
            for (i = 0; i < 2; i++) {
                s = &gs->slot[i];
                if (mode == 10 && gs->partner_mode == 2 && i == 0) {
                    for (j = 0; j < 4; j++) {
                        s = &gs->slot[j];
                        if (s->type == 1) {
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        s = &gs->slot[i];
                    }
                }
                dmgr_pt_set_all(i, s->type, s->type2, 3, s->deck_id, s->name, s->deck_name);
            }
            return;
        }
        side = YgAdh_Game_GetMyID() % 2;
        if (gs->partner_mode == 1) {
            n = 2;
        }
        for (i = 0; i < 2; i++) {
            for (m = 0; m < n; m++) {
                s = &gs->slot[m];
                kind = s->type;
                if (kind == 0) {
                    kind = 1;
                }
                if ((i == 0 && side == s->net_id && kind == 1) || (i == 1 && side != s->net_id && kind == 1)) {
                    dmgr_pt_set_all(i, kind, s->type2, 3, s->deck_id, s->name, s->deck_name);
                    break;
                }
            }
        }
        break;
    case 6:
    case 7:
    case 9:
        if (*net == 0) {
            for (i = 0; i < 4; i++) {
                s = &gs->slot[i];
                dmgr_pt_set_all(i, s->type, s->type2, 3, s->deck_id, s->name, s->deck_name);
            }
            break;
        }
        side = YgAdh_Game_GetMyID() % 2;
        for (i = 0; i < 4; i++) {
            s = &gs->slot[i];
            k = i;
            if (side != 0) {
                if (i % 2 != 0) {
                    k = i - 1;
                } else {
                    k = i + 1;
                }
            }
            kind = s->type;
            if (kind == 0) {
                kind = 1;
            }
            dmgr_pt_set_all(k, kind, s->type2, 3, s->deck_id, s->name, s->deck_name);
        }
        break;
    }
}

void dmgr_pt_set(short i, int kind, int type2, int src, int deck)
{
    DmgrPtEnt *e = PT_ENT(i);

    if (kind >= 0) {
        e->kind = kind;
    }
    if (type2 >= 0) {
        e->type2 = type2;
    }
    if (src >= 0) {
        e->src = src;
    }
    if (deck >= 0) {
        e->deck = deck;
    }
    if (e->kind == 1 || e->kind == 0x29) {
        switch (e->src) {
        case 0:
            if (deck == 0) {
                e->deckname = 0;
            } else {
                e->deckname = YgSys_GetUserRecipePtr(deck - 1)->name;
            }
            break;
        case 1:
            e->deckname = YgSys_Recipe_GetNameFromID(deck);
            break;
        case 2:
        case 3:
            break;
        }
    } else {
        e->deckname = YgSys_Recipe_GetNameFromID(deck);
    }
}

void dmgr_pt_set_name(short i, int kind, int type2, int src, int deck, void *name)
{
    DmgrPtEnt *e = PT_ENT(i);

    dmgr_pt_set(i, kind, type2, src, deck);
    if (name != 0) {
        e->name = name;
    }
}

void dmgr_pt_set_all(short i, int kind, int type2, int src, int deck, void *name, void *deckname)
{
    DmgrPtEnt *e = PT_ENT(i);

    dmgr_pt_set_name(i, kind, type2, src, deck, name);
    if (deckname != 0) {
        e->deckname = deckname;
    }
}

void dmgr_pt_anim_start(int on, int len)
{
    dmgr_anim_start(&dmgr_pt->anim, on, len);
}

int dmgr_partner_update(int net)
{
    DmgrPartner *p = dmgr_pt;
    DmgrAnim *anim = &p->anim;
    int f1;
    int t1;
    int f2;
    int e1;
    int a1 = 0x1D;
    int a2 = 0x3B;
    int b2 = 0x3C;
    int b1 = 0x5D;

    p->net = YgSys_IsNetActive();
    switch (p->mode) {
    case 1:
    case 5:
    case 8:
        f1 = a1;
        t1 = a2;
        f2 = b2;
        e1 = b1;
        break;
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 9:
        f1 = 0x81;
        t1 = 0x9F;
        f2 = 0xA0;
        e1 = 0xC1;
        break;
    case 0:
    case 10:
        break;
    }
    if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
        a1 = 0x81;
        a2 = 0x9F;
        b2 = 0xA0;
        b1 = 0xC1;
    }
    switch (p->state) {
    case 0:
        YgFade_FadeIn(1, 0xFF000000, 0xF);
        p->state = 1;
        break;
    case 1:
        break;
    case 2:
        YgSys_SndPlaySE(0x6289);
        p->state = 3;
    case 3:
        if (f1 == dmgr_pt_frame(1)) {
            dmgr_pt_anim(1, 2, f1 + 1, t1);
            dmgr_pt_anim(2, 2, a1 + 1, a2);
            p->state = 4;
            if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
                dmgr_pt_anim(3, 2, 0x82, 0x9F);
            }
        }
        break;
    case 4:
        if ((unsigned int)(p->mode - 8) < 3) {
            if (dmgr_anim_step(anim) != 0) {
                if (p->mode == 9) {
                    dmgr_pt_anim(0, 2, 0, 0xE);
                    p->state = 5;
                } else {
                    p->state = 6;
                }
            }
        } else if (dmgr_anim_step(anim) != 0) {
            return 1;
        }
        break;
    case 5:
        if (dmgr_pt_frame(0) == 0xE) {
            dmgr_pt_anim(0, 0, 0xE, 0xE);
            p->state = 6;
        }
        break;
    case 6:
        if ((unsigned int)(p->mode - 8) < 2) {
            EhPad_Get();
            if (net != 0 && p->timer >= 0x78) {
                dmgr_pt_anim_start(2, 10);
                YgSys_SndPlaySE(0x628A);
                p->state = 7;
                dmgr_pt_anim(1, 2, f2, e1);
                dmgr_pt_anim(2, 2, b2, b1);
                if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
                    dmgr_pt_anim(3, 2, 0xA0, 0xAA);
                }
            }
            if (p->timer < 0x78) {
                p->timer++;
            }
        }
        break;
    case 7:
        if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2 && dmgr_pt_frame(3) == 0xAA) {
            dmgr_pt_anim(3, 2, 0xAA, 0xAA);
        }
        if (e1 == dmgr_pt_frame(1)) {
            dmgr_pt_anim(1, 0, e1, e1);
            dmgr_pt_anim(2, 0, b1, b1);
            p->state = 8;
        }
        break;
    case 8:
        return 1;
    }
    return 0;
}

unsigned int *dmgr_partner_draw(unsigned int *list)
{
    DmgrPartner *p = dmgr_pt;
    int mode = p->mode;
    int from = 0;
    int to = 0;
    int on = 0;

    switch (mode) {
    case 8:
    case 9:
        if (p->state >= 2) {
            list = dmgr_pt_draw_ehf(list, 1);
            list = dmgr_pt_draw_ehf(list, 2);
        }
        break;
    }
    switch (p->mode) {
    case 5:
    case 8:
        from = 0x17;
        to = 0x46;
        on = 1;
        break;
    case 6:
    case 7:
    case 9:
        from = 0x7B;
        to = 0xAA;
        on = 1;
        break;
    case 10:
        break;
    }
    if (on) {
        if (from == dmgr_pt_frame(1)) {
            YgSys_SndPlaySE(0x628C);
        } else if (to == dmgr_pt_frame(1)) {
            YgSys_SndPlaySE(0x628D);
        }
    }
    list = dmgr_pt_draw_faces(list, mode);
    list = dmgr_pt_draw_names(list, mode);
    list = dmgr_pt_draw_decks(list, mode);
    list = dmgr_pt_draw_frames(list, mode);
    switch (p->mode) {
    case 9:
        dmgr_pt_set_pos(0, 0, 10);
        list = dmgr_pt_draw_ehf(list, 0);
        break;
    }
    if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 == 2) {
        switch (p->mode) {
        case 8:
        case 9:
            list = dmgr_pt_draw_ehf(list, 3);
            if (p->state > 0 && p->state < 2 && YgFade_Draw(&list) != 0) {
                p->state = 2;
            }
            break;
        }
    }
    return list;
}

/* card side shown for slot i in a given layout mode: 1 = front. Inlined by the original (its returns keep the
   dead copies after each b) */
static inline int dmgr_pt_flip_side(int mode, int i)
{
    if (mode == 1 || mode == 5 || mode == 8) {
        if (i == 0) return 0; else return 1;
    } else if (mode == 3) {
        if (i < 2) return 0; else return 1;
    } else if (i < 2) {
        return 0;
    }
    return 1;
}

int dmgr_pt_flip(int mode, int i)
{
    short cur;
    short len = 1;
    int on;
    int r = 0;

    on = dmgr_anim_get(&dmgr_pt->anim, &cur, &len);
    if (on == 0) {
        return 0;
    } else {
        if (len != 0) {
            switch (dmgr_pt_flip_side(mode, i)) {
            case 0:
                if (on == 1) {
                    r = cur * 0x168 / (short)(int)len - 0x168;
                } else {
                    r = cur * -0x168 / (short)(int)len;
                }
                break;
            case 1:
                if (on == 1) {
                    r = 0x168 - cur * 0x168 / (short)(int)len;
                } else {
                    r = cur * 0x168 / (short)(int)len;
                }
                break;
            case 2:
                r = -0x168;
                break;
            case 3:
                r = 0x168;
                break;
            }
            return r;
        }
    }
    return 0;
}

#if VERSION == VERSION_JP
#define DMGR_PT_NAMES 32
#else
#define DMGR_PT_NAMES 38
#endif
typedef struct DmgrPtNames { char n[DMGR_PT_NAMES][0x40]; } DmgrPtNames;

char dmgr_pt_names[DMGR_PT_NAMES][0x40] = {
    "d_menu_partner.ehf", "d_menu_vs01.ehf", "vs_bg01_1_j.ehf", "vs_bg01_1_e.ehf", "vs_bg01_1_g.ehf",
    "vs_bg01_1_f.ehf", "vs_bg01_1_i.ehf", "vs_bg01_1_s.ehf", "vs_bg01_2_j.ehf", "vs_bg01_2_e.ehf",
    "vs_bg01_2_g.ehf", "vs_bg01_2_f.ehf", "vs_bg01_2_i.ehf", "vs_bg01_2_s.ehf", "vs_much1_j.ehf",
    "vs_much1_e.ehf", "vs_much1_g.ehf", "vs_much1_f.ehf", "vs_much1_i.ehf", "vs_much1_s.ehf",
    "vs_much2_j.ehf", "vs_much2_e.ehf", "vs_much2_g.ehf", "vs_much2_f.ehf", "vs_much2_i.ehf",
    "vs_much2_s.ehf", "vs_much3_j.ehf", "vs_much3_e.ehf", "vs_much3_g.ehf", "vs_much3_f.ehf",
    "vs_much3_i.ehf", "vs_much3_s.ehf",
#if VERSION >= VERSION_US
    "d_menu_partner_j.ehf", "d_menu_partner_e.ehf", "d_menu_partner_g.ehf", "d_menu_partner_f.ehf",
    "d_menu_partner_i.ehf", "d_menu_partner_s.ehf",
#endif
};

void dmgr_pt_load(int i, int mode, int from, int to)
{
    DmgrPartner *p = dmgr_pt;
    void **slot = &dmgr_pt->ehf[i];
    DmgrPtNames names = *(DmgrPtNames *)dmgr_pt_names;
    int n;
    int k = i;

#if VERSION >= VERSION_US
    if (i == 0 && (unsigned int)(dmgr_pt->mode - 8) < 2) {
        k = YgSys_GetLang() + 0x20;
    }
#endif
    if (i == 1 && (unsigned int)(p->mode - 8) < 2) {
        k = YgSys_GetLang() + 2;
    }
    if (i == 2 && (unsigned int)(p->mode - 8) < 2) {
        k = YgSys_GetLang() + 8;
    } else if (i == 3 && (unsigned int)(p->mode - 8) < 2) {
        n = ((DuelResults *)YgSys_GetDuelResultLatestPtr())->n_duels;
        k = n * 6 + (YgSys_GetLang() + 0xE);
    }
    *slot = EhFolder_SearchFile(p->pack, names.n[k], 0);
    dmgr_pt_anim(i, mode, from, to);
}

void dmgr_pt_anim(int i, int mode, int from, int to)
{
    void **slot = &dmgr_pt->ehf[i];

    if (*slot != 0) {
        switch (mode) {
        case 0:
            EhfDraw_SetLoopRange(*slot, from, from + 1);
            break;
        case 1:
            EhfDraw_SetLoopRange(*slot, from, to + 1);
            break;
        case 2:
            EhfDraw_SetLoopRange(*slot, from, to + 1);
            break;
        }
    }
}

int dmgr_pt_frame(int i)
{
    void **slot = &dmgr_pt->ehf[i];

    if (*slot != 0) {
        return EhfDraw_GetCurrentFrame(*slot);
    }
    return -1;
}

int dmgr_pt_set_pos(int i, int a, int b)
{
    void **slot = &dmgr_pt->ehf[i];

    if (*slot != 0) {
        return EhfDraw_SetLocation(*slot, a, b);
    }
    return 0;
}

unsigned int *dmgr_pt_draw_ehf(unsigned int *list, int i)
{
    void **slot = &dmgr_pt->ehf[i];
    int opts[0x18];

    if (*slot != 0) {
        memset(opts, 0, sizeof opts);
        opts[0] = *(int *)EhGe_GetInfo();
        list = EhfDraw_SetupViewPre(list);
        list = EhfDraw_DrawParam(list, *slot, opts);
        list = EhfDraw_SetupViewPost(list);
    }
    return list;
}

short dmgr_pt_face_pos2[4] = { 0x25, 0x9E, 0x175, 0x3D };
short dmgr_pt_face_spr2[2] = { 1, 0 };
short dmgr_pt_face_pos10[4] = { 3, 0xC7, 0x197, 2 };
short dmgr_pt_face_pos4[8] = { 0x11, 0xA8, 0x11, 0x47, 0x189, 0xA8, 0x189, 0x47 };
short dmgr_pt_face_spr4[4] = { 1, 0, 1, 0 };

unsigned int *dmgr_pt_draw_faces(unsigned int *list, int mode)
{
    DmgrPtView *pt = (DmgrPtView *)&dmgr_pt->net;
    DmgrPtEnt *e;
    int dy = 0;
    int i;
    int r;

    if ((unsigned int)(mode - 8) < 2) {
        dy = 10;
    }
    if (mode == 1 || mode == 5 || mode == 8) {
        DmgrXY2 pos = *(DmgrXY2 *)dmgr_pt_face_pos2;
        DmgrS2 spr = *(DmgrS2 *)dmgr_pt_face_spr2;
        short x;

        for (i = 0, e = pt->ent; i < 2; i++, e++) {
            r = dmgr_pt_flip(mode, i);
            if (r != 0) {
                x = r + pos.v[i].x;
            } else {
                x = pos.v[i].x;
            }
            list = dmgr_pt_sprite_def(list, spr.v[i], x, (short)(dy + pos.v[i].y));
            if (e->kind > 0) {
                list = dmgr_pt_draw_face(list, mode, pt->ent[i].kind, pt->ent[i].type2, (short)(x + 3), (short)(dy + (pos.v[i].y + 3)));
            }
        }
    } else if (mode == 10) {
        DmgrXY2 pos = *(DmgrXY2 *)dmgr_pt_face_pos10;
        short x;

        for (i = 0; i < 2; i++) {
            e = &pt->ent[i];
            r = dmgr_pt_flip(mode, i);
            if (r != 0) {
                x = r + pos.v[i].x;
            } else {
                x = pos.v[i].x;
            }
            if (e->kind > 0) {
                list = dmgr_pt_draw_face(list, mode, pt->ent[i].kind, pt->ent[i].type2, (short)(x + 3), (short)(pos.v[i].y + 3));
            }
        }
    } else {
        DmgrXY4 pos = *(DmgrXY4 *)dmgr_pt_face_pos4;
        DmgrS4 spr = *(DmgrS4 *)dmgr_pt_face_spr4;

        if (mode == 3) {
            DmgrPtEnt *e;
            short x;

            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                if (i % 2 == 0) {
                    r = dmgr_pt_flip(mode, i);
                    if (r != 0) {
                        x = r + pos.v[i].x;
                    } else {
                        x = pos.v[i].x;
                    }
                    list = dmgr_pt_sprite_def(list, spr.v[i], x, pos.v[i].y);
                    if (e->kind == 1) {
                        list = dmgr_pt_draw_face(list, mode, pt->ent[i].kind, pt->ent[i].type2, (short)(x + 3), (short)(dy + (pos.v[i].y + 3)));
                    }
                }
            }
        } else {
            DmgrPtEnt *e;
            short x;

            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                r = dmgr_pt_flip(mode, i);
                if (r != 0) {
                    x = r + pos.v[i].x;
                } else {
                    x = pos.v[i].x;
                }
                list = dmgr_pt_sprite_def(list, spr.v[i], x, (short)(dy + pos.v[i].y));
                if (e->kind > 0) {
                    list = dmgr_pt_draw_face(list, mode, pt->ent[i].kind, pt->ent[i].type2, (short)(x + 3), (short)(dy + (pos.v[i].y + 3)));
                }
            }
        }
    }
    return list;
}

short dmgr_pt_name_pos2[4] = { 0x6E, 0xB6, 0xEF, 0x55 };
short dmgr_pt_name_pos10[4] = { 0x4C, 0xF7, 0x111, 2 };
short dmgr_pt_name_pos4[8] = { 0x5A, 0xC0, 0x5A, 0x5F, 0x103, 0xC0, 0x103, 0x5F };

unsigned int *dmgr_pt_draw_names(unsigned int *list, int mode)
{
    DmgrPtView *pt = (DmgrPtView *)&dmgr_pt->net;
    DmgrPtEnt *e;
    int i;
    int x;
    int dy = 0;
    int r;

    if ((unsigned int)(mode - 8) < 2) {
        dy = 10;
    }
    if (mode == 1 || mode == 5 || mode == 8) {
        DmgrXY2 pos = *(DmgrXY2 *)dmgr_pt_name_pos2;

        for (i = 0, e = pt->ent; i < 2; i++, e++) {
            r = dmgr_pt_flip(mode, i);
            if (r != 0) {
                x = r + pos.v[i].x;
            } else {
                x = pos.v[i].x;
            }
            list = dmgr_pt_sprite_def(list, 4, x, dy + pos.v[i].y);
            if (e->kind > 0) {
                list = dmgr_pt_draw_name(list, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x6D, 0);
            }
        }
    } else if (mode == 10) {
        DmgrXY2 pos = *(DmgrXY2 *)dmgr_pt_name_pos10;
#if VERSION >= VERSION_EU
#define NAME_POS pos.v[i]
#define NAME_NEXT
#else
#define NAME_POS (*p)
#define NAME_NEXT p++,
        DmgrXY *p = pos.v;
#endif
        DmgrPtEnt *e;

        for (i = 0, e = pt->ent; i < 2; NAME_NEXT i++, e++) {
            r = dmgr_pt_flip(mode, i);
            if (r != 0) {
                x = r + NAME_POS.x;
            } else {
                x = NAME_POS.x;
            }
            if (e->kind > 0) {
                list = dmgr_pt_draw_name(list, &pt->ent[i], x + 0x12, NAME_POS.y + 5, 0x6D, 0);
            }
        }
    } else {
        DmgrXY4 pos = *(DmgrXY4 *)dmgr_pt_name_pos4;

        if (mode == 3) {
            DmgrPtEnt *e;

            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                if (i % 2 == 0) {
                    r = dmgr_pt_flip(mode, i);
                    if (r != 0) {
                        x = r + pos.v[i].x;
                    } else {
                        x = pos.v[i].x;
                    }
                    list = dmgr_pt_sprite_def(list, 4, x, dy + pos.v[i].y);
                    if (e->kind == 1) {
                        list = dmgr_pt_draw_name(list, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x6D, 0);
                    }
                }
            }
        } else {
            DmgrPtEnt *e;

            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                r = dmgr_pt_flip(mode, i);
                if (r != 0) {
                    x = r + pos.v[i].x;
                } else {
                    x = pos.v[i].x;
                }
                list = dmgr_pt_sprite_def(list, 4, x, dy + pos.v[i].y);
                if (mode != 3 && e->kind > 0) {
                    list = dmgr_pt_draw_name(list, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x6D, 0);
                }
            }
        }
    }
    return list;
}

unsigned int *dmgr_pt_draw_name(unsigned int *list, DmgrPtEnt *e, int x, int y, int w, int small)
{
    void *name = 0;

    if (e->kind > 0) {
        if (small == 0) {
            YgFont_SetSize(0xE, 0xE);
            YgFont_SetDefaultColor(0xFF000000);
            YgFont_SetShadowFlg(1);
        } else {
            YgFont_SetSize(0xC, 0xC);
            YgFont_SetDefaultColor(0xFFFFFFFF);
            YgFont_SetShadowFlg(1);
        }
        if (e->kind == 1) {
            if (e->name != 0) {
                name = e->name;
            }
        } else {
            name = YgSys_GetChrNameFromID(0, e->kind);
        }
        list = dmgr_text_draw(list, x, y, w, name, 2);
    }
    return list;
}

short dmgr_pt_deck_pos2[4] = { 0x6E, 0xCE, 0xDF, 0x6D };
short dmgr_pt_deck_spr2[2] = { 3, 2 };
short dmgr_pt_deck_pos4[8] = { 0x5A, 0xD8, 0x5A, 0x77, 0xF3, 0xD8, 0xF3, 0x77 };
short dmgr_pt_deck_spr4[2] = { 3, 2 };

unsigned int *dmgr_pt_draw_decks(unsigned int *list, int mode)
{
    DmgrPtView *pt = (DmgrPtView *)&dmgr_pt->net;
    DmgrPtEnt *e;
    int i;
    int dy = 0;
    int x;
    int r;

    if ((unsigned int)(mode - 8) < 2) {
        dy = 10;
    }
    if (mode == 1 || mode == 5 || mode == 8) {
        DmgrXY2 pos = *(DmgrXY2 *)dmgr_pt_deck_pos2;
        DmgrS2 spr = *(DmgrS2 *)dmgr_pt_deck_spr2;

        for (i = 0, e = pt->ent; i < 2; i++, e++) {
            r = dmgr_pt_flip(mode, i);
            if (r != 0) {
                x = r + pos.v[i].x;
            } else {
                x = pos.v[i].x;
            }
            list = dmgr_pt_sprite_def(list, spr.v[i], x, dy + pos.v[i].y);
            if (e->kind > 0) {
                list = dmgr_pt_draw_deck(list, i, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x7B);
            }
        }
    } else if (mode != 10) {
        DmgrXY4 pos = *(DmgrXY4 *)dmgr_pt_deck_pos4;
        DmgrS2 spr = *(DmgrS2 *)dmgr_pt_deck_spr4;
        int m;

        if (mode == 3) {
            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                m = i % 2;
                if (m == 0) {
                    r = dmgr_pt_flip(mode, i);
                    if (r != 0) {
                        x = r + pos.v[i].x;
                    } else {
                        x = pos.v[i].x;
                    }
                    list = dmgr_pt_sprite_def(list, spr.v[m], x, dy + pos.v[i].y);
                    if ((mode != 3 && e->kind > 0) || (mode == 3 && e->kind == 1)) {
                        list = dmgr_pt_draw_deck(list, i, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x7B);
                    }
                }
            }
        } else {
            DmgrPtEnt *e;

            for (i = 0, e = pt->ent; i < 4; i++, e++) {
                r = dmgr_pt_flip(mode, i);
                if (r != 0) {
                    x = r + pos.v[i].x;
                } else {
                    x = pos.v[i].x;
                }
                list = dmgr_pt_sprite_def(list, spr.v[i % 2], x, dy + pos.v[i].y);
                if (mode != 3 && e->kind > 0) {
                    list = dmgr_pt_draw_deck(list, i, &pt->ent[i], x + 0x12, dy + (pos.v[i].y + 5), 0x7B);
                }
            }
        }
    }
    return list;
}

unsigned short dmgr_pt_no_deck[16] = { '?', '?', '?' };

unsigned int *dmgr_pt_draw_deck(unsigned int *list, int i, DmgrPtEnt *e, int x, int y, int w)
{
    DmgrPtView *pt = (DmgrPtView *)&dmgr_pt->net;
    DmgrNoDeck none;
    unsigned short name[DECK_NAME_LEN];
    int hide = 0;

    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetShadowFlg(1);
    switch (pt->mode) {
    case 5:
    case 6:
    case 7:
        if (i % 2 != 0) {
            hide = 1;
        }
        break;
    }
    if (hide) {
        none = *(DmgrNoDeck *)dmgr_pt_no_deck;
        list = dmgr_text_draw(list, x, y, w, none.v, 2);
    } else {
        switch (e->kind) {
        case 1:
        case 0x29:
            switch (e->src) {
            case 0:
                if (e->deck == 0) {
                    unsigned char *d = (unsigned char *)name;
                    int n = sizeof name;

                    if (d) {
                        do {
                            *d++ = 0;
                        } while (--n);
                    }
                    YgSys_GetDeckName(name);
                    if (name[0] != 0) {
                        list = dmgr_text_draw(list, x, y, w, name, 2);
                    }
                } else {
                    list = dmgr_text_draw(list, x, y, w, e->deckname, 2);
                }
                break;
            case 1:
                list = dmgr_text_draw(list, x, y, w, e->deckname, 2);
                break;
            case 2:
            case 3:
                list = dmgr_text_draw(list, x, y, w, e->deckname, 2);
                break;
            default:
                break;
            }
            break;
        default:
            switch (e->src) {
            case 3:
                list = dmgr_text_draw(list, x, y, w, e->deckname, 2);
                break;
            default:
                e->deckname = YgSys_Recipe_GetNameFromID(e->deck);
                list = dmgr_text_draw(list, x, y, w, e->deckname, 2);
                break;
            }
            break;
        }
    }
    return list;
}

short dmgr_pt_frame_pos[8] = { 0x5A, 0xA8, 0x5A, 0x47, 0x138, 0xA8, 0x138, 0x47 };
short dmgr_pt_frame_spr[4] = { 7, 5, 8, 6 };

#if VERSION >= VERSION_EU
unsigned int *dmgr_pt_draw_frames(unsigned int *list, int mode)
{
    DmgrXY4 pos = *(DmgrXY4 *)dmgr_pt_frame_pos;
    DmgrS4 spr = *(DmgrS4 *)dmgr_pt_frame_spr;
    int j;
    int r;
    int i;

    switch (mode) {
    case 2:
    case 4:
    case 6:
        for (j = 0; j < 4; j++) {
            r = dmgr_pt_flip(mode, j);
            if (r != 0) {
                r += pos.v[j].x;
            } else {
                r = pos.v[j].x;
            }
            list = dmgr_pt_sprite_def(list, spr.v[j], r, pos.v[j].y);
        }
        break;
    case 3:
        for (i = 0; i < 4; i++) {
            if (i % 2 == 0) {
                r = dmgr_pt_flip(mode, i);
                if (r != 0) {
                    r += pos.v[i].x;
                } else {
                    r = pos.v[i].x;
                }
                list = dmgr_pt_sprite_def(list, spr.v[i], r, pos.v[i].y);
            }
        }
        break;
    }
    return list;
}
#else
unsigned int *dmgr_pt_draw_frames(unsigned int *list, int mode)
{
    DmgrXY4 pos = *(DmgrXY4 *)dmgr_pt_frame_pos;
    DmgrS4 spr = *(DmgrS4 *)dmgr_pt_frame_spr;
    DmgrXY *p;
    short *k = spr.v;
    int j;
    DmgrXY *q;
    short *m;
    int r;
    int i;

    switch (mode) {
    case 2:
    case 4:
    case 6:
        for (j = 0, q = pos.v, m = spr.v; j < 4; j++, q++, m++) {
            r = dmgr_pt_flip(mode, j);
            if (r != 0) {
                r += q->x;
            } else {
                r = q->x;
            }
            list = dmgr_pt_sprite_def(list, *m, r, q->y);
        }
        break;
    case 3:
        for (i = 0, p = pos.v; i < 4; i++, p++, k++) {
            if (i % 2 == 0) {
                r = dmgr_pt_flip(mode, i);
                if (r != 0) {
                    r += p->x;
                } else {
                    r = p->x;
                }
                list = dmgr_pt_sprite_def(list, *k, r, p->y);
            }
        }
        break;
    }
    return list;
}
#endif

unsigned int *dmgr_pt_draw_face(unsigned int *list, int mode, unsigned short kind, unsigned short var, short x, short y)
{
    short u;
    short v;

    if (dmgr_pt_face_uv(mode, kind, var, &u, &v) != 0) {
        return dmgr_pt_sprite(list, 0x17, x, y, 0x40, 0x40, u, v, 0x40, 0x40);
    }
    return dmgr_pt_draw_body(list, kind, x, y);
}

unsigned int *dmgr_pt_draw_body(unsigned int *list, unsigned short kind, short x, short y)
{
    DmgrPartner *p = dmgr_pt;
    int sx = x;
    void *face;
    void *body;
    short w;

    if (sx >= -0x40 && sx < 0x1E0) {
        face = EhFolder_SearchFile(p->pack, "kao.gim", 0);
        body = EhFolder_SearchFile(p->pack, "karada.gim", 0);
        w = 0x1E0 - x;
        if (w > 0x40) {
            w = 0x40;
        }
        list = EhPckt_GuScissor(list, sx, y, w, 0x40);
        list = EhPckt_GuEnable(list, 2);
        list = dmgr_pt_draw_chr(list, kind, sx - 9, y - 0x15, 0xA5, face, body);
        list = EhPckt_GuDisable(list, 2);
    }
    return list;
}

int dmgr_pt_face_uv(int mode, unsigned short kind, unsigned short var, short *u, short *v)
{
    unsigned char *net = &dmgr_pt->net;
    int f;
    int x;
    int y;

    if (kind == 1) {
        if (*net != 0) {
            *u = var << 6;
            *v = 0x180;
        } else {
            *u = 0;
            *v = 0;
        }
        return 1;
    }
    if (kind == 0x12 && var == 2) {
        var = 1;
    }
    f = dmgr_chr_face(kind, var);
    if (f >= 0) {
        x = f % 8;
        y = f / 8;
        if ((unsigned int)(mode - 5) < 2 && f == 0) {
            *u = var << 6;
            *v = 0x180;
        } else {
            *u = x << 6;
            *v = y << 6;
        }
        return 1;
    }
    return 0;
}

unsigned int *dmgr_pt_sprite_def(unsigned int *list, int i, short x, short y)
{
    return dmgr_pt_sprite(list, i, x, y, -1, -1, -1, -1, -1, -1);
}

unsigned int *dmgr_pt_gfx_setup(unsigned int *list, int unused) /* the caller passes 0 */
{
    list = EhPckt_GuClearColor(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 10);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    return EhPckt_GuColor(list, 0xFFFFFFFF);
}

char dmgr_pt_gims[10][0x40] = {
    "d_menu01.gim", "d_menu01_j.gim", "d_menu01_e.gim", "d_menu01_g.gim", "d_menu01_f.gim",
    "d_menu01_i.gim", "d_menu01_s.gim", "dmenu_recipe.gim", "recipe_panel.gim", "mdl_bup01.gim",
};
DmgrSpr dmgr_pt_sprites[24] = {
    { 0, 0, { 0, 0, 71, 71 } }, { 0, 0, { 72, 0, 71, 71 } }, { 0, 0, { 0, 72, 148, 23 } },
    { 0, 0, { 0, 96, 148, 23 } }, { 0, 0, { 121, 169, 132, 23 } }, { 0, 0, { 149, 0, 78, 13 } },
    { 0, 0, { 149, 15, 78, 13 } }, { 0, 0, { 149, 30, 78, 13 } }, { 0, 0, { 149, 45, 78, 13 } },
    { 0, 0, { 148, 60, 60, 13 } }, { 0, 0, { 149, 72, 59, 13 } }, { 0, 0, { 149, 85, 59, 13 } },
    { 0, 0, { 121, 192, 135, 38 } }, { 0, 0, { 120, 128, 120, 32 } }, { 0, 0, { 0, 128, 120, 32 } },
    { 0, 0, { 0, 160, 120, 32 } }, { 0, 0, { 0, 192, 120, 32 } }, { 0, 0, { 0, 224, 120, 32 } },
    { 0, 0, { 156, 230, 24, 10 } }, { 0, 0, { 181, 230, 24, 10 } }, { 0, 0, { 206, 230, 24, 10 } },
    { 0, 0, { 231, 230, 24, 10 } }, { 0, 0, { 141, 241, 115, 15 } }, { 9, 0, { 0, 0, 64, 64 } },
};

/* draws sprite i of the panel sheet (negative size/uv = the table's); the deck slots 14-17 get their digit */
unsigned int *dmgr_pt_sprite(unsigned int *list, int i, short x, short y, short w, short h, short u, short v,
                             short tw, short th)
{
    DmgrPartner *p = dmgr_pt;
    DmgrPtGims gims = *(DmgrPtGims *)dmgr_pt_gims;
    DmgrPtSprs sprs = *(DmgrPtSprs *)dmgr_pt_sprites;

    list = dmgr_pt_gfx_setup(list, 0);
    if (u < 0) {
        u = sprs.s[i].r[0];
    }
    if (v < 0) {
        v = sprs.s[i].r[1];
    }
    if (tw < 0) {
        tw = sprs.s[i].r[2];
    }
    if (th < 0) {
        th = sprs.s[i].r[3];
    }
    if (w < 0) {
        w = tw;
    }
    if (h < 0) {
        h = th;
    }
    switch (p->mode) {
    case 8:
    case 9:
        if (sprs.s[i].file == 0) {
            sprs.s[i].file = YgSys_GetLang() + 1;
        }
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, EhFolder_SearchFile(p->pack, gims.n[sprs.s[i].file], 0));
    list = EhPckt_GuSpriteMode(list, tw, th, w, h);
    list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
    switch (i) {
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
        x += w;
        y += 9;
        u = (i - 0xE) * 0xC + 0x79;
        list = EhPckt_GuSpriteMode(list, 0xC, 0x17, 0xC, 0x17);
        list = EhPckt_GuDrawSprite(list, x, y, 0, u, 0xC0, 0, 0);
        break;
    }
    return list;
}

void dmgr_anim_stop(DmgrAnim *a)
{
    a->on = 0;
    a->cur = 0;
    a->len = 0;
}

void dmgr_anim_start(DmgrAnim *a, int on, int len)
{
    a->on = on;
    a->cur = 0;
    a->len = len;
}

int dmgr_anim_step(DmgrAnim *a)
{
    if (a->on != 0) {
        if (a->cur < a->len) {
            a->cur++;
            return 0;
        }
        dmgr_anim_stop(a);
    }
    return 1;
}

int dmgr_anim_get(DmgrAnim *a, short *cur, short *len)
{
    *cur = a->cur;
    *len = a->len;
    return a->on;
}

unsigned int *dmgr_text_draw(unsigned int *list, int x, int y, int w, void *text, int align)
{
    int tw;
    int n = w;

    switch (align) {
    case 1:
        n = YgFont_GetStrWidth(text) >> 6;
        x += (w - n) / 2;
        break;
    case 3:
        tw = YgFont_GetStrWidth(text) >> 6;
        if (w > tw) {
            x += (w - tw) / 2;
        }
        break;
    }
    switch (align) {
    case 0:
    case 1:
        list = dmgr_text_sjis(list, x, y, n, text);
        break;
    case 2:
    case 3:
        list = dmgr_text_wide(list, x, y, n, text);
        break;
    }
    return list;
}

unsigned int *dmgr_text_wide(unsigned int *list, int x, int y, int w, void *text)
{
    YgFont_SetEhPckt(list);
    YgFont_PrintLineFit64(x << 6, y << 6, (w + 2) * 0x40, text);
    return YgFont_GetEhPckt();
}

unsigned int *dmgr_text_sjis(unsigned int *list, int x, int y, int w, void *text)
{
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64(x << 6, y << 6, (w + 2) * 0x40, text);
    return YgFont_GetEhPckt();
}

unsigned int *dmgr_pt_draw_chr(unsigned int *list, unsigned short kind, int x, int y, int scale, void *face,
                               void *body)
{
    unsigned char m[4];
    int whole = 0;
    int v;
    int u;
    int c;
    int sw;

    if (face == 0 || body == 0) {
        return list;
    }

    c = YgSys_GetChrPatternID((unsigned short)(int)kind, 0);
    u = 0;
    v = 0;
    switch (c) {
    case 1000:
        u = 0x54;
        whole = 1;
        break;
    case 0x3EF:
        v = 0x33;
        u = 0x54;
        whole = 1;
        break;
    case 0x3F0:
        v = 0x66;
        u = 0x54;
        whole = 1;
        break;
    case 0x3F1:
        v = 0x99;
        u = 0x54;
        whole = 1;
        break;
    case 0x3F2:
        v = 0xCC;
        u = 0x54;
        whole = 1;
        break;
    case 0x3F3:
        u = 0xA8;
        whole = 1;
        break;
    case 0x3F4:
        v = 0x33;
        u = 0xA8;
        whole = 1;
        break;
    default:
        if (YgSys_GetChrComponent(c, m) == 0) {
            return list;
        }
        break;
    }
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 1, 1);
    if (whole) {
        list = EhGimPckt_SetTextureSimple(list, body);
        list = EhPckt_GuSpriteMode(list, 0x33, 0x54, scale * 0x33 / 100, scale * 0x54 / 100);
        return EhPckt_GuDrawSprite(list, x, y - scale * 6 / 100, 0, v, u, 0, 0);
    }
    list = EhGimPckt_SetTextureSimple(list, body);
    sw = scale * 0x33 / 100;
    list = EhPckt_GuSpriteMode(list, 0x33, 0x40, sw, (scale << 6) / 100);
    list = EhPckt_GuDrawSprite(list, x, y + (scale << 4) / 100, 0, m[1] * 0x33, 0, 0, 0);
    list = EhGimPckt_SetTextureFrameLevel(list, face, 0, 0, 0, m[2] & 0xF);
    list = EhPckt_GuSpriteMode(list, 0x33, 0x32, sw, scale * 0x32 / 100);
    return EhPckt_GuDrawSprite(list, x, y, 0, m[0] % 5 * 0x33, m[0] / 5 * 0x32, 0, 0);
}

DmgrChr *dmgr_chr_find(unsigned short id)
{
    DmgrChr *c;
    int lo = 0;
    int hi = 0x28;
    int mid;
    int k;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        c = &dmgr_chr_tab[mid];
        k = c->id;
        if (k == id) {
            return c;
        }
        if (k < id) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return 0;
}

int dmgr_chr_face(unsigned short id, unsigned short var)
{
    DmgrChr *c = dmgr_chr_find(id);

    if (c == 0) {
        return -1;
    }
    if (var > 0 && var >= c->nvar) {
        return -1;
    }
    return c->face + var;
}

DmgrChr dmgr_chr_tab[41] = {
    { 0, 0, 0, 0, 0, { "", "", "" }, -1, 0 },
    { 1, 0, 0, 0, 0, { "", "", "" }, 0, 0 },
    { 2, 1, 1, 0, 0, { "jdi", "", "" }, 1, 0 },
    { 3, 1, 1, 0, 0, { "sho", "", "" }, 2, 0 },
    { 4, 1, 1, 0, 0, { "hyt", "", "" }, 3, 0 },
    { 5, 3, 1, 0, 0, { "ask", "", "" }, 4, 0 },
    { 6, 1, 2, 1, 0, { "mab", "maa", "" }, 5, 0 },
    { 7, 2, 1, 0, 0, { "mis", "", "" }, 7, 0 },
    { 8, 3, 1, 0, 0, { "ryo", "", "" }, 8, 0 },
    { 9, 4, 1, 0, 0, { "cro", "", "" }, 9, 0 },
    { 10, 4, 1, 0, 0, { "dai", "", "" }, 10, 0 },
    { 11, 3, 2, 0, 0, { "fba", "fbb", "" }, 11, 0 },
    { 12, 5, 1, 0, 0, { "cmu", "", "" }, 13, 0 },
    { 13, 5, 1, 0, 0, { "tny", "", "" }, 14, 0 },
    { 14, 5, 2, 0, 0, { "zrg", "zmg", "" }, 15, 0 },
    { 15, 5, 1, 0, 0, { "ad3", "", "" }, 17, 0 },
    { 16, 5, 2, 0, 0, { "tiy", "tit", "" }, 18, 0 },
    { 17, 5, 1, 0, 0, { "amu", "", "" }, 20, 0 },
    { 18, 6, 3, 1, 0, { "kgy", "kgo", "kgw" }, 21, 0 },
    { 19, 3, 1, 0, 0, { "tai", "", "" }, 24, 0 },
    { 20, 0, 1, 0, 0, { "mtg", "", "" }, -1, 0 },
    { 21, 3, 1, 0, 0, { "jun", "", "" }, 26, 0 },
    { 22, 3, 1, 0, 0, { "moe", "", "" }, 27, 0 },
    { 23, 0, 1, 0, 0, { "sal", "", "" }, -1, 0 },
    { 24, 1, 2, 1, 0, { "rei", "rec", "" }, 29, 0 },
    { 25, 6, 1, 0, 0, { "ani", "", "" }, 31, 0 },
    { 26, 6, 1, 0, 0, { "oto", "", "" }, 32, 0 },
    { 27, 6, 1, 0, 0, { "bmg", "", "" }, 33, 0 },
    { 28, 6, 1, 0, 0, { "sas", "", "" }, 34, 0 },
    { 29, 0, 1, 0, 0, { "kmz", "", "" }, -1, 0 },
    { 30, 6, 1, 0, 0, { "sei", "", "" }, 36, 0 },
    { 31, 6, 2, 0, 0, { "tob", "tom", "" }, 37, 0 },
    { 32, 6, 1, 0, 0, { "cho", "", "" }, 39, 0 },
    { 33, 6, 1, 0, 0, { "shg", "", "" }, 40, 0 },
    { 34, 0, 0, 0, 0, { "", "", "" }, -1, 0 },
    { 35, 0, 1, 0, 0, { "kni", "", "" }, -1, 0 },
    { 36, 4, 1, 0, 0, { "ayu", "", "" }, 43, 0 },
    { 37, 6, 1, 0, 0, { "boy", "", "" }, 44, 0 },
    { 38, 6, 1, 0, 0, { "sra", "", "" }, 45, 0 },
    { 39, 0, 1, 0, 0, { "sam", "", "" }, -1, 0 },
    { 40, 5, 1, 0, 0, { "daa", "", "" }, 47, 0 },
};
