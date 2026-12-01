// @range 0x088624AC-0x08862D28
// @data 0x088F0428-0x088F04AC
/* original file: common\snd\snd_param.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of snd_obj.c and snd_rand.c: parameter deltas, pan/volume, random numbers */

#include "psp.h"
#include "libc.h"
#include "allegrex.h"
#include "snd.h"
typedef struct SndGroup {              /* 0x10 per group */
    int data;                          /* loaded data or 0 */
    void *buf;                         /* +0x04 buffer the data is read into */
    int unk8;
    unsigned char state;               /* +0x0C 1 failed, 8 unload when read, 0x20 partial, 0x40 reading, 0x80 loaded */
    unsigned char pad[3];
} SndGroup;
typedef struct SndHandle {
    int data;
    int key;
    unsigned short id;
} SndHandle;
typedef struct SndBankHdr {
    unsigned char pad[0xC];
    unsigned short n_groups_a;         /* +0x0C */
} SndBankHdr;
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
extern unsigned char snd_PlayerCB[];   /* 0x08C1B1D8, 0x118 per object */
extern SndList snd_ListPlayerAll;             /* 0x08C1B004 */
extern SndFader snd_SystemBGMATTDlt;        /* 0x08C1B010 */
extern short snd_stBgmPlayer;             /* 0x08C1B030 */
extern SndObj *snd_slot_tab[4];        /* 0x08C1B034 */
extern int snd_LoadSema;              /* 0x08C1B04C */
extern float snd_ViewMatrix[16];         /* 0x08C1D710 */
extern Snd3D snd_st_3DEnv;                   /* 0x08C1D750 */
extern SndBankHdr *snd_bank;           /* 0x08C1D88C */
extern short snd_EffectVolR;             /* 0x08C1D896 */
extern short snd_EffectVolL;             /* 0x08C1D898 */
extern unsigned short snd_SystemFlag;  /* 0x08C1D894 0x2000: reads take an offset */
extern int snd_VplID;                    /* 0x08C1D89C */
extern unsigned int snd_PackNoLim;      /* 0x08C1D8AC */
extern int snd_AllInFileOffset;              /* 0x08C1D8B0 */
extern int (*snd_FileReadStartHook)(void *name, void *buf, int size, int off);  /* 0x08C1D8B8 */
extern void *(*snd_HeapAllocHook)(int size, int align, int tag);           /* 0x08C1D8C0 */
int Snd_DataGetDatTypFromID(unsigned int id);
int Snd_DataChkDataFlag(unsigned int id, int mask);
int Snd_DataChkSysBit(unsigned int id, int mask);
int Snd_DataGetSysBit(unsigned int id);
int Snd_DataGetGrp3D(unsigned int id);
int Snd_IsPlaying(int handle);
SndGroup *Snd_DataGetPacInfo(unsigned int g);
int Snd_DataGetLoadPacAddress(unsigned int g);
int Snd_DataGetPacSize(unsigned int g);
unsigned int Snd_DataAllInFileOffsetFromPackNo(unsigned int g);
SndHandle *Snd_FileReadWatchEntry(int id, void *key, void *data);
SndHandle *Snd_FileGetReadWatch(void *data);
void Snd_FileReadWatchFreeDirect(SndHandle *h);
void Snd_StopPackNo(unsigned int g, int x);
void sceVfpuMatrix4Transform(float *out, float *m, float *v);
float sceVfpuScalarSqrt(float x);
float sceVfpuScalarAtan2(float y, float x);
void sceVfpuVector4NormalizeXYZ(float *out, float *v);
float sceVfpuVector4InnerProductXYZ(float *a, float *b);
void Sndi_ParamInitDlt16(SndFader *f, short v);
void Sndi_ParamInitDlt8(SndFader8 *f, signed char v);
void Sndi_ParamChangeDlt16(SndFader *f, short value, int time);
void Snd_ParamPlayerChangeDlt(SndObj *o, int which, short value, int time);
int Sndi_UnLoadPackData(unsigned int g, int free);
void Snd_FileReadEndCallback(void *arg, int result);
void *snd_alloc(int size, int align, int tag);
int Sndi_HeapFree(void *p);
int Sndi_FileReadStart(void *name, void *buf, int size, int off);
void Sndi_SetAssignAddress(unsigned int g, int data);
int Sndi_Get3DVolRate(float dist, SndCurve *c);

unsigned char Sndi_PanTbl[0x81] = {
    0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x02, 0x02, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
    0x0A, 0x0B, 0x0C, 0x0D, 0x0F, 0x10, 0x11, 0x13, 0x14, 0x16, 0x17, 0x19, 0x1A, 0x1C, 0x1D, 0x1F,
    0x20, 0x21, 0x23, 0x24, 0x26, 0x27, 0x29, 0x2A, 0x2C, 0x2D, 0x2F, 0x30, 0x31, 0x33, 0x34, 0x35,
    0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3D, 0x3E, 0x3E, 0x3F, 0x3F, 0x3F, 0x40, 0x40,
    0x40, 0x40, 0x41, 0x41, 0x41, 0x42, 0x42, 0x43, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A,
    0x4B, 0x4C, 0x4D, 0x4F, 0x50, 0x51, 0x53, 0x54, 0x56, 0x57, 0x59, 0x5A, 0x5C, 0x5D, 0x5F, 0x60,
    0x61, 0x63, 0x64, 0x66, 0x67, 0x69, 0x6A, 0x6C, 0x6D, 0x6F, 0x70, 0x71, 0x73, 0x74, 0x75, 0x76,
    0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7D, 0x7E, 0x7E, 0x7F, 0x7F, 0x7F, 0x80, 0x80, 0x80,
    0x80,
};

void Sndi_ParamInitDlt16(SndFader *f, short v)
{
    f->target = v;
    f->cur = v;
    f->frac = 0x80;
    f->count = 0;
    f->step = 0;
}

void Sndi_ParamInitDlt8(SndFader8 *f, signed char v)
{
    f->target = v;
    f->cur = v;
    f->frac = 0x80;
    f->count = 0;
    f->step = 0;
}

/* Ramps to `value` over `time` ms (ticks of 5.8 ms), at once for 0, the default for <0. */
void Sndi_ParamChangeDlt16(SndFader *f, short value, int time)
{
    if (time != 0) {
        if (time < 0) {
            time = 0x56;
        } else {
            time = time * 10 / 58;
        }
    }
    f->count = time;
    f->target = value;
    f->step = 0;
}

void Snd_ParamPlayerChangeDlt(SndObj *o, int which, short value, int time)
{
    Sndi_ParamChangeDlt16(&o->fade[which], value, time);
    o->state |= 0x100;
}

/* One tick; 0 when the fader is at rest. */
int Sndi_ParamDltCtl16(SndFader *f)
{
    int target;
    int v;
    int step;

    if (f->target != f->cur || f->count != 0) {
        if (f->count == 0) {
            Sndi_ParamInitDlt16(f, f->target);
            return 1;
        }
        v = f->cur << 8 | f->frac;
        target = f->target << 8;
        if (f->step == 0) {
            step = (target - v) / f->count;
            if (step == 0) {
                f->step = 1;
            } else {
                f->step = step;
            }
        }
        v += f->step;
        if (--f->count < 0) {
            f->count = 0;
            v = target;
        }
        if (f->step < 0) {
            if (v < target) {
                v = target;
                f->step = 0;
            }
        } else if (v >= target) {
            v = target;
            f->step = 0;
        }
        f->frac = v;
        f->cur = v >> 8 & 0xFFFF;
        return 1;
    }
    return 0;
}

int Sndi_ParamDltCtl8(SndFader8 *f)
{
    int target;
    int v;
    int step;

    if (f->target != f->cur || f->count != 0) {
        if (f->count == 0) {
            Sndi_ParamInitDlt8(f, f->target);
            return 1;
        }
        v = f->cur << 8 | f->frac;
        target = f->target << 8;
        if (f->step == 0) {
            step = (target - v) / f->count;
            if (step == 0) {
                f->step = 1;
            } else {
                f->step = step;
            }
        }
        v += f->step;
        if (--f->count < 0) {
            f->count = 0;
            v = target;
        }
        if (f->step < 0) {
            if (v < target) {
                v = target;
                f->step = 0;
            }
        } else if (v >= target) {
            v = target;
            f->step = 0;
        }
        f->frac = v;
        f->cur = v >> 8 & 0xFFFF;
        return 1;
    }
    return 0;
}

/* SAS pitch of an object: base pitch scaled by fader 7, 1..0x4000. */
int Sndi_ParamGetRealPitchFromPlayer(SndObj *o)
{
    int p = o->volA4 * o->fade[7].cur >> 12;

    if (p < 1) {
        p = 1;
    }
    if (p > 0x4000) {
        p = 0x4000;
    }
    return p;
}

/* Volume of an object through the BGM master (non-SE) and faders 5..0; `sq` squares it. */
int Sndi_ParamGetRealVolFromPlayer(SndObj *o, int sq)
{
    int v = o->volA0 * 0x1021 >> 7;
    int i;
    SndFader *f;

    if (!(o->id & 0x100000)) {
        v = v * snd_SystemBGMATTDlt.cur >> 12;
    }
    i = 5;
    f = &o->fade[5];
    do {
        i--;
        v = v * f->cur >> 12;
        f--;
    } while (i >= 0);
    if (sq) {
        long long x = (long long)v * v;
        v = x >> 12;
        if (v == 0 && x != 0) {
            v = 1;
        }
    }
    return v;
}

/* Squares a 0x1000-based volume (SAS volumes follow the power), keeping it non-zero. */
#define VOL_SQ(v)                                                \
    do {                                                         \
        long long sq_ = (long long)(v) * (v);                    \
        (v) = sq_ >> 12;                                         \
        if ((v) == 0 && sq_ != 0) {                              \
            (v) = 1;                                             \
        }                                                        \
    } while (0)

/* Left/right volumes of an object for pan angle `ang` (0..0x7F), through the object's pan fader. */
void Sndi_ParamSetPanVolFromPlayer(SndObj *o, short *l, short *r, int ang)
{
    int vol;
    int pan;
    int p;
    int t;

    ang = ang * 0x40A0 >> 14;
    pan = o->fade[6].cur * 0x40A0 >> 14;
    vol = o->volA2;
    if (pan >= 64) {
        ang = 0x80 - ang;
    }
    p = Sndi_PanTbl[ang * pan >> 6];
    if (p == 0x40) {
        t = vol;
        VOL_SQ(t);
        *r = t;
        *l = t;
    } else {
        t = vol * (0x80 - p) >> 6;
        if (vol < t) {
            t = vol;
        }
        if (t < -vol) {
            t = -vol;
        }
        VOL_SQ(t);
        *l = t;
        t = vol * p >> 6;
        if (vol < t) {
            t = vol;
        }
        if (t < -vol) {
            t = -vol;
        }
        VOL_SQ(t);
        *r = t;
    }
}

/* Effect send levels of an object; sounds without flag 0x10 add the global wet levels. */
void Sndi_ParamSetPanWetVolFromPlayer(SndObj *o, short *l, short *r)
{
    int dry = Snd_DataChkSysBit(o->id, 0x10);
    int vol;
    int p;
    int t;

    *r = 0;
    *l = 0;
    if (((o->id >> 16) & 0xF) - 1 <= 1) {
        return;
    }
    vol = o->s.u.v.send * o->volA2 >> 12;
    if (vol == 0) {
        return;
    }
    p = Sndi_PanTbl[o->s.u.v.send_pan * 0x40A0 >> 14];
    if (p == 0x40) {
        t = vol;
        VOL_SQ(t);
        *r = t;
        *l = t;
    } else {
        t = vol * (0x80 - p) >> 6;
        if (vol < t) {
            t = vol;
        }
        if (t < -vol) {
            t = -vol;
        }
        VOL_SQ(t);
        if (!dry) {
            t += snd_EffectVolL;
            if (t < 0) {
                t = 0;
            } else if (t > 0x1000) {
                t = 0x1000;
            }
        }
        *l = t;
        t = vol * p >> 6;
        if (vol < t) {
            t = vol;
        }
        if (t < -vol) {
            t = -vol;
        }
        VOL_SQ(t);
        if (!dry) {
            t += snd_EffectVolR;
            if (t < 0) {
                t = 0;
            } else if (t > 0x1000) {
                t = 0x1000;
            }
        }
        *r = t;
    }
}

extern volatile unsigned int snd_RandBuf;     /* 0x08C1AFC0 */
extern volatile unsigned int snd_rng_a;     /* 0x08C1AFC4 */
unsigned int snd_rand(void);

void Sndi_RandSeed(unsigned int seed)
{
    snd_rng_a = seed;
    snd_RandBuf = seed;
}

unsigned int snd_rand(void)
{
    unsigned int t = (snd_rng_a << 31) | (snd_RandBuf >> 1);

    snd_rng_a += snd_rng_a + (snd_RandBuf & 1);
    t ^= snd_RandBuf << 12;
    return snd_RandBuf = t ^ (t >> 20);
}

/* 0..n-1 */
int Sndi_GetLimRand(int n)
{
    if (n < 2)
        return 0;
    return (unsigned int)(n * (unsigned short)snd_rand()) >> 16;
}
