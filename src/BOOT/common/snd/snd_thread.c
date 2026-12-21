// @range 0x0885C688-0x0885DEE8
/* original file: common\snd\snd_thread.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was snd_mix.c, snd_out.c and the first function of snd_bank.c: the sound thread */

#include "psp.h"
#include "libc.h"
#include "snd.h"
typedef struct SndStreamRef {          /* Sndi_MainThreadProgAtracSetOrder output */
    SndObj *obj;
    int left;                          /* samples still decodable (+0x4000 when not looping) */
} SndStreamRef;
extern SndList snd_ListPlayerAtrac;        /* 0x08C1AFEC */
extern SndList snd_ListPlayerVag;           /* 0x08C1AFF8 */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemBGMATTDlt;        /* 0x08C1B010 */
extern SndVoiceSlot snd_voice_slots[32]; /* 0x08C1B058 */
extern int snd_ReverbTps;               /* 0x08BEA49C in frames */
extern short snd_ReverbBuf[0x6000];     /* 0x08BEA4A0 */
extern short AtracFilterBuf[][16][2]; /* 0x08BF64E8 per stream */
extern short WaveOutBuf[2][0x200];    /* 0x08BF6680 */
extern int SW_WaveOutBuf;                /* 0x08BF6E80 */
extern unsigned char AtracOutBuf[][0x6000]; /* 0x08BF6EC0 per stream: 0x1000-frame ring + overflow */
extern int snd_AtracDecodeSema;             /* 0x08C1B048 */
int Sndi_ParamDltCtl16(SndFader *f);
int Sndi_ParamGetRealVolFromPlayer(SndObj *o, int sq);
int Sndi_ParamGetRealPitchFromPlayer(SndObj *o);
void Sndi_ParamSetPanVolFromPlayer(SndObj *o, short *l, short *r, int ang);
void Sndi_ParamSetPanWetVolFromPlayer(SndObj *o, short *l, short *r);
int sceSasSetVolume(int v, int l, int r, int el, int er);
int sceSasSetPitch(int v, int pitch);
int sceSasSetKeyOn(int v);
unsigned int sceSasGetEndFlag(void);
int Sndi_ParamDltCtl8(SndFader8 *f);
int sceAtracResetPlayPosition(int id, int sample, int a, int b);
int sceAtracSetLoopNum(int id, int n);
int sceAtracGetLoopStatus(int id, int *loops, int *status);
int sceAtracDecodeData(int id, short *out, int *n, int *end, int *remain);
void Sndi_CloseVagChannelBit(unsigned int mask, int reset);

void Sndi_MainThreadProgCommon(void)
{
    SndObj *o;
    int master = 0;
    SndFader *m = &snd_SystemBGMATTDlt;
    SndFader *f;
    unsigned int upd;
    int i;

    if (snd_SystemBGMATTDlt.cur != snd_SystemBGMATTDlt.target) {
        Sndi_ParamDltCtl16(m);
        master = 1;
    }
    o = 0;
    for (;;) {
        o = Snd_FndGetNextListObject(&snd_ListPlayerAll, o);
        if (o == 0) {
            break;
        }
        upd = o->state & 0x100;
        if (master && !(o->id & 0x100000)) {
            upd = 0x100;
        }
        if (upd) {
            for (f = o->fade, i = 0; i < 8; i++, f++) {
                Sndi_ParamDltCtl16(f);
            }
            o->volA2 = Sndi_ParamGetRealVolFromPlayer(o, 0);
            o->volA6 = Sndi_ParamGetRealPitchFromPlayer(o);
        }
    }
}

void Sndi_ThreadSetVagParam(SndObj *o, SndVoiceSlot *v)
{
    short l;
    short r;
    short el;
    short er;

    Sndi_ParamSetPanVolFromPlayer(o, &l, &r, v->angle);
    Sndi_ParamSetPanWetVolFromPlayer(o, &el, &er);
    if (!(o->state & 0x10)) {
        sceSasSetVolume(v->voice, l, r, el, er);
        sceSasSetPitch(v->voice, Sndi_ParamGetRealPitchFromPlayer(o));
    }
}

/* Keys on newly started voices and frees the ones the SAS reports finished. */
void Sndi_MainThreadProgVag(void)
{
    SndVoiceSlot *v;
    int i;
    unsigned int bit;
    SndObj *o;
    unsigned int end;

    bit = 1;
    for (v = snd_voice_slots, i = 0; i < 32; i++, v++, bit <<= 1) {
        o = v->obj;
        if (o != 0 && (o->state & 0x2000) && !(o->state & 0x10)) {
            if (!(v->flags & 0x40)) {
                v->flags |= 0x40;
                Sndi_ThreadSetVagParam(o, v);
                sceSasSetKeyOn(i);
            } else {
                o->frames++;
                if (o->state & 0x100) {
                    Sndi_ThreadSetVagParam(o, v);
                }
                end = sceSasGetEndFlag();
                if (end & bit) {
                    o->s.atrac |= bit;
                    Sndi_CloseVagChannelBit(bit, 1);
                }
            }
        }
    }
}

/* Adds 0x100 frames of `in` to the echo buffer at the object's delay and level. */
void Sndi_ThreadReverbSetSamples(SndObj *o, short *in)
{
    int lvl = o->s.e4 * 0x40A0 >> 14;
    int pos = (o->s.e5 * 0x40A0 >> 14) * 0x2F00 >> 7;
    short *p;
    int n;

    pos += snd_ReverbTps;
    if (pos >= 0x3000) {
        pos -= 0x3000;
    }
    p = &snd_ReverbBuf[pos * 2];
    n = 0x200;
    if (pos + 0x100 > 0x3000) {
        n = (0x3000 - pos) * 2;
        while (--n >= 0) {
            int v = *in * lvl >> 7;

            if (v < 0) {
                v++;
            }
            v += *p;
            if (v >= 0x8000) {
                v = 0x7FFF;
            } else if (v < -0x8000) {
                v = -0x8000;
            }
            *p = v;
            in++;
            p++;
        }
        n = (pos - 0x2F00) * 2;
        p = snd_ReverbBuf;
    }
    while (--n >= 0) {
        int v = *in * lvl >> 7;

        if (v < 0) {
            v++;
        }
        v += *p;
        if (v >= 0x8000) {
            v = 0x7FFF;
        } else if (v < -0x8000) {
            v = -0x8000;
        }
        *p = v;
        in++;
        p++;
    }
}

/* Mixes the echo at the read position into `out` (0x100 frames), halving what stays in the buffer. */
#ifdef __MWERKS__ /* static: Sndi_MainThreadProgAtrac keeps $t/$v0 alive across the jal (in the original this file and snd_out.c are a single unit; symbols: type:func static) */
static
#endif
void Sndi_ThreadAtracReverbMixProg(short *out)
{
    int i;
    int v;
    short *p = &snd_ReverbBuf[snd_ReverbTps * 2];

    for (i = 0; i < 0x200; i++) {
        v = *p >> 1;
        if (v < 0) {
            v++;
        }
        *p = v;
        v += *out;
        if (v >= 0x8000) {
            v = 0x7FFF;
        } else if (v < -0x8000) {
            v = -0x8000;
        }
        *out = v;
        p++;
        out++;
    }
    i = snd_ReverbTps + 0x100;
    if (i >= 0x3000) {
        i = 0;
    }
    snd_ReverbTps = i;
}

/* Widens the stereo image: adds the L-R difference of the frame two back; `hist` carries the last two
   differences across blocks. Each sum is clamped to 16 bits on the side its sign can overflow. */
#ifdef __MWERKS__ /* static: Sndi_MainThreadProgAtrac keeps $t/$v0 alive across the jal (in the original this file and snd_out.c are a single unit; symbols: type:func static) */
static
#endif
void Sndi_ThreadAtracSurroundFilter(short *hist, short *buf, int n)
{
    short save[2];
    short *p;
    int i;
    short *s;
    int d;
    int a;
    int b;

    for (s = buf + (n - 2) * 2, i = 0; i < 2; i++, s += 2) {
        a = s[0] - s[1];
        if (a < -0x8000)
            a = -0x8000;
        else if (a > 0x7FFF)
            a = 0x7FFF;
        save[i] = a;
    }
    for (p = buf + (n - 1) * 2; p >= buf + 4; p -= 2) {
        d = p[-4] - p[-3];
        a = p[0] + d;
        b = p[1] - d;
        if (d >= 0) {
            if (a > 0x7FFF)
                a = 0x7FFF;
            p[0] = a;
            if (b < -0x8000)
                b = -0x8000;
            p[1] = b;
        } else {
            if (a < -0x8000)
                a = -0x8000;
            p[0] = a;
            if (b > 0x7FFF)
                b = 0x7FFF;
            p[1] = b;
        }
    }
    for (i = 1; i >= 0; i--, p -= 2) {
        a = p[0] + hist[i];
        if (a < -0x8000)
            a = -0x8000;
        else if (a > 0x7FFF)
            a = 0x7FFF;
        p[0] = a;
        b = p[1] - hist[i];
        if (b < -0x8000)
            b = -0x8000;
        else if (b > 0x7FFF)
            b = 0x7FFF;
        p[1] = b;
        hist[i] = save[i];
    }
}

/* Box filter of `taps` frames over `n` stereo frames; `hist` holds the 16 frames before the block. */
#ifdef __MWERKS__ /* static: Sndi_MainThreadProgAtrac keeps $t/$v0 alive across the jal (in the original this file and snd_out.c are a single unit; symbols: type:func static) */
static
#endif
void Sndi_ThreadAtracLowPassFilter(short *hist, short *buf, int n, int taps)
{
    short save[32];
    int k;
    int l;
    int r;
    int idx;
    int i;

    for (k = (n - 16) * 2, i = 0; i < 32; i++, k++) {
        save[i] = buf[k];
    }
    if (taps != 0) {
        for (k = (n - 1) * 2; k >= 0; k -= 2) {
            idx = k;
            r = 0;
            l = 0;
            i = 0;
            do { /* no test before the first pass: one frame even when taps < 0 */
                if (idx >= 0) {
                    l += buf[idx];
                    r += buf[idx + 1];
                } else {
                    short *h = &hist[idx + 32];

                    l += h[0];
                    r += h[1];
                }
                i++;
                idx -= 2;
            } while (i < taps);
            /* quotients below zero are bumped by one (as the original) */
            r /= taps;
            if (r < 0)
                r++;
            l /= taps;
            if (l < 0)
                l++;
            buf[k] = l;
            buf[k + 1] = r;
        }
    }
    for (i = 0; i < 32; i++) {
        hist[i] = save[i];
    }
}

/* Playing streams ordered by samples left, 0-terminated; returns their number. */
int Sndi_MainThreadProgAtracSetOrder(SndStreamRef *out)
{
    int n = 0;
    SndObj *o = 0;
    SndStreamRef *r = out;
    SndObj *t;
    int left;
    int i;
    int j;

    for (;;) {
        o = Snd_FndGetNextListObject(&snd_ListPlayerAtrac, o);
        if (o == 0) {
            break;
        }
        if (o->index >= 0 && (o->state & 0x2000)) {
            r->obj = o;
            r->left = o->s.decoded - o->s.pos;
            if (!(o->s.sflags & 0x40)) {
                r->left += 0x4000;
            }
            r++;
            n++;
        }
    }
    switch (n) {
    case 0:
    case 1:
        break;
    case 2:
        left = out[0].left;
        if (out[1].left < left) {
            t = out[0].obj;
            out[0].obj = out[1].obj;
            out[0].left = out[1].left;
            out[1].obj = t;
            out[1].left = left;
        }
        break;
    default:
        for (i = 0; i < n - 1; i++) {
            for (j = i + 1; j < n; j++) {
                left = out[i].left;
                if (out[j].left < left) {
                    t = out[i].obj;
                    out[i].obj = out[j].obj;
                    out[i].left = out[j].left;
                    out[j].obj = t;
                    out[j].left = left;
                }
            }
        }
        break;
    }
    out[n].obj = 0;
    return n;
}

/* Mean absolute level of the left channel of 0x100 stereo frames. */
int Sndi_MainThreadProgAtrac_GetAtracVol(short *p)
{
    int sum;
    int v;
    int n;

    n = 0x100;
    sum = 0;
    do {
        v = *p;
        if (v < 0) {
            v = -v;
        }
        n--;
        sum += v;
        p += 2;
    } while (n > 0);
    return sum >> 8;
}

/* Decodes the active Atrac streams into their PCM rings (0x1000 frames, decoded ahead by up to
   `budget` frames, less when many SAS voices are active) and mixes 0x100 frames of each into the
   current output block: copied when it is the only stream of the first pass, else added with
   saturation. Handles the loop points and the end of the stream. */
void Sndi_MainThreadProgAtrac(int mix)
{
    short l;
    short r;
    int tmp;
    int loops;
    SndStreamRef list[7];
    int decoded;
    int end;
    int remain;
    int n;
    int budget;
    int loop_end;
    SndObj *o;
    SndStream *s;
    int id;
    int v;
    int filled;
    SndStreamRef *e;
    short (*hist)[2];
    unsigned int *pcm_hi;
    int rd0;
    unsigned int *pcm;
    unsigned int *dst;
    int cnt;
    int wrap;
    unsigned int *a;
    unsigned int *b;
    int rd;
    int x;
    int lo;
    int sum;

    sceKernelWaitSema(snd_AtracDecodeSema, 1, 0);
    tmp = snd_ListPlayerVag.count;
    budget = 0xC00;
    if (tmp >= 4) {
        budget = 0x800;
        if (tmp >= 8) {
            budget = 0;
        }
    }
    e = list;
    n = Sndi_MainThreadProgAtracSetOrder(e);
    e--;
    for (;;) {
        e++;
        o = e->obj;
        if (o == 0)
            break;
        if (o->state & 0x10) {
            continue;
        }
        v = o->index - 0x1C;
        Sndi_ParamSetPanVolFromPlayer(o, &l, &r, 0x40);
        id = o->s.atrac;
        s = &o->s;
        if (!(s->sflags & 0x80)) {
            s->sflags |= 0x80;
            if (s->pos > s->u.st.end) {
                tmp = s->u.st.loop;
                if (tmp < 0) {
                    tmp = 0;
                }
                s->pos = s->decoded = tmp;
            }
            sceAtracResetPlayPosition(id, s->pos, 0, 0);
            sceAtracSetLoopNum(id, -1);
            s->u.st.start = 0;
            s->u.st.rd = s->wr = 0x800;
        }
        if (s->e7) {
            s->e7 = 0;
            sceAtracSetLoopNum(id, 0);
        }
        sceAtracGetLoopStatus(id, &loops, &tmp);
        loop_end = s->u.st.end;
        if (loops < 0) {
            loop_end = s->u.st.loop2;
        }
        if (s->pos >= s->u.st.end) {
            continue;
        }
        if (s->fade8.cur != s->fade8.target) {
            Sndi_ParamDltCtl8(&s->fade8);
        }
        rd0 = s->u.st.rd;
        filled = 0;
        pcm = (unsigned int *)AtracOutBuf[v];
        pcm_hi = (unsigned int *)(AtracOutBuf[v] + 0x4000);
        hist = AtracFilterBuf[v];
        do {
            decoded = 0;
            x = budget - s->u.st.c4;
            if (s->sflags & 1) {
                goto out;
            }
            if (e->left < 0x100 || x > 0) {
                tmp = s->decoded - s->pos;
                if ((s->sflags & 0x40) && tmp > s->u.st.c4) {
                    goto out;
                }
                v = s->wr;
                dst = pcm + v;
                tmp = sceAtracDecodeData(id, (short *)dst, &decoded, &end, &remain);
                if (tmp != 0 && tmp != (int)0x80630024) {
                    goto next;
                }
                if (o->state & 0x20) {
                    tmp = Sndi_MainThreadProgAtrac_GetAtracVol((short *)dst);
                    if (s->sflags & 0x10) {
                        s->sflags &= ~0x10;
                        s->meter = tmp;
                    } else {
                        tmp += s->meter;
                        s->meter = tmp >> 1;
                    }
                }
                s->decoded += decoded;
                v += decoded;
                budget = -1;
                if (v > 0x1000) {
                    v -= 0x1000;
                    memcpy(pcm, pcm_hi, v * 4);
                    s->sflags |= 0x40;
                }
                s->wr = v;
            }
        out:
            if (!(s->sflags & 0x40)) {
                goto next;
            }
            rd = s->u.st.rd;
            b = pcm + rd;
            dst = (unsigned int *)WaveOutBuf[SW_WaveOutBuf] + filled;
            a = b;
            cnt = s->decoded - s->pos;
            wrap = 0;
            tmp = 0x100 - filled;
            if (tmp < cnt) {
                cnt = tmp;
            }
            rd += cnt;
            s->pos += cnt;
            filled += cnt;
            if (rd >= 0x1000) {
                rd -= 0x1000;
                b = pcm;
                wrap = rd;
                cnt -= rd;
            }
            s->u.st.rd = rd;
            switch (s->e6) {
            case 1:
                if ((lo = s->fade8.cur) != 0) {
                    Sndi_ThreadAtracLowPassFilter((short *)hist, (short *)a, cnt, (signed char)lo);
                }
                break;
            case 2:
                Sndi_ThreadAtracSurroundFilter((short *)hist, (short *)a, cnt);
                break;
            }
            if (r != 0 || l != 0) {
                if (mix == 0 && n == 1) {
                    if (r == 0x1000 && l == 0x1000) {
                        while (--cnt >= 0) {
                            *dst = *a;
                            dst++;
                            a++;
                        }
                        while (--wrap >= 0) {
                            *dst = *b;
                            dst++;
                            b++;
                        }
                    } else {
                        while (--cnt >= 0) {
                            x = *a;
                            lo = (short)(x & 0xFFFF) * l >> 12;
                            if (lo < 0) {
                                lo++;
                            }
                            tmp = (x >> 16) * r >> 12;
                            if (tmp < 0) {
                                tmp++;
                            }
                            *dst = (lo & 0xFFFF) | tmp << 16;
                            dst++;
                            a++;
                        }
                        while (--wrap >= 0) {
                            x = *b;
                            lo = (short)(x & 0xFFFF) * l >> 12;
                            if (lo < 0) {
                                lo++;
                            }
                            tmp = (x >> 16) * r >> 12;
                            if (tmp < 0) {
                                tmp++;
                            }
                            *dst = (lo & 0xFFFF) | tmp << 16;
                            dst++;
                            b++;
                        }
                    }
                } else {
                    while (--cnt >= 0) {
                        x = *a;
                        tmp = (short)(x & 0xFFFF) * l >> 12;
                        if (tmp < 0) {
                            tmp++;
                        }
                        sum = tmp + ((short *)dst)[0];
                        if (sum < -0x8000) {
                            sum = -0x8000;
                        } else if (sum > 0x7FFF) {
                            sum = 0x7FFF;
                        }
                        tmp = (x >> 16) * r >> 12;
                        if (tmp < 0) {
                            tmp++;
                        }
                        tmp += ((short *)dst)[1];
                        if (tmp < -0x8000) {
                            tmp = -0x8000;
                        } else if (tmp > 0x7FFF) {
                            tmp = 0x7FFF;
                        }
                        *dst = (sum & 0xFFFF) | tmp << 16;
                        dst++;
                        a++;
                    }
                    while (--wrap >= 0) {
                        x = *b;
                        tmp = (short)(x & 0xFFFF) * l >> 12;
                        if (tmp < 0) {
                            tmp++;
                        }
                        sum = tmp + ((short *)dst)[0];
                        if (sum < -0x8000) {
                            sum = -0x8000;
                        } else if (sum > 0x7FFF) {
                            sum = 0x7FFF;
                        }
                        tmp = (x >> 16) * r >> 12;
                        if (tmp < 0) {
                            tmp++;
                        }
                        tmp += ((short *)dst)[1];
                        if (tmp < -0x8000) {
                            tmp = -0x8000;
                        } else if (tmp > 0x7FFF) {
                            tmp = 0x7FFF;
                        }
                        *dst = (sum & 0xFFFF) | tmp << 16;
                        dst++;
                        b++;
                    }
                }
            }
            tmp = s->decoded - s->u.st.start - loop_end;
            if (tmp >= 0) {
                if (loops == 0) {
                    s->sflags |= 1;
                } else {
                    s->u.st.start = s->u.st.loop2 - s->u.st.loop;
                }
            }
            if (s->pos >= s->u.st.end && loops == 0 && filled < 0x100) {
                do {
                    *dst++ = 0;
                } while (++filled < 0x100);
            }
        } while (filled < 0x100);
        o->frames++;
        if (s->decoded >= loop_end && s->pos >= loop_end) {
            tmp = s->u.st.start;
            s->pos -= tmp;
            s->decoded -= tmp;
            s->u.st.start = 0;
        }
        if (s->e4) {
            Sndi_ThreadReverbSetSamples(o, (short *)(pcm + rd0));
        }
    next:;
    }
    sceKernelSignalSema(snd_AtracDecodeSema, 1);
    Sndi_ThreadAtracReverbMixProg(WaveOutBuf[SW_WaveOutBuf]);
}

typedef struct SndFx {                 /* 0x08C1AFC8 */
    unsigned char type;                /* 1 stereo widening, 2 echo, 3 box filter */
    unsigned char mode;                /* 0x10 SAS core, 0x20 effect before the mix, 0x30 after */
    unsigned char pad2[2];
    SndFader8 amount;                  /* +0x04 box filter taps */
    int vpl;                           /* +0x0C echo buffer allocation, <0 none */
    short *buf;                        /* +0x10 echo buffer, 0x3000 stereo frames */
    unsigned char lvl;                 /* +0x14 */
    unsigned char delay;               /* +0x15 */
    unsigned short pos;                /* +0x16 in frames */
} SndFx;
extern short OutputEffectSurround[4];        /* 0x08BF64A0 */
extern short OutputEffectFilterBuf[32];         /* 0x08BF64A8 */
extern SndFx snd_OutputEffectParam;                   /* 0x08C1AFC8 */
extern SndFader snd_SystemMasterVolDlt;            /* 0x08C1B01C */
extern int snd_SemaID;               /* 0x08C1B050 */
extern int snd_SeqEvtID;               /* 0x08E1FD84 */
int sceSasCore(short *buf);
int sceSasCoreWithMix(short *buf, int l, int r);
int sceWaveAudioWriteBlocking(int ch, int l, int r, void *buf);
int sceKernelDeleteVpl(int vpl);

void Sndi_OutputEffectPrg(short *buf)
{
    short *in;
    short *p;
    int pos;
    int lvl;
    int n;
    SndFx *fx = &snd_OutputEffectParam;

    switch (fx->type) {
    case 1:
            Sndi_ThreadAtracSurroundFilter(OutputEffectSurround, buf, 0x100);
        break;
    case 2:
        in = buf;
        lvl = fx->lvl * 0x40A0 >> 14;
        pos = (fx->delay * 0x40A0 >> 14) * 0x2F00 >> 7;
        pos += fx->pos;
        if (pos >= 0x3000) {
            pos -= 0x3000;
        }
        n = 0x200;
        p = fx->buf + pos * 2;
        if (pos + 0x100 > 0x3000) {
            n = (0x3000 - pos) * 2;
            while (--n >= 0) {
                int s = *in * lvl >> 7;

                if (s < 0) {
                    s++;
                }
                s += *p;
                if (s < -0x8000) {
                    s = -0x8000;
                } else if (s > 0x7FFF) {
                    s = 0x7FFF;
                }
                *p = s;
                in++;
                p++;
            }
            n = (pos - 0x2F00) * 2;
            p = fx->buf;
        }
        while (--n >= 0) {
            int s = *in * lvl >> 7;

            if (s < 0) {
                s++;
            }
            s += *p;
            if (s < -0x8000) {
                s = -0x8000;
            } else if (s > 0x7FFF) {
                s = 0x7FFF;
            }
            *p = s;
            in++;
            p++;
        }
        break;
    case 3:
            Sndi_ThreadAtracLowPassFilter(OutputEffectFilterBuf, buf, 0x100, fx->amount.cur);
        break;
    }
    if (fx->amount.cur != fx->amount.target) {
        Sndi_ParamDltCtl8(&fx->amount);
    }
    if (fx->vpl >= 0) {
        short *q;
        int i;
        unsigned int any;
        int v;

        any = 0;
        q = fx->buf + fx->pos * 2;
        for (i = 0; i < 0x200; i++) {
            v = *q >> 1;
            if (v < 0) {
                v++;
            }
            *q = v;
            any |= v;
            v += *buf;
            if (v < -0x8000) {
                v = -0x8000;
            } else if (v > 0x7FFF) {
                v = 0x7FFF;
            }
            *buf = v;
            q++;
            buf++;
        }
        n = fx->pos + 0x100;
        if (n >= 0x3000) {
            n = 0;
        }
        fx->pos = n;
        if (fx->type != 2 && any == 0 && sceKernelDeleteVpl(fx->vpl) == 0) {
            fx->vpl = -1;
        }
    }
}

int Snd_ThreadMain(unsigned int args, void *argp)
{
    unsigned char mode;
    int vol;

    SW_WaveOutBuf = 0;
    snd_ReverbTps = 0;
    memset(snd_ReverbBuf, 0, 0xC000);
    for (;;) {
        SndFader *m = &snd_SystemMasterVolDlt;

        if (snd_SystemMasterVolDlt.cur != snd_SystemMasterVolDlt.target) {
            Sndi_ParamDltCtl16(m);
        }
        mode = snd_OutputEffectParam.mode;
        if (mode != 0x10) {
            memset(WaveOutBuf[SW_WaveOutBuf], 0, 0x400);
        }
        sceKernelWaitSema(snd_SemaID, 1, 0);
        Sndi_MainThreadProgCommon();
        Sndi_MainThreadProgVag();
        if (mode == 0x10) {
            sceSasCore(WaveOutBuf[SW_WaveOutBuf]);
            Sndi_OutputEffectPrg(WaveOutBuf[SW_WaveOutBuf]);
        }
        Sndi_MainThreadProgAtrac(mode == 0x10);
        sceKernelSignalSema(snd_SemaID, 1);
        if (mode != 0x10) {
            if (mode == 0x20) {
                sceKernelWaitSema(snd_SemaID, 1, 0);
                Sndi_OutputEffectPrg(WaveOutBuf[SW_WaveOutBuf]);
                sceKernelSignalSema(snd_SemaID, 1);
            }
            sceSasCoreWithMix(WaveOutBuf[SW_WaveOutBuf], 0x1000, 0x1000);
            if (mode == 0x30) {
                sceKernelWaitSema(snd_SemaID, 1, 0);
                Sndi_OutputEffectPrg(WaveOutBuf[SW_WaveOutBuf]);
                sceKernelSignalSema(snd_SemaID, 1);
            }
        }
        vol = m->cur << 1;
        sceKernelSetEventFlag(snd_SeqEvtID, 1);
        sceWaveAudioWriteBlocking(2, vol, vol, WaveOutBuf[SW_WaveOutBuf]);
        if (++SW_WaveOutBuf >= 2) {
            SW_WaveOutBuf = 0;
        }
    }
}

typedef struct SndEntry {              /* 8 bytes per sound id */
    unsigned char kind;                /* low nibble: kind */
    unsigned char prio;                /* low 5 bits */
    unsigned char b2, b3;
    unsigned char flags4, flags5;
    unsigned char pad[2];
} SndEntry;
typedef struct SndGroup {              /* 0x10 per group */
    int data;                          /* loaded data or 0 */
    int unk4;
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
    void *unk0C;
    void *unk10;
} SndCallbacks;
extern SndBank *snd_bank;                  /* 0x08C1D88C */
extern int snd_EntryNumAll;                  /* 0x08C1D8A8 */
extern int snd_PackNoLim;                   /* 0x08C1D8AC */
extern SndHandle snd_FileEnv[16];          /* 0x08C1AEC0 */
SndGroup *Snd_DataGetPacInfo(unsigned int g);
void *Snd_FndGetNextListObject(SndList *l, void *node);

/* Clears the filter history and the PCM ring of the object's voice. */
void Sndi_InitAtracWork(unsigned char *obj)
{
    int v = (signed char)obj[0x30] - 0x1C;
    short (*h)[2] = AtracFilterBuf[v];
    int i = 0;

    do {                                   /* `while (++i < n)` keeps -O4,p from unrolling the loop x8 */
        (*h)[1] = 0;
        (*h)[0] = 0;
        h++;
    } while (++i < 16);
    memset(AtracOutBuf[v], 0, 0x4000);
}
