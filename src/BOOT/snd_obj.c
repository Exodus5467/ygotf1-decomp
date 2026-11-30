// @range 0x088615D0-0x08862C5C
// @data 0x088F0428-0x088F04AC
/* Sound library, object side (continued): handles of the object pool, lookup by sound id, start
   order of sounds of a class, the 4 slots of the current sound, group data loading through the
   read/alloc callbacks or the VPL, the 3D model (distance curve, pan from the angle, Doppler pitch),
   faders, and the final SAS volumes of an object. */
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
extern int (*snd_HeapFreeHook)(void *p);    /* 0x08C1D8BC */
extern void *(*snd_HeapAllocHook)(int size, int align, int tag);           /* 0x08C1D8C0 */

/* Pan law: share of the right channel (0..0x80) for an angle 0..0x80. */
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
    short *cur = &snd_stBgmPlayer;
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
        pv = v; /* depois do 1.0f: o original materializa a constante antes de &v */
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
            float k = sceVfpuVector4InnerProductXYZ(dir, n) * 4096.0f; /* local de bloco: o produto fica como 1º operando do mul.s */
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
