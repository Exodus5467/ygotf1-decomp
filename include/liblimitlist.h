/* liblimitlist: forbidden/limited card list sub-screen (imported by libtitle/libstory/liblabo).
   Module state and the BOOT functions it calls that no shared header declares. */
#ifndef LIBLIMITLIST_H
#define LIBLIMITLIST_H

#include "font.h"
#include "ehsys.h"

typedef struct LlPoint {       /* screen position, passed by value in one register */
    short x, y;
} LlPoint;

typedef struct GfxState {      /* EhGe_GetInfo() */
    unsigned int frame;        /* +0x00 frame counter */
    int fps;                   /* +0x04 30 or 60 */
} GfxState;

typedef struct LlEntry {       /* one card of a list, 6 bytes */
    unsigned short id;         /* card id */
    unsigned short file;       /* index in fileTbl.dat (text_start) */
    unsigned char lines : 7;   /* +0x04 set to 1 */
    unsigned char flag7 : 1;
    unsigned char pad5;
} LlEntry;

typedef struct LlScroll {      /* scroll state of the card text (+0x34 of LimitList) */
    int card;                  /* +0x00 card shown, -1 none */
    int unk04;
    unsigned int pos;          /* +0x08 */
    unsigned int max;          /* +0x0C */
} LlScroll;

typedef struct LlRect {
    short x, y, w, h;
} LlRect;

typedef struct LimitList {     /* ll 0x0880D670 (.bss), 0x5C bytes cleared by limitlist_init */
    unsigned short state;      /* +0x00 0 load, 1 fade in, 2 list, 3/5 menu, 4 card info, 6 fade out, 7 release */
    unsigned short step;       /* +0x02 step of the card info state */
    unsigned short mode : 2;   /* +0x04 argument of limitlist_init */
    unsigned short tab : 4;    /* current list: 0 forbidden, 1 limited, 2 semi-limited */
    unsigned short release : 4; /* release step */
    unsigned short grid : 1;   /* +0x05 bit 2: pictures (11 per row) instead of names */
    unsigned short info : 1;   /* +0x05 bit 3: card info open */
    unsigned short cancelled : 1; /* +0x05 bit 4 */
    unsigned short bits13 : 3;
    unsigned short top[3];     /* +0x06 first visible entry per list */
    unsigned short cursor[3];  /* +0x0C cursor relative to top per list */
    LlRect cur;                /* +0x12 cursor rectangle */
    unsigned short count[3];   /* +0x1A entries per list */
    LlEntry *list[3];          /* +0x20 */
    void *heap;                /* +0x2C */
    void *cip;                 /* +0x30 card picture reader */
    LlScroll scroll;           /* +0x34 */
    unsigned char pad44[0xC];
    int fpl;                   /* +0x50 own 5 MB block when the caller passes no heap */
    void *fpl_mem;             /* +0x54 */
    int pad58;
} LimitList;

typedef struct LlResFlags {    /* llres_flags 0x0880D660 */
    unsigned char ready : 1;   /* no read in flight */
    unsigned char step : 7;    /* load progress */
} LlResFlags;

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

typedef struct LlLimit {
    unsigned short id;         /* card id */
    unsigned short limit;      /* 0 forbidden, 1 limited, 2 semi-limited */
} LlLimit;

typedef struct LlSave {        /* a list found in the extra data, 0x108 bytes */
    unsigned short name[0x80]; /* list name, also given to YgSys_SetLimitationTitle */
    unsigned short count;      /* +0x100 */
    unsigned short pad102;
    LlLimit *limits;           /* +0x104 */
} LlSave;

extern LimitList ll;
extern LlLimit ll_default_limits[93];
extern LlResFlags llres_flags;
extern void *llres_cipbuf;     /* 0x0880D650 CIP reader buffer */

/* BOOT (libehsys) */
void *memset(void *, int, unsigned int);
void qsort(void *, unsigned int, unsigned int, int (*)(const void *, const void *));
int sprintf(char *, const char *, ...);
int sceKernelCreateFpl(const char *name, int part, int attr, unsigned int size, unsigned int blocks, void *opt);
int sceKernelAllocateFpl(int fpl, void **data, unsigned int *timeout);
int sceKernelFreeFpl(int fpl, void *data);
int sceKernelDeleteFpl(int fpl);
int sceKernelChangeCurrentThreadAttr(unsigned int clear, unsigned int set);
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
unsigned int YgSys_SndGetPlayingInfo(int id);
void YgSys_SndUnLoadPackAll(void);
void YgSys_SndLoadPack(int x);
void YgSys_SndPlayBGM(int id);
void YgSys_SndStopBGMAll_FadeOut(int arg);
void YgSys_SndPlaySE(int id);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
int YgFade_Draw(void **list);
void YgSys_SetLoading(int on);
GfxState *EhGe_GetInfo(void);
PadState *EhPad_Get(void);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);

/* this module */
void llres_init(void);
int llres_poll(void);
void llres_free(void);
void *llres_get(unsigned short id);
int limitlist_release(void);
void ll_build(void);
void ll_free_lists(void);
void ll_input(void);
void ll_info_update(void);
void ll_menu_update(void);

#endif
