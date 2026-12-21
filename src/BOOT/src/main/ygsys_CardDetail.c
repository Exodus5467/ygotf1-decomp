// @range 0x08854920-0x08859044
// @data 0x088EF468-0x088EFFF8
// @rodata 0x088B499C-0x088B4B04
/* original file: src\main\ygsys_CardDetail.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was cardlist.c */
/* Card list / card panel drawing: the card picture (read through cip.c into VRAM and drawn with
   a cross-fade when the card changes), its frame from cil_0000<l>.gim, level stars, attribute
   and type icons, ATK/DEF, the description box with scroll bar and blinking arrows, and the
   comparison column used by the deck editor. Everything is drawn into the caller's display
   list from tables of 16-bit vertices {u, v, x, y, z}. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "font.h"
#include "card_db.h"
#include "allegrex.h"

typedef struct CardListCfg {           /* 0x24, copied by YgSys_CardDetail_Init */
    void *gim;                         /* +0x00 main sprite sheet */
    void *digits_gim;                  /* +0x04 */
    void *frame_ehf;                   /* +0x08 animated card frame */
    void *attr_gim;                    /* +0x0C */
    void *kind_gim;                    /* +0x10 */
    void *cil_gim;                     /* +0x14 cil_0000<l>.gim, loaded when 0 */
    void *icon_gim;                    /* +0x18 */
    void *cip;                         /* +0x1C CIP reader handle */
    int frame_view;                    /* +0x20 */
} CardListCfg;

typedef struct CardList {              /* 0x08BE9F2C, 0x44 */
    CardListCfg cfg;
    int arrows[4];                     /* +0x24 blink timers of the scroll arrows */
    int pad[4];
} CardList;

typedef struct CardStats {             /* 0x3C */
    int attr;                          /* CARD_GetKind: 0xD/0xE spell/trap */
    int attr_icon;
    int atk;                           /* -1 = "?" */
    int def;
    int type;
    int kind;
    int level;
    int prop5;
    int extra[6];                      /* +0x20 */
    int mask;                          /* +0x38 */
} CardStats;

typedef struct CardView {              /* 0x118 */
    int id;                            /* +0x000 -1 none */
    int variant;                       /* +0x004 */
    int vram;                          /* +0x008 picture buffer offset */
    CardStats cur;                     /* +0x00C */
    CardStats cmp;                     /* +0x048 compared card */
    int show_mask;                     /* +0x084 */
    int desc_scroll;                   /* +0x088 */
    int desc_max;                      /* +0x08C */
    int shown_id;                      /* +0x090 */
    int shown_variant;                 /* +0x094 */
    unsigned int fade;                 /* +0x098 cross-fade frame, 10 = done */
    CardStats shown;                   /* +0x09C */
    CardStats shown_cmp;               /* +0x0D8 */
    int shown_mask;                    /* +0x114 */
} CardView;

typedef struct CardPanel {             /* the 7-int record callers keep */
    int id;
    int vram;
    int scroll;
    int desc_max;
    int shown_id;
    int shown_variant;
    int fade;
} CardPanel;

extern CardList cardlist;              /* 0x08BE9F2C */
extern unsigned short cardlist_desc[]; /* 0x08BE8F2C type line buffer */

const unsigned short UTF16_SLASH[] = { 0x002F, 0 };    /* "/" */
const unsigned short UTF16_DOT_CENTER[] = { 0x30FB, 0 }; /* katakana middle dot */

void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexImage(void *list, int level, int w, int h, int tbw, void *addr);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuGetMemory(void **list, int size);
void *EhPckt_GuTexSync(void *list);
void *EhPckt_GuTexFlush(void *list);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhGimPckt_SetTextureFrameLevel(void *list, void *gim, int a, int b, int c, int frame);
void *EhGe_StartRenderBuffer(void *list, int addr, int a, int w, int h, int fmt);
void *EhGe_FinishRenderBuffer(void *list);
unsigned int *EhGe_GetInfo(void);
void *EhfDraw_SetupViewPre(void *list);
void *EhfDraw_SetupViewPost(void *list);
void EhfDraw_GetLoopRange(void *ehf, int *w, int *h);
void *EhfDraw_DrawParam(void *list, void *ehf, void *frame);
void EhfDraw_SetLoopRange(void *ehf, int first, int last);
#ifdef __MWERKS__
void ehf_inst_init(float a, float b, float c, float d, void *ehf, int view);
#else
void ehf_inst_init(float a, float b, void *ehf, int view);
#define ehf_inst_init(a, b, c, d, ehf, view) ehf_inst_init(a, b, ehf, view) /* port: cx, cy: the definition takes only w, h (the original also loads f14/f15, which it never reads) */
#endif
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
unsigned char *YgSys_GetResourceHandle(void);
int YgSys_GetSaleZone(void);
int YgSys_GetLang(void);
int YgSys_GetCardOffset(unsigned short id);
int int_abs(int x);
float sceVfpuScalarSin(float x);
int sceFpuCeil(float f);
unsigned short *YgSys_wcscpy(unsigned short *dst, unsigned short *src);
unsigned short *YgSys_wcscat(unsigned short *dst, unsigned short *src);
int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
int YgSysCIP_IsCreated(void *h);
void *YgSysCIP_GetGimImage(void *h, int id, int variant);
int YgSysCIP_GetCardStatus(void *h, int id, int variant);
int memcmp2(const void *a, const void *b, int n);

short avrtsBack[10] = { /* 0x088EF468 */
    0, 0, 108, 0, 0, 154, 108, 0, 154, 0,
};

short avrtsFrame[40] = { /* 0x088EF47C */
    0, 0, 0, 0, 0, 108, 34, 108, 34, 0,
    78, 64, 108, 34, 0, 0, 49, 93, 112, 0,
    78, 49, 15, 34, 0, 0, 34, 0, 112, 0,
    0, 64, 0, 112, 0, 108, 106, 108, 154, 0,
};

short cardlist_v_pict[30] = { /* 0x088EF4CC */
    0, 0, 0, 0, 0, 78, 60, 78, 60, 0,
    80, 0, 0, 60, 0, 128, 18, 48, 78, 0,
    80, 20, 48, 60, 0, 110, 38, 78, 78, 0,
};

short cardlist_v_pict2[30] = { /* 0x088EF508 */
    80, 40, 0, 0, 0, 128, 52, 48, 12, 0,
    80, 52, 48, 0, 0, 128, 60, 96, 8, 0,
    0, 60, 48, 8, 0, 48, 64, 96, 12, 0,
};

short avrtsLevel[110] = { /* 0x088EF544 */
    56, 120, 88, 22, 0, 64, 128, 96, 30, 0,
    56, 120, 80, 22, 0, 64, 128, 88, 30, 0,
    56, 120, 72, 22, 0, 64, 128, 80, 30, 0,
    56, 120, 64, 22, 0, 64, 128, 72, 30, 0,
    56, 120, 56, 22, 0, 64, 128, 64, 30, 0,
    56, 120, 48, 22, 0, 64, 128, 56, 30, 0,
    56, 120, 40, 22, 0, 64, 128, 48, 30, 0,
    56, 120, 32, 22, 0, 64, 128, 40, 30, 0,
    56, 120, 24, 22, 0, 64, 128, 32, 30, 0,
    56, 120, 16, 22, 0, 64, 128, 24, 30, 0,
    56, 120, 8, 22, 0, 64, 128, 16, 30, 0,
};

short avrtsLevel12[130] = { /* 0x088EF620 */
    56, 120, 90, 22, 0, 64, 128, 98, 30, 0,
    56, 120, 83, 22, 0, 64, 128, 91, 30, 0,
    56, 120, 76, 22, 0, 64, 128, 84, 30, 0,
    56, 120, 69, 22, 0, 64, 128, 77, 30, 0,
    56, 120, 62, 22, 0, 64, 128, 70, 30, 0,
    56, 120, 55, 22, 0, 64, 128, 63, 30, 0,
    56, 120, 48, 22, 0, 64, 128, 56, 30, 0,
    56, 120, 41, 22, 0, 64, 128, 49, 30, 0,
    56, 120, 34, 22, 0, 64, 128, 42, 30, 0,
    56, 120, 27, 22, 0, 64, 128, 35, 30, 0,
    56, 120, 20, 22, 0, 64, 128, 28, 30, 0,
    56, 120, 13, 22, 0, 64, 128, 21, 30, 0,
    56, 120, 6, 22, 0, 64, 128, 14, 30, 0,
};

short aavrtsCardIcon[180] = { /* 0x088EF724 */
    30, 0, 0, 0, 0, 128, 8, 98, 8, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    30, 8, 0, 0, 0, 128, 16, 98, 8, 0,
    16, 8, 76, 0, 0, 24, 16, 84, 8, 0,
    30, 8, 0, 0, 0, 128, 16, 98, 8, 0,
    16, 0, 76, 0, 0, 24, 8, 84, 8, 0,
    30, 16, 0, 0, 0, 128, 24, 98, 8, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    30, 24, 0, 0, 0, 128, 32, 98, 8, 0,
    8, 0, 76, 0, 0, 16, 8, 84, 8, 0,
    30, 24, 0, 0, 0, 128, 32, 98, 8, 0,
    0, 0, 76, 0, 0, 8, 8, 84, 8, 0,
    30, 24, 0, 0, 0, 128, 32, 98, 8, 0,
    16, 0, 76, 0, 0, 24, 8, 84, 8, 0,
    30, 24, 0, 0, 0, 128, 32, 98, 8, 0,
    0, 8, 76, 0, 0, 8, 16, 84, 8, 0,
    30, 24, 0, 0, 0, 128, 32, 98, 8, 0,
    8, 8, 76, 0, 0, 16, 16, 84, 8, 0,
};

short avrtsAtkDef[20] = { /* 0x088EF88C */
    0, 90, 1, 0, 0, 20, 99, 21, 9, 0,
    22, 90, 46, 0, 0, 42, 99, 66, 9, 0,
};

short cardlist_v_digits[100] = { /* 0x088EF8B4 */
    0, 99, 0, 0, 0, 7, 108, 7, 9, 0,
    7, 99, 0, 0, 0, 14, 108, 7, 9, 0,
    14, 99, 0, 0, 0, 21, 108, 7, 9, 0,
    21, 99, 0, 0, 0, 28, 108, 7, 9, 0,
    28, 99, 0, 0, 0, 35, 108, 7, 9, 0,
    35, 99, 0, 0, 0, 42, 108, 7, 9, 0,
    42, 99, 0, 0, 0, 49, 108, 7, 9, 0,
    49, 99, 0, 0, 0, 56, 108, 7, 9, 0,
    56, 99, 0, 0, 0, 63, 108, 7, 9, 0,
    63, 99, 0, 0, 0, 70, 108, 7, 9, 0,
};

short cardlist_v_unknown[10] = { /* 0x088EF97C */
    70, 99, 18, 0, 0, 77, 108, 25, 9, 0,
};

unsigned short lgaUVCardIcon01[97][4] = { /* 0x088EF990 */
    0, 0, 17, 17, 17, 0, 17, 17,
    34, 0, 17, 17, 51, 0, 17, 17,
    68, 0, 17, 17, 85, 0, 17, 17,
    102, 0, 17, 17, 0, 17, 17, 17,
    17, 17, 17, 17, 34, 17, 17, 17,
    51, 17, 17, 17, 68, 17, 17, 17,
    85, 17, 17, 17, 102, 17, 17, 17,
    0, 34, 17, 17, 17, 34, 17, 17,
    34, 34, 17, 17, 51, 34, 17, 17,
    68, 34, 17, 17, 85, 34, 17, 17,
    102, 34, 17, 17, 0, 51, 17, 17,
    17, 51, 17, 17, 34, 51, 17, 17,
    51, 51, 17, 17, 68, 51, 17, 17,
    85, 51, 17, 17, 102, 51, 17, 17,
    0, 68, 17, 17, 17, 68, 17, 17,
    34, 68, 17, 17, 51, 68, 17, 17,
    68, 68, 17, 17, 85, 68, 17, 17,
    102, 68, 17, 17, 85, 85, 17, 17,
    102, 85, 17, 17, 0, 120, 8, 8,
    8, 120, 8, 8, 16, 120, 8, 8,
    24, 120, 8, 8, 32, 120, 8, 8,
    40, 120, 8, 8, 48, 120, 8, 8,
    56, 120, 8, 8, 64, 120, 8, 8,
    72, 120, 8, 8, 80, 120, 8, 8,
    88, 120, 8, 8, 96, 120, 8, 8,
    104, 120, 8, 8, 0, 108, 12, 12,
    12, 108, 12, 12, 24, 108, 12, 12,
    36, 108, 12, 12, 48, 108, 12, 12,
    60, 108, 12, 12, 72, 108, 12, 12,
    84, 108, 12, 12, 96, 108, 12, 12,
    0, 99, 7, 9, 7, 99, 7, 9,
    14, 99, 7, 9, 21, 99, 7, 9,
    28, 99, 7, 9, 35, 99, 7, 9,
    42, 99, 7, 9, 49, 99, 7, 9,
    56, 99, 7, 9, 63, 99, 7, 9,
    0, 90, 20, 9, 20, 90, 20, 9,
    40, 90, 20, 9, 60, 90, 20, 9,
    119, 0, 8, 5, 119, 5, 8, 10,
    119, 15, 8, 5, 119, 20, 4, 5,
    119, 25, 4, 10, 119, 35, 4, 5,
    123, 20, 4, 5, 123, 25, 4, 10,
    123, 35, 4, 5, 119, 40, 4, 5,
    119, 45, 4, 10, 119, 55, 4, 5,
    123, 40, 4, 5, 123, 45, 4, 10,
    123, 55, 4, 5, 119, 60, 8, 7,
    119, 68, 8, 7, 119, 76, 8, 7,
    119, 84, 8, 7, 119, 92, 8, 7,
    119, 100, 8, 7, 119, 107, 8, 7,
    119, 116, 8, 7,
};

unsigned short lgaUVCardIcon03[84][4] = { /* 0x088EFC98 */
    0, 0, 7, 9, 7, 0, 7, 9,
    14, 0, 7, 9, 21, 0, 7, 9,
    28, 0, 7, 9, 35, 0, 7, 9,
    42, 0, 7, 9, 49, 0, 7, 9,
    56, 0, 7, 9, 63, 0, 7, 9,
    70, 0, 7, 9, 77, 0, 7, 9,
    84, 0, 7, 9, 0, 9, 7, 9,
    7, 9, 7, 9, 14, 9, 7, 9,
    21, 9, 7, 9, 28, 9, 7, 9,
    35, 9, 7, 9, 42, 9, 7, 9,
    49, 9, 7, 9, 56, 9, 7, 9,
    63, 9, 7, 9, 70, 9, 7, 9,
    77, 9, 7, 9, 84, 9, 7, 9,
    91, 9, 7, 9, 0, 18, 9, 8,
    9, 18, 9, 8, 18, 18, 9, 8,
    27, 18, 9, 8, 36, 18, 9, 8,
    45, 18, 9, 8, 54, 18, 27, 8,
    0, 26, 9, 12, 9, 26, 9, 12,
    18, 26, 9, 12, 27, 26, 9, 12,
    36, 26, 9, 12, 45, 26, 9, 12,
    54, 26, 9, 12, 63, 26, 9, 12,
    72, 26, 9, 12, 81, 26, 9, 12,
    90, 26, 18, 12, 0, 38, 7, 8,
    7, 38, 7, 8, 14, 38, 7, 8,
    21, 38, 7, 8, 28, 38, 7, 8,
    35, 38, 7, 8, 42, 38, 7, 8,
    49, 38, 7, 8, 56, 38, 7, 8,
    63, 38, 7, 8, 70, 38, 28, 8,
    0, 46, 19, 10, 19, 46, 19, 10,
    38, 46, 19, 10, 57, 46, 19, 10,
    76, 46, 19, 10, 95, 46, 19, 10,
    0, 57, 19, 10, 19, 57, 19, 10,
    38, 57, 19, 10, 57, 57, 19, 10,
    76, 57, 19, 10, 95, 57, 19, 10,
    0, 67, 16, 16, 16, 67, 16, 16,
    32, 67, 16, 16, 48, 67, 16, 16,
    64, 67, 16, 16, 80, 67, 16, 16,
    96, 67, 16, 16, 112, 67, 16, 16,
    0, 83, 9, 9, 9, 83, 9, 9,
    18, 83, 9, 9, 27, 83, 9, 9,
    36, 83, 9, 9, 45, 83, 11, 11,
    56, 83, 11, 11, 67, 83, 11, 11,
};

unsigned short lgaUVCounter[6][4] = { /* 0x088EFF38 */
    4, 52, 12, 13, 16, 52, 12, 13,
    28, 52, 12, 13, 40, 52, 12, 13,
    52, 52, 12, 13, 64, 52, 12, 13,
};

typedef struct Vtx16 {                 /* GU_TEXTURE_16BIT | GU_VERTEX_16BIT */
    short u, v;
    short x, y, z;
} Vtx16;

#define VTYPE 0x800102                 /* 16-bit uv and xyz, transform 2D */

int lYgSys_CardDetail_CheckInited(void);
void *YgSys_CardDetail_Draw_WithPosition(void *list, int x, int y, CardView *v);
void *YgSys_CardDetail_Draw2_WithPosition(void *list, int x, int y, CardView *a, CardView *b);
void YgSys_CardDetail_Raw_AnimateCardPicture(CardView *v);
void *YgSys_CardDetail_Raw_DrawAnimatedCardPicture(void *list, int x, int y, void *tex, int vram, unsigned int fade, unsigned short *name, unsigned short *type_line, unsigned short *desc, CardStats *s);
void *YgSys_CardDetail_Raw_DrawAnimatedCardPicture_NoFrame(void *list, int x, int y, void *tex, int vram, unsigned int fade);
void *YgSys_CardDetail_Raw_DrawCardFrame(void *list, int x, int y, int attr, int kind);
void *YgSys_CardDetail_Raw_DrawCardPicture(void *list, int x, int y, void *tex);
void *YgSys_CardDetail_Raw_DrawCardTitle(void *list, int x, int y, void *tex);
void *YgSys_CardDetail_Raw_DrawCardTitleIcon(void *list, int x, int y, int attr);
void *YgSys_CardDetail_Raw_DrawCardIcon1(void *list, int x, int y, int attr, int sub);
void *YgSys_CardDetail_Raw_DrawCardIcon2(void *list, int x, int y, int attr, int sub);
void *YgSys_CardDetail_Raw_DrawCardKindIcon(void *list, int x, int y, int attr);
void *YgSys_CardDetail_Raw_DrawStarChips(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawAttackDefence1(void *list, int x, int y, int atk, int def);
void *YgSys_CardDetail_Raw_DrawAtkDefBack(void *list, int x, int y, int attr, void *ehf);
void *YgSys_CardDetail_Raw_DrawCardText(void *list, int x, int y, int w, int h, int scroll, unsigned short *name, unsigned short *type_line, unsigned short *desc, int *max);
void *YgSys_CardDetail_Raw_DrawScrollBar(void *list, int x, int y, int h, int pos, int size);
void *YgSys_CardDetail_Raw_DrawScrollArray(void *list, int x, int y, int up, unsigned int period, unsigned int t0, unsigned int t1, unsigned int now);
void *YgSys_CardDetail_Raw_DrawScrollBar_H(void *list, int x, int y, int w, int pos, int size);
void *YgSys_CardDetail_Raw_DrawScrollArray_H(void *list, int x, int y, int up, int unused, int on);
void *YgSys_CardDetail_Raw_DrawAttack2(void *list, int x, int y, unsigned int color, int value);
void *YgSys_CardDetail_Raw_DrawDefence2(void *list, int x, int y, unsigned int color, int value);
void *YgSys_CardDetail_Raw_DrawMonsterAttribute(void *list, int x, int y, int kind);
void *YgSys_CardDetail_Raw_DrawMonsterType(void *list, int x, int y, int type);
void *YgSys_CardDetail_Raw_DrawMonsterLevel(void *list, int x, int y, int n, unsigned int color);
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText(int id, int mask, CardStats *s, CardStats *cmp);
void *YgSys_CardDetail_Raw_DrawTurnCounter(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawMagicCounter(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawNormalCounter(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawACounter(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawMaidenCounter(void *list, int x, int y, int n);
void *YgSys_CardDetail_Raw_DrawMGuardCounter(void *list, int x, int y, int n);
/* JP has no scrolling card name */
#if VERSION == VERSION_JP
#define CD_SCROLL_P
#define CD_SCROLL(v)
#else
#define CD_SCROLL_P , int scroll
#define CD_SCROLL(v) , v
#endif
void *lYgSys_CardDetail_DrawCurrentStatus(void *list, int x, int y, unsigned int mask, CardStats *s, CardStats *cmp CD_SCROLL_P);
void *lYgSys_CardDetail_DrawCurrentStatusIconsH(void *list, int x, int y, int w, unsigned int mask, CardStats *s, CardStats *cmp);
void *lYgSys_CardDetail_DrawCurrentStatusIconsV(void *list, int x, int y, unsigned int mask, CardStats *s, CardStats *cmp);
Vtx16 *lYgsys_CardDetail_GetMovedVrts(void **list, short *tab, int n, int x, int y);
void *lYgSys_CardDetail_DrawSprite(void *list, int x, int y, unsigned short *r);
void *lYgSys_CardDetail_DrawSprite_90(void *list, int x, int y, unsigned short *r);
void lYgSys_CardDetail_DrawAtkDefNumbers2(int x, int y, int value);
void lYgSys_CardDetail_DrawFontRaw(int x, int y, unsigned short *text);
void *YgSys_CardDetail_Raw_DrawSmallText(void *list, int x, int y, int w, int h, unsigned short *line, unsigned short *text);
void *YgSys_CardDetail_Raw_DrawCardFace(void *list, int x, int y, void *tex, unsigned short *name, unsigned short *line, unsigned short *desc, CardStats *s);
void *YgSys_CardDetail_Raw_DrawCardBack(void *list, int x, int y);
void *lYgSys_CardDetail_GetCardImage(int id, int variant);
void lYgSys_CardDetail_CopySimpleToNormal(CardView *v, CardPanel *p);
void lYgSys_CardDetail_CopyNormalToSimple(CardPanel *p, CardView *v);
void *lYgSys_CardDetail_DrawScrollBarSet(void *list, int x, int y, int h, int w, CardView *v, int *timers);
void *lYgSys_CardDetail_DrawCounterIcon(void *list, int x, int y, int i);
void *lYgSys_CardDetail_DrawCounterNumber(void *list, int x, int y, int n);

void YgSys_CardDetail_Init(CardListCfg *cfg)
{
    CardList *c = &cardlist;
    unsigned char *pack;

    memset(c, 0, 0x44);
    c->cfg = *cfg;
    if (cardlist.cfg.cil_gim == 0) {
        pack = YgSys_GetResourceHandle();
        c->cfg.cil_gim = EhFolder_SearchFile(pack, YgSys_GetSaleZone() == 0 ? "cil_0000j.gim" : "cil_0000e.gim", 0);
    }
    if (c->cfg.frame_view != 0) {
        ehf_inst_init(480.0f, 272.0f, 240.0f, 136.0f, c->cfg.frame_ehf, c->cfg.frame_view);
    }
}

void YgSys_CardDetail_Term(void)
{
    memset(&cardlist, 0, 0x44);
}

void *YgSys_CardDetail_Draw(void *list, CardView *v)
{
    return YgSys_CardDetail_Draw_WithPosition(list, 0, 0, v);
}

/* The 1st call of YgSys_CardDetail_Raw_GetCardTypeText computes &v->shown_cmp (a3) before the other arguments: only the form with
   integer arithmetic `(CardStats *)((int)v + 0xD8)` reproduces that order (round 33). */
void *YgSys_CardDetail_Draw_WithPosition(void *list, int x, int y, CardView *v)
{
    CardStats *sh;
    unsigned short *desc;
    int id;
    unsigned short *name;
    int variant;
    unsigned short *line;
    void *tex;
    CardList *c = &cardlist;

    if (!lYgSys_CardDetail_CheckInited()) {
        return list;
    }
    if (list == 0) {
        return list;
    }
    if (v == 0) {
        return list;
    }
    {
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        YgSys_CardDetail_Raw_AnimateCardPicture(v);
        id = v->shown_id;
        variant = v->shown_variant;
        name = CARD_GetCardName(id);
        desc = CARD_GetCardDesc(id);
        sh = &v->shown;
#ifdef __MWERKS__
        line = YgSys_CardDetail_Raw_GetCardTypeText(id, v->shown_mask, sh, (CardStats *)((int)v + 0xD8));
#else
        line = YgSys_CardDetail_Raw_GetCardTypeText(id, v->shown_mask, sh, &v->shown_cmp);
#endif
        if (id == -1) {
            tex = 0;
        } else {
            tex = lYgSys_CardDetail_GetCardImage(id, variant);
        }
        list = YgSys_CardDetail_Raw_DrawAnimatedCardPicture(list, x + 5, y + 4, tex, v->vram, v->fade, name, line, desc, sh);
        {
            unsigned short *name2;
            unsigned short *line2;
            int id2;
            CardStats *s2;
            CardStats *cs2;
            int mask2;

            id2 = v->id;
            name2 = CARD_GetCardName(id2);
            desc = CARD_GetCardDesc(id2);
            s2 = &v->cur;
            cs2 = &v->cmp;
            mask2 = v->show_mask;
            line2 = YgSys_CardDetail_Raw_GetCardTypeText(id2, mask2, s2, cs2);
            if (id2 == -1 || tex == 0) {
                unsigned short empty[1] = { 0 };

                list = YgSys_CardDetail_Raw_DrawAtkDefBack(list, x, y + 0x9D, -1, 0);
                list = YgSys_CardDetail_Raw_DrawCardText(list, x + 1, y + 0xAE, 0x87, 0x61, 0, empty, empty, empty, &v->desc_max);
                list = YgSys_CardDetail_Raw_DrawScrollBar(list, x + 0x8A, y + 0xB8, 0x4D, 0, 0x4B);
            } else {
                list = YgSys_CardDetail_Raw_DrawAtkDefBack(list, x, y + 0x9D, s2->attr, 0);
                list = lYgSys_CardDetail_DrawCurrentStatus(list, x, y + 0x9D, mask2, s2, cs2 CD_SCROLL(v->fade));
                list = lYgSys_CardDetail_DrawCurrentStatusIconsV(list, x + 0x73, y + 0x9B, mask2, s2, cs2);
                list = YgSys_CardDetail_Raw_DrawCardText(list, x + 1, y + 0xAE, 0x87, 0x61, v->desc_scroll, name2, line2, desc, &v->desc_max);
                list = lYgSys_CardDetail_DrawScrollBarSet(list, x + 0x8A, y + 0xB0, 0x5D, 0x61, v, c->arrows);
            }
        }
    }
    return list;
}

void *YgSys_CardDetail_Draw2(void *list, CardView *a, CardView *b)
{
    return YgSys_CardDetail_Draw2_WithPosition(list, 0, 0, a, b);
}

/* Two cards side by side (deck editor comparison). */

/* Second loop: its own pos (block local) and id2 declared first, so that the creation order gives the
   original's $s (i/pos and id/s were swapped with the shared variables). */
void *YgSys_CardDetail_Draw2_WithPosition(void *list, int x, int y, CardView *a, CardView *b)
{
    int id2;
    int tp[2][6] = { { 1, 3, 0, 107, 0, 125 }, { 1, 167, 0, 150, 0, 137 } };  /* picture x, y; frame x, y; icons x, y */
    CardList *c = &cardlist;
    CardView *tv[2] = { 0 };
    CardStats *s;
    int variant;
    int id;
    int *pos;
    void *tex;
    CardStats *cs;
    int mask;
    CardView *v;
    int i;
    unsigned short *desc;
    CardView **pv;
    void *ehf;
    unsigned short *line;
    unsigned short *name;

    tv[0] = a;
    tv[1] = b;
    if (!lYgSys_CardDetail_CheckInited()) {
        return list;
    }
    {
        for (i = 0, pv = tv, pos = tp[0]; i < 2; i++, pv++, pos += 6) {
            v = *pv;
            if (v != 0) {
                YgSys_CardDetail_Raw_AnimateCardPicture(v);
                id = v->shown_id;
                variant = v->shown_variant;
                CARD_GetCardName(id);
                CARD_GetCardDesc(id);
                YgSys_CardDetail_Raw_GetCardTypeText(id, 0, &v->shown, &v->shown);
                if (id == -1) {
                    tex = 0;
                } else {
                    tex = lYgSys_CardDetail_GetCardImage(id, variant);
                }
                list = YgSys_CardDetail_Raw_DrawAnimatedCardPicture_NoFrame(list, x + pos[0] + 0x1C, y + pos[1] + 0xD, tex, v->vram, v->fade);
                list = EhPckt_GuTexSync(list);
            }
        }
        list = EhPckt_GuDisable(list, 9);
        list = EhPckt_GuTexFunc(list, 4, 0);
        list = EhPckt_GuAmbientColor(list, 0x80000000);
        list = EhPckt_GuSpriteMode(list, 0, 0, 0x8E, tp[1][5] + 0xF - tp[0][5]);
        list = EhPckt_GuDrawSprite(list, x + 1, y + tp[0][5], 0, 0, 0, 0, 0);
        {
            int *pos2;

            for (i = 0, pv = tv, pos2 = tp[0]; i < 2; i++, pv++, pos2 += 6) {
                v = *pv;
                if (v != 0) {
                    ehf = i == 0 ? 0 : (void *)c->cfg.frame_view;
                    id2 = v->id;
                    if (i == 0) {
                        list = EhPckt_GuDisable(list, 9);
                        list = EhPckt_GuTexFunc(list, 4, 0);
                        list = EhPckt_GuAmbientColor(list, 0x80000000);
                        list = EhPckt_GuSpriteMode(list, 0, 0, 0x87, 3);
                        list = EhPckt_GuDrawSprite(list, x + pos2[0], y + pos2[1] + 0x68, 0, 0, 0, 0, 0);
                    }
                    if (id2 < 1) {
                        unsigned short empty[1] = { 0 };

                        list = YgSys_CardDetail_Raw_DrawAtkDefBack(list, x + pos2[2], y + pos2[3], -1, ehf);
                        list = YgSys_CardDetail_Raw_DrawCardText(list, x + pos2[0], y + pos2[1], 0x87, 0x68, 0, empty, empty, empty, &v->desc_max);
                        list = YgSys_CardDetail_Raw_DrawScrollBar(list, x + pos2[0] + 0x89, y + pos2[1] + 10, 0x54, 0, 0x52);
                    } else {
                        mask = v->show_mask;
                        s = &v->cur;
                        cs = &v->cmp;
                        name = CARD_GetCardName(id2);
                        desc = CARD_GetCardDesc(id2);
                        line = YgSys_CardDetail_Raw_GetCardTypeText(id2, mask, s, cs);
                        list = YgSys_CardDetail_Raw_DrawAtkDefBack(list, x + pos2[2], y + pos2[3], s->attr, ehf);
                        list = lYgSys_CardDetail_DrawCurrentStatus(list, x + pos2[2], y + pos2[3], mask, s, cs CD_SCROLL(v->fade));
                        list = lYgSys_CardDetail_DrawCurrentStatusIconsH(list, x + pos2[4], y + pos2[5], 0x91, mask, s, cs);
                        list = YgSys_CardDetail_Raw_DrawCardText(list, x + pos2[0], y + pos2[1], 0x87, 0x68, v->desc_scroll, name, line, desc, &v->desc_max);
                        list = lYgSys_CardDetail_DrawScrollBarSet(list, x + pos2[0] + 0x89, y + pos2[1] + 2, 100, 0x68, v, c->arrows);
                    }
                }
            }
        }
    }
    return list;
}

/* Exported: card panel record -> drawn panel. */
void *YgSys_CardDetail_DrawSimple(void *list, CardPanel *p)
{
    CardView v;

    lYgSys_CardDetail_CopySimpleToNormal(&v, p);
    list = YgSys_CardDetail_Draw(list, &v);
    lYgSys_CardDetail_CopyNormalToSimple(p, &v);
    return list;
}

/* Exported: just the card picture of `id` (any variant). */
#ifdef __MWERKS__
void YgSys_CardDetail_DrawSimpleFace(void *list, int x, int y, unsigned int id)
#else /* port: void for mwcc, the callers use the list of the tail call left in $v0 */
void *YgSys_CardDetail_DrawSimpleFace(void *list, int x, int y, unsigned int id)
#endif
{
    CardStats s;
    void *tex;
    unsigned short *name;
    unsigned short *desc;
    unsigned short *line;

    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    if (id != 0xFFFFFFFF) {
        tex = lYgSys_CardDetail_GetCardImage(id, YgSys_GetCardOffset(id));
        if (tex != 0) {
            name = CARD_GetCardName(id);
            desc = CARD_GetCardDesc(id);
            s.attr = CARD_GetKind(id);
            s.attr_icon = CARD_GetFrame(id);
            s.atk = CARD_GetAtk2(id) == 0xFFFF ? -1 : CARD_GetAtk2(id);
            s.def = CARD_GetDef2(id) == 0xFFFF ? -1 : CARD_GetDef2(id);
            s.type = CARD_GetType(id);
            s.kind = CARD_GetAttr(id);
            s.level = CARD_GetLevel(id);
            s.prop5 = CARD_GetIcon(id);
            line = YgSys_CardDetail_Raw_GetCardTypeText(id, 0, &s, 0);
#ifdef __MWERKS__
            YgSys_CardDetail_Raw_DrawCardFace(list, x, y, tex, name, line, desc, &s);
            return;
#else
            return YgSys_CardDetail_Raw_DrawCardFace(list, x, y, tex, name, line, desc, &s);
#endif
        }
    }
#ifndef __MWERKS__
    return
#endif
    YgSys_CardDetail_Raw_DrawCardBack(list, x, y);
}

/* Exported: like YgSys_CardDetail_DrawSimple but only the picture. */
void *YgSys_CardDetail_DrawAnimatedFace(void *list, int x, int y, CardPanel *p)
{
    CardView v;
    CardView *pv = &v;
    CardStats *sh;
    void *tex;
    unsigned short *name;
    unsigned short *desc;
    unsigned short *line;
    int variant;
    int id;

    if (!lYgSys_CardDetail_CheckInited()) {
        return list;
    }
    if (list == 0) {
        return list;
    }
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    lYgSys_CardDetail_CopySimpleToNormal(pv, p);
    YgSys_CardDetail_Raw_AnimateCardPicture(pv);
    id = pv->shown_id;
    variant = pv->shown_variant;
    name = CARD_GetCardName(id);
    desc = CARD_GetCardDesc(id);
    sh = &pv->shown;
    line = YgSys_CardDetail_Raw_GetCardTypeText(id, pv->shown_mask, sh, &pv->shown_cmp);
    if (id == -1) {
        tex = 0;
    } else {
        tex = lYgSys_CardDetail_GetCardImage(id, variant);
    }
    list = YgSys_CardDetail_Raw_DrawAnimatedCardPicture(list, x, y, tex, pv->vram, pv->fade, name, line, desc, sh);
    lYgSys_CardDetail_CopyNormalToSimple(p, pv);
    return list;
}

/* Grey placeholder when the picture is not available. */
void *YgSys_CardDetail_Raw_DrawCardBack(void *list, int x, int y)
{
    CardList *c = &cardlist;
    Vtx16 *vt;

    list = EhGimPckt_SetTextureSimple(list, c->cfg.cil_gim);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, avrtsBack, 2, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, 2, 0, vt);
    return list;
}

/* The full card: picture, attribute frame, name, level stars, type icons, ATK/DEF, text. */
void *YgSys_CardDetail_Raw_DrawCardFace(void *list, int x, int y, void *tex, unsigned short *name, unsigned short *line, unsigned short *desc, CardStats *s)
{
    list = YgSys_CardDetail_Raw_DrawCardFrame(list, x, y, s->attr, s->attr_icon);
    if (tex != 0) {
        list = YgSys_CardDetail_Raw_DrawCardPicture(list, x + 0xF, y + 0x22, tex);
        list = YgSys_CardDetail_Raw_DrawCardTitle(list, x + 8, y + 9, tex);
    }
    list = YgSys_CardDetail_Raw_DrawCardTitleIcon(list, x + 0x58, y + 9, s->kind);
    if (s->attr - 0xDU < 2) {
        list = YgSys_CardDetail_Raw_DrawCardIcon1(list, x + 10, y + 0x16, s->attr, s->prop5);
    } else {
        list = YgSys_CardDetail_Raw_DrawStarChips(list, x, y, s->level);
    }
    if (s->attr == 0xD || s->attr == 0xE) {
    } else {
        list = YgSys_CardDetail_Raw_DrawAttackDefence1(list, x + 10, y + 0x87, s->atk, s->def);
    }
    if (s->attr - 0xDU < 2) {
        return YgSys_CardDetail_Raw_DrawSmallText(list, x + 0xB, y + 0x79, 0x56, 0x18, 0, desc);
    }
    return YgSys_CardDetail_Raw_DrawSmallText(list, x + 0xB, y + 0x79, 0x56, 0xE, line, desc);
}

/* Card background by attribute (and monster kind), with the separator line under the name. */
void *YgSys_CardDetail_Raw_DrawCardFrame(void *list, int x, int y, int attr, int kind)
{
    void *gim = cardlist.cfg.attr_gim;
    Vtx16 *vt;
    static short sep[6] = { 11, 133, 0, 96, 133, 0 };
    short *line;
    int frame;

    if (attr == 9) {
        frame = 6;
    } else {
        switch (kind) {
        default:
        case 0:
        case 4:
        case 5:
        case 6:
            frame = 0;
            break;
        case 1:
            frame = 1;
            break;
        case 2:
            frame = 2;
            break;
        case 3:
            frame = 3;
            break;
        case 7:
            frame = 4;
            break;
        case 8:
            frame = 5;
            break;
        }
    }
    if (gim == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureFrameLevel(list, gim, 0, 0, 0, frame);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, avrtsFrame, 8, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, 8, 0, vt);
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
        line = EhPckt_GuGetMemory(&list, 6);
        memcpy(line, sep, 0xC);
        line[0] += x;
        line[1] += y;
        line[3] += x;
        line[4] += y;
        list = EhPckt_GuDisable(list, 9);
        list = EhPckt_GuColor(list, 0xFF808080);
        list = EhPckt_GuDrawArray(list, 1, 0x800100, 2, 0, line);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuColor(list, 0xFFFFFFFF);
        break;
    }
    return list;
}

/* Picks the picture to show; cross-fades over 10 frames when the card changes. */
void YgSys_CardDetail_Raw_AnimateCardPicture(CardView *v)
{
    CardList *c = &cardlist;
    unsigned int f;
    void *tex;

    if (v->shown_id == 0) {
        if (lYgSys_CardDetail_GetCardImage(v->id, v->variant) == 0) {
            v->shown_id = -1;
            v->shown_variant = 0;
            v->fade = 10;
        } else {
            v->fade = 10;
            v->shown_mask = v->show_mask;
            v->shown_cmp = v->cmp;
            v->shown = v->cur;
            v->shown_id = v->id;
            v->shown_variant = v->variant;
        }
    }
    if (v->id != v->shown_id || v->variant != v->shown_variant) {
        if (YgSysCIP_GetCardStatus(c->cfg.cip, v->id, v->variant) < 0) {
            v->id = -1;
            v->variant = 0;
        }
    }
    if (v->id == v->shown_id && v->variant == v->shown_variant && memcmp2(&v->cur, &v->shown, 0x3C) == 0) {
        v->fade++;
        return;
    }
    f = v->fade;
    if (f > 10) {
        v->fade = 0;
        if (v->id > 0) {
            lYgSys_CardDetail_GetCardImage(v->id, v->variant);
        }
    } else if (f == 5) {
        if (v->id > 0) {
            tex = lYgSys_CardDetail_GetCardImage(v->id, v->variant);
        } else {
            tex = 0;
        }
        if (tex == 0 && v->id != -1) {
            return;
        }
        v->fade++;
        v->shown_id = v->id;
        v->shown_variant = v->variant;
        v->shown_mask = v->show_mask;
        v->shown = v->cur;
        v->shown_cmp = v->cmp;
    } else {
        v->fade = f + 1;
    }
}

/* Renders the card into VRAM at `vram`, then draws it with the fade (width shrinks to 0 at 5). */
void *YgSys_CardDetail_Raw_DrawAnimatedCardPicture(void *list, int x, int y, void *tex, int vram, unsigned int fade, unsigned short *name, unsigned short *line, unsigned short *desc, CardStats *s)
{
    int w;
    int k;

    list = EhGe_StartRenderBuffer(list, vram, -1, 0x80, 0xC4, 3);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    if (tex == 0) {
        list = YgSys_CardDetail_Raw_DrawCardBack(list, 0, 0);
    } else {
        list = YgSys_CardDetail_Raw_DrawCardFace(list, 0, 0, tex, name, line, desc, s);
    }
    list = EhGe_FinishRenderBuffer(list);
    if (fade != 0 && fade <= 9) {
        k = int_abs(fade - 5);
        w = k * 0x6C / 5;
        list = EhPckt_GuAmbientColor(list, (k * 0xFF / 5) << 24 | 0xFFFFFF);
    } else {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        w = 0x6C;
    }
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexFunc(list, 0, 0);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, (char *)sceGeEdramGetAddr() + vram);
    list = EhPckt_GuSpriteMode(list, 0x6C, 0x9A, w, 0x9A);
    return EhPckt_GuDrawSprite(list, x + (0x6C - w) / 2, y, 0, 0, 0, 0, 0);
}

void *YgSys_CardDetail_Raw_DrawAnimatedCardPicture_NoFrame(void *list, int x, int y, void *tex, int vram, unsigned int fade)
{
    int w;
    int k;

    if (tex == 0) {
        return list;
    }
    list = EhGe_StartRenderBuffer(list, vram, -1, 0x80, 0xC4, 3);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = YgSys_CardDetail_Raw_DrawCardPicture(list, 0, 0, tex);
    list = EhGe_FinishRenderBuffer(list);
    if (fade != 0 && fade <= 9) {
        k = int_abs(fade - 5);
        w = k * 0x4E / 5;
        list = EhPckt_GuAmbientColor(list, (k * 0xFF / 5) << 24 | 0xFFFFFF);
    } else {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        w = 0x4E;
    }
    list = EhPckt_GuTexFlush(list);
    list = EhPckt_GuTexFunc(list, 0, 0);
    list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
    list = EhPckt_GuTexImage(list, 0, 0x80, 0x100, 0x80, (char *)sceGeEdramGetAddr() + vram);
    list = EhPckt_GuSpriteMode(list, 0x4E, 0x4E, w, 0x4E);
    return EhPckt_GuDrawSprite(list, x + (0x4E - w) / 2, y, 0, 0, 0, 0, 0);
}

void *YgSys_CardDetail_Raw_DrawCardPicture(void *list, int x, int y, void *tex)
{
    Vtx16 *vt;

    list = EhGimPckt_SetTextureSimple(list, tex);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_pict, 6, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, 6, 0, vt);
    return list;
}

void *YgSys_CardDetail_Raw_DrawCardTitle(void *list, int x, int y, void *tex)
{
    Vtx16 *vt;

    list = EhGimPckt_SetTextureSimple(list, tex);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_pict2, 6, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, 6, 0, vt);
    return list;
}

void *YgSys_CardDetail_Raw_DrawCardTitleIcon(void *list, int x, int y, int attr)
{
    CardList *c = &cardlist;
    int k;

    switch (attr) {
    case 0:
        return list;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        k = attr + 0x32;
        break;
    default:
        k = 0x3B;
        break;
    case 8:
        k = 0x39;
        break;
    case 9:
        k = 0x3A;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[k]);
}

/* Spell/trap frame with its sub-type. */
void *YgSys_CardDetail_Raw_DrawCardIcon1(void *list, int x, int y, int attr, int sub)
{
    CardList *c = &cardlist;
    Vtx16 *vt;
    int k;
    int n = 4;

    switch (sub) {
    case 0:
        n = 2;
        if (attr == 0xD) {
            k = 3;
        } else if (attr == 0xE) {
            k = 0;
        } else {
            return list;
        }
        break;
    case 1:
        k = 1;
        break;
    case 2:
        k = 4;
        break;
    case 3:
        k = 5;
        break;
    case 4:
        if (attr == 0xD) {
            k = 6;
        } else if (attr == 0xE) {
            k = 2;
        } else {
            return list;
        }
        break;
    case 5:
        k = 7;
        break;
    case 6:
        k = 8;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.kind_gim);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, aavrtsCardIcon + k * 20, n, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, n, 0, vt);
    return list;
}

void *YgSys_CardDetail_Raw_DrawCardIcon2(void *list, int x, int y, int attr, int sub)
{
    CardList *c = &cardlist;
    int k;

    switch (sub) {
    case 0:
        return list;
    case 1:
        k = 0x15;
        break;
    case 2:
        k = 0x16;
        break;
    case 3:
        k = 0x17;
        break;
    case 4:
        k = 0x18;
        break;
    case 5:
        k = 0x19;
        break;
    case 6:
        k = 0x1A;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[k]);
}

void *YgSys_CardDetail_Raw_DrawCardKindIcon(void *list, int x, int y, int attr)
{
    CardList *c = &cardlist;
    int k;

    switch (attr) {
    default:
        return list;
    case 0xD:
        k = 0x22;
        break;
    case 0xE:
        k = 0x23;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[k]);
}

void *YgSys_CardDetail_Raw_DrawStarChips(void *list, int x, int y, int n)
{
    CardList *c = &cardlist;
    Vtx16 *vt;
    int cnt;

    if (n <= 0) {
        return list;
    }
    n = ALLEGREX_MIN(ALLEGREX_MAX(n, 1), 12);
    cnt = n << 1;
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    if (n < 11) {
        vt = lYgsys_CardDetail_GetMovedVrts(&list, avrtsLevel, cnt, x, y + 1);
    } else {
        vt = lYgsys_CardDetail_GetMovedVrts(&list, avrtsLevel12, cnt, x, y + 1);
    }
    list = EhPckt_GuDrawArray(list, 6, VTYPE, cnt, 0, vt);
    return list;
}

void *YgSys_CardDetail_Raw_DrawAttackDefence1(void *list, int x, int y, int atk, int def)
{
    CardList *c = &cardlist;
    Vtx16 *vt;
    int dx;

    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    vt = lYgsys_CardDetail_GetMovedVrts(&list, avrtsAtkDef, 4, x, y);
    list = EhPckt_GuDrawArray(list, 6, VTYPE, 4, 0, vt);
    if (atk < 0) {
        vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_unknown, 8, x + 0x13, y);
        list = EhPckt_GuDrawArray(list, 6, VTYPE, 2, 0, vt);
    } else {
        atk = ALLEGREX_MIN(ALLEGREX_MAX(atk, 0), 9999);
        dx = x + 0x25;
        do {
            vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_digits + (atk % 10) * 10, 2, dx, y);
            list = EhPckt_GuDrawArray(list, 6, VTYPE, 2, 0, vt);
            atk /= 10;
            dx -= 6;
        } while (atk != 0);
    }
    if (def < 0) {
        vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_unknown, 8, x + 0x3E, y);
        list = EhPckt_GuDrawArray(list, 6, VTYPE, 2, 0, vt);
    } else {
        dx = x + 0x50;
        def = ALLEGREX_MIN(ALLEGREX_MAX(def, 0), 9999);
        do {
            vt = lYgsys_CardDetail_GetMovedVrts(&list, cardlist_v_digits + (def % 10) * 10, 2, dx, y);
            list = EhPckt_GuDrawArray(list, 6, VTYPE, 2, 0, vt);
            def /= 10;
            dx -= 6;
        } while (def != 0);
    }
    return list;
}

typedef struct EhfFrame {              /* 0x68 */
    unsigned int time;
    int unk04[2];
    int scale;                         /* +0x0C 16.16 */
    int unk10;
    float x;                           /* +0x14 */
    float y;                           /* +0x18 */
    int unk1c[19];                     /* 0x68 in all, only 0x60 cleared */
} EhfFrame;

/* Animated frame around the card (EHF), its loop range chosen by attribute. */
void *YgSys_CardDetail_Raw_DrawAtkDefBack(void *list, int x, int y, int attr, void *ehf)
{
    CardList *c = &cardlist;
    int w;
    int h;
    EhfFrame f;
    int lo;
    int hi;

    if (cardlist.cfg.frame_ehf == 0) {
        return list;
    }
    if (ehf == 0) {
        ehf = c->cfg.frame_ehf;
    }
    EhfDraw_GetLoopRange(ehf, &w, &h);
    switch (attr) {
    case -1:
    case 10:
    case 11:
    case 12:
    default:
        lo = 0x1A4;
        hi = 0x1A5;
        break;
    case 0:
        lo = 0;
        hi = 0x3B;
        break;
    case 1:
    case 6:
    case 7:
    case 8:
        lo = 0x3C;
        hi = 0x77;
        break;
    case 2:
    case 3:
        lo = 0xB4;
        hi = 0xEF;
        break;
    case 4:
    case 5:
        lo = 0x78;
        hi = 0xB3;
        break;
    case 9:
        lo = 0x168;
        hi = 0x1A3;
        break;
    case 0xD:
        lo = 0xF0;
        hi = 0x12B;
        break;
    case 0xE:
        lo = 0x12C;
        hi = 0x167;
        break;
    }
    if (lo != w || hi != h) {
        EhfDraw_SetLoopRange(ehf, lo, hi);
    }
    memset(&f, 0, 0x60);
    f.time = EhGe_GetInfo()[0];
    f.x = x;
    f.y = y - 0x9D;
    f.scale = 0x10000;
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, ehf, &f);
    list = EhfDraw_SetupViewPost(list);
    return EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
}

/* Text box: name (magenta), type line (green), description (white), clipped and scrolled by
   `scroll` (26.6); *max receives how far it can scroll. */
void *YgSys_CardDetail_Raw_DrawCardText(void *list, int x, int y, int w, int h, int scroll, unsigned short *name, unsigned short *type_line, unsigned short *desc, int *max)
{
    int tx = (x + 2) * 0x40;
    int ty = (y + 3) * 0x40 - scroll;
    int tw = (w - 3) * 0x40;
    unsigned short flags;
    unsigned int used;

    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, 0x80000000);
    list = EhPckt_GuSpriteMode(list, 0, 0, w, h);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0, 0, 0, 0);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuScissor(list, x + 2, y + 3, w - 3, h - 6);
    list = EhPckt_GuEnable(list, 2);
    if (name == 0 || type_line == 0 || desc == 0) {
        *max = 0;
    } else {
    flags = YgFont_GetDrawOption();
    YgFont_SetEhPckt(list);
    YgFont_SetShadowFlg(0);
    YgFont_SetSize(0xC, 0xC);
    YgFont_SetDefaultColor(0xFF00FFFF);
    YgFont_SetDefaultColor(0xFF00FFFF);
    if (YgSys_GetLang() != 0) {
        YgFont_SetMatrixFontFlg(1);
    }
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
    } else {
        YgFont_SetWordSeparateFlg(1);
    }
    YgFont_PrintBox64(tx, ty, tw, 0xFFFF, name, -1);
    ty = YgFont_GetNextDrawYPos();
    YgFont_SetDefaultColor(0xFF00FF00);
    YgFont_PrintBox64(tx, ty, tw, 0xFFFF, type_line, -1);
    ty = YgFont_GetNextDrawYPos();
    YgFont_SetMatrixFontFlg(0);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_PrintBox64(tx, ty, tw, 0xFFFF, desc, -1);
    used = YgFont_GetNextDrawYPos() - ((y + 3) * 0x40 - scroll);
    if (used < (unsigned int)((h - 6) * 0x40)) {
        *max = 0;
    } else {
        *max = used - (h - 6) * 0x40;
    }
    YgFont_SetDrawOption(flags);
    }
    return EhPckt_GuDisable(YgFont_GetEhPckt(), 2);
}

/* Vertical scroll bar: track of height h, thumb at pos with size. */
void *YgSys_CardDetail_Raw_DrawScrollBar(void *list, int x, int y, int h, int pos, int size)
{
    CardList *c = &cardlist;
    int t;

    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    list = lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[0x4A]);
    list = lYgSys_CardDetail_DrawSprite(list, x, y + h - 5, lgaUVCardIcon01[0x4C]);
    list = EhPckt_GuSpriteMode(list, lgaUVCardIcon01[0x4B][2], lgaUVCardIcon01[0x4B][3], lgaUVCardIcon01[0x4B][2], h - 10);
    list = EhPckt_GuDrawSprite(list, x, y + 5, 0, lgaUVCardIcon01[0x4B][0], lgaUVCardIcon01[0x4B][1], 0, 0);
    pos = ALLEGREX_MIN(ALLEGREX_MAX(pos, 0), h - 12);
    size = ALLEGREX_MIN(ALLEGREX_MAX(size, 10), h - 2 - pos);
    pos += y;
    list = lYgSys_CardDetail_DrawSprite(list, x + 2, pos + 2, lgaUVCardIcon01[0x4D]);
    list = lYgSys_CardDetail_DrawSprite(list, x + 2, size + (pos - 3), lgaUVCardIcon01[0x4F]);
    list = EhPckt_GuSpriteMode(list, lgaUVCardIcon01[0x4E][2], lgaUVCardIcon01[0x4E][3], lgaUVCardIcon01[0x4E][2], size - 10);
    return EhPckt_GuDrawSprite(list, x + 2, pos + 7, 0, lgaUVCardIcon01[0x4E][0], lgaUVCardIcon01[0x4E][1], 0, 0);
}

/* Blinking scroll arrow: alpha from a triangle wave of `period` frames, faded out after a
   scroll stopped (t0 start, t1 stop, now current frame). */
/* The three exits in one `||` chain: a conditional branch to a return whose value is already in v0 turns on
   mwcc's no-cleanup mode (dead copies after `b` in the unsigned->float conversions), see docs/matching.md. */
void *YgSys_CardDetail_Raw_DrawScrollArray(void *list, int x, int y, int up, unsigned int period, unsigned int t0, unsigned int t1, unsigned int now)
{
    unsigned int half = period >> 1;
    unsigned int ph;
    float a;

    list = lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[!up + 95]);
    if (t0 == 0 || (t1 != 0 && now > t1 + period) || (t1 != 0 && now < t1)) {
        return list;
    }
    if (t1 == 0) {
        if (now - t0 >= half) {
            ph = now % period;
        } else {
            ph = (now - t0) % period;
            if (ph >= (period - t0 % period) >> 1) {
                ph = now % period;
            }
        }
    } else {
        ph = t1 % period;
    }
    if (ph < half) {
        a = (float)ph / (float)half;
    } else {
        a = (float)(period - ph) / (float)half;
    }
    if (t1 != 0) {
        a = a - (float)(now - t1) / (float)half * 2.0f;
    }
    if (a < 0.0f) {
        a = 0.0f;
    }
    if (a > 1.0f) {
        a = 1.0f;
    }
    list = EhPckt_GuAmbientColor(list, (unsigned int)(a * 255.0f) << 24 | 0xFFFFFF);
    list = lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[((up != 0) ^ 1) + 0x59]);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    return list;
}

/* Horizontal bar (sprites flipped). */
void *YgSys_CardDetail_Raw_DrawScrollBar_H(void *list, int x, int y, int w, int pos, int size)
{
    CardList *c = &cardlist;
    int p;
    int bx;

    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    list = lYgSys_CardDetail_DrawSprite_90(list, x, y, lgaUVCardIcon01[0x4A]);
    list = lYgSys_CardDetail_DrawSprite_90(list, x + w - 5, y, lgaUVCardIcon01[0x4C]);
    list = EhPckt_GuSpriteMode(list, lgaUVCardIcon01[0x4B][2], lgaUVCardIcon01[0x4B][3], w - 10, lgaUVCardIcon01[0x4B][2]);
    list = EhPckt_GuDrawSprite(list, x + 5, y, 0, lgaUVCardIcon01[0x4B][0], lgaUVCardIcon01[0x4B][1], 0, 1);
    p = ALLEGREX_MIN(ALLEGREX_MAX(pos, 0), w - 12);
    size = ALLEGREX_MIN(ALLEGREX_MAX(size, 10), w - 2 - pos);
    bx = p + x;
    list = lYgSys_CardDetail_DrawSprite_90(list, bx + 2, y + 2, lgaUVCardIcon01[0x4D]);
    list = lYgSys_CardDetail_DrawSprite_90(list, size + (bx - 3), y + 2, lgaUVCardIcon01[0x4F]);
    list = EhPckt_GuSpriteMode(list, lgaUVCardIcon01[0x4E][2], lgaUVCardIcon01[0x4E][3], size - 10, lgaUVCardIcon01[0x4E][2]);
    return EhPckt_GuDrawSprite(list, p + 7 + x, y + 2, 0, lgaUVCardIcon01[0x4E][0], lgaUVCardIcon01[0x4E][1], 0, 1);
}

/* Pulsing highlight (sine of the frame counter). */
void *YgSys_CardDetail_Raw_DrawScrollArray_H(void *list, int x, int y, int up, int unused, int on)
{
    unsigned int period;
    float a;

    list = lYgSys_CardDetail_DrawSprite_90(list, x, y, lgaUVCardIcon01[!up + 95]);
    if (on == 0) {
        return list;
    }
    {
        period = EhGe_GetInfo()[1];
        a = (sceVfpuScalarSin((float)(EhGe_GetInfo()[0] % period) / (float)period * 2.0f * 3.1415927f) + 1.0f) / 2.0f;
        if (a < 0.0f) {
            a = 0.0f;
        }
        if (a > 1.0f) {
            a = 1.0f;
        }
        list = EhPckt_GuAmbientColor(list, (unsigned int)(a * 255.0f) << 24 | 0xFFFFFF);
        list = lYgSys_CardDetail_DrawSprite_90(list, x, y, lgaUVCardIcon01[((up != 0) ^ 1) + 0x59]);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    }
    return list;
}

void *YgSys_CardDetail_Raw_DrawAttack2(void *list, int x, int y, unsigned int color, int value)
{
    unsigned short label[] = { 'A', 'T', 'K', '/', 0 };
    unsigned short *p;
    unsigned short label_short[] = { 'A', '/', 0 };

    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(9, 0xC);
    if (value >= 10000) {
        p = label_short;
    } else {
        p = label;
    }
    lYgSys_CardDetail_DrawFontRaw(x, y, p);
    YgFont_SetDefaultColor(color);
    lYgSys_CardDetail_DrawAtkDefNumbers2(x + 10, y, value);
    return YgFont_GetEhPckt();
}

void *YgSys_CardDetail_Raw_DrawDefence2(void *list, int x, int y, unsigned int color, int value)
{
    unsigned short label[] = { 'D', 'E', 'F', '/', 0 };
    unsigned short *p;
    unsigned short label_short[] = { 'D', '/', 0 };

    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetSize(9, 0xC);
    if (value >= 10000) {
        p = label_short;
    } else {
        p = label;
    }
    lYgSys_CardDetail_DrawFontRaw(x, y, p);
    YgFont_SetDefaultColor(color);
    lYgSys_CardDetail_DrawAtkDefNumbers2(x + 10, y, value);
    return YgFont_GetEhPckt();
}

void *YgSys_CardDetail_Raw_DrawMonsterAttribute(void *list, int x, int y, int kind)
{
    CardList *c = &cardlist;
    int k;

    switch (kind) {
    default:
        return list;
    case 1:
        k = 0x1C;
        break;
    case 2:
        k = 0x1D;
        break;
    case 3:
        k = 0x1E;
        break;
    case 4:
        k = 0x1F;
        break;
    case 5:
        k = 0x20;
        break;
    case 6:
        k = 0x21;
        break;
    case 7:
        k = 0x24;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[k]);
}

void *YgSys_CardDetail_Raw_DrawMonsterType(void *list, int x, int y, int type)
{
    CardList *c = &cardlist;
    int k;

    switch (type) {
    default:
        return list;
    case 1:
        k = 0;
        break;
    case 2:
        k = 1;
        break;
    case 3:
        k = 2;
        break;
    case 4:
        k = 3;
        break;
    case 5:
        k = 4;
        break;
    case 6:
        k = 5;
        break;
    case 7:
        k = 6;
        break;
    case 8:
        k = 7;
        break;
    case 9:
        k = 8;
        break;
    case 10:
        k = 9;
        break;
    case 11:
        k = 10;
        break;
    case 12:
        k = 11;
        break;
    case 13:
        k = 12;
        break;
    case 14:
        k = 13;
        break;
    case 15:
        k = 14;
        break;
    case 16:
        k = 15;
        break;
    case 17:
        k = 16;
        break;
    case 18:
        k = 17;
        break;
    case 19:
        k = 18;
        break;
    case 20:
        k = 19;
        break;
    case 21:
        k = 20;
        break;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCardIcon01[k]);
}

/* Level: star icon and the count in digits. */
void *YgSys_CardDetail_Raw_DrawMonsterLevel(void *list, int x, int y, int n, unsigned int color)
{
    CardList *c = &cardlist;

    if (n <= 0) {
        return list;
    }
    n = ALLEGREX_MIN(ALLEGREX_MAX(n, 1), 12);
    list = EhGimPckt_SetTextureSimple(list, c->cfg.gim);
    list = lYgSys_CardDetail_DrawSprite(list, x, y + 1, lgaUVCardIcon01[0x2B]);
    list = EhPckt_GuAmbientColor(list, color);
    list = EhGimPckt_SetTextureSimple(list, c->cfg.digits_gim);
    return lYgSys_CardDetail_DrawSprite(list, x + 9, y, lgaUVCardIcon03[n + 0x37]);
}

/* Exported: type line of card `id` (uses its own stats). */
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText_Simple(int id)
{
    CardStats s;

    s.attr = CARD_GetKind(id);
    s.attr_icon = CARD_GetFrame(id);
    s.atk = CARD_GetAtk2(id) == 0xFFFF ? -1 : CARD_GetAtk2(id);
    s.def = CARD_GetDef2(id) == 0xFFFF ? -1 : CARD_GetDef2(id);
    s.type = CARD_GetType(id);
    s.kind = CARD_GetAttr(id);
    s.level = CARD_GetLevel(id);
    s.prop5 = CARD_GetIcon(id);
    return YgSys_CardDetail_Raw_GetCardTypeText(id, 0, &s, &s);
}

/* "[Type / Effect]" style line in cardlist_desc. */
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText(int id, int mask, CardStats *s, CardStats *cmp)
{
    unsigned short *open = DIALOG_GetNameOfType(0x19);
    unsigned short *close = DIALOG_GetNameOfType(0x1A);
    unsigned short *sep = YgSys_GetLang() == 0 ? (unsigned short *)UTF16_DOT_CENTER : (unsigned short *)UTF16_SLASH;

    YgSys_wcscpy(cardlist_desc, open);
    switch (s->attr_icon) {
    case 0:
    case 1:
    case 2:
    case 3:
        YgSys_wcscat(cardlist_desc, s->type == 0 ? DIALOG_GetDialogText(0x20F) : DIALOG_GetNameOfType(s->type));
        if (s->attr != 0) {
            YgSys_wcscat(cardlist_desc, DIALOG_GetNameOfKind(s->attr));
        }
        break;
    case 7:
    case 8:
        YgSys_wcscat(cardlist_desc, DIALOG_GetNameOfAttr(s->kind + 2));
        if (s->prop5 != 0) {
            open = DIALOG_GetNameOfIcon(s->prop5);
            YgSys_wcscat(cardlist_desc, sep);
            YgSys_wcscat(cardlist_desc, open);
        }
        break;
    }
    YgSys_wcscat(cardlist_desc, close);
    return cardlist_desc;
}

void *YgSys_CardDetail_Raw_DrawTurnCounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 0), x + 0xC, y + 1, n);
}

void *YgSys_CardDetail_Raw_DrawMagicCounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 1), x + 0xC, y + 1, n);
}

void *YgSys_CardDetail_Raw_DrawNormalCounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 2), x + 0xC, y + 1, n);
}

void *YgSys_CardDetail_Raw_DrawACounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 3), x + 0xC, y + 1, n);
}

void *YgSys_CardDetail_Raw_DrawMaidenCounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 4), x + 0xC, y + 1, n);
}

void *YgSys_CardDetail_Raw_DrawMGuardCounter(void *list, int x, int y, int n)
{
    return lYgSys_CardDetail_DrawCounterNumber(lYgSys_CardDetail_DrawCounterIcon(list, x, y, 5), x + 0xC, y + 1, n);
}

int lYgSys_CardDetail_CheckInited(void)
{
    int bad = 0;

    bad |= !cardlist.cfg.gim;
    bad |= !cardlist.cfg.kind_gim;
    bad |= !cardlist.cfg.cil_gim;
    bad |= !cardlist.cfg.cip;
    return !bad;
}

/* Stats strip under the picture: spell/trap kind icon and scrolling name, or ATK/DEF (red or
   blue against the compared card), kind and type icons. Bits of `mask` pick cmp fields. */
/* The scrolling name uses block locals (sc, sx, ty): the original gives them the $s of dead parameters. */
void *lYgSys_CardDetail_DrawCurrentStatus(void *list, int x, int y, unsigned int mask, CardStats *s, CardStats *cmp CD_SCROLL_P)
{
    unsigned short *name;
    unsigned int color;
    int attr;
    int sub;
    int w;
    int tw;

    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    attr = (mask & 1) ? cmp->attr : s->attr;
    if (attr - 0xDU < 2) {
        sub = (mask & 0x80) ? cmp->prop5 : s->prop5;
        list = YgSys_CardDetail_Raw_DrawCardIcon2(list, x + 0x7F, y, attr, sub);
        w = sub == 0 ? 0x7F : 0x6E;
        list = YgSys_CardDetail_Raw_DrawCardKindIcon(list, x + w, y, attr);
        if (mask & 0x20000) {
#if VERSION == VERSION_JP
            YgFont_SetEhPckt(list);
            YgFont_SetDefaultColor(0xFFFFFFFF);
            YgFont_SetSize(9, 0xC);
            YgFont_PrintLine64(x << 6, (y + 4) << 6, w << 6, CARD_GetCardName(cmp->mask));
            list = YgFont_GetEhPckt();
#else
            int sc;
            int sx;
            int ty;

            name = CARD_GetCardName(cmp->mask);
            list = EhPckt_GuScissor(list, x, y, w, 0x18);
            list = EhPckt_GuEnable(list, 2);
            YgFont_SetEhPckt(list);
            YgFont_SetDefaultColor(0xFFFFFFFF);
            YgFont_SetSize(9, 0xC);
            tw = (YgFont_GetStrWidth(name) + 0x3F) >> 6;
            if (w < tw) {
                sc = scroll % (tw + 0x14);
            } else {
                sc = 0;
            }
            ty = (y + 4) * 0x40;
            sx = x - sc;
            YgFont_PrintLine64(sx * 0x40, ty, (0x1E0 - sx) * 0x40, name);
            if (sc > 0) {
                tw = tw + sx + 0x14;
                YgFont_PrintLine64(tw * 0x40, ty, (0x1E0 - tw) * 0x40, name);
            }
            list = EhPckt_GuDisable(YgFont_GetEhPckt(), 2);
#endif
        }
        return list;
    } else {
        attr = (mask & 4) ? cmp->atk : s->atk;
        if (attr == s->atk) {
            color = 0xFFFFFFFF;
        } else if (attr < s->atk) {
            color = 0xFF8888FF;
        } else {
            color = 0xFFFF8888;
        }
        list = YgSys_CardDetail_Raw_DrawAttack2(list, x + 1, y + 4, color, attr);
        attr = (mask & 8) ? cmp->def : s->def;
        if (attr == s->def) {
            color = 0xFFFFFFFF;
        } else if (attr < s->def) {
            color = 0xFF8888FF;
        } else {
            color = 0xFFFF8888;
        }
        list = YgSys_CardDetail_Raw_DrawDefence2(list, x + 0x39, y + 4, color, attr);
        attr = (mask & 0x20) ? cmp->kind : s->kind;
        list = EhPckt_GuColor(list, 0xFFFFFFFF);
        list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, x + 0x6E, y, attr);
        attr = (mask & 0x10) ? cmp->type : s->type;
        list = YgSys_CardDetail_Raw_DrawMonsterType(list, x + 0x7F, y, attr);
    }
    return list;
}

/* Extra icons laid out to the right. */
void *lYgSys_CardDetail_DrawCurrentStatusIconsH(void *list, int x, int y, int w, unsigned int mask, CardStats *s, CardStats *cmp)
{
    int attr;
    int i;

    attr = (mask & 1) ? cmp->attr : s->attr;
    if (attr != 0xD && attr != 0xE) {
        list = YgSys_CardDetail_Raw_DrawMonsterLevel(list, x + w - 0x1C, y + 2, (mask & 0x40) ? cmp->level : s->level, 0xFFFFFFFF);
    }
    if (mask & 0x4000) {
        list = YgSys_CardDetail_Raw_DrawMonsterType(list, x, y, cmp->mask);
        x += 0x12;
    } else if (mask & 0x8000) {
        list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, x, y, cmp->mask);
        x += 0x12;
    } else if (mask & 0x10000) {
        for (i = 1; i <= 7; i++) {
            if (cmp->mask & (1 << i)) {
                list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, x, y, i);
                x += 0x12;
            }
        }
    }
    if ((mask & 0x200) && cmp->extra[1] >= 0) {
        list = YgSys_CardDetail_Raw_DrawTurnCounter(list, x, y, cmp->extra[1]);
        x += 0x1E;
    }
    if ((mask & 0x100) && cmp->extra[0] >= 0) {
        list = YgSys_CardDetail_Raw_DrawMagicCounter(list, x, y, cmp->extra[0]);
        x += 0x1E;
    }
    if ((mask & 0x400) && cmp->extra[2] >= 0) {
        list = YgSys_CardDetail_Raw_DrawNormalCounter(list, x, y, cmp->extra[2]);
        x += 0x1E;
    }
    if ((mask & 0x800) && cmp->extra[2] >= 0) {
        list = YgSys_CardDetail_Raw_DrawACounter(list, x, y, cmp->extra[3]);
        x += 0x1E;
    }
    if ((mask & 0x1000) && cmp->extra[2] >= 0) {
        list = YgSys_CardDetail_Raw_DrawMaidenCounter(list, x, y, cmp->extra[4]);
        x += 0x1E;
    }
    if ((mask & 0x2000) && cmp->extra[2] >= 0) {
        list = YgSys_CardDetail_Raw_DrawMGuardCounter(list, x, y, cmp->extra[5]);
    }
    return list;
}

/* Extra icons stacked upwards. */
void *lYgSys_CardDetail_DrawCurrentStatusIconsV(void *list, int x, int y, unsigned int mask, CardStats *s, CardStats *cmp)
{
    int attr;
    int i;

    attr = (mask & 1) ? cmp->attr : s->attr;
    if (attr != 0xD && attr != 0xE) {
        list = YgSys_CardDetail_Raw_DrawMonsterLevel(list, x, (y -= 0xD) + 2, (mask & 0x40) ? cmp->level : s->level, 0xFFFFFFFF);
    }
    if (mask & 0x4000) {
        y -= 0x12;
        list = YgSys_CardDetail_Raw_DrawMonsterType(list, x, y, cmp->mask);
    } else if (mask & 0x8000) {
        y -= 0x12;
        list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, x, y, cmp->mask);
    } else if (mask & 0x10000) {
        for (i = 1; i <= 7; i++) {
            if (cmp->mask & (1 << i)) {
                y -= 0x12;
                list = YgSys_CardDetail_Raw_DrawMonsterAttribute(list, x, y, i);
            }
        }
    }
    if ((mask & 0x200) && cmp->extra[1] >= 0) {
        y -= 0xD;
        list = YgSys_CardDetail_Raw_DrawTurnCounter(list, x, y, cmp->extra[1]);
    }
    if ((mask & 0x100) && cmp->extra[0] >= 0) {
        y -= 0xD;
        list = YgSys_CardDetail_Raw_DrawMagicCounter(list, x, y, cmp->extra[0]);
    }
    if ((mask & 0x400) && cmp->extra[2] >= 0) {
        y -= 0xD;
        list = YgSys_CardDetail_Raw_DrawNormalCounter(list, x, y, cmp->extra[2]);
    }
    if ((mask & 0x800) && cmp->extra[2] >= 0) {
        y -= 0xD;
        list = YgSys_CardDetail_Raw_DrawACounter(list, x, y, cmp->extra[3]);
    }
    if ((mask & 0x1000) && cmp->extra[2] >= 0) {
        y -= 0xD;
        list = YgSys_CardDetail_Raw_DrawMaidenCounter(list, x, y, cmp->extra[4]);
    }
    if ((mask & 0x2000) && cmp->extra[2] >= 0) {
        list = YgSys_CardDetail_Raw_DrawMGuardCounter(list, x, y - 0xD, cmp->extra[5]);
    }
    return list;
}

/* Copies n vertices from tab into the display list, offset by (x, y). */
Vtx16 *lYgsys_CardDetail_GetMovedVrts(void **list, short *tab, int n, int x, int y)
{
    Vtx16 *v = EhPckt_GuGetMemory(list, n * 10);
    int i;

    memcpy(v, tab, n * 10);
    for (i = 0; i < n; i++) {
        v[i].x += x;
        v[i].y += y;
    }
    return v;
}

void *lYgSys_CardDetail_DrawSprite(void *list, int x, int y, unsigned short *r)
{
    list = EhPckt_GuSpriteMode(list, r[2], r[3], r[2], r[3]);
    return EhPckt_GuDrawSprite(list, x, y, 0, r[0], r[1], 0, 0);
}

void *lYgSys_CardDetail_DrawSprite_90(void *list, int x, int y, unsigned short *r)
{
    list = EhPckt_GuSpriteMode(list, r[2], r[3], r[3], r[2]);
    return EhPckt_GuDrawSprite(list, x, y, 0, r[0], r[1], 0, 1);
}

/* Right-aligned decimal number (max 99999), "?" when negative. */
void lYgSys_CardDetail_DrawAtkDefNumbers2(int x, int y, int value)
{
    if (value > 99999) {
        value = 99999;
    }
    YgFont_SetSize(10, 0xC);
    if (value < 0) {
        unsigned short q[] = { '?', 0 };

        lYgSys_CardDetail_DrawFontRaw(x + 0x23, y, q);
    } else {
        x += 0x23;
        do {
            char d[4] = { 0 };

            d[0] = value % 10 + '0';
            lYgSys_CardDetail_DrawFontRaw(x, y, (unsigned short *)d);
            value /= 10;
            x -= 7;
        } while (value > 0);
    }
}

void lYgSys_CardDetail_DrawFontRaw(int x, int y, unsigned short *text)
{
    unsigned short flags = YgFont_GetDrawOption();

    YgFont_SetShadowFlg(1);
    YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) * 0x40, text);
    YgFont_SetDrawOption(flags);
}

void *YgSys_CardDetail_Raw_DrawSmallText(void *list, int x, int y, int w, int h, unsigned short *line, unsigned short *text)
{
    int f;

    YgFont_SetEhPckt(list);
    YgFont_SetSize(4, 4);
    YgFont_SetDefaultColor(0x80000000);
    f = YgFont_GetShadowFlg();
    YgFont_SetShadowFlg(0);
    YgFont_PrintBox64(x << 6, y << 6, w << 6, h << 6, text, -1);
    YgFont_SetShadowFlg(f);
    return YgFont_GetEhPckt();
}

void *lYgSys_CardDetail_GetCardImage(int id, int variant)
{
    void *h = cardlist.cfg.cip;

    if (!YgSysCIP_IsCreated(h)) {
        return 0;
    }
    return YgSysCIP_GetGimImage(h, id, variant);
}

void lYgSys_CardDetail_CopySimpleToNormal(CardView *v, CardPanel *p)
{
    int k;

    memset(v, 0, 0x118);
    v->fade = p->fade;
    v->shown_id = p->shown_id;
    v->shown_variant = p->shown_variant;
    v->shown.attr = CARD_GetKind(p->shown_id);
    v->shown.attr_icon = CARD_GetFrame(p->shown_id);
    k = CARD_GetAtk2(p->shown_id);
    v->shown.atk = k == 0xFFFF ? -1 : CARD_GetAtk2(p->shown_id);
    k = CARD_GetDef2(p->shown_id);
    v->shown.def = k == 0xFFFF ? -1 : CARD_GetDef2(p->shown_id);
    v->shown.type = CARD_GetType(p->shown_id);
    v->shown.kind = CARD_GetAttr(p->shown_id);
    v->shown.level = CARD_GetLevel(p->shown_id);
    v->shown.prop5 = CARD_GetIcon(p->shown_id);
    v->shown_mask = 0;
    v->vram = p->vram == 0 ? 0x1E8000 : p->vram;
    if (p->id == -1) {
        v->id = -1;
    } else {
        v->id = p->id;
        v->variant = YgSys_GetCardOffset(p->id);
        v->cur.attr = CARD_GetKind(p->id);
        v->cur.attr_icon = CARD_GetFrame(p->id);
        k = CARD_GetAtk2(p->id);
        v->cur.atk = k == 0xFFFF ? -1 : CARD_GetAtk2(p->id);
        k = CARD_GetDef2(p->id);
        v->cur.def = k == 0xFFFF ? -1 : CARD_GetDef2(p->id);
        v->cur.type = CARD_GetType(p->id);
        v->cur.kind = CARD_GetAttr(p->id);
        v->cur.level = CARD_GetLevel(p->id);
        v->cur.prop5 = CARD_GetIcon(p->id);
        v->show_mask = 0;
        v->desc_scroll = p->scroll;
    }
}

void lYgSys_CardDetail_CopyNormalToSimple(CardPanel *p, CardView *v)
{
    p->desc_max = v->desc_max;
    p->fade = v->fade;
    p->shown_id = v->shown_id;
    p->shown_variant = v->shown_variant;
}

/* Scroll bar of the description plus the two blinking arrows; timers[0..1] up, [2..3] down. */
void *lYgSys_CardDetail_DrawScrollBarSet(void *list, int x, int y, int h, int w, CardView *v, int *timers)
{
    int hh = h - 0x10;
    int hh2 = hh - 2;
    unsigned int scroll = v->desc_scroll;
    unsigned int total = ((unsigned int)v->desc_max >> 6) + w;
    int pos = (scroll >> 6) * hh2 / total;
    int st;

    list = YgSys_CardDetail_Raw_DrawScrollBar(list, x, y + 8, hh, pos, sceFpuCeil((float)w * (float)hh2 / (float)(int)total));
    if (v->desc_scroll != 0) {
        if (timers[0] == 0) {
            timers[0] = EhGe_GetInfo()[0];
        }
    } else if (timers[0] != 0 && timers[1] == 0) {
        timers[1] = EhGe_GetInfo()[0];
    }
    if (timers[0] != 0 && timers[1] != 0 && EhGe_GetInfo()[0] - timers[1] > 0xF) {
        timers[0] = 0;
        timers[1] = 0;
    }
    list = YgSys_CardDetail_Raw_DrawScrollArray(list, x, y, 1, (st = EhGe_GetInfo()[1]), timers[0], timers[1], EhGe_GetInfo()[0]);
    if ((unsigned int)v->desc_scroll < (unsigned int)v->desc_max) {
        if (timers[2] == 0) {
            timers[2] = EhGe_GetInfo()[0];
        }
    } else if (timers[2] != 0 && timers[3] == 0) {
        timers[3] = EhGe_GetInfo()[0];
    }
    if (timers[2] != 0 && timers[3] != 0 && EhGe_GetInfo()[0] - timers[3] > 0xF) {
        timers[2] = 0;
        timers[3] = 0;
    }
    return YgSys_CardDetail_Raw_DrawScrollArray(list, x, y + 9 + hh, 0, (st = EhGe_GetInfo()[1]), timers[2], timers[3], EhGe_GetInfo()[0]);
}

void *lYgSys_CardDetail_DrawCounterIcon(void *list, int x, int y, int i)
{
    CardList *c = &cardlist;

    if (cardlist.cfg.icon_gim == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, c->cfg.icon_gim);
    return lYgSys_CardDetail_DrawSprite(list, x, y, lgaUVCounter[i]);
}

void *lYgSys_CardDetail_DrawCounterNumber(void *list, int x, int y, int n)
{
    unsigned short fmt[] = { 'x', '%', 'd', 0 };
    unsigned short buf[16];
    int flags;

    YgSys_swprintf(buf, fmt, n);
    flags = YgFont_GetDrawOption();
    YgFont_SetEhPckt(list);
    YgFont_SetSize(9, 0xB);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetShadowFlg(1);
    YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) * 0x40, buf);
    list = YgFont_GetEhPckt();
    YgFont_SetDrawOption(flags);
    return list;
}
