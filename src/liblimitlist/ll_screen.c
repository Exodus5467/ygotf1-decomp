// @range 0x08806490-0x0880740C
// @data 0x0880D5EC-0x0880D634
/* The screen: background animation, tab titles with the list sizes, header with the list name,
   the list rows (kind banner, picture, name, icons, ATK/DEF and the deck/partner/owned counters)
   or the picture grid, the cursor frame, menus and the fade. */
#include "liblimitlist.h"
#include "card_db.h"

typedef struct LlCounter {     /* see ll_draw.c */
    unsigned char icon;
    unsigned char pad1[3];
    unsigned int color;
    unsigned char value;
    unsigned char pad9[3];
} LlCounter;

void *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(void *list);
void *EhPckt_GuClearColor(void *list, unsigned int rgba);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClearDepth(void *list, int s);
void *EhPckt_GuClear(void *list, int flags);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhfDraw_SetupViewPre(void *list);
void *EhfDraw_SetupViewPost(void *list);
void *EhfDraw_DrawParam(void *list, void *e, void *opts);
void *YgSys_CardDetail_DrawSimple(void *list, LlScroll *s);
void YgSys_PerfectDetail_Draw(void);
unsigned short *YgSys_GetLimitationTitle(void);
int YgSys_GetTrunk(unsigned short id);
int YgSys_GetRentalCount(void);
unsigned short YgSys_GetRentalCard(int i);
int YgSys_GetRentalTo(int i);

void *ll_menu_draw(void *list);
void *ll_draw_frame(void *list, int x, int y, int w, int h, void *gim, unsigned int flags);
void *ll_draw_number(void *list, short x, short y, int n, int step, unsigned short digits, int zeros);
void *ll_draw_scrollbar(void *list, int x, int y, int h, int pos, int page, int total, int style, void *gim);
void *ll_draw_card(void *list, int x, int y, int shadow, unsigned int color, LlEntry *e, void *gim,
                   void *alt_gim, int *alt);
void *ll_draw_kind(void *list, int pos, unsigned short width, unsigned short kind, void *gim);
void *ll_draw_race(void *list, int pos, unsigned short icon, void *gim);
void *ll_draw_type(void *list, int pos, unsigned short icon, void *gim);
void *ll_draw_attr(void *list, int pos, unsigned short icon, void *gim);
void *ll_draw_badge(void *list, int pos, unsigned short n, unsigned int color, void *gim);
void *ll_draw_stat(void *list, int stat, int pos, unsigned short size, unsigned int color, void *gim);
void *ll_draw_counters(void *list, int pos, LlCounter *c, void *bar_gim, void *icon_gim);

void *ll_draw_bg(void *dl);
void *ll_draw_tabs(void *dl);
void *ll_draw_header(void *dl);
void *ll_draw_entries(void *dl);
void *ll_draw_list(void *dl);
void *ll_draw_grid(void *dl);
void *ll_draw_row(void *dl, unsigned short x, unsigned short y, LlEntry *e);

/* entry i of list t, 0 past the end */
static inline LlEntry *ll_entry_at(LimitList *l, unsigned int t, unsigned short i)
{
    if (i >= l->count[t])
        return 0;
    return &l->list[t][i];
}

/* `switch (ll.state) { case 7: return; }`: the case return is a branch target and makes mwcc keep the dead copy of
   `li a0,4` after the `b`, like the original (docs/matching.md, round 19); menu in a switch with case 3/5 */
/* 0x08806490: export */
void limitlist_draw(void)
{
    void *dl = EhPckt_Open(0, 0);

    dl = EhPckt_GuClearColor(dl, 0xFF000000);
    dl = EhPckt_GuClearStencil(dl, 0);
    dl = EhPckt_GuClearDepth(dl, 0);
    dl = EhPckt_GuClear(dl, 0x17);
    EhPckt_Close(dl);
    switch (ll.state) {
    case 7:
        return;
    }
    if (ll.state == 0)
        return;
    {
        if (ll.info) {
            YgSys_PerfectDetail_Draw();
        } else {
            dl = EhPckt_Open(4, 0);
            dl = EhPckt_GuEnable(dl, 9);
            dl = EhPckt_GuEnable(dl, 4);
            dl = EhPckt_GuTexFunc(dl, 0, 1);
            dl = EhPckt_GuTexFilter(dl, 0, 0);
            dl = EhPckt_GuBlendFunc(dl, 0, 2, 3, 0, 0);
            dl = EhPckt_GuDisable(dl, 1);
            dl = ll_draw_bg(dl);
            dl = YgSys_CardDetail_DrawSimple(dl, &ll.scroll);
            dl = ll_draw_tabs(dl);
            dl = ll_draw_header(dl);
            dl = ll_draw_entries(dl);
            switch (ll.state) {
            case 3:
            case 5:
                dl = ll_menu_draw(dl);
                break;
            default: {
                LlRect *r = &ll.cur;
                dl = ll_draw_frame(dl, r->x, r->y, r->w, r->h, llres_get(0x8006), EhGe_GetInfo()->frame);
            }
            }
            EhPckt_Close(dl);
            dl = EhPckt_Open(5, 0);
            dl = EhPckt_GuDisable(dl, 1);
            YgFade_Draw(&dl);
            EhPckt_Close(dl);
        }
    }
}

void *ll_draw_bg(void *dl)
{
    void *ehf = llres_get(0x8021);
    unsigned int opts[24];

    if (ehf == 0)
        return dl;
    memset(opts, 0, sizeof(opts));
    opts[0] = EhGe_GetInfo()->frame;
    dl = EhfDraw_SetupViewPre(dl);
    dl = EhfDraw_DrawParam(dl, ehf, opts);
    dl = EhfDraw_SetupViewPost(dl);
    dl = EhPckt_GuEnable(dl, 4);
    dl = EhPckt_GuTexFunc(dl, 0, 1);
    dl = EhPckt_GuBlendFunc(dl, 0, 2, 3, 0, 0);
    return dl;
}

unsigned short ll_tab_x[6 * 3] = {   /* x of the list sizes in the tab titles, 3 per language */
    0xFC, 0x16A, 0x1D9, 0xFC, 0x16A, 0x1D9, 0xFC, 0x16A, 0x1D9,
    0xFC, 0x16A, 0x1D9, 0xFC, 0x16A, 0x1D9, 0xFC, 0x16A, 0x1D9,
};

/* initial counters of a row (main deck / side deck / rest), the template ll_draw_row copies */
LlCounter ll_row_counters[3] = {
    { 1, { 0 }, 0xFF000000, 0 },
    { 2, { 0 }, 0xFF000000, 0 },
    { 4, { 0 }, 0xFF000000, 0 },
};

/* tab titles (animated), the size of each list and the scrollbar */
void *ll_draw_tabs(void *dl)
{
    void *ehf = llres_get(0x1010);
    unsigned int opts[24];
    int i;
    int page;

    if (ehf == 0)
        return dl;
    memset(opts, 0, sizeof(opts));
    opts[0] = EhGe_GetInfo()->frame;
    dl = EhfDraw_SetupViewPre(dl);
    dl = EhfDraw_DrawParam(dl, ehf, opts);
    dl = EhfDraw_SetupViewPost(dl);
    YgFont_SetSize(11, 12);
    YgFont_SetDefaultColor(0xFF000000);
    dl = EhPckt_GuScissor(dl, 0, 26, 480, 12);
    dl = EhPckt_GuEnable(dl, 2);
    for (i = 0; i < 3; i++) {
        unsigned short x = ll_tab_x[i + YgSys_GetLang() * 3];
        int y = 29;
        if (i == ll.tab)
            y -= 2;
        dl = ll_draw_number(dl, x, y, ll.count[i], 8, 3, 0);
    }
    dl = EhPckt_GuDisable(dl, 2);
    page = 7;
    if (ll.grid == 1)
        page = 66;
    return ll_draw_scrollbar(dl, 469, 50, 192, ll.top[ll.tab], page, ll.count[ll.tab], 2, llres_get(0x8007));
}

/* header bar with the name of the list */
void *ll_draw_header(void *dl)
{
    void *gim = llres_get(0x1002);

    if (gim == 0)
        return dl;
    dl = EhGimPckt_SetTextureSimple(dl, gim);
    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    dl = EhPckt_GuTexFilter(dl, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 12, 23, 12, 23);
    dl = EhPckt_GuDrawSprite(dl, 148, 0, 0, 0, 20, 0, 0);
    dl = EhPckt_GuDrawSprite(dl, 467, 0, 0, 13, 20, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 1, 23, 307, 23);
    dl = EhPckt_GuDrawSprite(dl, 160, 0, 0, 12, 20, 0, 0);
    YgFont_SetSize(14, 14);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(dl);
    YgFont_PrintLine64(156 << 6, 4 << 6, 324 << 6, YgSys_GetLimitationTitle());
    return YgFont_GetEhPckt();
}

void *ll_draw_entries(void *dl)
{
    if (ll.grid == 0)
        return ll_draw_list(dl);
    else
        return ll_draw_grid(dl);
}

/* name list: up to 7 rows from the top entry */
void *ll_draw_list(void *dl)
{
    unsigned short y = 41;
    unsigned int t = ll.tab;
    unsigned short i = ll.top[t];
    unsigned short n = 7;
    int k;

    if (i + 7 >= ll.count[t])
        n = ll.count[t] - i;
    for (k = 0; k < n; k++) {
        dl = ll_draw_row(dl, 151, y, ll_entry_at((LimitList *)(char *)&ll, t, i));
        i++;
        y += 30;
    }
    return dl;
}

/* picture grid: 6 rows of 11 */
void *ll_draw_grid(void *dl)
{
    unsigned short y = 46;
    unsigned int t = ll.tab;
    unsigned short x;
    unsigned short i = ll.top[t];
    unsigned short count = ll.count[t];
    int row;

    for (row = 0; row < 6; row++) {
        int col;

        if (i >= count)
            break;
        x = 156;
        col = 0;
        do {
            LlEntry *e = ll_entry_at((LimitList *)(char *)&ll, t, i);
            if (e)
                dl = ll_draw_card(dl, x, y, 1, 0xFFFFFFFF, e, llres_get(0x8001), llres_get(0x8002),
                                  llres_get(0x8032));
            x += 28;
            i++;
        } while (i < count && ++col < 11);
        y += 34;
    }
    return dl;
}

typedef struct LlRowCounters { LlCounter c[3]; } LlRowCounters;
/* one row of the name list */
void *ll_draw_row(void *dl, unsigned short x, unsigned short y, LlEntry *e)
{
    unsigned short icon = CARD_GetFrame(e->id);
    int yy;

    dl = ll_draw_kind(dl, (unsigned short)(x + 23) | y << 16, 318, icon, llres_get(0x8006));
    dl = ll_draw_card(dl, x, y, 1, 0xFFFFFFFF, e, llres_get(0x8001), llres_get(0x8002), llres_get(0x8032));
    x = x + 29;
    YgFont_SetEhPckt(dl);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFF000000);
    if (YgSys_GetLang() != 0) {
        YgFont_SetMatrixFontFlg(1);
#if VERSION >= VERSION_EU
        YgFont_SetWordSeparateFlg(0);
#endif
    }
    {
        unsigned short *name = CARD_GetCardName(e->id);
        YgFont_PrintLine64(x << 6, (y + 2) << 6, 16896, name);
    }
#if VERSION >= VERSION_EU
    if (YgSys_GetLang() != 0) {
        YgFont_SetMatrixFontFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
#else
    YgFont_SetMatrixFontFlg(0);
#endif
    dl = YgFont_GetEhPckt();
    if (icon == 7 || icon == 8) {
        unsigned short type = CARD_GetIcon(e->id);
        unsigned short kind = CARD_GetAttr(e->id);
        yy = (unsigned short)(y + 14) << 16;
        dl = ll_draw_race(dl, x | yy, kind, llres_get(0x8007));
        x += 18;
        dl = ll_draw_type(dl, x | yy, type, llres_get(0x8007));
        x += 175;
    } else {
        unsigned short attr = CARD_GetType(e->id);
        unsigned short kind = CARD_GetAttr(e->id);
        unsigned short atk = CARD_GetAtk2(e->id);
        unsigned short def = CARD_GetDef2(e->id);
        unsigned short level = CARD_GetLevel(e->id);
        unsigned int xb;
        int y2;
        yy = (unsigned short)(y + 14) << 16;
        dl = ll_draw_race(dl, x | yy, kind, llres_get(0x8007));
        xb = x;
        dl = ll_draw_attr(dl, (unsigned short)(xb + 18) | yy, attr, llres_get(0x8007));
        y2 = (unsigned short)(y + 16) << 16;
        dl = ll_draw_badge(dl, (unsigned short)(xb + 37) | y2, level, 0xFF000000, llres_get(0x8009));
        dl = ll_draw_stat(dl, atk << 16, (unsigned short)(xb + 73) | y2, 0xC0A, 0xFF000000, llres_get(0x8009));
        dl = ll_draw_stat(dl, def << 16 | 1, (unsigned short)(xb + 133) | y2, 0xC0A, 0xFF000000, llres_get(0x8009));
        x += 193;
    }
    {
        LlRowCounters row = *(LlRowCounters *)ll_row_counters;
        int i;

        if (CARD_IsThisFusionMonster(e->id)) {
            /* extra deck card: the extra deck, partners holding it, then the rest */
            row.c[1].icon = 3;
            row.c[0].icon = 0;
            for (i = 0; i < YgSys_GetDeckCount(3); i++) {
                if (e->id == YgSys_GetCardInDeck(3, i))
                    row.c[1].value++;
            }
            for (i = 0; i < YgSys_GetRentalCount(); i++) {
                if (e->id == YgSys_GetRentalCard(i) && YgSys_GetRentalTo(i) == 3) {
                    row.c[1].value++;
                    row.c[1].color = 0xFF0080FF;
                }
            }
            row.c[2].value = YgSys_GetTrunk(e->id) - row.c[1].value;
        } else {
            /* main deck, side deck (with the partners holding it), then the rest */
            for (i = 0; i < YgSys_GetDeckCount(1); i++) {
                if (e->id == YgSys_GetCardInDeck(1, i))
                    row.c[0].value++;
            }
            for (i = 0; i < YgSys_GetDeckCount(2); i++) {
                if (e->id == YgSys_GetCardInDeck(2, i))
                    row.c[1].value++;
            }
            for (i = 0; i < YgSys_GetRentalCount(); i++) {
                if (e->id == YgSys_GetRentalCard(i)) {
                    if (YgSys_GetRentalTo(i) == 1) {
                        row.c[0].value++;
                        row.c[0].color = 0xFF0080FF;
                    }
                    if (YgSys_GetRentalTo(i) == 2) {
                        row.c[1].value++;
                        row.c[1].color = 0xFF0080FF;
                    }
                }
            }
            row.c[2].value = YgSys_GetTrunk(e->id) - row.c[0].value - row.c[1].value;
        }
        return ll_draw_counters(dl, (unsigned short)(x + 7) | yy, row.c, llres_get(0x8006), llres_get(0x800A));
    }
}
