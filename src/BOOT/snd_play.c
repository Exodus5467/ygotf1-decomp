// @range 0x0885FAA8-0x08860DA4
/* Sound library, playback: object reset, attaching to the per-kind lists, starting a sound (random
   or sequential variants, group data loading, SAS voices), the BGM slots (a new BGM suspends the
   current one, which resumes when it ends), voice clips, stopping with fade-out and the release
   callback, BGM ducking, and stopping by group or class. */
#include "psp.h"
#include "libc.h"
#include "snd.h"

typedef struct SndRandHist {           /* last pick of a sound with variants */
    int unk0;
    unsigned short last;               /* +0x04 random variant */
    signed char seq;                   /* +0x06 sequential variant */
} SndRandHist;

extern SndList snd_ListPlayerSeq;          /* 0x08C1AFE0 kind 0 */
extern SndList snd_ListPlayerAtrac;        /* 0x08C1AFEC kinds 3-4 */
extern SndList snd_ListPlayerVag;           /* 0x08C1AFF8 kinds 1-2 */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemBGMATTDlt;        /* 0x08C1B010 */
extern short snd_SystemVolumeBuf[3];         /* 0x08C1B028 */
extern short snd_stBgmPlayer;             /* 0x08C1B030, followed by the 4 slot objects */
extern int snd_SeqSemaID;                   /* 0x08C1B044 */
extern int snd_AtracDecodeSema;             /* 0x08C1B048 */
extern int snd_SemaID;               /* 0x08C1B050 */
extern SndVoiceSlot snd_voice_slots[32]; /* 0x08C1B058 */
extern unsigned char snd_PlayerCB[];   /* 0x08C1B1D8, 0x118 per object */
extern int WaitPlayVoiceHandle;             /* 0x08C1D884 */
extern int NowPlayVoiceHandle;              /* 0x08C1D888 */
extern unsigned char snd_Atrac3PlusChannelNumReq[4];  /* 0x08C1D890 */

int Snd_DataGetPacNoFromID(unsigned int id);
int Snd_DataGetLoadPacAddressFromID(unsigned int id);
unsigned char *Snd_DataGetHedDatAddressFromID(unsigned int id);
int Snd_DataGetAtt(unsigned int id);
int Snd_DataGetChannelFromID(unsigned int id);
int Snd_DataGetPlayNumFromID(unsigned int id);
int Snd_FndIsEntryListObject(SndList *l, void *node);
void Snd_FndAppendListObject(SndList *l, void *node);
void Snd_FndRemoveListObject(SndList *l, void *node);
SndRandHist *Sndi_SetGetFreeUsrIDBuf(unsigned int id, int pan);
int Sndi_GetPlayerIndex(unsigned int id, int pan, int b2, unsigned int flags);
int Sndi_GetLimRand(int n);
unsigned int Sndi_CnvSndID(unsigned int id);
unsigned int Snd_GetFreeVagChannelBit(int n);
void Sndi_OpenVagChannelBit(unsigned int mask, int obj);
void Sndi_CloseVagChannelIndex(int v, int reset);
SndObj *Sndi_GetNowPlayingPlayer(void);
void Sndi_ChangeAtracChannel(unsigned char a, unsigned char b);
unsigned int Sndi_PlayerToHandle(SndObj *o);
SndObj *Sndi_CnvHandleToPlayerComp(unsigned int h);
void Sndi_RemakeReqHistNo(SndObj *o, int add);
void Sndi_MakeBGMChannelCond(void);
void *Sndi_LoadPackDataParam(unsigned int g, void *buf, void *name, unsigned int limit);
int Sndi_UnLoadPackData(unsigned int g, int free);
void Sndi_ParamInitDlt16(SndFader *f, short v);
void Sndi_ParamInitDlt8(SndFader8 *f, signed char v);
void Sndi_ParamChangeDlt16(SndFader *f, short value, int time);
void Snd_ParamPlayerChangeDlt(SndObj *o, int which, short value, int time);
int sceAtracReleaseAtracID(int id);
unsigned int Sndi_Play(unsigned int id, void *name, int fade, unsigned int flags, int pan);
int Sndi_Stop(unsigned int h, int fade);
int Snd_Stop(unsigned int h, int fade);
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
    int data = Snd_DataGetLoadPacAddressFromID(cur);
    unsigned char *d = Snd_DataGetHedDatAddressFromID(cur);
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
            d = Snd_DataGetHedDatAddressFromID(cur);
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
        data = Snd_DataGetLoadPacAddressFromID(cur);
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
    short *base = &snd_stBgmPlayer;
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
        for (p = &snd_stBgmPlayer, i = 0; i < 4; i++, p += 2) {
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
/* Forma que bate (rodada 33): o valor mascarado numa variável atribuída DENTRO da condição com vírgula; com a
   expressão direta (ou `(id = ...) == val`) o mwcc põe `val` como primeiro operando do bne. */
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
