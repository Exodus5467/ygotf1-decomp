// @range 0x0885E634-0x0885F05C
// @data 0x088F03BC-0x088F0428
/* Sound library, engine side: initialization (state, lists, callbacks or heap, semaphores, SAS,
   object pool, threads), thread start, the bank file opened for direct reads, the per-frame
   pause/resume step and the frame update of every active sound (waiting for group data, 3D, start,
   fader end, stream end). */
#include "psp.h"
#include "libc.h"
#include "snd.h"

typedef struct SndCallbacks {
    int (*read)(void *name, void *buf, int size, int off);
    void *(*alloc)(int size);
    void (*free)(void *p);
    void *heap;                        /* +0x0C group data goes to this buffer instead of alloc */
    int heap_size;                     /* +0x10 size of `heap`, or of a VPL created when heap is 0 */
} SndCallbacks;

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

typedef struct SndGroup {
    int data;
    void *buf;
    int unk8;
    unsigned char state;               /* +0x0C 1 failed */
} SndGroup;

extern SndList snd_ListPlayerSeq;          /* 0x08C1AFE0 */
extern SndList snd_ListPlayerAtrac;        /* 0x08C1AFEC */
extern SndList snd_ListPlayerVag;           /* 0x08C1AFF8 */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemBGMATTDlt;        /* 0x08C1B010 */
extern SndFader snd_SystemMasterVolDlt;            /* 0x08C1B01C */
extern short snd_SystemVolumeBuf[3];         /* 0x08C1B028 */
extern SndCur snd_stBgmPlayer;            /* 0x08C1B030 */
extern int snd_SeqSemaID;                   /* 0x08C1B044 */
extern int snd_AtracDecodeSema;             /* 0x08C1B048 */
extern int snd_LoadSema;              /* 0x08C1B04C */
extern int snd_SemaID;               /* 0x08C1B050 */
extern SndVoiceTab snd_stChannelEnv;      /* 0x08C1B054 */
extern SndObj snd_PlayerCB[34];        /* 0x08C1B1D8 */
extern SndFxState snd_OutputEffectParam;              /* 0x08C1AFC8 */
extern int snd_st_3DEnv;                     /* 0x08C1D750 */
extern unsigned int snd_UsrIDBuf[32][2]; /* 0x08C1D77C */
extern int snd_PauseExPushCount;             /* 0x08C1D87C */
extern int snd_UsrID3D_Polyphony;             /* 0x08C1D880 */
extern int WaitPlayVoiceHandle;             /* 0x08C1D884 */
extern int NowPlayVoiceHandle;              /* 0x08C1D888 */
extern void *snd_bank;                 /* 0x08C1D88C */
extern unsigned char snd_Atrac3PlusChannelNumReq[4];  /* 0x08C1D890 */
extern short snd_EffectTyp;              /* 0x08C1D89A */
extern int snd_VplID;                    /* 0x08C1D89C */
extern int snd_HeapSize;              /* 0x08C1D8A0 */
extern void *snd_pHeap;                 /* 0x08C1D8A4 */
extern int snd_PackNoLim;               /* 0x08C1D8AC */
extern void *snd_FileReadStartHook;              /* 0x08C1D8B8 */
extern void *snd_HeapFreeHook;              /* 0x08C1D8BC */
extern void *snd_HeapAllocHook;             /* 0x08C1D8C0 */
extern int snd_SeqEvtID;               /* 0x08E1FD84 */
extern unsigned short snd_SystemFlag;   /* 0x08C1D894 0x2000 reads take an offset, 0x4000 3D enabled */
extern int snd_AllInFileOffset;              /* 0x08C1D8B0 */
extern int snd_AllInFileHandle;                     /* 0x08C1D8B4 psp_snddat.bin, -1 when read through the callback */

void Sndi_ParamInitDlt16(SndFader *f, short v);
void Sndi_ParamInitDlt8(SndFader8 *f, signed char v);
int Sndi_AssignHeadData(void *cfg);
void Snd_FndInitList(SndList *l, int link_off);
int sceWaveInit(void);
int sceWaveAudioSetSample(int ch, int n);
int sceWaveAudioSetVolume(int ch, int l, int r);
int sceSasInitWithGrain(int grain);
void Sndi_ChangeAtracChannel(unsigned char a, unsigned char b);
void Snd_FileInit(void);
void Snd_SetEffectTyp(int type, int a, int b);
void Sndi_RandSeed(unsigned int seed);
int Snd_ThreadMain(unsigned int args, void *argp);
int Snd_SeqThreadMain(unsigned int args, void *argp);
int sceKernelCreateVpl(const char *name, int part, int attr, int size, void *opt);
int Snd_DataGetPacNoFromID(unsigned int id);
SndGroup *Snd_DataGetPacInfo(unsigned int g);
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
    snd_st_3DEnv = 0;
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
        snd_HeapAllocHook = cb->alloc;
        snd_HeapFreeHook = cb->free;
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
    o = snd_PlayerCB;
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
