/* libduelrecord: duel record screen (three tabs of counters read from the save, drawn as a scrolling
   list). Module state and the BOOT functions it calls that no shared header declares. */
#ifndef LIBDUELRECORD_H
#define LIBDUELRECORD_H

typedef struct DrecEntry {             /* one line of a tab, 16 bytes */
    unsigned short index;              /* +0x00 item index in the tab's text table */
    unsigned short number;             /* +0x02 running number of the visible items */
    unsigned char is_new : 1;          /* +0x04 bit 0: first time shown (save flag cleared on build) */
    unsigned char has_value : 1;       /*       bit 1: draws a value column */
    unsigned char flags_pad : 6;
    unsigned char pad5[3];
    unsigned int value;                /* +0x08 */
    unsigned char lines : 6;           /* +0x0C text height in font lines */
    unsigned char lines_pad : 2;
    unsigned char padd[3];
} DrecEntry;

typedef struct DuelRecordState {       /* drec 0x0880A7D0, 0x34 bytes zeroed by duelrecord_init */
    unsigned short state;              /* +0x00 0 load, 1 fade in, 2 input, 3 fade out, 4 term */
    unsigned short pad2;
    unsigned char tab : 4;             /* +0x04 current tab */
    unsigned char n_tabs : 4;          /*       tabs available (2 or 3) */
    unsigned char percent;             /* +0x05 completion */
    unsigned short scroll[3];          /* +0x06 first visible entry per tab */
    unsigned short count[3];           /* +0x0C entries per tab */
    DrecEntry *entries[3];             /* +0x14 */
    unsigned char *save;               /* +0x20 YgSys_GetDuelRecordPtr() */
    void *heap;                        /* +0x24 */
    int fpl;                           /* +0x28 own 2 MB pool when the caller passes no heap */
    void *fpl_mem;                     /* +0x2C */
    int unk30;
} DuelRecordState;

typedef struct DrecFile {              /* files inside database/duelrecord.ehp, sorted by id */
    unsigned short id;
    void *data;
    const char *name;                  /* sprintf format, %c = language letter */
} DrecFile;

typedef struct DrecPackFlags {         /* 0x0880A810 */
    unsigned char ready : 1;           /* no read in flight */
    unsigned char loads : 7;           /* completed reads */
} DrecPackFlags;

extern DuelRecordState drec;
extern void *drec_pack;                /* 0x0880A804 database/duelrecord.ehp in memory */
extern DrecPackFlags drec_pack_flags;

/* entry i of tab t, or 0 past the end */
inline DrecEntry *drec_entry(unsigned short t, int i)
{
    if (i >= drec.count[t])
        return 0;
    return &drec.entries[t][i];
}

void *drec_get_file(unsigned short id);
int drec_tab_rows(); /* K&R definition: callers pass an int, the callee truncates */
unsigned short drec_text_index(unsigned short tab, unsigned short i);

/* BOOT */
void *EhHeap_Create(void *mem, int size);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
int sceKernelFreeFpl(int fpl, void *data);
int sceKernelDeleteFpl(int fpl);
int EhFile_GetFileSize(int dir, const char *name);
int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
void EhFolder_CreateFromMemory(int slot, void *pack);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
int YgFade_Draw(void **list);
void YgSys_SetLoading(int on);
unsigned int *EhGe_GetInfo(void);
void YgSys_SndPlaySE(int id);
int YgSys_IsExtra(unsigned int bit);
int YgSys_GetNpcPairStatus(int i);
int YgSys_GetLevel(void);
int font_get_height(void);
unsigned short *YgSys_GetStrFromResource(void *table, int i);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuClearColor(void *list, unsigned int rgba);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClearDepth(void *list, int s);
void *EhPckt_GuClear(void *list, int flags);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);

#endif
