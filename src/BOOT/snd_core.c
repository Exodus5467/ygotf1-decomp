// @range 0x08860DA4-0x088615D0
/* Sound library, object side: SAS voice allocation mask, per-channel volumes (BGM/SE/voice),
   counters over the active object list, the level meter used for lip sync, and the SAS
   effect/output setup. */
#include "psp.h"
#include "libc.h"
#include "snd.h"

typedef struct SndVoiceTab {           /* 0x08C1B054 */
    unsigned int busy;                 /* mask of SAS voices in use */
    SndVoiceSlot v[32];
} SndVoiceTab;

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

extern SndBankHdr *snd_bank;           /* 0x08C1D88C */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemMasterVolDlt;            /* 0x08C1B01C */
extern unsigned short snd_SystemVolumeBuf[3]; /* 0x08C1B028 */
extern short snd_stBgmPlayer;             /* 0x08C1B030 */
extern int snd_slot_tab[];             /* 0x08C1B034 */
extern SndVoiceTab snd_stChannelEnv;      /* 0x08C1B054 */
extern unsigned char snd_PlayerCB[];   /* 0x08C1B1D8, 0x118 per object */
extern unsigned short snd_sas_busy;    /* 0x08C1AFF4 */
extern unsigned char snd_Atrac3PlusChannelNumReq[4];  /* 0x08C1D890 */
extern short snd_EffectVolR;             /* 0x08C1D896 */
extern short snd_EffectVolL;             /* 0x08C1D898 */
extern short snd_EffectTyp;              /* 0x08C1D89A */

int sceAtracReinit(void);
void sceSasSetADSR(int v, int mask, int a, int d, int s, int r);
void sceSasSetADSRmode(int v, int mask, int a, int d, int s, int r);
void sceSasSetKeyOff(int v);
void Sndi_ParamChangeDlt16(SndFader *f, int value, int time);
void Snd_ParamPlayerChangeDlt(SndObj *o, int which, short value, int time);
int Snd_DataGetLoadPacAddress(unsigned int g);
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

int Sndi_GetNowPlayingPlayer(void)
{
    if (snd_stBgmPlayer < 0)
        return 0;
    return snd_slot_tab[snd_stBgmPlayer];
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
