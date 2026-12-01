/* libpassword: card password screen (Password Machine). Shared state and the BOOT (libehsys) calls it
   uses; prototypes copy the BOOT definitions (parameter types decide the caller's masking). */
#ifndef LIBPASSWORD_H
#define LIBPASSWORD_H

#include "ehsys.h"
#include "font.h"
#include "psp.h"

/* resource ids (res_table) */
#define RES_BG          0x1001  /* bg.gim */
#define RES_MONITOR     0x1002  /* monitor_shadow.gim */
#define RES_ICON01      0x1003
#define RES_ICON03      0x1004
#define RES_FRAME       0x1005
#define RES_SPELLTRAP   0x1006  /* spelltrap_%c.gim */
#define RES_KEYPAD      0x1010  /* key.ehf: the 3x4 keypad */
#define RES_DIGIT0      0x1011  /* nixi.ehf x8: the nixie-tube digits, copied per slot */
#define RES_SCORE       0x1019  /* score-atkdef10.ehf */
#define RES_STRINGS     0x1020  /* strTbl_%c.bin */

/* keys of the keypad (key_at): 0-9 digits, then */
#define KEY_CLEAR   10
#define KEY_BACK    11
#define KEY_ENTER   12

/* digit glyphs (digit_set_anim): 0-9, then */
#define GLYPH_BLANK  10
#define GLYPH_CURSOR 12

#if VERSION == VERSION_JP
#define PW_NAMELEN 0x3D  /* JP: card names are shorter */
#else
#define PW_NAMELEN 0x45
#endif

typedef struct KeyCursor {             /* keypad cursor, 2 bytes */
    unsigned char anim : 4;            /* 0 idle, 1 key press animating, 3 after a reset */
    unsigned char col : 4;             /* column 0-2 */
    unsigned char row : 4;             /* row: 0 the enter key, 1 clear/0/back, 2-4 digits 1-9 */
    unsigned char pad : 4;
} KeyCursor;

typedef struct PasswordState {         /* 0x08B0B670, 0x1140 bytes cleared by password_init */
    unsigned short scene;              /* +0x00 password_update state */
    unsigned short step;               /* +0x02 step inside the scene state */
    KeyCursor cur;                     /* +0x04 */
    unsigned char ndigits : 4;         /* +0x06 digits typed */
    unsigned char pad06 : 4;
    unsigned char digits[8];           /* +0x07 */
    int password;                      /* +0x10 */
    unsigned short text_len;           /* +0x14 glyph count of the message being typed out */
    unsigned short name_pos;           /* +0x16 */
    unsigned short text_pos;           /* +0x18 glyphs of text shown */
    unsigned short text2_pos;          /* +0x1A glyphs of text2 shown */
    unsigned short name_shown[PW_NAMELEN];   /* +0x1C card name typed out so far */
    unsigned short name_full[PW_NAMELEN];    /* +0xA6 */
    unsigned short text[0x400];        /* +0x130 message window */
    unsigned short text2[0x400];       /* +0x930 second message */
    unsigned short card_id;            /* +0x1130 */
    unsigned short timer;              /* +0x1132 */
    unsigned char text_skip : 1;       /* +0x1134 */
    unsigned char typing : 1;          /*         a message is being typed out */
    unsigned char pad1134 : 6;
    void *heap;                        /* +0x1138 */
    void *cip;                         /* +0x113C card image reader */
} PasswordState;

typedef struct RandSeed {              /* BOOT rand3_seeds entry, 12 bytes */
    unsigned int lcg;                  /* x * 0x41C64E6D + 0x3039 */
    unsigned int b, c;
} RandSeed;

typedef struct PasswordLoad {          /* 0x08B177C0 */
    unsigned char ready : 1;           /* no file read in flight */
    unsigned char step : 7;
} PasswordLoad;

extern PasswordState pw;
extern PasswordLoad pw_load;
extern void *pw_pack;                  /* labo/password.ehp */
extern int gEhMath_nRandIndex;                 /* BOOT variable imports (NIDs F464F466, AE605361); */
extern RandSeed rand3_seeds[];         /* unresolved (0) in the relocated ELF */

void *res_get(unsigned short id);
void keypad_reset(void);
void digits_refresh(void);
int card_is_forbidden(unsigned short id);
void key_set_anim(unsigned short key, unsigned short mode);
int key_anim_done(void);
void digit_set_anim(unsigned short slot, unsigned short glyph);
unsigned char key_at(unsigned short col, unsigned short row);
void key_select(unsigned short key);

/* BOOT */
extern void *memset(void *, int, unsigned int);
extern void *memcpy(void *, const void *, unsigned int);
extern int sprintf(char *, const char *, ...);
extern void qsort(void *, unsigned int, unsigned int, int (*)(const void *, const void *));
extern int YgSys_GetLang(void);
extern unsigned short YgSys_GetAssignButton(int flag);
extern void YgSys_SndPlaySE(int id);
extern void YgSys_SndPlayBGM(int id);
extern void YgSys_SndStop(int x);
extern void YgSys_SndLoadPack(int x);
extern void YgSys_SndStopBGMAll_FadeOut(int x);
extern void YgSys_SndUnLoadPack(int x);
extern void YgSys_SndUnLoadBGMAll(void);
extern int YgSys_SndGetPlayingNumSE();
extern void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
extern void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
extern int YgFade_IsFadeFinish(void);
extern int YgFade_Draw(void **list);
extern void YgSys_SetLoading(int on);
extern void *EhHeap_Create(void *mem, unsigned int size);
extern void *EhHeap_Alloc(void *heap, int n);
extern int EhFile_GetFileSize(int dir, const char *name);
extern int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
extern int EhFolder_CreateFromMemory(void (*cb)(void *), void *pack);
extern void *EhFolder_SearchFile(void *pack, const char *name, int *size);
extern int EhFolder_GetFileSizeFromPtr(void *pack, void *data);
extern void *YgSysCIP_CreateHandle(void *handle, int bufsize, int prefetch);
extern int YgSysCIP_IsCreated(void *c);
extern void YgSysCIP_DestroyHandle(void *c);
extern int YgSysCIP_IsDestroyed(void *c);
extern unsigned int YgSysCIP_GetGimImage(void *handle, int id, int variant);
extern void YgSys_CardDetail_Init(void *cfg);
extern void YgSys_CardDetail_Term(void);
extern int CARD_GetCardIDByPassword(unsigned int pass);
extern int CARD_GetCardExistFlag(int id);
extern unsigned short *CARD_GetCardName(int id);
extern void YgSys_SetRental(unsigned short id);
extern int YgSys_GetCardOffset(unsigned short id);
extern unsigned short *YgSys_GetStrFromResource(void *t, unsigned int i);
extern unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
extern int YgFont_GetCharNumOnDrawScreen(unsigned short *src);
extern void YgFont_DelRubyFromText(unsigned short *dst, unsigned short *src);
extern int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
extern int EhfDraw_SetLoopRange(void *e, int target, int limit);
extern int EhfDraw_GetCurrentFrame(void *e);
extern void EhfDraw_GetLoopRange(void *e, int *target, int *limit);
extern void *EhfDraw_DrawParam(void *list, void *e, void *opts);

#endif
