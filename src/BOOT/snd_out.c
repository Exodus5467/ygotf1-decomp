// @range 0x0885D948-0x0885DE90
/* Sound library, output: the global effect (stereo widening, echo into its own buffer, box filter)
   applied to the mixed block, and the sound thread that mixes SAS voices and streams into one of two
   0x100-frame buffers and hands it to the audio channel. */
#include "psp.h"
#include "libc.h"
#include "snd.h"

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
extern short WaveOutBuf[2][0x200];    /* 0x08BF6680 */
extern int SW_WaveOutBuf;                /* 0x08BF6E80 */
extern int snd_ReverbTps;               /* 0x08BEA49C */
extern short snd_ReverbBuf[0x6000];     /* 0x08BEA4A0 */
extern SndFx snd_OutputEffectParam;                   /* 0x08C1AFC8 */
extern SndFader snd_SystemMasterVolDlt;            /* 0x08C1B01C */
extern int snd_SemaID;               /* 0x08C1B050 */
extern int snd_SeqEvtID;               /* 0x08E1FD84 */

void Sndi_ThreadAtracLowPassFilter(short *hist, short *buf, int n, int taps);
void Sndi_ThreadAtracSurroundFilter(short *hist, short *buf, int n);
int Sndi_ParamDltCtl16(SndFader *f);
int Sndi_ParamDltCtl8(SndFader8 *f);
void Sndi_MainThreadProgCommon(void);
void Sndi_MainThreadProgVag(void);
void Sndi_MainThreadProgAtrac(int sas);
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
