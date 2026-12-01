// @range 0x088282E4-0x08828DD0
// @bss 0x08C5A880-0x08C5A884
// @data 0x0887653C-0x08876710
/* Callbacks of a monster model played by the duel scene: the callback table, the start/event
   hooks, the pick of an animation from the voice set of the character, the bone transform of the
   tracked bones, the partner voice line and the LP/ATK panels shown at fixed frames of the
   attack, damage and destruction animations. */
#include "dd_d3.h"
#include "region.h"

typedef struct DdQuat {
    float x, y, z, w;
} __attribute__((aligned(16))) DdQuat;

typedef struct DdAnimRange {           /* animations of one kind */
    int kind;
    int lo, hi;                        /* range of animation ids */
} DdAnimRange;

typedef struct DdTgmt {                /* animation data of a model (Tgmt) */
    int x00;
    unsigned short *bones;             /* +0x04 per bone: position, rotation, scale track or 0xFFFF */
    unsigned char *keys;               /* +0x08 position/scale tracks, 8 bytes each */
    int x0c;
    unsigned char *rots;               /* +0x10 rotation tracks, 8 bytes each */
} DdTgmt;

typedef struct DdModel {
    unsigned char pad00[0x54];
    DdTgmt *anim;                      /* +0x54 */
} DdModel;

/* defined in dd_fx_slot.c with (owner, id) / (owner) / (owner, a, b, c, v); the original passes every
   callback argument to dd_fx_start/dd_fx_stop, which ignore the extra ones */
#ifdef __MWERKS__
void dd_fx3_start();                   /* called with a0/a1 still holding the callback's o and id */
void dd_fx3_stop();
#else
void dd_fx3_start(int o, int id);
void dd_fx3_stop(int o);
#endif
#ifdef __MWERKS__
void dd_fx_start(int o, int id, int c);
#else
void dd_fx_start(int o, int id);
#define dd_fx_start(o, id, c) dd_fx_start(o, id) /* port: the definition takes 2 arguments */
#endif
#ifdef __MWERKS__
void dd_fx_stop(int o, int anim, int c, int d);
#else
void dd_fx_stop(int o);
#define dd_fx_stop(o, anim, c, d) dd_fx_stop(o) /* port: the definition takes 1 argument */
#endif
void dd_fx3_set_param(DdMon *o, int anim, int c, int frame, int flag);
void dd_fx_set_param(DdMon *m, int anim, int c, int frame, int flag);
void voice_event(DdMon *m, int anim, int c, int frame, int flag);
void caption_enable(int on);
void caption_set(int voice, int id);
void dd_scene_flags(int a, int b);
int dd_chr_cb_bone(DdModel *model, int bone);
void dd_lp_count(int x, int y, int a, int b);
void dd_lp_show(int x, int y, int atk, int def);
int dd_lp_busy(void);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
int YgSys_SndGetCvPack_BasicID(unsigned int chr, unsigned int variant);
int rand_next(void);
int YgSys_SndGetCvPack_Kind(void);
unsigned short YgSys_GetDuelChrWordsID(int flag, unsigned short mode, unsigned short idx, unsigned short *table);
int YgSys_SndGetDuelVoice_PlayingID(int slot);
int YgSys_SndGetDuelVoiceID(int slot, int arg);
int CARD_GetAtk2(int id);
int CARD_GetDef2(int id);
int tgModel_GetCurrentFrameEnd(void *m);
float keyframe_eval(void *tr, float t);
void tgChanQuat_Evaluate(DdQuat *out, DdTgmt *a, void *tr, float t);
DdMat4 *sceVfpuQuaternionToMatrix(DdMat4 *out, DdQuat *q);
DdMat4 *sceVfpuMatrix4Unit(DdMat4 *out);
DdMat4 *sceVfpuMatrix4Mul(DdMat4 *out, DdMat4 *a, DdMat4 *b);
float *sceVfpuVector4ScaleXYZ(float *out, float *v, float s);


int dd_mon_on_start(int a, int b, int c);
int dd_mon_on_event(int a, int anim, int c, int d);
int dd_mon_pick_anim(DdMon *m, int anim);
int dd_mon_cb_ret0(void);
int dd_mon_cb_ret0b(void);
void dd_mon_bone(DdModel *model, DdMat4 *out, DdMat4 *in, int bone, float t);
void dd_mon_bone_xform(DdModel *model, DdMat4 *out, DdMat4 *in, int i, float t);
void dd_mon_voice(DdMon *m, int anim, int c, int frame, int flag);
void dd_mon_panels(DdMon *m, int anim, int c, int frame, int flag);

void dd_mon_cb_init(int a, int b, DdMonCb *cb)
{
    memset(cb, 0, sizeof(*cb));
    cb->a = a;
    cb->b = b;
    cb->bone = dd_mon_bone;
    cb->cb24 = dd_mon_cb_ret0;
    cb->cb28 = dd_mon_cb_ret0b;
    cb->on_event = dd_mon_on_event;
    cb->on_start = dd_mon_on_start;
    cb->pick_anim = dd_mon_pick_anim;
}

int dd_mon_on_start(int a, int b, int c)
{
#ifdef __MWERKS__
    dd_fx3_start();
#else
    dd_fx3_start(a, b);
#endif
    dd_fx_start(a, b, c);
    caption_enable(0);
    return 0;
}

int dd_mon_on_event(int a, int anim, int c, int d)
{
#ifdef __MWERKS__
    dd_fx3_stop();
#else
    dd_fx3_stop(a);
#endif
    dd_fx_stop(a, anim, c, d);
    switch (anim) {
    case 52 ... 54:
        YgFade_FadeIn(1, 0xFFFFFFFF, 16);
        dd_scene_flags(32, 1);
        break;
    }
    return 0;
}

int dd_mon_on_frame(DdMon *m, int anim, int c, int frame, int flag)
{
    dd_fx3_set_param(m, anim, c, frame, flag);
    dd_fx_set_param(m, anim, c, frame, flag);
    voice_event(m, anim, c, frame, flag);
    dd_mon_voice(m, anim, c, frame, flag);
    dd_mon_panels(m, anim, c, frame, flag);
    return 0;
}

int dd_mon_bones[9] = { 4, 5, 6, 7, 8, 9, 10, 11, 12 };

void dd_mon_bone(DdModel *model, DdMat4 *out, DdMat4 *in, int bone, float t)
{
    unsigned int i;

    for (i = 0; i < 9; i++) {
        if (bone == dd_chr_cb_bone(model, dd_mon_bones[i])) {
            dd_mon_bone_xform(model, out, in, i, t);
            return;
        }
    }
}

DdAnimRange dd_mon_anim_ranges[26] = {
    { 0, 0x66, 0x6A }, { 1, FXID(0xf8), FXID(0x122) }, { 2, FXID(0x82), FXID(0x8c) }, { 3, 0x0D, 0x1A },
    { 4, 0x6B, 0x72 }, { 5, 0x37, 0x40 }, { 6, 0x2A, 0x32 }, { 7, 0x33, 0x33 },
    { 8, 0x5B, 0x65 }, { 9, 0x76, 0x80 }, { 10, 0x76, 0x80 }, { 11, 0x00, 0x0C },
    { 12, FXID(0x8d), FXID(0x96) }, { 13, 0x20, 0x29 }, { 14, 0x34, 0x36 }, { 15, 0x1B, 0x1F },
    { 16, FXID(0x14f), FXID(0x179) }, { 17, FXID(0x123), FXID(0x14e) }, { 18, FXID(0xcd), FXID(0xf7) }, { 19, 0x41, 0x46 },
    { 20, 0x47, 0x4D }, { 21, 0x4E, 0x52 }, { 22, 0x53, 0x5A }, { 23, 0x53, 0x5A },
    { 24, 0x73, 0x75 }, { 25, 0x66, 0x6A },
};

int dd_mon_voice_anims[6][4] = {
    { FXID(0x11c), FXID(0x173), FXID(0x148), FXID(0xf1) }, { FXID(0x11d), FXID(0x174), FXID(0x149), FXID(0xf2) }, { FXID(0x11e), FXID(0x175), FXID(0x14a), FXID(0xf3) },
    { FXID(0x11f), FXID(0x176), FXID(0x14b), FXID(0xf4) }, { FXID(0x120), FXID(0x177), FXID(0x14c), FXID(0xf5) }, { FXID(0x121), FXID(0x178), FXID(0x14d), FXID(0xf6) },
};

int dd_mon_pick_anim(DdMon *m, int anim)
{
    int list[64];
    int n;
    int i;
    int v;
    int kind;
    int sub;
    static DdAnimRange *dd_mon_anim_cur; /* 0x08C5A880 (@bss) */

    if (anim >= 0x1000) {
        anim -= 0x1000;
        if (m->anim_ok[anim] == 0)
            return -1;
        return anim;
    }
    dd_mon_anim_cur = &dd_mon_anim_ranges[anim];
    v = YgSys_SndGetCvPack_BasicID(m->chara, m->x04);
    kind = -1;
    switch (v) {
    case 228 ... 240:
        kind = 0;
        break;
    case 243 ... 255:
        kind = 1;
        break;
    case 258 ... 270:
        kind = 2;
        break;
    case 273 ... 285:
        kind = 3;
        break;
    case 288 ... 300:
        kind = 4;
        break;
    case 303 ... 315:
        kind = 5;
        break;
    }
    if (kind >= 0) {
        sub = -1;
        switch (anim) {
        case 1:
            sub = 0;
            break;
        case 16:
            sub = 1;
            break;
        case 17:
            sub = 2;
            break;
        case 18:
            sub = 3;
            break;
        }
        if (sub >= 0)
            return dd_mon_voice_anims[kind][sub];
    }
    n = 0;
    for (i = dd_mon_anim_cur->lo; i <= dd_mon_anim_cur->hi; i++) {
        if (m->anim_ok[i] != 0)
            list[n++] = i;
    }
    if (n == 0) {
        if (anim == 7)
            return dd_mon_pick_anim(m, 5);
        if (anim == 14)
            return dd_mon_pick_anim(m, 13);
        for (i = 0; i < FXID(335); i++) {
            if (m->anim_ok[i] != 0)
                return i;
        }
        return -1;
    }
    return list[rand_next() % n];
}

int dd_mon_cb_ret0(void)
{
    return 0;
}

int dd_mon_cb_ret0b(void)
{
    return 0;
}

void dd_mon_bone_xform(DdModel *model, DdMat4 *out, DdMat4 *in, int i, float t)
{
    DdQuat q;
    DdMat4 tm;
    DdMat4 rm;
    DdTgmt *a = model->anim;
    unsigned short *trk;
    unsigned char *k;
    float x, y, z;

    if (a == 0)
        return;
    trk = &a->bones[i * 4];
    *out = *in;
    if (trk[0] != 0xFFFF) {
        k = a->keys + trk[0] * 8;
        x = keyframe_eval(k, t);
        y = keyframe_eval(k + 8, t);
        z = keyframe_eval(k + 16, t);
        sceVfpuMatrix4Unit(&tm);
        tm.m[15] = 1.0f;
        tm.m[12] = x;
        tm.m[13] = y;
        tm.m[14] = z;
        sceVfpuMatrix4Mul(out, out, &tm);
    }
    if (trk[1] == 0xFFFF) {
        q = (DdQuat){ 0.0f, 0.0f, 0.0f, 1.0f };
    } else {
        tgChanQuat_Evaluate(&q, a, a->rots + trk[1] * 8, t);
        sceVfpuQuaternionToMatrix(&rm, &q);
        sceVfpuMatrix4Mul(out, out, &rm);
    }
    if (trk[2] != 0xFFFF) {
        k = a->keys + trk[2] * 8;
        x = keyframe_eval(k, t);
        y = keyframe_eval(k + 8, t);
        z = keyframe_eval(k + 16, t);
        sceVfpuVector4ScaleXYZ(&out->m[0], &out->m[0], x);
        sceVfpuVector4ScaleXYZ(&out->m[4], &out->m[4], y);
        sceVfpuVector4ScaleXYZ(&out->m[8], &out->m[8], z);
    }
}

void dd_mon_voice(DdMon *m, int anim, int c, int frame, int flag)
{
    int v;
    int played;
    int story;
    int id;

    if (flag == 0)
        return;
    v = YgSys_SndGetDuelVoice_PlayingID(m->chan);
    played = YgSys_SndGetDuelVoiceID(m->chan, 0);
    if (v == 0) {
        caption_enable(0);
        return;
    }
    story = m->chara < 41;
    id = YgSys_GetDuelChrWordsID(story, YgSys_SndGetCvPack_Kind(), v - played, (unsigned short *)m->x0c);
    if (id >= 0) {
        caption_enable(1);
        caption_set(m->voice, id);
    }
}

void dd_mon_panels(DdMon *m, int anim, int c, int frame, int flag)
{
    int last;
    int atk, def;

    if (flag == 0)
        return;
    last = tgModel_GetCurrentFrameEnd(m->model) - 1;
    switch (anim) {
    case 83 ... 90:
    case 118 ... 128:
        if (frame == last && m->card > 0) {
            atk = CARD_GetAtk2(m->card);
            def = CARD_GetDef2(m->card);
            if (atk == 0xFFFF)
                atk = -1;
            if (def == 0xFFFF)
                def = -1;
            dd_lp_show(96, 215, atk, def);
        }
        break;
    case 32 ... 41:
    case 27 ... 31:
        if (frame == 25)
            dd_lp_count(94, 212, m->lp_from, m->lp_to);
        break;
    case 52 ... 54:
        if (frame == 25)
            dd_lp_count(94, 212, m->lp_from, m->lp_to);
        if (m->faded) {
            if (!YgFade_IsFadeFinish())
                m->hold = 1;
        } else if (frame >= 25 && dd_lp_busy() == 0) {
            m->hold = 1;
            m->faded = 1;
            YgFade_FadeOut(1, 0xFFFFFFFF, 60);
            dd_scene_flags(32, 1);
        } else {
            m->hold = 1;
        }
        break;
    case 102 ... 106:
        if (m->lp_from != m->lp_to && frame == 10)
            dd_lp_count(94, 212, m->lp_from, m->lp_to);
        break;
    }
}
