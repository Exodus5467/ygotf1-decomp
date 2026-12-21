// @range 0x08859DF0-0x0885C688
// @data 0x088F00E4-0x088F0114
/* original file: src\main\ygsys_PerfectDetail.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was cardinfo.c */
/* Card detail viewer: full-screen panel with the card picture, name, description / genre list /
   deck-list tab, ATK/DEF, level stars and scroll bar. Driven by 0x50 bytes of state at 0x08BEA44C
   and drawn on its own display-list layer; opened/closed with a black fade. */
#include "psp.h"
#include "libc.h"
#include "game.h"
#include "ehsys.h"
#include "font.h"
#include "card_db.h"

/* Viewer state: separate globals laid out consecutively from 0x08BEA44C (YgSys_PerfectDetail_Init clears the
   0x50 bytes in one memset). They are not one struct in the original: &cardinfo_entry is a direct
   address, where a struct member would compile to base + offset. */
typedef struct CardInfoFlags {
    unsigned char has_lists : 1;       /* YgSys_PerfectDetail_SetViewOCGPackList called */
    unsigned char has_alt : 1;         /* alternate pictures available (YgSys_PerfectDetail_SetPictChange) */
    unsigned char pad : 6;
} CardInfoFlags;

typedef struct CardInfoEntry {         /* index entry: deck lists mentioning the card */
    unsigned short id;
    unsigned short count;              /* lines at index + offset, each pict:4 text_id:12 */
    unsigned int offset;
} CardInfoEntry;

extern unsigned short cardinfo_card_id;     /* 0x08BEA44C */
extern CardInfoFlags cardinfo_flags;        /* 0x08BEA44E */
extern void *cardinfo_window_gim;           /* 0x08BEA450 frame / icon sheet */
extern void *cardinfo_bg_gim;               /* 0x08BEA454 480x272 background */
extern void *cardinfo_list_gim;             /* 0x08BEA458 deck-list box sheet */
extern unsigned int *cardinfo_text_pack;    /* 0x08BEA45C {count, table_off, data_off}, entries off:28 kind:4 */
extern unsigned short *cardinfo_index;      /* 0x08BEA460 {count, CardInfoEntry[count]} */
extern CardInfoEntry cardinfo_entry;        /* 0x08BEA464 copy of the entry for card_id */
extern unsigned short cardinfo_view_state;  /* 0x08BEA46C 1 fade in, 2 active, 3 fade out, 4 done */
extern unsigned short cardinfo_tab;         /* 0x08BEA46E 0 description, 1 genres, 2 lists */
extern unsigned short cardinfo_n_pict;      /* 0x08BEA470 */
extern unsigned int cardinfo_scroll;        /* 0x08BEA474 26.6 */
extern unsigned int cardinfo_scroll_max;    /* 0x08BEA478 */
extern unsigned short cardinfo_layer;       /* 0x08BEA47C display-list layer */
extern unsigned int cardinfo_panel[7];      /* 0x08BEA480 card panel record, [0] = card id */

void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_Close(void *list);
void *EhPckt_GuClearColor(void *list, unsigned int rgba);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClearDepth(void *list, int s);
void *EhPckt_GuClear(void *list, int flags);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
unsigned int *EhGe_GetInfo(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
unsigned char *YgSys_GetResourceHandle(void);
int sceFpuCeil(float f);
unsigned short YgSys_GetAssignButton(int flag);
void YgSys_SndPlaySE(int id);
unsigned short *YgSys_GetSysMessage(int i);
int YgSys_IsReplace(unsigned short id);
void YgSys_SetCardOffset(unsigned short id, int v);
int YgSys_GetCardOffset(unsigned short id);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
int YgFade_Draw(void **list);
void *YgSys_CardDetail_DrawAnimatedFace(void *list, int x, int y, unsigned int *panel);
void *YgSys_CardDetail_Raw_DrawCardKindIcon(void *list, int x, int y, int attr);
void *YgSys_CardDetail_Raw_DrawCardIcon2(void *list, int x, int y, int attr, int prop);
void *YgSys_CardDetail_Raw_DrawMonsterLevel(void *list, int x, int y, int n, int color);
void *YgSys_CardDetail_Raw_DrawMonsterAttribute(void *list, int x, int y, int kind);
void *YgSys_CardDetail_Raw_DrawMonsterType(void *list, int x, int y, int type);
void *YgSys_CardDetail_Raw_DrawScrollBar(void *list, int x, int y, int h, int pos, int size);
void *YgSys_CardDetail_Raw_DrawScrollArray(void *list, int x, int y, int dir, unsigned int a, int active, int b, unsigned int c);
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText_Simple(int id);

void lYgSys_PerfectDetail_SetScrollArea(void);
void *lYgSys_PerfectDetail_DrawBG(void *list);
void *lYgSys_PerfectDetail_DrawFrame(void *list, unsigned int style, int x, int y, int w, int h);
void *lYgSys_PerfectDetail_DrawNameFrame(void *list, int x, int y, int w, int h);
void *lYgSys_PerfectDetail_DrawSpellSpdFrame(void *list, int x, int y);
void lYgSys_PerfectDetail_DrawAtkDef(int x, int y, int is_def, int value);
void lYgSys_PerfectDetail_DrawNumbers(int x, int y, int value);
void *lYgSys_PerfectDetail_DrawTextLabel(void *list, int x, int y, int w, unsigned short *text);
void *lYgSys_PerfectDetail_DrawSpellSpeed(void *list, int x, int y, int type_class);
void *lYgSys_PerfectDetail_DrawAGenre(void *list, int x, int y, int h, int genre);
void *lYgSys_PerfectDetail_DrawAGenreIcon(void *list, int x, int y, int genre);
void *lYgSys_PerfectDetail_DrawAOCGPack(void *list, int x, int y, int text_id);
void *lYgSys_PerfectDetail_DrawAOCGPackList(void *list, int x, int y, int lines);
unsigned short *lYgSys_PerfectDetail_GetOCGCardTable(unsigned short id);
unsigned short *lYgSys_PerfectDetail_GetOCGPackName(unsigned short id);
unsigned int lYgSys_PerfectDetail_GetOCGPackType(unsigned short id);
void *lYgSys_PerfectDetail_DrawAHelpLine(void *list, int x, int y, unsigned short *text, unsigned char arrows);
void *lYgSys_PerfectDetail_DrawLRButton(void *list);

int YgSys_PerfectDetail_Init(unsigned short card_id, void *window_gim, void *bg_gim)
{
    memset(&cardinfo_card_id, 0, 0x50);
    cardinfo_layer = 4;
    cardinfo_card_id = card_id;
    cardinfo_n_pict = 1;
    cardinfo_panel[0] = card_id;
    cardinfo_bg_gim = bg_gim;
    cardinfo_window_gim = window_gim;
    lYgSys_PerfectDetail_SetScrollArea();
    YgFade_FadeIn(1, 0xFF000000, 16);
    cardinfo_view_state = 1;
    return 1;
}

/* Input and fades; returns 1 once the viewer has closed. */
int YgSys_PerfectDetail_Main(void)
{
    PadState *pad = EhPad_Get();
    unsigned short pict;
    unsigned int s;
    int n, delta, ay;

    switch (cardinfo_view_state) {
    case 0:
    case 4:
        return 1;
    case 1:
    case 3:
        if (YgFade_IsFadeFinish())
            cardinfo_view_state++;
        return 0;
    }
    {
        if (pad->b.trig & YgSys_GetAssignButton(1)) {
            YgFade_FadeOut(1, 0xFF000000, 16);
            cardinfo_view_state = 3;
            YgSys_SndPlaySE(0x6214);
        }
        if (cardinfo_flags.has_alt) {
            pict = YgSys_GetCardOffset(cardinfo_card_id);
            if (pad->b.trig & 0x100) {
                pict = (pict + cardinfo_n_pict - 1) % cardinfo_n_pict;
                YgSys_SetCardOffset(cardinfo_card_id, pict);
                if (cardinfo_flags.has_lists)
                    lYgSys_PerfectDetail_SetScrollArea();
                YgSys_SndPlaySE(0x621B);
            }
            if (pad->b.trig & 0x200) {
                pict = (pict + 1) % cardinfo_n_pict;
                YgSys_SetCardOffset(cardinfo_card_id, pict);
                if (cardinfo_flags.has_lists)
                    lYgSys_PerfectDetail_SetScrollArea();
                YgSys_SndPlaySE(0x621B);
            }
        }
        if (pad->b.trig & 0x80) {
            if (cardinfo_flags.has_lists)
                n = 3;
            else
                n = 2;
            cardinfo_tab = (cardinfo_tab + n - 1) % n;
            lYgSys_PerfectDetail_SetScrollArea();
            YgSys_SndPlaySE(0x6212);
        }
        if (pad->b.trig & 0x20) {
            if (cardinfo_flags.has_lists)
                n = 3;
            else
                n = 2;
            cardinfo_tab = (cardinfo_tab + 1) % n;
            lYgSys_PerfectDetail_SetScrollArea();
            YgSys_SndPlaySE(0x6212);
        }
        ay = pad->b.analog_y;
        delta = 0;
        if (ay > 0x9E)
            delta = (ay - 0x9E) * 4;
        if (ay < 0x62)
            delta = (ay - 0x62) * 4;
        if (pad->b.down & 0x10)
            delta = -0x80;
        if (pad->b.down & 0x40)
            delta = 0x80;
        s = cardinfo_scroll + delta;
        if ((int)s <= 0)
            cardinfo_scroll = 0;
        else if (s >= cardinfo_scroll_max)
            cardinfo_scroll = cardinfo_scroll_max;
        else
            cardinfo_scroll = s;
    }
    return 0;
}

/* One counter (i, k, j) and one y (y, ly) of its own per loop and n declared last: they decide the $s (round 30). */
void YgSys_PerfectDetail_Draw(void)
{
    unsigned short saved_flags;
    unsigned int attr;
    unsigned short *line;
    int range;
    void *list;
    unsigned short id;
    int pict;
    int pos;
    unsigned int st;
    unsigned short v;
    unsigned short *title = 0;
    unsigned short *hint_l = 0;
    int cls;
    unsigned short *hint_r = 0;
    int i;
    int k;
    int j;
    int n;
    unsigned int y;
    unsigned int ly;

    list = EhPckt_Open(cardinfo_layer, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    switch (cardinfo_view_state) {
    case 0:
    case 4:
        return;
    }
    list = EhPckt_Open(cardinfo_layer, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    id = cardinfo_card_id;
    list = lYgSys_PerfectDetail_DrawBG(list);
    list = YgSys_CardDetail_DrawAnimatedFace(list, 5, 4, cardinfo_panel);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = lYgSys_PerfectDetail_DrawFrame(list, 2, 0x76, 4, 0x165, 0x30);
    list = lYgSys_PerfectDetail_DrawNameFrame(list, 0x7B, 8, 0x136, 0x1B);
    list = lYgSys_PerfectDetail_DrawFrame(list, 0, 0x76, 0x35, 0x165, 0xD9);
    list = lYgSys_PerfectDetail_DrawSpellSpdFrame(list, 3, 0xA4);
    if (CARD_IsMonster(id) != 0) {
        list = YgSys_CardDetail_Raw_DrawMonsterLevel(list, 0x1B5, 8, CARD_GetLevel(id), -1);
        list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, 0x1B2, 0x13, CARD_GetAttr(id));
        list = YgSys_CardDetail_Raw_DrawMonsterType(list, 0x1C3, 0x13, CARD_GetType(id));
    } else {
        attr = CARD_GetKind(id);
        list = YgSys_CardDetail_Raw_DrawCardKindIcon(list, 0x1B2, 0x13, attr);
        list = YgSys_CardDetail_Raw_DrawCardIcon2(list, 0x1C3, 0x13, attr, CARD_GetIcon(id));
    }
    saved_flags = YgFont_GetDrawOption();
    YgFont_SetShadowFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetRubyCharFlg(1);
        YgFont_SetJpnTabooFlg(1);
    } else {
        YgFont_SetWordSeparateFlg(1);
    }
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(14, 14);
    YgFont_SetLinePitch(0x80);
    YgFont_SetEhPckt(list);
    if (YgSys_GetLang() == 0) {
        YgFont_PrintLineFit64(8000, 0x2C0, 0x4C80, CARD_GetCardName(id));
    } else {
        YgFont_SetMatrixFontFlg(1);
        YgFont_PrintLineFit64(8000, 0x480, 0x4C80, CARD_GetCardName(id));
        YgFont_SetMatrixFontFlg(0);
    }
    YgFont_SetDefaultColor(0xFF000000);
    list = YgFont_GetEhPckt();
    list = EhPckt_GuScissor(list, 0x7A, 0x48, 0x155, 0xC0);
    list = EhPckt_GuEnable(list, 2);
    switch (cardinfo_tab) {
    case 0:
        YgFont_SetEhPckt(list);
        YgFont_PrintBox64(0x1F00, 0x1200 - cardinfo_scroll, 0x5300, cardinfo_scroll_max + 0x3000, CARD_GetCardDesc(id), -1);
        list = YgFont_GetEhPckt();
        if (CARD_IsMonster(id) != 0)
            title = YgSys_GetSysMessage(0x10);
        else
            title = YgSys_GetSysMessage(0x11);
        hint_r = YgSys_GetSysMessage(0x12);
        if (cardinfo_flags.has_lists)
            hint_l = YgSys_GetSysMessage(0x13);
        else
            hint_l = hint_r;
        break;
    case 1:
        y = 0x48 - (cardinfo_scroll >> 6);
        for (i = 1; i < 0x23; i++) {
            if (CARD_IsCardThisGenre(id, i)) {
                list = lYgSys_PerfectDetail_DrawAGenre(list, 0x80, y, 0x18, i);
                y += 0x18;
            }
        }
        if (YgSys_IsReplace(cardinfo_card_id) && CARD_GetCardPictNum(cardinfo_card_id) > 1)
            list = lYgSys_PerfectDetail_DrawAGenre(list, 0x80, y, 0x18, 0x23);
        title = YgSys_GetSysMessage(0x12);
        if (CARD_IsMonster(id) != 0)
            hint_l = YgSys_GetSysMessage(0x10);
        else
            hint_l = YgSys_GetSysMessage(0x11);
        if (cardinfo_flags.has_lists)
            hint_r = YgSys_GetSysMessage(0x13);
        else
            hint_r = hint_l;
        break;
    case 2:
        if (cardinfo_entry.count > 0) {
            line = (unsigned short *)((unsigned char *)cardinfo_index + cardinfo_entry.offset);
            ly = 0x48 - (cardinfo_scroll >> 6);
            YgFont_SetLinePitch(0);
            for (k = 0; k < cardinfo_entry.count; k++) {
                v = *line++;
                pict = (v >> 12) & 0xF;
                if (pict == YgSys_GetCardOffset(cardinfo_card_id)) {
                    list = lYgSys_PerfectDetail_DrawAOCGPack(list, 0x7A, ly, v & 0xFFF);
                    ly = (YgFont_GetNextDrawYPos() >> 6) + 6;
                }
            }
        }
        title = YgSys_GetSysMessage(0x13);
        hint_l = YgSys_GetSysMessage(0x12);
        if (CARD_IsMonster(id) != 0)
            hint_r = YgSys_GetSysMessage(0x10);
        else
            hint_r = YgSys_GetSysMessage(0x11);
        break;
    }
    YgFont_SetDrawOption(saved_flags);
    list = EhPckt_GuDisable(list, 2);
    YgFont_SetLinePitch(0);
    YgFont_SetSize(12, 12);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    if (cardinfo_window_gim != 0) {
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
        list = EhPckt_GuSpriteMode(list, 8, 8, 8, 0xCA);
        list = EhPckt_GuDrawSprite(list, 0x1CE, 0x40, 0, 0x4F, 0x65, 0, 0);
    }
    range = (cardinfo_scroll_max >> 6) + 0xC0;
    pos = (cardinfo_scroll >> 6) * 0xB2 / range;
    list = YgSys_CardDetail_Raw_DrawScrollBar(list, 0x1D0, 0x4E, 0xB4, pos, sceFpuCeil(34176.0f / (float)range));
    st = EhGe_GetInfo()[1];
    list = YgSys_CardDetail_Raw_DrawScrollArray(list, 0x1D0, 0x46, 1, st, cardinfo_scroll != 0, 0, EhGe_GetInfo()[0]);
    st = EhGe_GetInfo()[1];
    list = YgSys_CardDetail_Raw_DrawScrollArray(list, 0x1D0, 0x103, 0, st, cardinfo_scroll < cardinfo_scroll_max, 0,
                               EhGe_GetInfo()[0]);
    if ((CARD_IsMonster(id) == 0 || CARD_IsThisEffectiveMonster(id) != 0) && (cls = CARD_GetSpellSpeed(id)) > 0)
        list = lYgSys_PerfectDetail_DrawSpellSpeed(list, 8, 0xCE, cls);
    n = 0;
    for (j = 1; j < 0x23; j++) {
        if (CARD_IsCardThisGenre(id, j)) {
            list = lYgSys_PerfectDetail_DrawAGenreIcon(list, (n % 6) * 0x11 + 9, (n / 6) * 0x11 + 0xAA, j);
            n++;
        }
    }
    if (YgSys_IsReplace(cardinfo_card_id) && CARD_GetCardPictNum(cardinfo_card_id) > 1)
        list = lYgSys_PerfectDetail_DrawAGenreIcon(list, (n % 6) * 0x11 + 9, (n / 6) * 0x11 + 0xAA, 0x23);
    if (hint_l != 0 || hint_r != 0) {
        if (hint_l == hint_r) {
            list = lYgSys_PerfectDetail_DrawAHelpLine(list, 3, 0xFA, hint_l, 3);
        } else {
            if (hint_l != 0)
                list = lYgSys_PerfectDetail_DrawAHelpLine(list, 3, 0xE5, hint_l, 1);
            if (hint_r != 0)
                list = lYgSys_PerfectDetail_DrawAHelpLine(list, 3, 0xFA, hint_r, 2);
        }
    }
    if (cardinfo_flags.has_alt)
        list = lYgSys_PerfectDetail_DrawLRButton(list);
    list = lYgSys_PerfectDetail_DrawTextLabel(list, 0x79, 0x38, 0x15E, title);
    YgFont_SetEhPckt(list);
    if (YgSys_GetLang() != 0)
        YgFont_SetMatrixFontFlg(1);
    if (CARD_IsMonster(id) != 0) {
        YgFont_SetDefaultColor(0xFF00FF00);
        YgFont_PrintLineFit64(0x1F00, 0x900, 0x2300, YgSys_CardDetail_Raw_GetCardTypeText_Simple(id));
        YgFont_SetMatrixFontFlg(0);
        YgFont_SetDefaultColor(0xFF00FFFF);
        YgFont_PrintLineFit64(0x4300, 0x900, 0xE00, DIALOG_GetNameOfAttr(CARD_GetAttr(id)));
        lYgSys_PerfectDetail_DrawAtkDef(0x14A, 0x24, 0, CARD_GetAtk2(id));
        lYgSys_PerfectDetail_DrawAtkDef(0x195, 0x24, 1, CARD_GetDef2(id));
    } else {
        YgFont_SetDefaultColor(0xFF00FF00);
        YgFont_PrintLineFit64(0x1F00, 0x900, 0x2200, YgSys_CardDetail_Raw_GetCardTypeText_Simple(id));
        YgFont_SetMatrixFontFlg(0);
    }
    list = YgFont_GetEhPckt();
    switch (cardinfo_view_state) {
    case 1:
    case 3:
        YgFade_Draw(&list);
    }
    EhPckt_Close(list);
}

/* Enables the L/R picture switch when the card has alternate pictures the player has seen. */
int YgSys_PerfectDetail_SetPictChange(void)
{
    unsigned short n;

    if (YgSys_IsReplace(cardinfo_card_id) != 0 && (n = CARD_GetCardPictNum(cardinfo_card_id)) > 1) {
        cardinfo_flags.has_alt = 1;
        cardinfo_n_pict = n;
        return 1;
    }
    return 0;
}

/* Deck-list tab data: box sheet, text pack and per-card index. */
void YgSys_PerfectDetail_SetViewOCGPackList(void *list_gim, unsigned int *text_pack, unsigned short *index)
{
    unsigned short *e;

    if (list_gim != 0 && text_pack != 0 && index != 0) {
        cardinfo_list_gim = list_gim;
        cardinfo_text_pack = text_pack;
        cardinfo_index = index;
        cardinfo_flags.has_lists = 1;
        e = lYgSys_PerfectDetail_GetOCGCardTable(cardinfo_card_id);
        if (e != 0)
            memcpy(&cardinfo_entry, e, 8);
    }
}

int YgSys_PerfectDetail_IsDrawNormal(void)
{
    return cardinfo_view_state == 2;
}

void YgSys_PerfectDetail_RequestClose(void)
{
    YgFade_FadeOut(1, 0xFF000000, 16);
    cardinfo_view_state = 3;
}

void YgSys_PerfectDetail_SetPcktID(unsigned short layer)
{
    cardinfo_layer = layer;
}

char cardinfo_window01_gim[] = "window01.gim";   /* .data 0x088F00E4 */

void *lYgSys_PerfectDetail_DrawBG(void *list)
{
    if (cardinfo_bg_gim != 0) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_bg_gim);
        list = EhPckt_GuSpriteMode(list, 0x80, 0x80, 0x1E0, 0x110);
        list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    }
    return list;
}

/* The last call writes x + 5, y + 5 (and v + 5) in full: mwcc reuses the registers that still hold them and
   recomputes the one whose register was taken (t), which gives the original's argument order. */
/* 9-slice window from window01.gim (style = row of 24 px in the sheet). */
void *lYgSys_PerfectDetail_DrawFrame(void *list, unsigned int style, int x, int y, int w, int h)
{
    int v;
    int t;
    int y1;
    void *gim;
    int x1;

    gim = EhFolder_SearchFile(YgSys_GetResourceHandle(), cardinfo_window01_gim, 0);
    v = (style & 0xFFFF) * 0x18;
    if (gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuSpriteMode(list, 5, 5, 5, 5);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0, v, 0, 0);
    x1 = x + w - 5;
    list = EhPckt_GuDrawSprite(list, x1, y, 0, 0x1B, v, 0, 0);
    y1 = y + h - 5;
    t = v + 0xC;
    list = EhPckt_GuDrawSprite(list, x1, y1, 0, 0x1B, t, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y1, 0, 0, t, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 5, w - 10, 5);
    t = x + 5;
    list = EhPckt_GuDrawSprite(list, t, y, 0, 5, v, 0, 0);
    list = EhPckt_GuDrawSprite(list, t, y1, 0, 5, v + 0xC, 0, 0);
    list = EhPckt_GuSpriteMode(list, 5, 1, 5, h - 10);
    y1 = y + 5;
    t = v + 5;
    list = EhPckt_GuDrawSprite(list, x, y1, 0, 0, t, 0, 0);
    list = EhPckt_GuDrawSprite(list, x1, y1, 0, 0x1B, t, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, w - 10, h - 10);
    return EhPckt_GuDrawSprite(list, x + 5, y + 5, 0, 5, v + 5, 0, 0);
}

/* 9-slice frame from the window sheet (pieces at 0x33,0x65). */
void *lYgSys_PerfectDetail_DrawNameFrame(void *list, int x, int y, int w, int h)
{
    int y1, x1, x5, y5;

    if (cardinfo_window_gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
    list = EhPckt_GuSpriteMode(list, 5, 5, 5, 5);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x33, 0x65, 0, 0);
    x1 = x + w - 5;
    list = EhPckt_GuDrawSprite(list, x1, y, 0, 0x49, 0x65, 0, 0);
    y1 = y + h - 5;
    list = EhPckt_GuDrawSprite(list, x1, y1, 0, 0x49, 0x7B, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y1, 0, 0x33, 0x7B, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 5, w - 10, 5);
    x5 = x + 5;
    list = EhPckt_GuDrawSprite(list, x5, y, 0, 0x38, 0x65, 0, 0);
    list = EhPckt_GuDrawSprite(list, x5, y1, 0, 0x38, 0x7B, 0, 0);
    list = EhPckt_GuSpriteMode(list, 5, 1, 5, h - 10);
    y5 = y + 5;
    list = EhPckt_GuDrawSprite(list, x, y5, 0, 0x33, 0x6A, 0, 0);
    list = EhPckt_GuDrawSprite(list, x1, y5, 0, 0x49, 0x6A, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, w - 10, h - 10);
    return EhPckt_GuDrawSprite(list, x + 5, y + 5, 0, 0x38, 0x6A, 0, 0);
}

/* Tab strip: left cap, stretched middle, right cap. */
void *lYgSys_PerfectDetail_DrawSpellSpdFrame(void *list, int x, int y)
{
    if (cardinfo_window_gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
    list = EhPckt_GuSpriteMode(list, 8, 0x3B, 8, 0x3B);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x58, 0x45, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x69, y, 0, 0x78, 0x45, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x3B, 0x61, 0x3B);
    return EhPckt_GuDrawSprite(list, x + 8, y, 0, 0x60, 0x45, 0, 0);
}

/* Height of the current tab's content, in 26.6, minus the visible area. */
void lYgSys_PerfectDetail_SetScrollArea(void)
{
    unsigned short saved_flags;
    int h = 0;
    int i, pict;
    unsigned short v;
    unsigned short *line;

    saved_flags = YgFont_GetDrawOption();
    YgFont_SetShadowFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetRubyCharFlg(1);
        YgFont_SetJpnTabooFlg(1);
    } else {
        YgFont_SetWordSeparateFlg(1);
    }
    YgFont_SetSize(14, 14);
    YgFont_SetLinePitch(0x80);
    switch (cardinfo_tab) {
    case 0:
        h = YgFont_GetStrBoxHeight(0x5300, CARD_GetCardDesc(cardinfo_card_id));
        break;
    case 1:
        for (i = 1; i < 0x23; i++) {
            if (CARD_IsCardThisGenre(cardinfo_card_id, i))
                h += 0x600;
        }
        if (YgSys_IsReplace(cardinfo_card_id) && CARD_GetCardPictNum(cardinfo_card_id) > 1)
            h += 0x600;
        break;
    case 2:
        if ((int)cardinfo_entry.count > 0) {
            line = (unsigned short *)((unsigned char *)cardinfo_index + cardinfo_entry.offset);
            YgFont_SetLinePitch(0);
            for (i = 0; i < cardinfo_entry.count; i++) {
                v = *line++;
                pict = (v >> 12) & 0xF;
                if (pict == YgSys_GetCardOffset(cardinfo_card_id)) {
                    h += 2;
                    h += YgFont_GetStrBoxHeight(0x4D40, lYgSys_PerfectDetail_GetOCGPackName(v & 0xFFF)) >> 6;
                    h += 6;
                }
            }
            h -= 6;
        }
        h *= 0x40;
        break;
    }
    YgFont_SetDrawOption(saved_flags);
    YgFont_SetLinePitch(0);
    if (h - 0x3000 > 0)
        cardinfo_scroll_max = h - 0x3000;
    else
        cardinfo_scroll_max = 0;
    cardinfo_scroll = 0;
}

/* "ATK/" or "DEF/" followed by the value. */
void lYgSys_PerfectDetail_DrawAtkDef(int x, int y, int is_def, int value)
{
    unsigned short atk[5] = { 'A', 'T', 'K', '/', 0 };
    unsigned short def[5] = { 'D', 'E', 'F', '/', 0 };
    unsigned short *s;

    if (is_def != 0)
        s = def;
    else
        s = atk;
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(12, 12);
    YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) * 0x40, s);
    lYgSys_PerfectDetail_DrawNumbers(x + 0xE, y, value);
}

/* Right-aligned decimal (0..9999) ending at x + 40; "?" for 0xFFFF. */
void lYgSys_PerfectDetail_DrawNumbers(int x, int y, int value)
{
    int px;

    YgFont_SetSize(12, 12);
    if (value == 0xFFFF) {
        unsigned short q[2] = { '?', 0 };
        YgFont_PrintLine64((x + 0x28) * 0x40, y << 6, (0x1E0 - (x + 0x28)) * 0x40, q);
    } else {
        if (value < 0)
            value = 0;
        else if (value > 9999)
            value = 9999;
        x += 0x28;
        px = x * 0x40;
        do {
            char digit[4] = { 0 };
            digit[0] = value % 10 + '0';
            YgFont_PrintLine64(px, y << 6, (0x1E0 - x) * 0x40, (unsigned short *)digit);
            px -= 0x200;
            value /= 10;
            x -= 8;
        } while (value > 0);
    }
}

/* Title bar: caps + stretched middle (row 0x73 of the window sheet) with centred text. */
void *lYgSys_PerfectDetail_DrawTextLabel(void *list, int x, int y, int w, unsigned short *text)
{
    if (cardinfo_window_gim != 0) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
        list = EhPckt_GuSpriteMode(list, 4, 0xD, 4, 0xD);
        list = EhPckt_GuDrawSprite(list, x, y, 0, 1, 0x73, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + w - 4, y, 0, 0xD, 0x73, 0, 0);
        list = EhPckt_GuSpriteMode(list, 4, 0xD, w - 8, 0xD);
        list = EhPckt_GuDrawSprite(list, x + 4, y, 0, 5, 0x73, 0, 0);
    }
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64((x + 3) * 0x40, (y + 1) * 0x40, (w - 3) * 0x40, text);
    return YgFont_GetEhPckt();
}

/* "Type:" label (sysmsg 0x14) and the type-class icon. */
void *lYgSys_PerfectDetail_DrawSpellSpeed(void *list, int x, int y, int type_class)
{
    void *dl;

    YgFont_SetEhPckt(list);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLineFit64(0x200, (y + 1) * 0x40, 0x1400, YgSys_GetSysMessage(0x14));
    dl = YgFont_GetEhPckt();
    if (cardinfo_window_gim != 0) {
        dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
        dl = EhPckt_GuTexFilter(dl, 0, 0);
        dl = EhGimPckt_SetTextureSimple(dl, cardinfo_window_gim);
        dl = EhPckt_GuSpriteMode(dl, 0x16, 10, 0x16, 10);
        dl = EhPckt_GuDrawSprite(dl, x + 0x50, y + 1, 0, 0, (type_class - 1) * 0xC + 0x50, 0, 0);
    }
    return dl;
}

/* Genre row of the genre tab: icon centred in h plus its name. */
void *lYgSys_PerfectDetail_DrawAGenre(void *list, int x, int y, int h, int genre)
{
    int iy, ty, d;

    if (YgSys_GetLang() == 0)
        iy = y + h - 0x10;
    else
        iy = y + (h - 0x10) / 2;
    list = lYgSys_PerfectDetail_DrawAGenreIcon(list, x, iy, genre);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetSize(14, 14);
    if (YgSys_GetLang() == 0) {
        ty = (y + h - 1) - (YgFont_GetStrHeight() >> 6);
    } else {
        d = h - (YgFont_GetStrHeight() >> 6);
        ty = y + d / 2;
    }
    YgFont_PrintLine64((x + 0x14) * 0x40, ty << 6, (0x1E0 - (x + 0x14)) * 0x40, DIALOG_GetNameOfGenre(genre));
    return YgFont_GetEhPckt();
}

/* 16x16 genre icon from the window sheet (8 per row). */
void *lYgSys_PerfectDetail_DrawAGenreIcon(void *list, int x, int y, int genre)
{
    if (cardinfo_window_gim != 0) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
        list = EhPckt_GuSpriteMode(list, 0x10, 0x10, 0x10, 0x10);
        list = EhPckt_GuDrawSprite(list, x, y, 0, (genre % 8) << 4, (genre / 8) << 4, 0, 0);
    }
    return list;
}

/* One deck-list entry: box sized to the text, kind icon and the text. */
/* text_id is int: the original re-extends the value at each call (the parameters of lYgSys_PerfectDetail_GetOCGPackName*
   are unsigned short) without an extra register. */
void *lYgSys_PerfectDetail_DrawAOCGPack(void *list, int x, int y, int text_id)
{
#if VERSION >= VERSION_US
    unsigned short ty = 3;
#endif
    int lines, kind;

    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetSize(14, 14);
    if (cardinfo_list_gim != 0) {
        lines = YgFont_GetStrBoxHeight(0x4D40, lYgSys_PerfectDetail_GetOCGPackName(text_id));
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_list_gim);
        list = lYgSys_PerfectDetail_DrawAOCGPackList(list, x, y, lines / YgFont_GetStrHeight());
        kind = lYgSys_PerfectDetail_GetOCGPackType(text_id) & 0xFF;
        if (kind < 5) {
            list = EhPckt_GuSpriteMode(list, 0x11, 0x13, 0x11, 0x13);
            list = EhPckt_GuDrawSprite(list, x + 4, y + 5, 0, kind * 0x11, 0x2D, 0, 0);
        }
    }
    YgFont_SetEhPckt(list);
#if VERSION == VERSION_JP
    YgFont_PrintBox64((x + 0x17) * 0x40, (y + 3) * 0x40, 0x4D40, 0x7800, lYgSys_PerfectDetail_GetOCGPackName(text_id), -1);
#else
    if (YgSys_GetLang() != 0) {
        ty += 3;
        YgFont_SetLinePitch(0x1C0);
    }
    YgFont_PrintBox64((x + 0x17) * 0x40, (y + ty) * 0x40, 0x4D40, 0x7800, lYgSys_PerfectDetail_GetOCGPackName(text_id), -1);
    if (YgSys_GetLang() != 0)
        YgFont_SetLinePitch(0);
#endif
    return YgFont_GetEhPckt();
}

/* Box with `lines` rows: top row 0x16 high, middle rows 0x15, bottom 5. */
void *lYgSys_PerfectDetail_DrawAOCGPackList(void *list, int x, int y, int lines)
{
    int i, ry;

#if VERSION == VERSION_JP
    if (YgSys_GetSaleZone() == 0) {
#endif
    list = EhPckt_GuSpriteMode(list, 0x18, 0x16, 0x18, 0x16);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x30, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 8, 0x16, 8, 0x16);
    list = EhPckt_GuDrawSprite(list, x + 0x14B, y, 0, 0x50, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x16, 0x133, 0x16);
    list = EhPckt_GuDrawSprite(list, x + 0x18, y, 0, 0x48, 0, 0, 0);
    for (i = 1; i < lines; i++) {
        ry = y + i * 0x16;                 /* strength-reduced by the compiler: preheader y + 0x16, += 0x16 */
        list = EhPckt_GuSpriteMode(list, 0x18, 0x15, 0x18, 0x15);
        list = EhPckt_GuDrawSprite(list, x, ry, 0, 0x58, 0x16, 0, 0);
        list = EhPckt_GuSpriteMode(list, 8, 0x15, 8, 0x15);
        list = EhPckt_GuDrawSprite(list, x + 0x14B, ry, 0, 0x78, 0x16, 0, 0);
        list = EhPckt_GuSpriteMode(list, 1, 0x15, 0x133, 0x15);
        list = EhPckt_GuDrawSprite(list, x + 0x18, ry, 0, 0x70, 0x16, 0, 0);
    }
    list = EhPckt_GuSpriteMode(list, 0x18, 5, 0x18, 5);
    ry = y + 0x16 + (lines - 1) * 0x15;
    list = EhPckt_GuDrawSprite(list, x, ry, 0, 0x30, 0x16, 0, 0);
    list = EhPckt_GuSpriteMode(list, 8, 5, 8, 5);
    list = EhPckt_GuDrawSprite(list, x + 0x14B, ry, 0, 0x50, 0x16, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 5, 0x133, 5);
    list = EhPckt_GuDrawSprite(list, x + 0x18, ry, 0, 0x48, 0x16, 0, 0);
#if VERSION == VERSION_JP
    }
#endif
    return list;
}

/* Binary search of the index ({count, entries[count]{id, count, offset}}) for a card id. */
unsigned short *lYgSys_PerfectDetail_GetOCGCardTable(unsigned short id)
{
    unsigned short *tab;
    int lo = 0, hi, mid;

    hi = cardinfo_index[0] - 1;
    tab = cardinfo_index + 1;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (id == tab[mid * 4])
            return &tab[mid * 4];
        if (tab[mid * 4] < id)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return 0;
}

unsigned short *lYgSys_PerfectDetail_GetOCGPackName(unsigned short id)
{
    unsigned int *p = cardinfo_text_pack;
    unsigned int *tbl;
    unsigned char *data;

    if (p != 0) {
        tbl = (unsigned int *)((unsigned char *)p + p[1]);
        data = (unsigned char *)p + p[2];
        if ((id & 0xFFFF) < p[0])
            return (unsigned short *)(data + (tbl[id & 0xFFFF] & 0x0FFFFFFF));
    }
    return 0;
}

unsigned int lYgSys_PerfectDetail_GetOCGPackType(unsigned short id)
{
    unsigned int *p = cardinfo_text_pack;
    unsigned int *tbl;

    if (p != 0) {
        tbl = (unsigned int *)((unsigned char *)p + p[1]);
        if ((id & 0xFFFF) < p[0])
            return (tbl[id & 0xFFFF] >> 28) & 0xF;
    }
    return 0;
}

/* Button hint box: small window, optional left/right arrows (bobbing with the frame counter) and centred text. */
void *lYgSys_PerfectDetail_DrawAHelpLine(void *list, int x, int y, unsigned short *text, unsigned char arrows)
{
    unsigned char bob[4] = { 0, 1, 2, 1 };
    unsigned int *gs;
    unsigned short off;
    unsigned char sz;

    list = lYgSys_PerfectDetail_DrawFrame(list, 2, x, y, 0x71, 0x14);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
    list = EhPckt_GuSpriteMode(list, 7, 0xD, 7, 0xD);
    gs = EhGe_GetInfo();
    off = bob[(gs[0] >> 2) & 3];
    if (arrows & 1)
        list = EhPckt_GuDrawSprite(list, x + 3 + off, y + 3, 0, 0x11, 0x73, 0, 0);
    if (arrows & 2)
        list = EhPckt_GuDrawSprite(list, x + 0x66 - off, y + 3, 0, 0x19, 0x73, 0, 0);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(12, 12);
    sz = YgFont_GetFontSizeFit64(0x1640, text);
    YgFont_SetSize(sz, 12);
    YgFont_SetEhPckt(list);
    x += (0x71 - ((YgFont_GetStrWidth(text) >> 6) + 1)) / 2;
    YgFont_PrintLine64(x * 0x40, (y + 4) * 0x40, (0x1E0 - x) * 0x40, text);
    return YgFont_GetEhPckt();
}

/* L / R button icons at the top when the picture can be switched. */
void *lYgSys_PerfectDetail_DrawLRButton(void *list)
{
    if (cardinfo_window_gim != 0 && ((EhGe_GetInfo()[0] >> 3) & 1)) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhGimPckt_SetTextureSimple(list, cardinfo_window_gim);
        list = EhPckt_GuSpriteMode(list, 0x17, 0xB, 0x17, 0xB);
        list = EhPckt_GuDrawSprite(list, 4, 3, 0, 0x41, 0x4F, 0, 0);
        list = EhPckt_GuDrawSprite(list, 0x5C, 3, 0, 0x41, 0x5A, 0, 0);
    }
    return list;
}
