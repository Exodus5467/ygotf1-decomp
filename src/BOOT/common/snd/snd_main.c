// @range 0x0885E50C-0x088624AC
// @data 0x088F0114-0x088F0428
/* original file: common\snd\snd_main.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of snd_bank.c, snd_engine.c, snd_alloc.c, snd_play.c, snd_core.c and snd_obj.c up to Sndi_3DSoundMain: the sound system */

#include "psp.h"
#include "libc.h"
typedef struct SndEntry {              /* 8 bytes per sound id */
    unsigned char kind;                /* low nibble: kind */
    unsigned char prio;                /* low 5 bits */
    unsigned char b2, b3;
    unsigned char flags4, flags5;
    unsigned char pad[2];
} SndEntry;
typedef struct SndGroup {              /* 0x10 per group */
    int data;                          /* loaded data or 0 */
    void *buf;                         /* +0x04 buffer the data is read into */
    int unk8;
    unsigned char state;
    unsigned char pad[3];
} SndGroup;
typedef struct SndBank {               /* "SHDS" */
    unsigned int magic;
    int unk4;
    unsigned short version;
    unsigned short pad0a;
    unsigned short n_groups_a;
    unsigned short n_entries_extra;
    unsigned short n_groups_b;
    unsigned short pad12;
    SndEntry *entries;                 /* +0x14 filled by Sndi_AssignHeadData */
    SndGroup *groups;                  /* +0x18 */
    unsigned int *offsets;             /* +0x1C */
    unsigned short *base_ids;          /* +0x20 first sound id of each group */
    int pad24[4];
    unsigned char data[1];             /* +0x34 */
} SndBank;
#include "snd.h"
typedef struct SndLink {
    void *prev;
    void *next;
} SndLink;
typedef struct SndHandle {             /* 16 cached handles */
    int data;
    int key;
    unsigned short id;
    signed char flags;                 /* bit 7: used */
    unsigned char pad;
    unsigned short refs;
    unsigned short pad2;
} SndHandle;
typedef struct SndCallbacks {
    int (*read)(void *name, void *buf, int size, int off);
    void *(*alloc)(int size);
    void (*free)(void *p);
    void *heap;                        /* +0x0C group data goes to this buffer instead of alloc */
    int heap_size;                     /* +0x10 size of `heap`, or of a VPL created when heap is 0 */
} SndCallbacks;
extern short AtracFilterBuf[][16][2];     /* 0x08BF64E8 per voice */
extern unsigned char AtracOutBuf[][0x6000]; /* 0x08BF6EC0 per voice */
extern SndBank *snd_bank;                  /* 0x08C1D88C */
extern int snd_EntryNumAll;                  /* 0x08C1D8A8 */
extern int snd_PackNoLim;                   /* 0x08C1D8AC */
extern SndHandle snd_FileEnv[16];          /* 0x08C1AEC0 */
SndGroup *Snd_DataGetPacInfo(unsigned int g);
void *Snd_FndGetNextListObject(SndList *l, void *node);

unsigned short Sndi_TonePitchTbl[84] = {
    0x0001, 0x000F, 0x001F, 0x0030, 0x0043, 0x0056, 0x006A, 0x0080, 0x0096, 0x00AF, 0x00C8, 0x00E3,
    0x0100, 0x010F, 0x011F, 0x0130, 0x0143, 0x0156, 0x016A, 0x0180, 0x0196, 0x01AF, 0x01C8, 0x01E3,
    0x0200, 0x021E, 0x023F, 0x0261, 0x0285, 0x02AB, 0x02D4, 0x02FF, 0x032D, 0x035D, 0x0390, 0x03C7,
    0x0400, 0x043D, 0x047D, 0x04C2, 0x050A, 0x0557, 0x05A8, 0x05FE, 0x0659, 0x06BA, 0x0721, 0x078D,
    0x0800, 0x087A, 0x08FB, 0x0983, 0x0A14, 0x0AAE, 0x0B50, 0x0BFD, 0x0CB3, 0x0D74, 0x0E41, 0x0F1A,
    0x1000, 0x10F4, 0x11F6, 0x1307, 0x1429, 0x155C, 0x16A1, 0x17F9, 0x1966, 0x1AE9, 0x1C82, 0x1E34,
    0x2000, 0x21E7, 0x23EB, 0x260E, 0x2851, 0x2AB7, 0x2D41, 0x2FF2, 0x32CC, 0x35D1, 0x3904, 0x3C68,
};
unsigned short Sndi_DetuneTbl[256] = {
    0x0800, 0x080B, 0x0816, 0x0822, 0x082D, 0x0839, 0x0844, 0x0850, 0x085B, 0x0867, 0x0873, 0x087F,
    0x088B, 0x0897, 0x08A3, 0x08AF, 0x08BB, 0x08C7, 0x08D3, 0x08E0, 0x08EC, 0x08F9, 0x0905, 0x0912,
    0x091F, 0x092B, 0x0938, 0x0945, 0x0952, 0x095F, 0x096C, 0x097A, 0x0987, 0x0994, 0x09A2, 0x09AF,
    0x09BD, 0x09CA, 0x09D8, 0x09E6, 0x09F4, 0x0A02, 0x0A10, 0x0A1E, 0x0A2C, 0x0A3A, 0x0A48, 0x0A57,
    0x0A65, 0x0A74, 0x0A83, 0x0A91, 0x0AA0, 0x0AAF, 0x0ABE, 0x0ACD, 0x0ADC, 0x0AEB, 0x0AFB, 0x0B0A,
    0x0B1A, 0x0B29, 0x0B39, 0x0B48, 0x0B58, 0x0B68, 0x0B78, 0x0B88, 0x0B98, 0x0BA9, 0x0BB9, 0x0BC9,
    0x0BDA, 0x0BEA, 0x0BFB, 0x0C0C, 0x0C1D, 0x0C2E, 0x0C3F, 0x0C50, 0x0C61, 0x0C73, 0x0C84, 0x0C96,
    0x0CA7, 0x0CB9, 0x0CCB, 0x0CDD, 0x0CEF, 0x0D01, 0x0D13, 0x0D25, 0x0D38, 0x0D4A, 0x0D5D, 0x0D70,
    0x0D82, 0x0D95, 0x0DA8, 0x0DBC, 0x0DCF, 0x0DE2, 0x0DF6, 0x0E09, 0x0E1D, 0x0E31, 0x0E44, 0x0E58,
    0x0E6D, 0x0E81, 0x0E95, 0x0EA9, 0x0EBE, 0x0ED3, 0x0EE7, 0x0EFC, 0x0F11, 0x0F26, 0x0F3C, 0x0F51,
    0x0F66, 0x0F7C, 0x0F92, 0x0FA8, 0x0FBD, 0x0FD4, 0x0FEA, 0x1000, 0x1000, 0x1016, 0x102D, 0x1044,
    0x105A, 0x1071, 0x1088, 0x10A0, 0x10B7, 0x10CE, 0x10E6, 0x10FD, 0x1115, 0x112D, 0x1145, 0x115D,
    0x1176, 0x118E, 0x11A7, 0x11C0, 0x11D8, 0x11F1, 0x120B, 0x1224, 0x123D, 0x1257, 0x1271, 0x128A,
    0x12A4, 0x12BE, 0x12D9, 0x12F3, 0x130E, 0x1328, 0x1343, 0x135E, 0x1379, 0x1395, 0x13B0, 0x13CC,
    0x13E7, 0x1403, 0x141F, 0x143B, 0x1458, 0x1474, 0x1491, 0x14AE, 0x14CB, 0x14E8, 0x1505, 0x1523,
    0x1540, 0x155E, 0x157C, 0x159A, 0x15B8, 0x15D7, 0x15F5, 0x1614, 0x1633, 0x1652, 0x1671, 0x1691,
    0x16B0, 0x16D0, 0x16F0, 0x1710, 0x1731, 0x1751, 0x1772, 0x1793, 0x17B4, 0x17D5, 0x17F6, 0x1818,
    0x183A, 0x185C, 0x187E, 0x18A0, 0x18C2, 0x18E5, 0x1908, 0x192B, 0x194E, 0x1972, 0x1995, 0x19B9,
    0x19DD, 0x1A02, 0x1A26, 0x1A4B, 0x1A70, 0x1A95, 0x1ABA, 0x1ADF, 0x1B05, 0x1B2B, 0x1B51, 0x1B77,
    0x1B9E, 0x1BC4, 0x1BEB, 0x1C12, 0x1C3A, 0x1C61, 0x1C89, 0x1CB1, 0x1CD9, 0x1D01, 0x1D2A, 0x1D53,
    0x1D7C, 0x1DA5, 0x1DCF, 0x1DF9, 0x1E23, 0x1E4D, 0x1E77, 0x1EA2, 0x1ECD, 0x1EF8, 0x1F23, 0x1F4F,
    0x1F7B, 0x1FA7, 0x1FD3, 0x2000,
};

void Snd_InitHookParam(SndCallbacks *cb)
{
    cb->read = 0;
    cb->alloc = 0;
    cb->free = 0;
    cb->heap = 0;
    cb->heap_size = 0;
}

/* Validates the "SHDS" header (version 0x2x), resolves its tables and clears the groups. */
int Sndi_AssignHeadData(SndBank *b)
{
    SndGroup *g;
    unsigned char *p;
    int i;

    if (b->magic != 0x53444853)
        return 0;
    if ((b->version & ~0xF) != 0x20)
        return 0;
    snd_PackNoLim = b->n_groups_a + b->n_groups_b;
    snd_EntryNumAll = snd_PackNoLim + b->n_entries_extra;
    b->entries = (SndEntry *)(p = b->data);
    b->groups = (SndGroup *)(p = p + snd_EntryNumAll * 8);
    b->offsets = (unsigned int *)(p = p + snd_PackNoLim * 0x10);
    b->base_ids = (unsigned short *)(p + snd_PackNoLim * 4);
    snd_bank = b;
    i = -1;
    while (++i < snd_PackNoLim) {
        g = Snd_DataGetPacInfo(i);
        if (g != 0) {
            g->buf = 0;
            g->data = 0;
            g->state = 0;
        }
    }
    return 1;
}

typedef struct SndVoiceTab {
    unsigned int busy;                 /* mask of SAS voices in use */
    SndVoiceSlot v[32];                /* 0x08C1B058 snd_voice_slots */
} SndVoiceTab;
typedef struct SndCur {
    short slot;                        /* current slot, -1 none */
    short pad;
    SndObj *obj[4];
} SndCur;
typedef struct SndFxState {            /* 0x08C1AFC8 (SndFx in snd_out.c) */
    unsigned char type;
    unsigned char mode;
    unsigned char pad2[2];
    SndFader8 amount;                  /* +0x04 */
    int vpl;                           /* +0x0C */
    short *buf;                        /* +0x10 */
} SndFxState;
extern SndList snd_ListPlayerSeq;          /* 0x08C1AFE0 */
extern SndList snd_ListPlayerAtrac;        /* 0x08C1AFEC */
extern SndList snd_ListPlayerVag;           /* 0x08C1AFF8 */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemBGMATTDlt;        /* 0x08C1B010 */
extern SndFader snd_SystemMasterVolDlt;            /* 0x08C1B01C */
extern unsigned short snd_SystemVolumeBuf[3];         /* 0x08C1B028 */
extern SndCur snd_stBgmPlayer;            /* 0x08C1B030 */
extern int snd_SeqSemaID;                   /* 0x08C1B044 */
extern int snd_AtracDecodeSema;             /* 0x08C1B048 */
extern int snd_LoadSema;              /* 0x08C1B04C */
extern int snd_SemaID;               /* 0x08C1B050 */
extern SndVoiceTab snd_stChannelEnv;      /* 0x08C1B054 */
extern unsigned char snd_PlayerCB[];   /* 0x08C1B1D8, 34 SndObj of 0x118 bytes */
extern SndFxState snd_OutputEffectParam;              /* 0x08C1AFC8 */
extern struct Snd3D snd_st_3DEnv;            /* 0x08C1D750 (Snd3D: the 3D part below) */
extern unsigned int snd_UsrIDBuf[32][2]; /* 0x08C1D77C */
extern int snd_PauseExPushCount;             /* 0x08C1D87C */
extern int snd_UsrID3D_Polyphony;             /* 0x08C1D880 */
extern int WaitPlayVoiceHandle;             /* 0x08C1D884 */
extern int NowPlayVoiceHandle;              /* 0x08C1D888 */
extern unsigned char snd_Atrac3PlusChannelNumReq[4];  /* 0x08C1D890 */
extern short snd_EffectTyp;              /* 0x08C1D89A */
extern int snd_VplID;                    /* 0x08C1D89C */
extern int snd_HeapSize;              /* 0x08C1D8A0 */
extern void *snd_pHeap;                 /* 0x08C1D8A4 */
extern int (*snd_FileReadStartHook)(void *name, void *buf, int size, int off);  /* 0x08C1D8B8 */
extern int (*snd_HeapFreeHook)(void *p);    /* 0x08C1D8BC */
extern void *(*snd_HeapAllocHook)(int size, int align, int tag);           /* 0x08C1D8C0 */
extern int snd_SeqEvtID;               /* 0x08E1FD84 */
extern unsigned short snd_SystemFlag;   /* 0x08C1D894 0x2000 reads take an offset, 0x4000 3D enabled */
extern int snd_AllInFileOffset;              /* 0x08C1D8B0 */
extern int snd_AllInFileHandle;                     /* 0x08C1D8B4 psp_snddat.bin, -1 when read through the callback */
void Sndi_ParamInitDlt16(SndFader *f, short v);
void Sndi_ParamInitDlt8(SndFader8 *f, signed char v);
void Snd_FndInitList(SndList *l, int link_off);
int sceWaveInit(void);
int sceWaveAudioSetSample(int ch, int n);
int sceWaveAudioSetVolume(int ch, int l, int r);
int sceSasInitWithGrain(int grain);
void Sndi_ChangeAtracChannel(unsigned char a, unsigned char b);
void Snd_FileInit(void);
int Snd_SetEffectTyp(int type, int wet_l, int wet_r);
void Sndi_RandSeed(unsigned int seed);
int Snd_ThreadMain(unsigned int args, void *argp);
int Snd_SeqThreadMain(unsigned int args, void *argp);
int sceKernelCreateVpl(const char *name, int part, int attr, int size, void *opt);
int Snd_DataGetPacNoFromID(unsigned int id);
int Snd_DataGetLoadPacAddress(unsigned int g);
int Snd_Stop(unsigned int h, int fade);
void Sndi_3DSoundMain(SndObj *o);
int Sndi_PlayGo(SndObj *o);
int Snd_GetPlayPositionBGM(unsigned int h);
void Snd_ParamPlayerChangeDlt(SndObj *o, int which, short value, int time);
int sceSasSetPauseMulti(unsigned int mask, int on);
int sceIoOpenAsync(const char *path, int flags, int mode);
int sceIoWaitAsyncCB(int fd, long long *res);

/* Returns 0, or 1 bad bank header, 2 heap without size, 3 VPL, 4 semaphore, 5 sceWave, 6 SAS,
   7 thread creation, 8 thread start or event flag, 9 no read callback. The priorities are unused. */
int Snd_InitParam(void *cfg, SndCallbacks *cb, int prio, int prio2)
{
    int i;
    int j;
    SndObj *o;
    SndCur *c;
    int th;

    snd_AllInFileHandle = -1;
    snd_AllInFileOffset = 0;
    Sndi_ParamInitDlt16(&snd_SystemMasterVolDlt, 0x4000);
    Sndi_ParamInitDlt16(&snd_SystemBGMATTDlt, -0x8000);
    i = 0;
    do {
        snd_SystemVolumeBuf[i] = 0x1000;
    } while (++i < 3);
    snd_HeapAllocHook = 0;
    snd_HeapFreeHook = 0;
    snd_FileReadStartHook = 0;
    snd_pHeap = 0;
    snd_HeapSize = 0;
    snd_VplID = -1;
    snd_EffectTyp = -1;
    snd_SystemFlag = 0;
    snd_PackNoLim = 0;
    snd_PauseExPushCount = -1;
    *(int *)&snd_st_3DEnv = 0;
    snd_UsrID3D_Polyphony = 3;
    WaitPlayVoiceHandle = 0;
    NowPlayVoiceHandle = 0;
    snd_bank = 0;
    snd_Atrac3PlusChannelNumReq[1] = 4;
    snd_Atrac3PlusChannelNumReq[3] = 4;
    snd_Atrac3PlusChannelNumReq[0] = 1;
    snd_Atrac3PlusChannelNumReq[2] = 1;
    if (Sndi_AssignHeadData(cfg) == 0) {
        return 1;
    }
    Snd_FndInitList(&snd_ListPlayerAll, 8);
    Snd_FndInitList(&snd_ListPlayerVag, 0);
    Snd_FndInitList(&snd_ListPlayerAtrac, 0);
    Snd_FndInitList(&snd_ListPlayerSeq, 0);
    if (cb != 0) {
        snd_FileReadStartHook = cb->read;
        if (snd_FileReadStartHook == 0) {
            return 9;
        }
        snd_HeapAllocHook = (void *(*)(int, int, int))cb->alloc;
        snd_HeapFreeHook = (int (*)(void *))cb->free;
        snd_pHeap = cb->heap;
        snd_HeapSize = cb->heap_size;
        if (snd_pHeap != 0) {
            if (snd_HeapSize == 0) {
                return 2;
            }
            snd_HeapAllocHook = 0;
            snd_HeapFreeHook = 0;
        } else if (snd_HeapSize != 0) {
            snd_VplID = sceKernelCreateVpl("SndHeapVPL", 2, 0, snd_HeapSize, 0);
            if (snd_VplID < 0) {
                return 3;
            }
        }
    }
    snd_SemaID = sceKernelCreateSema("SndSema", 0, 1, 1, 0);
    if (snd_SemaID <= 0) {
        return 4;
    }
    snd_AtracDecodeSema = sceKernelCreateSema("SndAtracDecodeSema", 0, 1, 1, 0);
    if (snd_AtracDecodeSema <= 0) {
        return 4;
    }
    snd_LoadSema = sceKernelCreateSema("SndLoadSema", 0, 1, 1, 0);
    if (snd_LoadSema <= 0) {
        return 4;
    }
    snd_SeqSemaID = sceKernelCreateSema("SndSeqSema", 0, 1, 1, 0);
    if (snd_SeqSemaID <= 0) {
        return 4;
    }
    if (sceWaveInit() != 0) {
        return 5;
    }
    sceWaveAudioSetSample(2, 0x100);
    sceWaveAudioSetVolume(2, 0x8000, 0x8000);
    if (sceSasInitWithGrain(0x100) < 0) {
        return 6;
    }
    o = (SndObj *)snd_PlayerCB;
    for (i = 0; i < 34; i++, o++) {
        o->index = -1;
        *(int *)&o->sid = -0x101;
        o->id = -0x101;
        for (j = 0; j < 8; j++) {
            Sndi_ParamInitDlt16(&o->fade[j], 0);
        }
    }
    snd_stChannelEnv.busy = 0;
    i = 0;
    do {
        snd_stChannelEnv.v[i].obj = 0;
        snd_stChannelEnv.v[i].flags = 0;
    } while (++i < 32);
    c = &snd_stBgmPlayer;
    c->slot = -1;
    i = 0;
    do {
        c->obj[i] = 0;
    } while (++i < 4);
    for (i = 0; i < 32; i++) {
        snd_UsrIDBuf[i][0] = 0;
    }
    Sndi_ChangeAtracChannel(4, 1);
    Snd_FileInit();
    Snd_SetEffectTyp(-1, 0, 0);
    snd_OutputEffectParam.type = 0;
    snd_OutputEffectParam.vpl = -1;
    snd_OutputEffectParam.buf = 0;
    Sndi_ParamInitDlt8(&snd_OutputEffectParam.amount, 0);
    th = sceKernelCreateThread("snd_thread_main", Snd_ThreadMain, 0x10, 0x3800, 0, 0);
    if (th < 0) {
        return 7;
    }
    if (sceKernelStartThread(th, 0, 0) != 0) {
        return 8;
    }
    th = sceKernelCreateEventFlag("SndSeqEvt", 0, 0, 0);
    if (th <= 0) {
        return 8;
    }
    snd_SeqEvtID = th;
    th = sceKernelCreateThread("snd_thread_seq", Snd_SeqThreadMain, 0x11, 0x1000, 0, 0);
    if (th < 0) {
        return 7;
    }
    if (sceKernelStartThread(th, 0, 0) != 0) {
        return 8;
    }
    Sndi_RandSeed(0x55555555);
    snd_SystemFlag = 0x8000;
    return 0;
}

int Snd_Init(void *cfg, SndCallbacks *cb)
{
    return Snd_InitParam(cfg, cb, 0x10, 0x6F);
}

/* Reads go straight to `fd` (or the file named by `fd` when it is a pointer) from offset `off`. */
/* The open + wait is an inline helper of the original: its `return`s become branches to the end of the inlined
   body that mwcc does not fuse with the next test (bgezl + "b; nop", bnez + nop). */
static inline int snd_bank_open_wait(int fd)
{
    long long res;
    int r;
    int ret;

    r = sceIoOpenAsync((const char *)fd, 1, 0);
    if (r < 0) {
        return r;
    }
    ret = sceIoWaitAsyncCB(r, &res);
    if (ret == 0) {
        return (int)res;
    }
    return ret;
}

int Snd_InitUseAllInFile(int fd, int off)
{
    int r = fd;

    if (off < 0) {
        off = 0;
    } else if (fd >= 0x8000000) {
        r = snd_bank_open_wait(fd);
        if (r < 0) {
            return r;
        }
        off = 0;
    }
    snd_AllInFileHandle = r;
    snd_AllInFileOffset = off;
    snd_SystemFlag |= 0x2000;
    return r;
}

/* State 0x8 requests pause, 0x4 resume (or the reverse while 0x10 is set): ramps fader 2 and, at the
   end of the ramp, pauses the SAS voices or remembers the stream position. 1 while paused. */
int Sndi_PauseMain(SndObj *o)
{
    unsigned short st = o->state;
    unsigned int kind;
    unsigned int m;
    unsigned short v;
    SndFader *f;

    if (!(st & 0x18)) {
        return 0;
    }
    if ((st & 0x10) && !(st & 8)) {
        return 1;
    }
    kind = (o->id >> 16) & 0xF;
    if (!(st & 2)) {
        o->state |= 2;
        v = 0;
        if (!(o->state & 4)) {
            if (o->state & 0x10) {
                switch (kind) {
                case 2:
                case 1:
                    m = o->s.pos ^ o->s.atrac;
                    if (m != 0) {
                        sceSasSetPauseMulti(m, 0);
                    }
                    break;
                }
                o->state &= ~0x10;
            }
            v = 0x1000;
        }
        Snd_ParamPlayerChangeDlt(o, 2, v, o->pause_time);
    }
    f = &o->fade[2];
    if (o->fade[2].cur == o->fade[2].target) {
        if (f->count == 0) {
            if (o->state & 4) {
                switch (kind) {
                case 2:
                case 1:
                    m = o->s.pos ^ o->s.atrac;
                    if (m != 0) {
                        sceSasSetPauseMulti(m, 1);
                    }
                    break;
                case 3:
                case 4:
                    o->e8 = Snd_GetPlayPositionBGM((unsigned int)o);
                    break;
                }
                o->state |= 0x10;
            }
            o->state &= 0xFFF3;
            return 1;
        }
    }
    return 0;
}

void Snd_Main(void)
{
    unsigned int do3d = snd_SystemFlag & 0x4000;
    int i;
    SndObj *cur;
    SndStream *s;
    SndObj *o = Snd_FndGetNextListObject(&snd_ListPlayerAll, 0);
    unsigned int g;
    SndGroup *gr;
    int moving;
    SndFader *f;
    int r;

    for (;;) {
        if (o == 0) {
            break;
        }
        cur = o;
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (cur->state & 0x40) {
            continue;
        }
        if (cur->state & 0x1000) {
            g = Snd_DataGetPacNoFromID(cur->id);
            gr = Snd_DataGetPacInfo(g);
            if (gr == 0 || gr->state == 1) {
                Snd_Stop((unsigned int)cur, 0);
                continue;
            }
            if (Snd_DataGetLoadPacAddress(g) == 0) {
                continue;
            }
            cur->state &= ~0x1000;
        }
        if (cur->state & 0x800) {
            continue;
        }
        if ((cur->state & 0x200) && do3d) {
            Sndi_3DSoundMain(cur);
        }
        if (!(cur->state & 0x2000)) {
            r = Sndi_PlayGo(cur);
            if (r < 0) {
                Snd_Stop((unsigned int)cur, 0);
            } else if (r > 0) {
                cur->state |= 0x2100;
            }
            continue;
        }
        if (Sndi_PauseMain(cur)) {
            continue;
        }
        if (cur->state & 0x100) {
            f = cur->fade;
            moving = 0;
            for (i = 0; i < 8; i++, f++) {
                if (f->cur != f->target || f->count != 0) {
                    moving = 1;
                    break;
                }
            }
            if (!moving) {
                cur->state &= ~0x100;
                if (cur->state & 0x80) {
                    Snd_Stop((unsigned int)cur, 0);
                }
            }
        }
        if (cur->kind < 3) {
            if ((cur->s.pos ^ cur->s.atrac) == 0) {
                Snd_Stop((unsigned int)cur, 0);
            }
            continue;
        }
        s = &cur->s;
        if (cur->state & 0x20) {
            s->level = s->meter;
            s->sflags |= 0x10;
        }
        if (s->u.st.loop < 0 && s->u.st.end != 0 && s->pos >= s->u.st.end) {
            Snd_Stop((unsigned int)cur, 0);
        }
    }
}

typedef struct SndRandHist {           /* last pick of a sound with variants, most recent first */
    unsigned int key;                  /* pan << 16 | sound id */
    unsigned short last;               /* +0x04 random variant */
    signed char seq;                   /* +0x06 sequential variant */
    unsigned char pad7;
} SndRandHist;
typedef struct SndDesc {               /* sound descriptor (Snd_DataGetHedDatAddressFromID) */
    unsigned char pad00[8];
    int data;                          /* +0x08 offset of the stream in the group data */
    unsigned char e4, e5;              /* +0x0C */
    unsigned char pad0e[4];
    signed char vol_lo, vol_hi;        /* +0x12 random volume spread */
    signed char semi_lo, semi_hi;      /* +0x14 random semitone spread */
    signed char fine_lo, fine_hi;      /* +0x16 random fine pitch spread */
} SndDesc;
typedef struct SndTone {               /* per-voice parameters (Snd_DataGetToneDatAddressFromWaveBank) */
    signed char vol;
    unsigned char angle;
    unsigned char ar;                  /* +0x02 attack */
    unsigned char dr;                  /* +0x03 decay */
    unsigned char sr;                  /* +0x04 sustain rate, or ADSR1 when the bank is newer */
    unsigned char rr;                  /* +0x05 release */
    unsigned char sr_dir;              /* +0x06 */
    unsigned char pad7;
    unsigned char sr_mode;             /* +0x08 */
    unsigned char send;                /* +0x09 */
    unsigned char sl;                  /* +0x0A sustain level */
    unsigned char pad0b;
    unsigned char semi;                /* +0x0C transpose */
    unsigned char fine;                /* +0x0D */
} SndTone;
typedef struct SndSample {             /* Snd_DataGetVagDatAddressFromWaveBank */
    int size;
    unsigned short pitch;              /* +0x04 */
    unsigned short pad6;
    unsigned char vag[1];              /* +0x08 */
} SndSample;
extern SndVoiceSlot snd_voice_slots[32]; /* 0x08C1B058 */
int Snd_DataGetPriFromID(unsigned int id);
SndDesc *Snd_DataGetHedDatAddressFromID(unsigned int id);
unsigned char *Snd_DataGetLoadPacAddressFromID(unsigned int id);
unsigned short Snd_DataGetVolumeBase(unsigned int id);
int Snd_DataChkDataFlag(unsigned int id, int mask);
unsigned char *Snd_DataGetWaveBankDatAddress(unsigned char *grp, SndDesc *d, int i);
SndSample *Snd_DataGetVagDatAddressFromWaveBank(unsigned char *grp, unsigned char *p);
unsigned char *Snd_DataGetToneDatAddressFromWaveBank(unsigned char *grp, unsigned char *p);
void Sndi_InitAtracWork(SndObj *o);
int Sndi_GetLimRand(int n);
void Sndi_BgmAtt(void);
int sceSasSetKeyOff(int v);
int sceSasSetVoice(int v, void *vag, int size, int loop);
int sceSasSetPitch(int v, int pitch);
int sceSasSetVolume(int v, int l, int r, int el, int er);
int sceSasSetSimpleADSR(int v, int adsr1, int adsr2);
int sceAtracSetDataAndGetID(void *buf, int size);
int sceAtracGetMaxSample(int id, int *n);
int sceAtracGetSoundSample(int id, int *end, int *loop_start, int *loop_end);
int sceAtracSetLoopNum(int id, int n);

/* Moves the history entry of (id, pan) to the front, or a fresh one (oldest dropped) when absent. */
SndRandHist *Sndi_SetGetFreeUsrIDBuf(unsigned int id, int pan)
{
    SndRandHist e;
    unsigned int key = pan << 16 | (id & 0xFFFF);
    int j = -1;
    SndRandHist *h = (SndRandHist *)snd_UsrIDBuf;
    int i;

    for (i = 0; i < 32; i++, h++) {
        if (h->key == key) {
            j = i;
            break;
        }
        if (h->key == 0) {
            j = i;
        }
    }
    if (j < 0) {
        j = 31;
        e.key = key + 1;
    } else {
        e = ((SndRandHist *)snd_UsrIDBuf)[j];
    }
    h = (SndRandHist *)snd_UsrIDBuf;
    for (i = 0; i < j; i++) {
        h[i + 1] = h[i];
    }
    h[0] = e;
    if (h[0].key != key) {
        h[0].seq = -1;
        h[0].key = key;
        h[0].last = 0xFFFF;
    }
    return (SndRandHist *)snd_UsrIDBuf;
}

/* `same`, or `low` when no instance of the same sound was found. Inlined by the original: its returns give the
   bltzl to the next instruction + "b end" of the SE tail. */
static inline int snd_pick(int same, int low)
{
    if (same >= 0) {
        return same;
    }
    return low;
}

/* Object slot for a new sound, <0 none. Voices (kinds 1-2) use slots 0-3 for one-shot sounds and
   4-27 for SE; BGM (4) and streams (3) use 28-33, limited by snd_Atrac3PlusChannelNumReq. An SE takes the oldest
   instance of itself when `max` are already playing, or the oldest SE of no higher priority. */
/* Old-style (K&R) definition, as in the original: callers pass `flags` unmasked (default promotion) while the body
   treats it as unsigned short; with a prototype either the callee or the caller (Sndi_Play) differs. */
int Sndi_GetPlayerIndex(id, pan, max, flags)
    unsigned int id;
    int pan;
    int max;
    unsigned short flags;
{
    int end;
    int free;
    int susp;
    unsigned int se = id & 0x100000;
    int prio;
    SndObj *o;
    int i;
    int cls;
    int avail;
    int same;
    int same_order;
    int low;
    int low_order;
    unsigned int kind;

    if (se == 0) {
        max = 1;
    }
    susp = -1;
    free = -1;
    switch ((id >> 16) & 0xF) {
    case 2:
    case 1:
        if (se != 0) {
            i = 4;
            end = 0x1C;
        } else {
            i = 0;
            end = 4;
        }
        cls = -1;
        avail = 0xFF;
        break;
    case 3:
        cls = 3;
        end = 0x22;
        avail = snd_Atrac3PlusChannelNumReq[3];
        i = 0x1C;
        break;
    case 4:
        cls = 4;
        end = 0x22;
        avail = snd_Atrac3PlusChannelNumReq[2];
        i = 0x1C;
        break;
    default:
        return susp;
    }
    prio = Snd_DataGetPriFromID(id);
    o = (SndObj *)(snd_PlayerCB + i * 0x118);
    same = -1;
    same_order = 0xFF;
    low = -1;
    low_order = 0xFF;
    for (; i < end; i++, o++) {
        if (o->index < 0) {
            free = i;
            continue;
        }
        kind = (o->id >> 16) & 0xF;
        if (cls == kind) {
            avail--;
        }
        if (se != 0 && pan != (unsigned short)o->pan_arg) {
            continue;
        }
        if (cls == kind && (o->state & 0x40)) {
            susp = i;
            continue;
        }
        if (prio < Snd_DataGetPriFromID(o->id)) {
            continue;
        }
        if (o->id == id) {
            if (o->order < same_order) {
                same_order = o->order;
                same = i;
            }
            max--;
        }
        if (se == (o->id & 0x100000) && o->order < low_order) {
            if (o->order < low_order) {
                low_order = o->order;
                low = i;
            }
        }
    }
    if (flags & 0x4000) {
        return susp;
    }
    if (se == 0) {
        if ((flags & 0x8000) && susp >= 0) {
            return susp;
        }
        if (avail <= 0 && !(flags & 0x8000)) {
            return -1;
        }
        return free;
    }
    if (free < 0) {
        return snd_pick(same, low);
    }
    if (avail <= 0) {
        return snd_pick(same, low);
    }
    if (max <= 0) {
        return same;
    }
    return free;
}

/* Starts the SAS voices of `o` (kinds 1-2, one per bit of the voice mask) or its Atrac stream
   (kinds 3-4). Returns 1, -1 on bad data, 0 when no Atrac id is free. */
int Sndi_PlayGo(SndObj *o)
{
    unsigned int id;
    SndDesc *d;
    unsigned char *grp;
    int loop;
    unsigned int mask;
    int at;
    unsigned char *p;
    unsigned char *e;
    int n;
    SndSample *smp;
    SndTone *t;
    int x;
    int a1;
    int a2;
    int *hdr;
    SndVoiceSlot *slot;
    SndStream *s;
    int v;
    int max;

    id = o->id;
    d = Snd_DataGetHedDatAddressFromID(id);
    grp = Snd_DataGetLoadPacAddressFromID(id);
    if (grp == 0 || d == 0) {
        return -1;
    }
    o->volA0 = Snd_DataGetVolumeBase(id);
    loop = 0;
    if (Snd_DataChkDataFlag(id, 0x80)) {
        loop = 1;
    }
    switch ((id >> 16) & 0xF) {
    case 2:
    case 1:
        mask = o->s.pos;
        slot = snd_voice_slots;
        n = 0;
        p = Snd_DataGetWaveBankDatAddress(grp, d, 0);
        for (v = 0; mask != 0; mask >>= 1, v++, slot++) {
            int pitch;

            if (!(mask & 1)) {
                continue;
            }
            sceSasSetKeyOff(v);
            smp = Snd_DataGetVagDatAddressFromWaveBank(grp, p);
            e = Snd_DataGetToneDatAddressFromWaveBank(grp, p);
            t = (SndTone *)e;
            sceSasSetVoice(v, smp->vag, smp->size, loop);
            pitch = smp->pitch;
            if (t->semi != 0) {
                pitch = pitch * Sndi_TonePitchTbl[t->semi + 60] >> 12;
            }
            x = d->semi_hi - d->semi_lo;
            if (x != 0) {
                x = d->semi_lo + Sndi_GetLimRand(x + 1) + 60;
                if (x < 0) {
                    x = 0;
                }
                if (x >= 0x54) {
                    x = 0x53;
                }
                pitch = pitch * Sndi_TonePitchTbl[x] >> 12;
            }
            x = d->fine_hi - d->fine_lo;
            if (x != 0) {
                x = d->fine_lo + Sndi_GetLimRand(x) + 0x80;
                a1 = Sndi_TonePitchTbl[t->fine + 1] - Sndi_TonePitchTbl[t->fine];
                pitch += a1 * Sndi_DetuneTbl[x] >> 12;
            }
            if (pitch <= 0) {
                pitch = 1;
            }
            if (pitch > 0x4000) {
                pitch = 0x4000;
            }
            o->volA4 = pitch;
            sceSasSetPitch(v, o->volA4);
            x = t->send * 0x1021 >> 7;
            o->s.u.v.send = x;
            if (x != 0x1000) {
                x = x * x >> 12;
            }
            o->s.u.v.b8 = x;
            o->s.u.v.send_pan = 0x40;
            sceSasSetVolume(v, 0, 0, 0, 0);
            if (((unsigned short *)snd_bank)[4] <= 0x20) {
                a1 = t->ar << 8 | (t->dr >> 3) << 4 | t->sl >> 3;
                if (t->sr_dir != 0) {
                    a1 |= 0x8000;
                }
                a2 = (0x7F - t->sr) << 6 | t->rr >> 2;
                if (t->send != 1) {
                    a2 |= 0x20;
                }
                switch (t->sr_mode) {
                case 1:
                    a2 |= 0x4000;
                    break;
                case 2:
                    a2 |= 0x2000;
                    break;
                case 3:
                    a2 |= 0xC000;
                    break;
                }
                sceSasSetSimpleADSR(v, a1, a2);
            } else {
                sceSasSetSimpleADSR(v, *(unsigned short *)&t->sr, *(unsigned short *)&t->sr_dir);
            }
            slot->obj = o;
            slot->b8 = n;
            slot->angle = t->angle;
            slot->voice = v;
            slot->pad7 = t->vol;
            x = d->vol_hi - d->vol_lo;
            if (x != 0) {
                x = t->vol + (d->vol_lo + Sndi_GetLimRand(x));
                if (x < 0) {
                    x = 0;
                }
                if (x > 0x7F) {
                    x = 0x7F;
                }
                slot->pad7 = x;
            }
            slot->flags = 0;
            p += 8;
            n++;
        }
        break;
    case 3:
    case 4:
        s = &o->s;
        hdr = (int *)(grp + *(int *)(grp + 0x14) + d->data);
        e = &d->e4;
        at = sceAtracSetDataAndGetID(hdr + 1, *hdr);
        if (at < 0) {
            return -(at != (int)0x80630003);
        }
        sceAtracGetMaxSample(at, &max);
        s->u.st.c4 = max;
        sceAtracGetSoundSample(at, &s->u.st.end, &s->u.st.loop, &s->u.st.loop2);
        s->u.st.end++;
        if (s->u.st.loop2 >= 0) {
            s->u.st.loop2++;
            if (s->u.st.loop < 0) {
                s->u.st.loop = 0;
            }
            if (s->pos > s->u.st.loop2) {
                s->pos = s->decoded = s->u.st.loop;
            }
        } else {
            s->u.st.loop = -1;
            if (s->u.st.end < s->pos) {
                s->pos = s->decoded = s->u.st.end;
            }
        }
        sceAtracSetLoopNum(at, -1);
        s->e4 = e[0];
        s->e5 = e[1];
        s->atrac = at;
        *(int **)(o->pad00 + 0x10) = hdr + 1;
        Sndi_InitAtracWork(o);
        break;
    default:
        return -1;
    }
    o->fade[5].cur = 0;
    o->fade[5].count = o->fade_in;
    Sndi_BgmAtt();
    return 1;
}

int Snd_DataGetAtt(unsigned int id);
int Snd_DataGetChannelFromID(unsigned int id);
int Snd_DataGetPlayNumFromID(unsigned int id);
int Snd_FndIsEntryListObject(SndList *l, void *node);
void Snd_FndAppendListObject(SndList *l, void *node);
void Snd_FndRemoveListObject(SndList *l, void *node);
unsigned int Sndi_CnvSndID(unsigned int id);
unsigned int Snd_GetFreeVagChannelBit(int n);
void Sndi_OpenVagChannelBit(unsigned int mask, int obj);
void Sndi_CloseVagChannelIndex(int v, int reset);
SndObj *Sndi_GetNowPlayingPlayer(void);
unsigned int Sndi_PlayerToHandle(SndObj *o);
SndObj *Sndi_CnvHandleToPlayerComp(unsigned int h);
void Sndi_RemakeReqHistNo(SndObj *o, int add);
void Sndi_MakeBGMChannelCond(void);
void *Sndi_LoadPackDataParam(unsigned int g, void *buf, void *name, unsigned int limit);
int Sndi_UnLoadPackData(unsigned int g, int free);
void Sndi_ParamChangeDlt16(SndFader *f, short value, int time);
int sceAtracReleaseAtracID(int id);
unsigned int Sndi_Play(unsigned int id, void *name, int fade, unsigned int flags, int pan);
int Sndi_Stop(unsigned int h, int fade);
int Snd_PlayBGM_S(unsigned int id, void *name, int fade_in, int fade_out, unsigned int flags);
void Snd_PlayVOICE(unsigned int id, int fade, unsigned int flags);
/* Milliseconds -> fader ticks of 5.8 ms; <0 is the default 0x56. */
#define MS_TICKS(ms) ((ms) < 0 ? 0x56 : (ms) * 10 / 58)

void Sndi_InitPlayerParam(SndObj *o, unsigned int id, unsigned int req)
{
    unsigned int kind;
    SndStream *s;
    int i;
    int ch;

    o->state = 0;
    o->b110 = 0;
    o->order = -1;
    o->id = id;
    *(unsigned int *)&o->sid = req;
    o->b113 = 0;
    o->volA4 = 0x1000;
    o->volA6 = 0x1000;
    o->volA0 = 0;
    kind = (id >> 16) & 0xF;
    o->kind = kind;
    o->volA2 = 0;
    o->frames = 0;
    o->on_end = 0;
    for (i = 5; i >= 0; i--) {
        Sndi_ParamInitDlt16(&o->fade[i], 0x1000);
    }
    ch = 0;
    if (id & 0x100000) {
        ch = 1;
        if (id & 0x200000) {
            ch = 2;
        }
    }
    Sndi_ParamInitDlt16(&o->fade[0], snd_SystemVolumeBuf[ch]);
    Sndi_ParamInitDlt16(&o->fade[6], 0x40);
    Sndi_ParamInitDlt16(&o->fade[7], 0x1000);
    o->fade_in = 0;
    o->fade_out = 0;
    switch (kind) {
    case 0:
        o->s.u.v.b4 = 0;
        break;
    case 2:
    case 1:
        o->s.atrac = 0;
        o->s.pos = 0;
        o->s.u.v.send = 0;
        o->s.u.v.b4 = 0;
        break;
    case 3:
    case 4:
        s = &o->s;
        s->atrac = -1;
        s->decoded = 0;
        s->pos = 0;
        s->u.st.end = 0;
        s->u.st.loop2 = -1;
        s->u.st.loop = -1;
        s->u.st.c4 = 0;
        s->u.st.start = 0;
        s->e7 = 0;
        s->e6 = 0;
        Sndi_ParamInitDlt8(&s->fade8, 0);
        s->e5 = 0;
        s->e4 = 0;
        s->sflags = 0;
        break;
    default:
        return;
    }
}


/* Puts `o` in the active list and the list of its kind as pool slot `idx`. */
void Sndi_AppendListPlayer(SndObj *o, int idx)
{
    if (Snd_FndIsEntryListObject(&snd_ListPlayerAll, o) == 0) {
        switch (o->kind) {
        case 0:
            Snd_FndAppendListObject(&snd_ListPlayerSeq, o);
            break;
        case 2:
        case 1:
            Snd_FndAppendListObject(&snd_ListPlayerVag, o);
            break;
        case 3:
        case 4:
            Snd_FndAppendListObject(&snd_ListPlayerAtrac, o);
            break;
        default:
            return;
        }
        Snd_FndAppendListObject(&snd_ListPlayerAll, o);
        o->index = idx;
    }
}

void Sndi_RemoveListPlayer(SndObj *o)
{
    switch (o->kind) {
    case 0:
        Snd_FndRemoveListObject(&snd_ListPlayerSeq, o);
        break;
    case 2:
    case 1:
        Snd_FndRemoveListObject(&snd_ListPlayerVag, o);
        break;
    case 3:
    case 4:
        Snd_FndRemoveListObject(&snd_ListPlayerAtrac, o);
        break;
    default:
        return;
    }
    Snd_FndRemoveListObject(&snd_ListPlayerAll, o);
    o->index = -1;
    *(unsigned int *)&o->sid = 0xFFFFFEFF;
    o->id = 0xFFFFFEFF;
    o->state = 0;
}

/* Starts sound `id` (handle form from Sndi_CnvSndID); `name` identifies the group read, `flags`
   0x8000 starts it suspended, 0x4000 marks a restart. Returns the object handle or 0. */
unsigned int Sndi_Play(unsigned int cur, void *name, int fade, unsigned int flags, int pan)
{
    SndObj *o;
    int data = (int)Snd_DataGetLoadPacAddressFromID(cur);
    unsigned char *d = (unsigned char *)Snd_DataGetHedDatAddressFromID(cur);
    SndRandHist *hist;
    unsigned int susp;
    unsigned int st;
    unsigned int kind;
    unsigned int v;
    unsigned int id;
    int n;
    int r;
    int idx;

    if ((cur & 0x100000) && data == 0) {
        return 0;
    }
    id = cur;
    if ((id & 0x100000) && d != 0 && (d[0x10] != 0 || d[0x11] != 0)) {
        hist = Sndi_SetGetFreeUsrIDBuf(id, pan);
        do {
            n = d[0x10];
            r = -1;
            if (n != 0) {
                r = Sndi_GetLimRand(n);
                v = (cur & 0xFFFF) + r;
                if (hist->last == v) {
                    r++;
                    v++;
                    if (r >= n) {
                        v = cur & 0xFFFF;
                        r = 0;
                    }
                }
                hist->last = v;
            }
            if (d[0x11] != 0) {
                r = hist->seq + 1;
                if (r >= d[0x11]) {
                    r = 0;
                }
                hist->seq = r;
            }
            if (r < 0) {
                break;
            }
            cur = Sndi_CnvSndID(cur + r) | 0x100000;
            d = (unsigned char *)Snd_DataGetHedDatAddressFromID(cur);
        } while (cur != id);
    }
    susp = (unsigned short)flags & 0x8000;
    st = 0x4000;
    if (susp) {
        st |= 0x40;
    }
    kind = (cur >> 16) & 0xF;
    idx = Sndi_GetPlayerIndex(cur, pan, Snd_DataGetPlayNumFromID(cur), flags);
    if (idx < 0) {
        return 0;
    }
    o = (SndObj *)(snd_PlayerCB + idx * 0x118);
    if (o->index >= 0 && !(o->state & 0x40)) {
        Sndi_Stop((unsigned int)o, 0);
        data = (int)Snd_DataGetLoadPacAddressFromID(cur);
    }
    if (data == 0 && !(cur & 0x100000) && !susp) {
        if (kind - 3 < 2) {
            if (Sndi_LoadPackDataParam(cur & 0xFFFF, 0, name, 0x4000) == 0) {
                return 0;
            }
        } else if (Sndi_LoadPackDataParam(cur & 0xFFFF, 0, name, 0) == 0) {
            return 0;
        }
        st |= 0x1400;
    }
    switch (kind) {
    case 0:
        Sndi_InitPlayerParam(o, cur, id);
        return 0;
    case 2:
    case 1:
        Sndi_InitPlayerParam(o, cur, id);
        if (!susp) {
            o->s.pos = Snd_GetFreeVagChannelBit(Snd_DataGetChannelFromID(cur));
            Sndi_OpenVagChannelBit(o->s.pos, idx);
        }
        o->state = st;
        break;
    case 3:
    case 4:
        Sndi_InitPlayerParam(o, cur, id);
        o->s.atrac = -1;
        o->state = st;
        break;
    default:
        return 0;
    }
    o->fade_in = fade;
    o->pan_arg = pan;
    sceKernelWaitSema(snd_SemaID, 1, 0);
    Sndi_AppendListPlayer(o, idx);
    Sndi_RemakeReqHistNo(o, 1);
    sceKernelSignalSema(snd_SemaID, 1);
    return idx << 16 | (cur & 0xFFFF) | 0x20000000;
}

/* Retries a start that found no free object once more as suspended. */
unsigned int Snd_PlayBGM_SS(unsigned int id, void *name, int fade, unsigned int flags)
{
    unsigned int h;

    for (;;) {
        h = Sndi_Play(id, name, fade, flags, 0);
        if (h != 0) {
            break;
        }
        if ((unsigned short)flags & 0x8000) {
            break;
        }
        flags = (unsigned short)(flags | 0x8000);
    }
    return h;
}

/* BGM in one of the 4 slots (a suspended one, else the last empty one): replaces the current BGM,
   fading it out over `fade_out` ticks, or becomes the current one when none is playing. */
int Snd_PlayBGM_S(unsigned int id, void *name, int fade_in, int fade_out, unsigned int flags)
{
    short *base = (short *)&snd_stBgmPlayer;
    SndObj *o;
    int i;
    int cur;
    short *p;
    SndObj *c;
    int slot = -1;
    unsigned int h;

    for (i = 0, p = base; i < 4; i++, p += 2) {
        o = *(SndObj **)(p + 2);
        if (o == 0) {
            slot = i;
        } else if (o->state & 0x40) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return 0;
    }
    cur = *base;
    if (cur >= 0) {
        c = ((SndObj **)(base + 2))[cur];
        if (c->id == id) {
            return Sndi_PlayerToHandle(o);
        }
        h = Snd_PlayBGM_SS(id, name, fade_in, flags & 0xFFFF);
        if (h == 0) {
            return 0;
        }
        o = Sndi_CnvHandleToPlayerComp(h);
        Sndi_Stop((unsigned int)c, fade_out);
        ((SndObj **)(base + 2))[slot] = o;
        Sndi_MakeBGMChannelCond();
        return h;
    }
    h = Snd_PlayBGM_SS(id, name, fade_in, flags & 0xFFFF);
    if (cur < 0 && h != 0) {
        o = Sndi_CnvHandleToPlayerComp(h);
        if (!(o->state & 0x40)) {
            *(SndObj **)(base + 2) = o;
            *base = 0;
        }
        Sndi_MakeBGMChannelCond();
    }
    return h;
}

void Snd_PlayBGM(unsigned int id, void *name, int in_ms, int out_ms, unsigned int flags)
{
    int in = MS_TICKS(in_ms);
    int out = MS_TICKS(out_ms);

    Snd_PlayBGM_S(Sndi_CnvSndID(id) & ~0x100000, name, in, out, flags);
}

/* Samples played of a stream, -1 for other kinds. */
int Snd_GetPlayPositionBGM(unsigned int h)
{
    SndObj *o = Sndi_SearchPlayer(h);

    if (o == 0) {
        return -1;
    }
    if (o->kind == 3) {
    } else if (o->kind != 4) {
        return -1;
    }
    return o->s.pos - o->s.u.st.start;
}

unsigned int Snd_PlaySE(unsigned int id, int fade_ms, unsigned short pan)
{
    int t = MS_TICKS(fade_ms);
    unsigned int h = Sndi_CnvSndID(id) | 0x100000;

    return Sndi_Play(h, (void *)h, t, 0, pan);
}

/* Voice clip: a new one cuts the previous (which fades out) and waits suspended for it. */
void Snd_PlayVOICE(unsigned int id, int fade_ms, unsigned int flags)
{
    int t;
    unsigned int h;
    unsigned int r;

    if (NowPlayVoiceHandle != 0) {
        Snd_Stop(NowPlayVoiceHandle, 0x78);
        if (WaitPlayVoiceHandle != 0) {
            Snd_Stop(WaitPlayVoiceHandle, 0);
            WaitPlayVoiceHandle = 0;
        } else {
            flags = 0x8000;
        }
    }
    t = MS_TICKS(fade_ms);
    h = Sndi_CnvSndID(id) | 0x300000;
    r = Sndi_Play(h, (void *)h, t, (unsigned short)flags, 0);
    if (r != 0) {
        if (NowPlayVoiceHandle == 0) {
            NowPlayVoiceHandle = r;
            WaitPlayVoiceHandle = 0;
        }
        if (flags & 0x8000) {
            WaitPlayVoiceHandle = r;
        }
    }
}

int Snd_SetMute(unsigned int h, int vol, int time)
{
    SndObj *o = Sndi_SearchPlayer(h);

    if (o == 0) {
        return 0;
    }
    Snd_ParamPlayerChangeDlt(o, 3, (unsigned int)(vol * 0x1021) >> 7, time);
    return 1;
}

int Snd_SetMuteBGM(int vol, int time)
{
    SndObj *o = Sndi_GetNowPlayingPlayer();

    if (o == 0) {
        return 0;
    }
    Snd_ParamPlayerChangeDlt(o, 3, (unsigned int)(vol * 0x1021) >> 7, time);
    return 1;
}

/* Releases `o` at once (or after a fade of `fade` ticks): frees its group data, Atrac id or SAS
   voices and calls its release callback. */
void Sndi_StopPlayer(SndObj *o, int fade, int reset)
{
    unsigned short st = o->state;
    unsigned short sid;
    unsigned int h;
    void (*cb)(int, unsigned short);
    SndVoiceSlot *v;
    int i;

#if VERSION >= VERSION_US
    if (st & 0x1000) {
        fade = 0;
    }
#endif
    if (st & 0x40) {
        fade = 0;
    }
    if (fade != 0) {
        o->state |= 0x80;
        Snd_ParamPlayerChangeDlt(o, 1, 0, fade);
        return;
    }
    sceKernelWaitSema(snd_SemaID, 1, 0);
    sid = o->id;
    h = Sndi_PlayerToHandle(o);
    cb = o->on_end;
    if (o->state & 0x400) {
        Sndi_UnLoadPackData(o->id, 1);
    }
    switch ((o->id >> 16) & 0xF) {
    case 0:
        sceKernelWaitSema(snd_SeqSemaID, 1, 0);
        sceKernelSignalSema(snd_SeqSemaID, 1);
        break;
    case 2:
    case 1:
        if (!(st & 0x40)) {
            for (v = snd_voice_slots, i = 0; i < 32; i++, v++) {
                if (v->obj == o) {
                    Sndi_CloseVagChannelIndex(i, reset);
                }
            }
        }
        Sndi_RemakeReqHistNo(o, 0);
        Sndi_RemoveListPlayer(o);
        break;
    case 3:
    case 4:
        sceKernelWaitSema(snd_AtracDecodeSema, 1, 0);
        if (!(st & 0x40) && o->s.atrac >= 0) {
            sceAtracReleaseAtracID(o->s.atrac);
        }
        Sndi_RemakeReqHistNo(o, 0);
        Sndi_RemoveListPlayer(o);
        sceKernelSignalSema(snd_AtracDecodeSema, 1);
        break;
    }
    sceKernelSignalSema(snd_SemaID, 1);
    if (cb != 0) {
        cb(h, sid);
    }
    if (h == NowPlayVoiceHandle) {
        NowPlayVoiceHandle = 0;
    }
}

/* Lowers the BGM master by the strongest ducking level among the playing sounds. */
void Sndi_BgmAtt(void)
{
    SndObj *cur;
    int min = 0x100;
    SndObj *o = Snd_FndGetNextListObject(&snd_ListPlayerAll, 0);
    int d;

    for (;;) {
        if (o == 0) {
            break;
        }
        cur = o;
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        d = Snd_DataGetAtt(cur->id);
        if (d > 0 && d < min) {
            min = d;
        }
    }
    {
        int v = 0x1000;

        if (min < 0x100) {
            v = (0xF - min) * 0x1112 >> 4;
        }
        Sndi_ParamChangeDlt16(&snd_SystemBGMATTDlt, v, 0x96);
    }
}

int Sndi_Stop(unsigned int h, int fade)
{
    SndObj *o = Sndi_SearchPlayer(h);

    if (o == 0) {
        return 0;
    }
    Sndi_PlayerToHandle(o);
    Sndi_StopPlayer(o, fade, 1);
    Sndi_BgmAtt();
    return 1;
}

/* Stops `h`; when it was released, resumes the suspended BGM and voice clips. */
int Snd_Stop(unsigned int h, int fade)
{
    SndObj *o = Sndi_SearchPlayer(h);
    unsigned int id;
    int i;
    short *p;
    SndObj *s;
    SndObj *next;

    if (o == 0) {
        return 0;
    }
    id = o->id;
    if (Sndi_Stop(h, fade) == 0) {
        return 0;
    }
    if (o->index >= 0) {
        return 1;
    }
    Sndi_MakeBGMChannelCond();
    if (snd_Atrac3PlusChannelNumReq[3] != snd_Atrac3PlusChannelNumReq[1] || snd_Atrac3PlusChannelNumReq[2] != snd_Atrac3PlusChannelNumReq[0]) {
        Sndi_ChangeAtracChannel(snd_Atrac3PlusChannelNumReq[1], snd_Atrac3PlusChannelNumReq[0]);
    }
    if (!(id & 0x100000)) {
        for (p = (short *)&snd_stBgmPlayer, i = 0; i < 4; i++, p += 2) {
            s = *(SndObj **)(p + 2);
            if (s != 0 && (s->state & 0x40)) {
                Snd_PlayBGM_S(s->id, s->name, s->fade_in, s->fade_out, 0x4000);
            }
        }
    }
    if ((id & 0x300000) == 0x300000) {
        next = Snd_FndGetNextListObject(&snd_ListPlayerAll, 0);
        for (;;) {
            if (next == 0) {
                break;
            }
            s = next;
            next = Snd_FndGetNextListObject(&snd_ListPlayerAll, next);
            if ((s->state & 0x40) && (s->id & 0x300000) == 0x300000) {
                Snd_PlayVOICE(s->id & 0xFFFF, 0, 0x4000);
            }
        }
    }
    return 1;
}

int Snd_StopPackNo(int g, int fade)
{
    SndObj *cur;
    SndObj *o = Snd_FndGetNextListObject(&snd_ListPlayerAll, 0);

    for (;;) {
        if (o == 0) {
            break;
        }
        cur = o;
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (g == Snd_DataGetPacNoFromID(cur->id)) {
            Snd_Stop((unsigned int)cur, fade);
        }
    }
    return 1;
}

/* -0x109 SE of channel 1 only, -0x108 voices, -0x107 SE, -0x106 BGM, -0x105 everything. */
/* Shape that matches (round 33): the masked value in a variable assigned INSIDE the comma condition; with the
   direct expression (or `(id = ...) == val`) mwcc puts `val` as the first operand of the bne. */
int Snd_StopAll(unsigned int cmd, int fade)
{
    unsigned int val;
    unsigned int mask;
    SndObj *cur;
    SndObj *o;
    unsigned int id;

    if (cmd < 0xFFFFFEF0) {
        return 0;
    }
    if (cmd >= 0xFFFFFF00) {
        return 0;
    }
    val = -1;
    mask = 0x300000;
    switch (cmd) {
    case 0xFFFFFEFB:
        break;
    case 0xFFFFFEFA:
        val = 0;
        break;
    case 0xFFFFFEF9:
        val = 0x100000;
        break;
    case 0xFFFFFEF8:
        val = 0x300000;
        break;
    case 0xFFFFFEF7:
        mask = 0x100000;
        val = 0x100000;
        break;
    default:
        return 0;
    }
    o = Snd_FndGetNextListObject(&snd_ListPlayerAll, 0);
    for (;;) {
        if (o == 0) {
            break;
        }
        cur = o;
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if ((int)val < 0 || (id = cur->id & mask, id == val)) {
            Snd_Stop((unsigned int)cur, fade);
        }
    }
    return 1;
}

typedef struct SndVoiceRec {           /* the slot table walked from &snd_stChannelEnv: record i's obj is at +4 */
    unsigned int prev;
    SndObj *obj;
    unsigned char b8;
    unsigned char flags;
    unsigned char pad[2];
} SndVoiceRec;
typedef struct SndBankHdr {
    unsigned char pad[0x20];
    unsigned short *base_ids;
} SndBankHdr;
extern int snd_slot_tab[];             /* 0x08C1B034 */
extern unsigned short snd_sas_busy;    /* 0x08C1AFF4 */
extern short snd_EffectVolR;             /* 0x08C1D896 */
extern short snd_EffectVolL;             /* 0x08C1D898 */
int sceAtracReinit(void);
void sceSasSetADSR(int v, int mask, int a, int d, int s, int r);
void sceSasSetADSRmode(int v, int mask, int a, int d, int s, int r);
void sceSasSetEffectVolume(int l, int r);
void sceSasSetEffect(int l, int r);
int sceSasSetEffectType(int type);

/* Bit mask of `n` free SAS voices, 0 when there are not enough. */
unsigned int Snd_GetFreeVagChannelBit(int n)
{
    unsigned int free = ~snd_stChannelEnv.busy;
    unsigned int bit = 1;
    unsigned int mask = 0;

    while (free != 0) {
        if (free & 1) {
            n--;
            mask |= bit;
            if (n <= 0)
                return mask;
        }
        free >>= 1;
        bit <<= 1;
    }
    return 0;
}

void Sndi_OpenVagChannelBit(unsigned int mask, int obj)
{
    SndVoiceRec *s;

    snd_stChannelEnv.busy |= mask;
    if (mask == 0)
        return;
    s = (SndVoiceRec *)&snd_stChannelEnv;
    do {
        if (mask & 1) {
            s->obj = (SndObj *)(snd_PlayerCB + obj * 0x118);
            s->b8 = 0;
            s->flags = 0;
        }
        mask >>= 1;
        s = (SndVoiceRec *)((unsigned char *)s + 12);
    } while (mask != 0);
}

void Sndi_CloseVagChannelBit(unsigned int mask, int reset)
{
    SndVoiceRec *s;
    int v;

    snd_stChannelEnv.busy &= ~mask;
    v = 0;
    if (mask == 0)
        return;
    s = (SndVoiceRec *)&snd_stChannelEnv;
    do {
        if (mask & 1) {
            if (reset) {
                sceSasSetADSR(v, 8, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF);
                sceSasSetADSRmode(v, 8, 1, 1, 1, 1);
            }
            sceSasSetKeyOff(v);
            s->obj = 0;
        }
        mask >>= 1;
        s++;
        v++;
    } while (mask != 0);
}

void Sndi_CloseVagChannelIndex(int v, int reset)
{
    unsigned int mask = -1;
    if (v >= 0)
        mask = 1 << v;
    Sndi_CloseVagChannelBit(mask, reset);
}

SndObj *Sndi_GetNowPlayingPlayer(void)
{
    if (snd_stBgmPlayer.slot < 0)
        return 0;
    return (SndObj *)snd_slot_tab[snd_stBgmPlayer.slot];
}

/* 0 stopped, 1 playing, 0x20 loaded; | 4 looping, | 2 paused. */
unsigned int Snd_GetPlayingInfo(int handle)
{
    SndObj *o;
    unsigned short st;
    unsigned int r = 0;

    o = Sndi_SearchPlayer(handle);
    if (o != 0 && o->index >= 0) {
        st = o->state;
        if (st & 0x2000)
            r |= 1;
        else
            r = 0x20;
        if (st & 0x80)
            r |= 4;
        if (st & 0x1000)
            r |= 2;
    }
    return r;
}

int Snd_IsPlaying(int handle)
{
    return Snd_GetPlayingInfo(handle) != 0;
}

int Snd_GetPlayingNumBGM(void)
{
    int n = 0;
    SndObj *o = 0;

    for (;;) {
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (o == 0)
            break;
        if ((o->id & 0x100000) == 0)
            n++;
    }
    return n;
}

int Snd_GetPlayingNumSE(void)
{
    int n = 0;
    SndObj *o = 0;

    for (;;) {
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (o == 0)
            break;
        if (o->id & 0x100000)
            n++;
    }
    return n;
}

int Snd_GetAssignData(unsigned int g)
{
    return Snd_DataGetLoadPacAddress(g);
}

int Snd_GetTopSndIDInsidePacFromPacID(int obj)
{
    return snd_bank->base_ids[obj];
}

/* Arms the level meter of a streamed sound (kind 3/4); returns its current level, -1 if none. */
int Snd_GetAtracWaveVolume(int handle)
{
    SndObj *o = Sndi_SearchPlayer(handle);
    SndStream *s;
    int st;
    short t;

    if (o == 0)
        return -1;
    switch ((o->id >> 16) & 0xF) {
    case 4:
    case 3:
        break;
    default:
        return -1;
    }
    st = o->state;
    if ((st & 0x2000) == 0)
        return 0;
    s = &o->s;
    if ((st & 0x20) == 0) {
        s->sflags |= 0x10;
        s->level = 0;
        t = s->meter = 0;
        s->acc = 0;
        s->shown = 0;
        s->peak = 0;
        s->tick = t;
        s->step = 0;
        o->state |= 0x20;
        return 0;
    }
    return s->level;
}

/* Smoothed mouth level for lip sync, advanced by `dt` ticks. */
int Snd_GetAtracWaveVolumeVoice(int handle, signed char dt)
{
    SndObj *o = Sndi_SearchPlayer(handle);
    SndStream *s;
    int v;

    if (o == 0)
        return -1;
    if (Snd_GetAtracWaveVolume((int)o) < 0) /* the object itself as the handle, as the original */
        return -1;
    if ((o->state & 0x20) == 0)
        return 0;
    v = (int)(o->s.level << 12) >> 14;
    s = &o->s;
    if (v >= 0x1000) {
        v = 0x1000;
    } else {
        v = 0x1000 - v;
        v = 0x1000 - (v * v >> 12);
    }
    if (s->peak >= 0x400 && v < 0x200)
        v = 0;
    if (v < 0x100) {
        if (s->peak != 0 || s->tick >= 4)
            s->tick = 5;
        s->acc = 0;
    } else {
        s->acc = (v + (unsigned short)s->acc) >> 1;
    }
    v = dt;
    dt = s->tick + v;
    s->tick = dt;
    if (dt >= 6) {
        s->peak = *(unsigned short *)&s->acc;
        s->acc = 0;
        s->tick = 0;
        s->step = (s->peak - s->shown) >> 2;
    } else if (dt >= 4) {
        return s->peak;
    } else {
        s->shown += s->step;
    }
    return s->shown;
}


int Snd_SetSystemMasterVolume(int vol, int time)
{
    int old = snd_SystemMasterVolDlt.target << 1;
    Sndi_ParamChangeDlt16(&snd_SystemMasterVolDlt, (short)((unsigned int)(vol * 0x8103) >> 8), time);
    return old;
}

/* Volume 0..127 of channel 0 BGM, 1 SE, 2 voice; ramps every active sound of the channel. */
int Snd_SetSystemVolume(int ch, unsigned int vol, int time)
{
    int old = snd_SystemVolumeBuf[ch];
    int v;
    unsigned int match;
    SndObj *o;

    if (vol > 0x7F)
        vol = 0x7F;
    v = vol * 0x1021 >> 7;
    snd_SystemVolumeBuf[ch] = v;
    if (time >= 0) {
        match = -1;
        switch (ch) {
        case 0:
            match = 0;
            break;
        case 1:
            match = 0x100000;
            break;
        case 2:
            match = 0x300000;
            break;
        }
        o = 0;
        for (;;) {
            o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
            if (o == 0)
                break;
            if ((o->id & 0x300000) != match)
                continue;
            Snd_ParamPlayerChangeDlt(o, 0, v, time);
        }
    }
    return old;
}

void Sndi_ChangeAtracChannel(unsigned char a, unsigned char b)
{
    if (sceAtracReinit() == 0) {
        snd_Atrac3PlusChannelNumReq[3] = a;
        snd_Atrac3PlusChannelNumReq[2] = b;
    }
}

int Snd_ReqChangeAtracChannel(unsigned char a, unsigned char b)
{
    if (snd_sas_busy == 0) {
        snd_Atrac3PlusChannelNumReq[1] = a;
        snd_Atrac3PlusChannelNumReq[0] = b;
        Sndi_ChangeAtracChannel(a, b);   /* returns whatever the apply left in v0 */
    } else {
        return 1;
    }
}

/* SAS effect (reverb) type 0..; -1 selects 4. Returns the previous type. */
int Snd_SetEffectTyp(int type, int wet_l, int wet_r)
{
    int r;

    if (snd_EffectTyp < 0) {
        sceSasSetEffectVolume(0x1000, 0x1000);
        sceSasSetEffect(1, 1);
    }
    if (type < 0)
        type = 4;
    if (type == 0) {
        wet_r = 0;
        wet_l = 0;
    }
    r = sceSasSetEffectType(type);
    if (r == 0) {
        r = snd_EffectTyp;
        snd_EffectVolL = wet_l * 0x1021 >> 7;
        snd_EffectVolR = wet_r * 0x1021 >> 7;
        snd_EffectTyp = type;
        return r;
    }
    return r;
}

/* Public handle of an object: index << 16 | id, with bit 29 set. */
unsigned int Sndi_PlayerToHandle(SndObj *o)
{
    if (o == 0)
        return 0;
    return (o->index << 16 | (unsigned short)o->id) | 0x20000000;
}

#include "allegrex.h"
typedef struct SndCurve {              /* distance attenuation, 0x1C */
    float near;                        /* full volume up to here */
    float mid;
    float far;                         /* silent from here */
    unsigned short vol_mid;            /* +0x0C volume at `mid` */
    unsigned short vol_far;            /* +0x0E volume past `far` */
    int pad[3];
} SndCurve;
typedef struct Snd3D {
    SndCurve *curves;                  /* per-sound curves (Snd_DataGetGrp3D picks one), or 0 */
    SndCurve def;                      /* +0x04 */
    float doppler_speed;               /* +0x20 0 disables Doppler */
    float near_dist;                   /* +0x24 inside it the pan swings towards the centre */
    int n_curves;                      /* +0x28 */
} Snd3D;
extern float snd_ViewMatrix[16];         /* 0x08C1D710 */
extern int (*snd_FileReadStartHook)(void *name, void *buf, int size, int off);  /* 0x08C1D8B8 */
int Snd_DataGetDatTypFromID(unsigned int id);
int Snd_DataChkSysBit(unsigned int id, int mask);
int Snd_DataGetSysBit(unsigned int id);
int Snd_DataGetGrp3D(unsigned int id);
int Snd_DataGetPacSize(unsigned int g);
unsigned int Snd_DataAllInFileOffsetFromPackNo(unsigned int g);
SndHandle *Snd_FileReadWatchEntry(int id, void *key, void *data);
SndHandle *Snd_FileGetReadWatch(void *data);
void Snd_FileReadWatchFreeDirect(SndHandle *h);
void sceVfpuMatrix4Transform(float *out, float *m, float *v);
float sceVfpuScalarSqrt(float x);
float sceVfpuScalarAtan2(float y, float x);
void sceVfpuVector4NormalizeXYZ(float *out, float *v);
float sceVfpuVector4InnerProductXYZ(float *a, float *b);
void Snd_FileReadEndCallback(void *arg, int result);
void *snd_alloc(int size, int align, int tag);
int Sndi_HeapFree(void *p);
int Sndi_FileReadStart(void *name, void *buf, int size, int off);
void Sndi_SetAssignAddress(unsigned int g, int data);
int Sndi_Get3DVolRate(float dist, SndCurve *c);

/* Object of a handle (bit 29, index << 16 | sound id), 0 if the slot was reused. */
SndObj *Sndi_CnvHandleToPlayer(unsigned int h)
{
    unsigned int i;
    SndObj *o;

    if (!(h & 0x20000000)) {
        return 0;
    }
    i = (h >> 16) & 0xFF;
    o = (SndObj *)(snd_PlayerCB + i * 0x118);
    if (o->index >= 0 && o->index == i && *(unsigned short *)&o->id == (h & 0xFFFF)) {
        return o;
    }
    return 0;
}

/* Same, but a free slot still yields its object. */
SndObj *Sndi_CnvHandleToPlayerComp(unsigned int h)
{
    unsigned int i;
    SndObj *o;

    if (!(h & 0x20000000)) {
        return 0;
    }
    i = (h >> 16) & 0xFF;
    o = (SndObj *)(snd_PlayerCB + i * 0x118);
    if (o->index >= 0 && (o->index != i || *(unsigned short *)&o->id != (h & 0xFFFF))) {
        o = 0;
    }
    return o;
}

/* Sound id -> id with bit 28, the kind in bits 16-19, 0x100000 for sounds past the groups and
   0x200000 for flag 0x20. */
unsigned int Sndi_CnvSndID(unsigned int id)
{
    if (!(id & 0x10000000)) {
        id = id | Snd_DataGetDatTypFromID(id) << 16 | 0x10000000;
        if (id >= snd_PackNoLim) {
            id |= 0x100000;
        }
        if (Snd_DataChkDataFlag(id, 0x20)) {
            id |= 0x200000;
        }
    }
    return id;
}

/* Object of a handle, a sound id (the earliest started one) or an object pointer. */
SndObj *Sndi_SearchPlayer(unsigned int h)
{
    SndObj *o;
    SndObj *best;
    unsigned int id;

    if (h & 0x20000000) {
        return Sndi_CnvHandleToPlayer(h);
    }
    if (!(h & 0x10000000)) {
        if (h >= 0x8000000) {
            return (SndObj *)h;
        }
        h = Sndi_CnvSndID(h);
    }
    id = h & 0xFFFF;
    best = 0;
    o = 0;
    for (;;) {
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (o == 0) {
            break;
        }
        if (o->sid == id) {
            if (best == 0 || o->order < best->order) {
                best = o;
            }
        }
    }
    return best;
}

/* Takes `o` out of the start order of its class (SE or not) and, with `add`, puts it last. */
void Sndi_RemakeReqHistNo(SndObj *o, int add)
{
    unsigned int cls;
    int ord;
    int n;
    SndObj *p;

    if (o == 0) {
        return;
    }
    cls = o->id & 0x100000;
    ord = o->order;
    if (ord < 0) {
        ord = 0xFF;
    }
    n = 0;
    p = 0;
    for (;;) {
        p = Snd_FndGetNextListObject(&snd_ListPlayerAll, p);
        if (p == 0) {
            break;
        }
        if ((p->id & 0x100000) == cls) {
            n++;
            if (p->order >= ord) {
                p->order--;
            }
        }
    }
    if (!add) {
        o->order = -1;
    } else {
        o->order = n;
    }
}

/* Drops finished sounds from the 4 slots and makes the latest started one current. */
void Sndi_MakeBGMChannelCond(void)
{
    short *cur = (short *)&snd_stBgmPlayer;
    int best;
    int top;
    int i;
    short *p;
    SndObj *o;

    best = top = -1;
    for (i = 0, p = cur; i < 4; i++, p += 2) {
        o = *(SndObj **)(p + 2);
        if (o != 0 && !(o->state & 0x50)) {
            if (Snd_IsPlaying((int)o) == 0) {
                *(SndObj **)(p + 2) = 0;
                if (*cur == i) {
                    *cur = -1;
                }
            } else if (o->order > top) {
                best = i;
                top = o->order;
            }
        }
    }
    if (best >= 0) {
        *cur = best;
    }
}

void Sndi_SetAssignAddress(unsigned int g, int data)
{
    SndGroup *gr = Snd_DataGetPacInfo(g);

    if (gr != 0 && gr->data == 0 && (gr->state & 0x40)) {
        gr->data = data;
        if (data != 0) {
            gr->state = 0x80;
        }
    }
}

/* Starts reading group `g` into `buf` (or a buffer of its own); `name` identifies the request to
   the read callback, which ends in Snd_FileReadEndCallback. Returns the buffer or 0. */
void *Sndi_LoadPackDataParam(unsigned int g, void *buf, void *name, unsigned int limit)
{
    SndGroup *gr;
    void *data;
    unsigned char st;
    unsigned int size;
    int off;

    if (snd_bank == 0) {
        return 0;
    }
    gr = Snd_DataGetPacInfo(g);
    if (gr == 0) {
        return 0;
    }
    sceKernelWaitSema(snd_LoadSema, 1, 0);
    if ((data = (void *)Snd_DataGetLoadPacAddress(g)) != 0) {
        buf = data;
        goto done;
    }
    if (buf == 0) {
        buf = gr->buf;
        if (buf == 0) {
            buf = snd_alloc(Snd_DataGetPacSize(g), 4, g);
            if (buf == 0) {
                goto done;
            }
        }
    }
    st = gr->state;
    if (!(st & ~1)) {
        if (Snd_FileReadWatchEntry(g, buf, name) == 0) {
        fail:
            if (buf != 0) {
                if (gr->buf == 0) {
                    Sndi_HeapFree(buf);
                }
            }
            buf = 0;
        } else {
            gr->buf = buf;
            gr->state = 0x40;
            size = Snd_DataGetPacSize(g);
            off = snd_AllInFileOffset + Snd_DataAllInFileOffsetFromPackNo(g);
            if (limit != 0 && limit < size) {
                gr->state |= 0x20;
            }
            if (Sndi_FileReadStart(name, buf, size, off) != 0) {
                goto done;
            }
            Snd_FileReadEndCallback(name, -1);
            goto fail;
        }
    } else if (st & 8) {
        gr->state = st & 0xF7;
    }
done:
    sceKernelSignalSema(snd_LoadSema, 1);
    return buf;
}

int Sndi_UnLoadPackData(unsigned int g, int free)
{
    int r = 0;
    SndGroup *gr = Snd_DataGetPacInfo(g);
    void *buf;

    if (gr != 0) {
        buf = gr->buf;
        if (free) {
            if (buf != 0) {
                if (gr->state & 0x40) {
                    gr->state |= 8;
                    goto done;
                }
                Sndi_HeapFree(buf);
            } else {
                gr->state = 0;
                goto clear;
            }
        }
        gr->state = 0;
    clear:
        gr->buf = 0;
        gr->data = 0;
    done:
        r = 1;
    }
    return r;
}

int Snd_UnLoadPackData(unsigned int g, int free)
{
    int r;

    Snd_StopPackNo(g, 0);
    sceKernelWaitSema(snd_LoadSema, 1, 0);
    r = Sndi_UnLoadPackData(g, free);
    sceKernelSignalSema(snd_LoadSema, 1);
    return r;
}

/* -0x107 groups of the second set, -0x106 the first set, -0x105 all. */
int Snd_UnLoadPackDataAll(int which, int free)
{
    unsigned int i;
    unsigned int n;

    switch (which) {
    case -0x105:
        i = 0;
        n = snd_PackNoLim;
        break;
    case -0x106:
        i = 0;
        n = snd_bank->n_groups_a;
        break;
    case -0x107:
        i = snd_bank->n_groups_a;
        n = snd_PackNoLim;
        break;
    default:
        return 0;
    }
    for (; (int)i < (int)n; i++) {
        Snd_UnLoadPackData(i, free);
    }
    return 1;
}

/* Read callback result: 0 done, -1 failed to start, -2 failed. */
void Snd_FileReadEndCallback(void *name, int result)
{
    SndHandle *h;
    SndGroup *gr;
    int data;
    int unload;

    sceKernelWaitSema(snd_LoadSema, 1, 0);
    h = Snd_FileGetReadWatch(name);
    if (h != 0) {
        gr = Snd_DataGetPacInfo(h->id);
        data = 0;
        switch (result) {
        case -2:
        case -1:
            goto shared;
        case 0:
            data = h->key;
        shared:
            unload = gr->state & 8;
            break;
        default:
            goto out;
        }
        Sndi_SetAssignAddress(h->id, data);
        Snd_FileReadWatchFreeDirect(h);
        if (gr != 0) {
            if (unload && data != 0) {
                Sndi_UnLoadPackData(h->id, 1);
            }
            if (result != 0) {
                gr->state = 1;
            }
        }
    }
out:
    sceKernelSignalSema(snd_LoadSema, 1);
}

void *snd_alloc(int size, int align, int tag)
{
    void *p;

    if (snd_VplID >= 0) {
        if (sceKernelTryAllocateVpl(snd_VplID, size, &p) != 0) {
            return 0;
        }
        return p;
    }
    if (snd_HeapAllocHook == 0) {
        return 0;
    }
    return snd_HeapAllocHook(size, align, tag);
}

int Sndi_HeapFree(void *p)
{
    int r;

    if (snd_VplID >= 0) {
        r = sceKernelFreeVpl(snd_VplID, p) == 0;
    } else if (snd_HeapFreeHook == 0) {
        r = 0;
    } else {
        r = snd_HeapFreeHook(p);
    }
    return r;
}

int Sndi_FileReadStart(void *name, void *buf, int size, int off)
{
    if (snd_FileReadStartHook != 0) {
        if (off < 0) {
            off = 0;
        }
        if (!(snd_SystemFlag & 0x2000)) {
            off = -1;
        }
        if (snd_FileReadStartHook(name, buf, size, off) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Volume (0x1000 = full) at distance `dist`: full up to near, linear to vol_mid at mid, then to
   vol_far at far. */
int Sndi_Get3DVolRate(float dist, SndCurve *c)
{
    int base;
    int v = 0x1000;

    if (dist > c->near) {
        base = c->vol_far;
        v = base;
        if (dist < c->far) {
            if (dist < c->mid) {
                base = c->vol_mid;
                v = (0x1000 - base) * (c->mid - dist) / (c->mid - c->near);
                if (v < 0) {
                    v = -v;
                }
                v = v + base;
            } else if (c->mid != c->far) {
                v = (c->vol_mid - base) * (c->far - dist) / (c->far - c->mid);
                if (v < 0) {
                    v = -v;
                }
                v = v + base;
            }
        }
    }
    return v;
}

/* 3D: distance volume (fader 5), pan from the angle (6) and Doppler pitch (7) of a positioned sound. */
void Sndi_3DSoundMain(SndObj *o)
{
    Snd3D *g = &snd_st_3DEnv;
    SndCurve *c;
    int pitch;
    unsigned int flags;
    unsigned short pf;
    SndPos *p;
    float *pv;
    int vol;
    int k;
    int pan;
    float dist;
    float ang;
    float near;
    float sp;
    float in[4];
    float d[4];
    float v[4];
    float dir[4];
    float n[4];

    c = &snd_st_3DEnv.def;
    if (g->curves != 0) {
        c = g->curves;
        k = Snd_DataGetGrp3D(o->id);
        if (k > 0) {
            if (k >= g->n_curves) {
                k = 0;
            }
            c += k;
        }
    }
    flags = Snd_DataGetSysBit(o->id);
    d[3] = 0.0f;
    pf = o->p3d.flags;
    p = &o->p3d;
    vol = -1;
    pitch = 0x1000;
    if (pf & 0x40) {
        if (!(pf & 0x80)) {
            p->flags = pf | 0x80;
            vol = 0;
        } else {
            d[0] = p->src[0] - p->pos[0];
            d[1] = p->src[1] - p->pos[1];
            d[2] = p->src[2] - p->pos[2];
            d[3] = 1.0f;
        }
        p->pos[0] = p->src[0];
        p->pos[1] = p->src[1];
        p->pos[2] = p->src[2];
    }
    if (p->flags & 0x20) {
        pv = v;
        v[0] = p->pos[0];
        v[1] = p->pos[1];
        v[2] = p->pos[2];
        v[3] = 1.0f;
    } else {
        in[0] = p->pos[0];
        in[1] = p->pos[1];
        in[2] = p->pos[2];
        in[3] = 1.0f;
        pv = v; /* after the 1.0f: the original materializes the constant before &v */
        sceVfpuMatrix4Transform(pv, snd_ViewMatrix, in);
    }
    dist = sceVfpuScalarSqrt(pv[2] * pv[2] + (pv[0] * pv[0] + pv[1] * pv[1]));
    ang = sceVfpuScalarAtan2(pv[2], pv[0]);
    if (!(flags & 8) && d[3] != 0.0f && g->doppler_speed != 0.0f) {
        sp = sceVfpuScalarSqrt(d[2] * d[2] + (d[0] * d[0] + d[1] * d[1]));
        sp = sp / g->doppler_speed;
        dir[0] = v[0] / dist;
        dir[1] = v[1] / dist;
        dir[2] = v[2] / dist;
        dir[3] = 1.0f / dist;
        sceVfpuVector4NormalizeXYZ(n, d);
        {
            float k = sceVfpuVector4InnerProductXYZ(dir, n) * 4096.0f; /* block-scope local: the product stays the 1st operand of the mul.s */
            pitch = -(int)(k * sp);
        }
        if (pitch > 0x1000) {
            pitch = 0x2000;
        } else {
            pitch += 0x1000;
            if (pitch < -1) {
                pitch = 1;
                vol = 0;
            }
        }
    }
    if (vol < 0) {
        vol = Sndi_Get3DVolRate(dist, c);
    }
    if (ang < 0.0f) {
        ang = -ang;
    }
    near = g->near_dist;
    if (dist < near && ((o->id >> 16) & 0xF) - 1 > 1) {
        ang = ang + (float)(1.5707963705062866 - ang) * (near - dist) / near;
    }
    pan = 128.0 * (3.1415927f - ang) / 3.1415927410125732;
    if (pan >= 0x80) {
        pan = 0x7F;
    }
    if (!(flags & 2)) {
        Snd_ParamPlayerChangeDlt(o, 5, (short)vol, 0);
    }
    if (!(flags & 4)) {
        Snd_ParamPlayerChangeDlt(o, 6, (short)pan, 0);
    }
    if (!(flags & 8)) {
        Snd_ParamPlayerChangeDlt(o, 7, (short)pitch, 0);
    }
}
