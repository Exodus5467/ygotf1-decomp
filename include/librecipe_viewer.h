/* librecipe_viewer: deck recipe viewer sub-screen (imported by libtitle/libstory/libdeck).
   Module state and the BOOT functions it calls that no shared header declares. */
#ifndef LIBRECIPE_VIEWER_H
#define LIBRECIPE_VIEWER_H

#include "font.h"
#include "ehsys.h"
#include "game.h"

typedef struct RvScroll {      /* scroll state of the card text */
    int card;                  /* +0x00 card shown, -1 none */
    int unk04;
    unsigned int pos;          /* +0x08 */
    unsigned int max;          /* +0x0C */
} RvScroll;

typedef struct RvEntry {       /* one card of the recipe, 6 bytes */
    unsigned short id;         /* card id */
    unsigned short file;       /* index in fileTbl.dat */
    unsigned char lines : 7;   /* +0x04 copies */
    unsigned char flag7 : 1;   /* new card */
    unsigned char b5_0 : 1;    /* +0x05 */
    unsigned char owned : 1;
    unsigned char b5_hi : 6;
} RvEntry;

typedef struct RvCards {       /* the cards of the shown recipe, 0x2F0 bytes */
    unsigned short n_main : 7; /* +0x00 */
    unsigned short n_side : 4;
    unsigned short n_fusion : 5;
    RvEntry main[80];          /* +0x02 */
    RvEntry side[15];           /* +0x1E2 */
    RvEntry fusion[30];        /* +0x23C */
} RvCards;

typedef struct RvGrid {        /* the shown recipe (+0x18 of RecipeViewer) */
    unsigned char col;         /* +0x00 cursor in the recipe grid */
    unsigned char row;         /* +0x01 0..3 main, 4..5 fusion, 6 side */
    unsigned short main_cols;  /* +0x02 cards per row of the main deck */
    unsigned short fusion_cols;  /* +0x04 cards per row of the fusion deck */
    RvCards c;                 /* +0x06 */
} RvGrid;

typedef struct RvPos {         /* list position of a tab */
    unsigned short top;
    unsigned short cursor;
} RvPos;

typedef struct RvRecipe {      /* one recipe (or saved deck) of the lists, 8 bytes */
    unsigned short index;      /* +0x00 recipe number (1..350) or saved deck slot */
    unsigned short number;     /* +0x02 running number among the existing recipes */
    unsigned char kind;        /* +0x04 DeckName.val (recipe author) */
    unsigned char have;        /* +0x05 different cards owned */
    unsigned char need;        /* +0x06 different cards in the recipe */
    unsigned char pad7;
} RvRecipe;

typedef struct RvExtList {     /* a recipe read from the extra data, 0x208 bytes */
    unsigned short name[0x80];
    RecipeData recipe;         /* +0x100 */
} RvExtList;

typedef struct RvParams {      /* recipe_viewer_init argument */
    void *heap;
    void *cip;
    void *deck_pack;
    void (*on_delete)(int slot);
    void (*on_select)(RecipeData *d, unsigned short *name);
} RvParams;

typedef struct RecipeViewer {  /* rv 0x0880EBE0 (.bss), 0x17E8 bytes cleared by recipe_viewer_init */
    unsigned short mode : 4;   /* +0x00 argument of recipe_viewer_init */
    unsigned short state : 8;  /* 0 load, 1 build, 2 fade in, 3 list, 4 recipe, 5 menu, 6 fade out, 7 release */
    unsigned short bits12 : 4;
    unsigned char step;        /* +0x02 step of the current state (load, card info, menu, release) */
    unsigned char blink;       /* +0x03 blink counter of the menu state */
    unsigned short cancelled : 1; /* +0x04 */
    unsigned short busy : 1;
    unsigned short osk : 8;    /* name entry (on-screen keyboard) step */
    unsigned short info : 1;   /* card info open */
    unsigned short info_open : 1; /* BOOT card info screen drawn */
    unsigned short no_frame : 1; /* +0x05 bit 4: no cursor frame */
    unsigned short loaded : 1; /* resources ready */
    unsigned short bits14 : 2;
    unsigned short held;       /* +0x06 up/down held (fast scrolling) */
    unsigned short hold_time;  /* +0x08 */
    unsigned char tab : 2;     /* +0x0A 0 saved decks, 1 recipes, 2 extra data lists */
    unsigned char bits0a : 6;
    unsigned char pad0b;
    RvPos pos[3];              /* +0x0C */
    RvGrid grid;               /* +0x18 */
    unsigned char shown;       /* +0x30E cards revealed so far (animation) */
    unsigned char pad30f;
    RvScroll scroll;           /* +0x310 */
    unsigned char pad320[0xC];
    unsigned short n_recipes;  /* +0x32C */
    RvRecipe recipes[351];     /* +0x32E */
    RvRecipe decks[50];        /* +0xE26 saved decks */
    unsigned short padfb6;
    struct RvExtList *ext;     /* +0xFB8 lists from the extra data */
    int n_ext;                 /* +0xFBC */
    RvRecipe ext_info[0xF];    /* +0xFC0 */
    unsigned char pad1038[0x17C0 - 0x1038];
    unsigned short n_type[6];  /* +0x17C0 cards per type in the shown recipe */
    void *heap;                /* +0x17CC */
    void *cip;                 /* +0x17D0 card picture reader */
    void *deck_pack;           /* +0x17D4 deck/all pack already in memory (from the caller), or 0 */
    void (*on_delete)(int slot);  /* +0x17D8 called before a saved deck is reloaded */
    void (*on_select)(RecipeData *d, unsigned short *name); /* +0x17DC */
    int fpl;                   /* +0x17E0 own 4 MB block when the caller passes no heap */
    void *fpl_mem;             /* +0x17E4 */
} RecipeViewer;

typedef struct RvResFlags {    /* rvres_flags 0x0880E900 */
    unsigned char ready : 1;   /* no read in flight */
    unsigned char step : 7;    /* load progress */
} RvResFlags;

typedef struct CardListCfg {   /* BOOT YgSys_CardDetail_Init argument, 0x24 */
    void *gim;
    void *digits_gim;
    void *frame_ehf;
    void *attr_gim;
    void *kind_gim;
    void *cil_gim;
    void *icon_gim;
    void *cip;
    int frame_view;
} CardListCfg;

typedef struct GfxState {      /* EhGe_GetInfo() */
    unsigned int frame;        /* +0x00 frame counter */
    int fps;                   /* +0x04 30 or 60 */
} GfxState;

extern RecipeViewer rv;
extern RvResFlags rvres_flags;
extern void *rvres_cipbuf;     /* 0x0880E8F0 CIP reader buffer */

/* BOOT (libehsys) */
void *memset(void *, int, unsigned int);
void *memcpy(void *, const void *, unsigned int);
void qsort(void *, unsigned int, unsigned int, int (*)(const void *, const void *));
int sprintf(char *, const char *, ...);
int sceKernelCreateFpl(const char *name, int part, int attr, unsigned int size, unsigned int blocks, void *opt);
int sceKernelAllocateFpl(int fpl, void **data, unsigned int *timeout);
int sceKernelFreeFpl(int fpl, void *data);
int sceKernelDeleteFpl(int fpl);
void *EhHeap_Create(void *mem, unsigned int size);
void *EhHeap_Alloc(void *h, int n);
int EhHeap_Free(void *h, void *p);
int EhFile_GetFileSize(int dir, const char *name);
int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
void EhFolder_CreateFromMemory(int slot, void *pack);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
int YgSys_GetLang(void);
int YgSys_GetSaleZone(void);
void *YgSysCIP_CreateHandle(void *handle, int bufsize, int prefetch);
int YgSysCIP_IsCreated(void *c);
int YgSysCIP_IsDestroyed(void *c);
void YgSysCIP_DestroyHandle(void *c);
void YgSys_CardDetail_Init(CardListCfg *cfg);
void YgSys_CardDetail_Term(void);
void YgSys_SndUnLoadPackAll(void);
void YgSys_SndLoadPack(int x);
void YgSys_SndPlayBGM(int id);
void YgSys_SndStopBGMAll_FadeOut(int arg);
void YgSys_SndPlaySE(int id);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
int YgFade_Draw(void **list);
GfxState *EhGe_GetInfo(void);
PadState *EhPad_Get(void);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);

/* this module */
void rvres_init(void);
int rvres_poll(void);
void rvres_free(void);
void *rvres_get(unsigned short id);

#endif
