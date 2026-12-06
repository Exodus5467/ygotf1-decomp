// @range 0x0882FC3C-0x088336B0
// @pool-eu 0x08872c00 0x08872c04 0x08872c08 0x08872c0c
// @data 0x088ED960-0x088ED9A8
/* original file: common\ehsys\ehflash.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was ehf.c and the view setup at the start of ehp.c
   EHF (Flash-like) animation player: instances, frames, script, primitives, shapes, fonts, matrices. */

#include "psp.h"
#include "libc.h"
#include "allegrex.h"
#define EHF_MAGIC 0x1A464845           /* "EHF\x1a" */
/* A file or an instance: files resolve to their instance. */
#define EHF_INST(p) (*(int *)(p) == EHF_MAGIC ? EhfDraw_GetDefaultWorkPointer((EhfFile *)(p)) : (EhfInst *)(p))
typedef struct EhfInst EhfInst;
typedef struct EhfHdr {                /* file + 0x10, offsets from the start of the file */
    int movie;                         /* +0x00 EhfMovie */
    int unk04;
    int inst;                          /* +0x08 instance embedded in the file */
    int inst_size;                     /* +0x0C instance size (header + clip pool) */
    int cmds;                          /* +0x10 root timeline */
    int cmds_size;                     /* +0x14 */
    int chars;                         /* +0x18 character blob, ids in 16-byte units */
    int unk1c;
    int tex;                           /* +0x20 texture table, 16 bytes per entry */
    int tex_size;                      /* +0x24 */
    EhfInst *attached;                 /* +0x28 instance used instead of the embedded one */
} EhfHdr;
typedef struct EhfFile {
    int magic;
    int pad04[3];
    EhfHdr h;                          /* +0x10 */
} EhfFile;
typedef struct EhfMovie {
    int frames;                        /* +0x00 */
    int unk04;
    unsigned int rate;                 /* +0x08 ticks per frame */
    int unk0c;
    int xmin, xmax, ymin, ymax;        /* +0x10 bounds in twips */
} EhfMovie;
typedef struct EhfTex {                /* texture table entry */
    int unk0;
    void *gim;                         /* +0x04 */
    int unk8;
    unsigned int flags;                /* +0x0C 1 additive blend, 0x10 linear filter */
} EhfTex;
typedef struct EhfCmd {                /* timeline command, 12 bytes */
    int chr;                           /* character id, -1 remove or end of frame */
    unsigned short track;              /* +0x04 index in the character's track table */
    unsigned short depth;              /* +0x06 0xFFFF with chr -1: nothing to remove */
    unsigned short clip;               /* +0x08 mask depth, 0 none */
    unsigned short wait;               /* +0x0A frames to wait after this command */
} EhfCmd;
typedef struct EhfTrack {              /* keyframes of a placed character */
    float m[6];                        /* base 2x3 matrix a, b, c, d, tx, ty */
    float pos_scale;                   /* +0x18 */
    float scale_scale;                 /* +0x1C */
    float rot_scale;                   /* +0x20 */
    unsigned short flags;              /* +0x24 1 pos, 2 scale, 4 rotation, 8 color mul, 0x30 color add, 0x40 ratio */
    unsigned short nkeys;              /* +0x26 */
    unsigned short key_size;           /* +0x28 */
    unsigned short pad2a;
    unsigned char keys[1];             /* +0x2C u16 frame then the values of each flag */
} EhfTrack;
typedef struct EhfVec4 {
    float x, y, z, w;
} EhfVec4;
typedef struct EhfColor {              /* Flash color transform: mul (0x100 = 1) then add */
    int mul[4];
    int add[4];
} EhfColor;
typedef struct EhfClip {               /* a placed character, 0x28 */
    struct EhfClip *next;              /* circular list sorted by depth */
    struct EhfClip *prev;
    int *chr;                          /* +0x08 character (type first), 0 when the slot is free */
    EhfTrack *track;                   /* +0x0C */
    struct EhfClip *child;             /* +0x10 display list of a sprite */
    EhfCmd *cmd;                       /* +0x14 next timeline command */
    EhfCmd *cmd_end;                   /* +0x18 */
    unsigned short start;              /* +0x1C parent frame at placement */
    unsigned short depth;              /* +0x1E */
    unsigned short clip;               /* +0x20 */
    unsigned short frame;              /* +0x22 */
    unsigned short wait;               /* +0x24 */
    unsigned short frames;             /* +0x26 */
} EhfClip;
struct EhfInst {
    EhfFile *file;                     /* +0x00 */
    EhfHdr *hdr;                       /* +0x04 */
    EhfMovie *movie;                   /* +0x08 */
    int wait;                          /* +0x0C ticks left in the current frame */
    unsigned short w, h;               /* +0x10 */
    short x, y;                        /* +0x14 */
    unsigned char ready;               /* +0x18 */
    unsigned char pad19;
    unsigned short unk1a;
    int tick;                          /* +0x1C last tick drawn */
    unsigned short target;             /* +0x20 frame to stop at */
    unsigned short limit;              /* +0x22 */
    short saved;                       /* +0x24 target saved by EhfDraw_SetPauseStateFrame */
    short pad26;
    EhfClip root;                      /* +0x28 */
    EhfClip pool[1];                   /* +0x50 up to hdr->inst_size */
};
typedef struct EhfOpts {               /* draw options */
    int time;                          /* +0x00 the animation advances once per distinct value */
    void *(*tex_cb)(void *list, void *arg, EhfTex *tex, int off); /* +0x04 */
    void *tex_arg;                     /* +0x08 */
    unsigned int flags;                /* +0x0C 4 color, 8 depth mask, 0x40, 0x80 eval callback,
                                          0x100 additive, 0x400 linear filter, 0x800, 0x10000 pos,
                                          0x20000 scale, 0x40000 rotation, 0x80000 current matrix */
    int angle;                         /* +0x10 */
    float x, y;                        /* +0x14 */
    int pad1c;
    float sx, sy;                      /* +0x20 x0.05 */
    int (*eval_cb)(int depth, void *arg, void *ev); /* +0x28 */
    void *eval_arg;                    /* +0x2C */
    unsigned long long mask;           /* +0x30 visible depths */
    int pad38[2];
    EhfColor color;                    /* +0x40 */
} EhfOpts;
typedef struct EhfEval {               /* handed to EhfOpts.eval_cb, which may call fn itself */
    void (*fn)(float *m, EhfColor *cx, int *ratio, EhfTrack *t, int start, int frame);
    float *m;
    float *parent;
    EhfColor *cx;
    int *ratio;
    EhfTrack *track;
    unsigned int start;
    unsigned int frame;
} EhfEval;
EhfColor gEhfDraw_UnitCxForm = { { 0x100, 0x100, 0x100, 0x100 }, { 0, 0, 0, 0 } };
/* Element-wise copy (the original does not use a struct copy here). */
#define EHF_COLOR_SET(d, s) \
    ((d).mul[0] = (s).mul[0], (d).mul[1] = (s).mul[1], (d).mul[2] = (s).mul[2], (d).mul[3] = (s).mul[3], \
     (d).add[0] = (s).add[0], (d).add[1] = (s).add[1], (d).add[2] = (s).add[2], (d).add[3] = (s).add[3])
EhfVec4 ehf_row3 = { 0.0f, 0.0f, 0.0f, 1.0f };
float ehf_light_scale[3] = { 32768.0f, 32768.0f, 1.0f };
float ehf_light_dir[3] = { -5.0f, 10.0f, 5.0f };
extern int ehf_debug_range;            /* 0x0890382C draw only depths in [lo, hi] */
extern int ehf_debug_lo;               /* 0x08903838 */
extern int ehf_debug_hi;               /* 0x0890383C */
extern int ehf_hold;                   /* 0x08903848 tick value that does not advance */
extern float ehf_light_pos[3];         /* 0x08903850 */
extern int gfx_saved_mtx_mode;         /* 0x0890385C */
unsigned int *EhGe_GetInfo(void);
void sceVfpuMatrix4Unit(float *m);
void sceVfpuMatrix4Mul(float *out, float *a, float *b);
float sceVfpuScalarCos(float x);
float sceVfpuScalarSin(float x);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Scale(float *v);
void EhGum_StoreMatrix(float *m);
void *EhGumPckt_SetCurMatrix(void *list);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
#ifdef __MWERKS__
void *dl_specular_power(void *list, float p);
#else
void *dl_specular_power(float p, void *list);
#define dl_specular_power(list, p) dl_specular_power(p, list) /* port: argument order of the definition */
#endif
void *EhPckt_GuTexWrap(void *list, int u, int v);
void *EhPckt_GuModelColor(void *list, unsigned int e, unsigned int a, unsigned int d, unsigned int s);
void *EhPckt_GuColorMaterial(void *list, int comps);
#ifdef __MWERKS__
void *dl_tex_offset(void *list, float u, float v);
#else
void *dl_tex_offset(float u, float v, void *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
void *dl_tex_scale(void *list, float u, float v);
#else
void *dl_tex_scale(float u, float v, void *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuShadeModel(void *list, int mode);
void *EhPckt_GuStencilFunc(void *list, int fail, int zfail, int zpass);
void *EhPckt_GuStencilOp(void *list, int func, int ref, int mask);
void *EhPckt_GuPixelMask(void *list, unsigned int mask);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuClear(void *list, int flags);
void *EhPckt_GuAmbient(void *list, unsigned int color);
void *EhPckt_GuSetMatrix(void *list, int type, float *m);
void *EhPckt_GuMorphWeight(float w, void *list, int i);
void *EhPckt_GuLightMode(void *list, int mode);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuLight(void *list, int light, int type, int comps, float *pos);
void *EhPckt_GuLightColor(void *list, int light, int comp, unsigned int color);
void *EhPckt_GuMaterial(void *list, int mode, unsigned int color);
EhfInst *EhfDraw_GetDefaultWorkPointer(EhfFile *f);
int lEhfDraw_Restart(EhfInst *e, EhfFile *f, int keep);
int lEhfDraw_ExecScript(EhfInst *e, EhfClip *c);
static void lEhfDraw_GetAnimMatrix(float *m, EhfColor *cx, int *ratio, EhfTrack *t, int start, int frame);
void *lEhfDraw_DrawPrim(void *list, EhfInst *e, EhfClip *clip, float *mtx, EhfColor *color, EhfOpts *o);
void *lEhfDraw_SetupShape(void *list, EhfInst *e, EhfClip *c, unsigned int frame, float *mtx, EhfColor *color, EhfOpts *o);
void *lEhfDraw_SetupFont(void *list, EhfInst *e, EhfClip *c, unsigned int frame, float *mtx, EhfColor *color);
EhfClip *lEhfDraw_AllocItem(EhfInst *e);
EhfClip *lEhfDraw_InsertItem(EhfClip *head, EhfClip *c);
EhfClip *lEhfDraw_RemoveItem(EhfClip *head, unsigned int depth);
void lEhfDraw_RemoveChild(EhfClip *c);
void EhfGeom_ScaleMatrix(float *m, float sx, float sy);
void EhfGeom_TransMatrix(float *m, float x, float y);
void EhfGeom_RotationMatrix(float *m, int angle);
static float EhfGeom_DetMatrix(float *m);
void EhfGeom_InvertMatrix(float *out, float *m);
int EhfDraw_GetLastFrame(EhfFile *f);

/* Calls cb(arg, entry) for each texture entry and stores the next byte of `flags` (0 when none)
   in the entry's flags. */
int EhfDraw_EnumTextures(EhfFile *f, unsigned char *flags, void (*cb)(void *arg, EhfTex *t), void *arg)
{
    EhfHdr *h = &f->h;
    EhfTex *t;
    EhfTex *end;

    if (h->tex == 0) {
        return 1;
    }
    t = (EhfTex *)((char *)f + h->tex);
    end = (EhfTex *)((char *)t + h->tex_size);
    for (; t < end; t++) {
        cb(arg, t);
        t->flags = flags == 0 ? 0 : *flags++;
    }
    return 1;
}

int EhfDraw_TexturesChange(EhfFile *f, void *gim, int i)
{
    EhfHdr *hd;
    EhfTex *t;

    if (f == 0 || gim == 0) {
        return 0;
    }
    hd = &f->h;
    if (hd->tex == 0) {
        return 0;
    }
    f = (EhfFile *)((char *)f + hd->tex);   /* the table start reuses f, as in the original */
    t = (EhfTex *)f + i;
    if ((EhfTex *)((char *)f + hd->tex_size) < t) {
        return 0;
    }
    t->gim = gim;
    return 1;
}

int EhfDraw_GetWorkSize(EhfFile *f)
{
    return f->h.inst_size;
}

void EhfDraw_SetDefaultWorkPointer(EhfFile *f, EhfInst *e)
{
    f->h.attached = e;
}

EhfInst *EhfDraw_GetDefaultWorkPointer(EhfFile *f)
{
    EhfHdr *h = &f->h;
    EhfInst *e = h->attached;

    if (e == 0) {
        e = (EhfInst *)((char *)f + h->inst);
    }
    return e;
}

/* Sets up `e` (or the instance embedded in `f`) for a w x h display; negative sizes take the
   movie bounds. */
EhfInst *ehf_inst_init(float w, float h, EhfFile *f, EhfInst *e)
{
    EhfHdr *hd = &f->h;
    EhfMovie *mv = (EhfMovie *)((char *)f + hd->movie);

    e = e == 0 ? (EhfInst *)((char *)f + hd->inst) : e;
    memset(e, 0, 0x50);
    if (w < 0.0f || h < 0.0f) {
        e->w = (mv->xmax - mv->xmin) / 20;
        e->h = (mv->ymax - mv->ymin) / 20;
    } else {
        e->w = w + 0.5f;
        e->h = h + 0.5f;
    }
    e->target = 0;
    e->limit = mv->frames;
    gfx_saved_mtx_mode = -1;
    lEhfDraw_Restart(e, f, 0);
    return e;
}

int EhfDraw_SkipFrame(EhfInst *e, unsigned int frame)
{
    EhfInst *i;
    EhfClip *root;
    unsigned short target;
    unsigned short limit;

    if (e == 0) {
        return 0;
    }
    if (*(int *)e == EHF_MAGIC) {
        i = EhfDraw_GetDefaultWorkPointer((EhfFile *)e);
    } else {
        i = e;
    }
    root = &i->root;
    if ((int)frame < i->root.frame) {
        lEhfDraw_Restart(i, i->file, 0);
    }
    target = i->target;
    limit = i->limit;
    i->target = 0;
    i->limit = i->movie->frames;
    while (root->frame != frame) {
        lEhfDraw_ExecScript(i, root);
    }
    i->target = target;
    i->limit = limit;
    return 1;
}

int EhfDraw_SetLoopRange(EhfInst *e, int target, int limit)
{
    unsigned short keep;

    if (e == 0) {
        return 0;
    }
    e = EHF_INST(e);
    e->target = target;
    if (limit < 0) {
        e->limit = e->movie->frames;
    } else {
        e->limit = limit;
    }
    keep = e->unk1a;
    if (target == 0) {
        lEhfDraw_Restart(e, e->file, 0);
        e->unk1a = keep;
    } else {
        e->target--;
        lEhfDraw_Restart(e, e->file, 0);
        e->target = target;
        e->unk1a = keep;
    }
    return 1;
}

int EhfDraw_GetCurrentFrame(EhfInst *e)
{
    if (e == 0) {
        return -1;
    }
    e = EHF_INST(e);
    return e->root.frame;
}

int EhfDraw_SetCurrentFrame(EhfInst *e, unsigned int frame)
{
    return EhfDraw_SkipFrame(e, frame);
}

int EhfDraw_GetLastFrame(EhfFile *f)
{
    if (f == 0) {
        return -1;
    }
    f = *(int *)f == EHF_MAGIC ? f : *(EhfFile **)f;
    return *(int *)((char *)f + f->h.movie);
}

void EhfDraw_SetPauseState(int tick)
{
    ehf_hold = tick;
}

void EhfDraw_SetPauseStateFrame(EhfInst *e, int frame)
{
    EhfInst *i;

    if (e == 0) {
        return;
    }
    i = EHF_INST(e);
    if (EhfDraw_GetLastFrame((EhfFile *)e) < frame) {
        frame = 1;
    }
    ehf_hold = frame;
    if (i->saved == 0) {
        i->saved = i->target;
        i->target = frame;
    } else {
        i->target = frame;
    }
    lEhfDraw_Restart(i, i->file, 0);
}

void EhfDraw_ResetPauseState(void)
{
    ehf_hold = 0;
}

void EhfDraw_ResetPauseStateFrame(EhfInst *e)
{
    EhfInst *i;

    if (e == 0) {
        return;
    }
    i = EHF_INST(e);
    ehf_hold = 0;
    i->target = i->saved;
    EhfDraw_SkipFrame(e, i->target);
    lEhfDraw_Restart(i, i->file, 0);
}

int EhfDraw_GetFrameMarker(EhfInst *e)
{
    if (e == 0) {
        return -1;
    }
    e = EHF_INST(e);
    return e->tick;
}

void EhfDraw_GetLoopRange(EhfInst *e, int *target, int *limit)
{
    if (e == 0) {
        *limit = -1;
        *target = -1;
        return;
    }
    e = EHF_INST(e);
    *target = e->target;
    *limit = e->limit;
}

int EhfDraw_SetLocation(EhfInst *e, short x, short y)
{
    if (e == 0) {
        return 0;
    }
    e = EHF_INST(e);
    e->x = x;
    e->y = y;
    return 1;
}

void *lEhfDraw_PrepareProcess(void *list, EhfInst *e, EhfOpts *o);
void *lEhfDraw_PostProcess(void *list, EhfInst *e, EhfOpts *o);
void lEhfDraw_SetupTexture(EhfInst *e, EhfClip *c);
int lEhfDraw_CheckRootMatrix(EhfInst *e, float *out);

/* Advances `e` by one frame when o->time changed and enough ticks passed, then draws it. */
void *EhfDraw_DrawParam(void *list, EhfInst *e, EhfOpts *o)
{
    float m[16];
    EhfColor color;
    float cur[16];
    unsigned int *st;
    int t;

    if (e == 0) {
        return list;
    }
    e = EHF_INST(e);
    list = lEhfDraw_PrepareProcess(list, e, o);
    if (ehf_debug_range == 0 && ehf_hold != o->time && e->tick != o->time) {
        e->tick = o->time;
        if (e->wait > 0) {
            e->wait--;
        } else {
            e->wait = e->movie->rate - 1;
            st = EhGe_GetInfo();
            if ((int)st[1] < 60) {
                e->wait = st[1] / (60 / e->movie->rate) - 1;
            }
            lEhfDraw_ExecScript(e, &e->root);
        }
    }
    lEhfDraw_SetupTexture(e, &e->root);
    sceVfpuMatrix4Unit(m);
    if (o->flags & 0x80000) {
        EhGum_StoreMatrix(cur);
        sceVfpuMatrix4Mul(m, m, cur);
    } else {
        EhfGeom_TransMatrix(m, e->x, e->y);
    }
    if (o->flags & 0x10000) {
        EhfGeom_TransMatrix(m, o->x, o->y);
    }
    if (o->flags & 0x20000) {
        EhfGeom_ScaleMatrix(m, 0.05f * o->sx, 0.05f * o->sy);
    } else {
        EhfGeom_ScaleMatrix(m, 0.05f, 0.05f);
    }
    if (o->flags & 0x40000) {
        EhfGeom_RotationMatrix(m, o->angle);
    }
    EhfGeom_TransMatrix(m, -(float)e->movie->xmin, -(float)e->movie->ymin);
    lEhfDraw_CheckRootMatrix(e, m);
    if (o->flags & 4) {
        color = o->color;
    } else {
        EHF_COLOR_SET(color, gEhfDraw_UnitCxForm);
    }
    list = lEhfDraw_DrawPrim(list, e, &e->root, m, &color, o);
    return lEhfDraw_PostProcess(list, e, o);
}

float *inverse_orthonormal(float *out, float *m)
{
    float tx = -m[12];
    float ty = -m[13];
    float tz = -m[14];

    {
        EhfVec4 r = { 0 };

        r.x = m[0];
        r.y = m[4];
        r.z = m[8];
        ((EhfVec4 *)out)[0] = r;
    }
    {
        EhfVec4 r = { 0 };

        r.x = m[1];
        r.y = m[5];
        r.z = m[9];
        ((EhfVec4 *)out)[1] = r;
    }
    {
        EhfVec4 r = { 0 };

        r.x = m[2];
        r.y = m[6];
        r.z = m[10];
        ((EhfVec4 *)out)[2] = r;
    }
    {
        EhfVec4 r = ehf_row3;

        r.x = m[0] * tx + m[1] * ty + m[2] * tz;
        r.y = m[4] * tx + m[5] * ty + m[6] * tz;
        r.z = m[8] * tx + m[9] * ty + m[10] * tz;
        ((EhfVec4 *)out)[3] = r;
    }
    return out;
}

float *rotate_vector3(float *out, float *m, float *v)
{
    float x = v[0];
    float y = v[1];
    float z = v[2];

    out[0] = m[0] * x + m[4] * y + m[8] * z;
    out[1] = m[1] * x + m[5] * y + m[9] * z;
    out[2] = m[2] * x + m[6] * y + m[10] * z;
    return out;
}

/* GE state for EHF drawing; pushes the projection and view matrices and computes the light
   position used by shapes. */
void *lEhfDraw_PrepareProcess(void *list, EhfInst *e, EhfOpts *o)
{
    float scale[3];
    float pos[3];
    float m[18];
    float inv[16];

    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDisable(list, 0x11);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuDisable(list, 5);
    list = EhPckt_GuDisable(list, 0xF);
    list = EhPckt_GuDisable(list, 0x10);
    list = EhPckt_GuDisable(list, 0x12);
    list = EhPckt_GuDisable(list, 0x13);
    list = EhPckt_GuDisable(list, 0x14);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuDisable(list, 0x15);
    list = EhPckt_GuDisable(list, 8);
    list = EhPckt_GuEnable(list, 10);
    list = EhPckt_GuDisable(list, 0xB);
    list = EhPckt_GuDisable(list, 0xC);
    list = EhPckt_GuDisable(list, 0xD);
    list = EhPckt_GuDisable(list, 0xE);
    list = dl_specular_power(list, 0.0f);
    list = EhPckt_GuTexWrap(list, 1, 1);
    list = EhPckt_GuModelColor(list, 0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000);
    list = EhPckt_GuColorMaterial(list, 7);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(list, 16.0f, 16.0f);
    if (o->flags & 0x400) {
        list = EhPckt_GuTexFilter(list, 1, 1);
    } else {
        list = EhPckt_GuTexFilter(list, 0, 0);
    }
    list = EhPckt_GuEnable(list, 4);
    if (o->flags & 0x100) {
        list = EhPckt_GuBlendFunc(list, 0, 2, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    } else {
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    }
    list = EhPckt_GuShadeModel(list, 1);
    if (!(o->flags & 0x800)) {
        list = EhPckt_GuDisable(list, 3);
    }
    if (o->flags & 0x40) {
        list = EhPckt_GuEnable(list, 1);
    } else {
        list = EhPckt_GuDisable(list, 1);
    }
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    scale[0] = ehf_light_scale[0];
    scale[1] = ehf_light_scale[1];
    scale[2] = ehf_light_scale[2];
    EhGum_Scale(scale);
    EhGum_StoreMatrix(m);
    inverse_orthonormal(inv, m);
    pos[0] = ehf_light_dir[0];
    pos[1] = ehf_light_dir[1];
    pos[2] = ehf_light_dir[2];
    rotate_vector3(ehf_light_pos, inv, pos);
    return EhGumPckt_SetCurMatrix(list);
}

void *lEhfDraw_PostProcess(void *list, EhfInst *e, EhfOpts *o)
{
    EhGum_MatrixMode(1);
    EhGum_PopMatrix();
    list = EhGumPckt_SetCurMatrix(list);
    EhGum_MatrixMode(2);
    EhGum_PopMatrix();
    list = EhGumPckt_SetCurMatrix(list);
    return dl_tex_scale(list, 1.0f, 1.0f);
}

/* Runs the timeline of `c` for one frame: places and removes characters, then steps the nested
   sprites. */
int lEhfDraw_ExecScript(EhfInst *e, EhfClip *c)
{
    EhfCmd *cmd;
    EhfClip *n;
    int *chr;
    char *tbl = 0;
    EhfClip *k;

    c->frame++;
    if (c->frame >= c->frames || (c == &e->root && c->frame >= e->limit)) {
        if (c == &e->root) {
            lEhfDraw_Restart(e, e->file, 1);
        } else {
            c->cmd = (EhfCmd *)((char *)c->chr + c->chr[2]);
            c->frame = 0;
            c->wait = 0;
            if (c->child != 0) {
                lEhfDraw_RemoveChild(c);
            }
        }
    }
    if (c->wait > 0) {
        c->wait--;
    } else {
        cmd = c->cmd;
        for (;;) {
            if (cmd >= c->cmd_end) {
                break;
            }
            if (cmd->chr == -1) {
                if (cmd->depth != 0xFFFF) {
                    c->child = lEhfDraw_RemoveItem(c->child, cmd->depth);
                }
            } else {
                n = lEhfDraw_AllocItem(e);
                n->chr = (int *)((char *)e->file + e->hdr->chars + cmd->chr * 0x10);
                n->depth = cmd->depth;
                n->start = c->frame;
                n->clip = cmd->clip;
                chr = n->chr;
                switch (chr[0]) {
                case 0:
                    tbl = (char *)chr + chr[8];
                    break;
                case 1:
                    tbl = (char *)chr + chr[3];
                    break;
                case 3:
                    tbl = (char *)chr + chr[4];
                    n->cmd = (EhfCmd *)((char *)chr + chr[2]);
                    n->cmd_end = (EhfCmd *)((char *)n->cmd + chr[3]);
                    n->frame = 0xFFFF;
                    n->frames = chr[1];
                    n->wait = 0;
                    break;
                }
                n->track = (EhfTrack *)(tbl + ((int *)tbl)[cmd->track]);
                c->child = lEhfDraw_InsertItem(c->child, n);
            }
            if (cmd->wait > 0) {
                c->wait = cmd->wait - 1;
                cmd++;
                break;
            }
            cmd++;
        }
        c->cmd = cmd;
    }
    k = c->child;
    if (k != 0) {
        do {
            if (k->chr[0] == 3) {
                lEhfDraw_ExecScript(e, k);
            }
            k = k->next;
        } while (k != c->child);
    }
    return 1;
}

void lEhfDraw_SetupTexture(EhfInst *e, EhfClip *c)
{
}

/* A sprite marked as camera (chr[6]) holding a shape: replaces `out` with the view that maps the
   camera rectangle onto the instance. */
int lEhfDraw_CheckRootMatrix(EhfInst *e, float *out)
{
    float cam[16];
    float m1[16];
    float m2[16];
    float inv[16];
    EhfColor cx;
    EhfClip *c;
    EhfClip *head;
    int *shape;
    float s;
    float r;
    EhfMovie *mv;
    EhfClip *root = &e->root;

    head = root->child;
    c = head;
    if (head == 0) {
        return 1;
    }
    do {
        if (c->chr[0] == 3 && c->chr[6] != 0 && c->child != 0 && c->child->child != 0) {
            shape = c->child->child->chr;
            if (shape[0] == 0) {
                lEhfDraw_GetAnimMatrix(m1, &cx, 0, c->track, c->start, root->frame);
                lEhfDraw_GetAnimMatrix(m2, &cx, 0, c->child->track, c->child->start, c->frame);
                sceVfpuMatrix4Mul(m1, m1, m2);
                EhfGeom_InvertMatrix(inv, m1);
                sceVfpuMatrix4Unit(out);
                EhfGeom_TransMatrix(out, e->x, e->y);
                EhfGeom_TransMatrix(out, -(float)e->w * 0.5f, -(float)e->h * 0.5f);
                mv = e->movie;
                s = ((float *)shape)[3] * 2048.0f;
                r = (float)(mv->xmax - mv->xmin) / (float)(mv->ymax - mv->ymin);
                EhfGeom_ScaleMatrix(out, (float)e->w / s, r * (float)e->h / s);
                sceVfpuMatrix4Mul(out, out, inv);
                return 1;
            }
        }
        c = c->next;
    } while (c != head);
    (void)cam;
    return 1;
}

/* Combines the clip's color transform `cx` with the parent's `p` into `cx`. */
#define EHF_DIV256(x) ((x) / 256)

void *lEhfDraw_DrawPrim(void *list, EhfInst *e, EhfClip *clip, float *mtx, EhfColor *p, EhfOpts *o)
{
    EhfEval ev;
    float m2[16];
    float m[16];
    EhfColor cx;
    int masking = -1;
    EhfClip *c;
    int mr, mg, mb, ma;
    int ar, ag, ab, aa;

    c = clip->child;
    if (c == 0) {
        return list;
    }
    do {
        if (c->chr == 0) {
            goto next;
        }
        if (ehf_debug_range != 0 && (c->depth < ehf_debug_lo || c->depth > ehf_debug_hi)) {
            goto next;
        }
        if ((o->flags & 8) && !(o->mask & (1 << c->depth))) {
            goto next;
        }
        if (c->clip > 0) {
            list = EhPckt_GuClearStencil(list, 0);
            list = EhPckt_GuClear(list, 0x12);
            list = EhPckt_GuStencilFunc(list, 1, 0xFF, 0xFF);
            list = EhPckt_GuStencilOp(list, 2, 2, 2);
            list = EhPckt_GuEnable(list, 3);
            list = EhPckt_GuPixelMask(list, 0xFFFFFF);
            masking = c->clip;
        } else if (c->depth < masking) {
            list = EhPckt_GuStencilFunc(list, 1, 0xFF, 0xFF);
            list = EhPckt_GuStencilFunc(list, 2, 0xFF, 0xFF);
            list = EhPckt_GuStencilOp(list, 0, 2, 2);
            list = EhPckt_GuEnable(list, 3);
        } else if (masking > 0) {
            list = EhPckt_GuDisable(list, 3);
            masking = -1;
        }
        switch (c->chr[0]) {
        case 0:
            list = lEhfDraw_SetupShape(list, e, c, clip->frame, mtx, p, o);
            break;
        case 1:
            list = lEhfDraw_SetupFont(list, e, c, clip->frame, mtx, p);
            break;
        case 3:
            if (c->chr[6] != 0) {
                break;
            }
            if (o->flags & 0x80) {
                ev.m = m;
                ev.cx = &cx;
                ev.parent = mtx;
                ev.ratio = 0;
                ev.track = c->track;
                ev.start = c->start;
                ev.frame = clip->frame;
                ev.fn = lEhfDraw_GetAnimMatrix;
                if (o->eval_cb(c->depth, o->eval_arg, &ev) == 0) {
                    lEhfDraw_GetAnimMatrix(m, &cx, 0, c->track, c->start, clip->frame);
                }
            } else {
                lEhfDraw_GetAnimMatrix(m, &cx, 0, c->track, c->start, clip->frame);
            }
            sceVfpuMatrix4Mul(m2, mtx, m);
            mb = EHF_DIV256(cx.mul[2] * p->mul[2]);
            mg = EHF_DIV256(cx.mul[1] * p->mul[1]);
            ma = EHF_DIV256(cx.mul[3] * p->mul[3]);
            ab = cx.add[2] + EHF_DIV256(cx.mul[2] * p->add[2]);
            ag = cx.add[1] + EHF_DIV256(cx.mul[1] * p->add[1]);
            ar = cx.add[0] + EHF_DIV256(cx.mul[0] * p->add[0]);
            aa = cx.add[3] + EHF_DIV256(cx.mul[3] * p->add[3]);
            mr = EHF_DIV256(cx.mul[0] * p->mul[0]);
            cx.mul[0] = mr;
            cx.mul[1] = mg;
            cx.mul[2] = mb;
            cx.mul[3] = ma;
            cx.add[0] = ar;
            cx.add[1] = ag;
            cx.add[2] = ab;
            cx.add[3] = aa;
            list = lEhfDraw_DrawPrim(list, e, c, m2, &cx, o);
            break;
        default:
            return list;
        }
        if (c->clip > 0) {
            list = EhPckt_GuDisable(list, 3);
            list = EhPckt_GuPixelMask(list, 0);
        }
    next:
        c = c->next;
    } while (c != clip->child);
    if (masking >= 0) {
        list = EhPckt_GuDisable(list, 3);
    }
    return list;
}

/* Base matrix and color of a track at `frame`, interpolated between the surrounding keys. */
static void lEhfDraw_GetAnimMatrix(float *m, EhfColor *cx, int *ratio, EhfTrack *t, int start, int frame)
{
    unsigned short f;
    unsigned short size;
    unsigned char *lo;
    unsigned char *hi;
    unsigned char *k;
    unsigned char *pb;
    unsigned char *kb;
    int n;
    float w0;
    float w1;

    m[0] = t->m[0];
    m[1] = t->m[1];
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = t->m[2];
    m[5] = t->m[3];
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = 1.0f;
    m[11] = 0.0f;
    m[12] = t->m[4];
    m[13] = t->m[5];
    m[14] = 0.0f;
    m[15] = 1.0f;
    *cx = gEhfDraw_UnitCxForm;
    if (t->nkeys > 0) {
        f = frame - start;
        size = t->key_size;
        lo = t->keys;
        hi = lo + size * (t->nkeys - 1);
        if (!(*(unsigned short *)lo < f)) {
            k = lo;
            goto exact;
        }
        if (*(unsigned short *)hi <= f) {
            k = hi;
            goto exact;
        }
        n = hi - lo;
        k = lo + size * ((n / (int)size) / 2);
        while (n > (int)size) {
            if (*(unsigned short *)k == f) {
                goto exact;
            }
            if (*(unsigned short *)k < f) {
                lo = k;
            } else {
                hi = k;
            }
            n = hi - lo;
            k = lo + size * ((n / (int)size) / 2);
        }
        kb = k + size;
        w1 = ((float)f - (float)*(unsigned short *)k) /
             ((float)*(unsigned short *)kb - (float)*(unsigned short *)k);
        w0 = 1.0f - w1;
        k += 2;
        pb = kb + 2;
        if (t->flags & 1) {
            m[12] += w0 * (((short *)k)[0] * t->pos_scale) + w1 * (((short *)pb)[0] * t->pos_scale);
            m[13] += w0 * (((short *)k)[1] * t->pos_scale) + w1 * (((short *)pb)[1] * t->pos_scale);
            k += 4;
            pb += 4;
        }
        if (t->flags & 2) {
            m[0] += w0 * (((short *)k)[0] * t->scale_scale) + w1 * (((short *)pb)[0] * t->scale_scale);
            m[5] += w0 * (((short *)k)[1] * t->scale_scale) + w1 * (((short *)pb)[1] * t->scale_scale);
            k += 4;
            pb += 4;
        }
        if (t->flags & 4) {
            m[1] += w0 * (((short *)k)[0] * t->rot_scale) + w1 * (((short *)pb)[0] * t->rot_scale);
            m[4] += w0 * (((short *)k)[1] * t->rot_scale) + w1 * (((short *)pb)[1] * t->rot_scale);
            k += 4;
            pb += 4;
        }
        if (t->flags & 8) {
            cx->mul[0] = (signed char)k[0] * 2.015748f * w0 + (signed char)pb[0] * 2.015748f * w1;
            cx->mul[1] = (signed char)k[1] * 2.015748f * w0 + (signed char)pb[1] * 2.015748f * w1;
            cx->mul[2] = (signed char)k[2] * 2.015748f * w0 + (signed char)pb[2] * 2.015748f * w1;
            cx->mul[3] = (signed char)k[3] * 2.015748f * w0 + (signed char)pb[3] * 2.015748f * w1;
            k += 4;
            pb += 4;
        }
        if (t->flags & 0x30) {
            cx->add[0] = k[0] * w0 + pb[0] * w1;
            cx->add[1] = k[1] * w0 + pb[1] * w1;
            cx->add[2] = k[2] * w0 + pb[2] * w1;
            cx->add[3] = k[3] * w0 + pb[3] * w1;
            k += 4;
            pb += 4;
        }
        if (t->flags & 0x40) {
            if (ratio != 0) {
                *ratio = *(unsigned short *)k * w0 + *(unsigned short *)pb * w1;
            }
        } else if (ratio != 0) {
            *ratio = -1;
        }
        return;
    exact:
        k += 2;
        if (t->flags & 1) {
            m[12] += ((short *)k)[0] * t->pos_scale;
            m[13] += ((short *)k)[1] * t->pos_scale;
            k += 4;
        }
        if (t->flags & 2) {
            m[0] += ((short *)k)[0] * t->scale_scale;
            m[5] += ((short *)k)[1] * t->scale_scale;
            k += 4;
        }
        if (t->flags & 4) {
            m[1] += ((short *)k)[0] * t->rot_scale;
            m[4] += ((short *)k)[1] * t->rot_scale;
            k += 4;
        }
        if (t->flags & 8) {
            cx->mul[0] = (signed char)k[0] * 0x100 / 0x7F;
            cx->mul[1] = (signed char)k[1] * 0x100 / 0x7F;
            cx->mul[2] = (signed char)k[2] * 0x100 / 0x7F;
            cx->mul[3] = (signed char)k[3] * 0x100 / 0x7F;
            k += 4;
        }
        if (t->flags & 0x30) {
            cx->add[0] = k[0];
            cx->add[1] = k[1];
            cx->add[2] = k[2];
            cx->add[3] = k[3];
            k += 4;
        }
        if (t->flags & 0x40) {
            if (ratio != 0) {
                *ratio = *(unsigned short *)k;
            }
        } else if (ratio != 0) {
            *ratio = -1;
        }
    }
}

typedef struct EhfMesh {               /* 0x18 per mesh of a shape */
    unsigned int color;                /* +0x00 RGB, alpha in the low byte of the next word */
    unsigned int alpha;                /* +0x04 */
    unsigned int vtype;                /* +0x08 */
    unsigned int tex;                  /* +0x0C texture offset in the table, 0 untextured */
    int verts;                         /* +0x10 */
    unsigned int prim;                 /* +0x14 prim << 16 | count */
} EhfMesh;

void *lEhfDraw_SetupShape(void *list, EhfInst *e, EhfClip *c, unsigned int frame, float *mtx, EhfColor *p, EhfOpts *o)
{
    int ratio;
    EhfEval ev;
    float zero[3];
    float lpos[3];
    float m[16] __attribute__((aligned(8)));
    EhfColor cx __attribute__((aligned(8)));
    int *shape;
    int r;
    int a;
    int g;
    int b;
    int ar;
    int ag;
    int ab;
    int aa;
    EhfMesh *mh;
    EhfMesh *end;
    unsigned int cur;
    EhfTex *tex;
    unsigned int col;
    float w;

    ratio = -1;
    shape = c->chr;
    lEhfDraw_GetAnimMatrix(m, &cx, &ratio, c->track, c->start, frame);
    if (o->flags & 0x80) {
        ev.m = m;
        ev.cx = &cx;
        ev.ratio = &ratio;
        ev.parent = mtx;
        ev.track = c->track;
        ev.start = c->start;
        ev.fn = lEhfDraw_GetAnimMatrix;
        ev.frame = frame;
        if (o->eval_cb(c->depth, o->eval_arg, &ev) == 0) {
            lEhfDraw_GetAnimMatrix(m, &cx, &ratio, c->track, c->start, frame);
        }
    }
    b = EHF_DIV256(cx.mul[2] * p->mul[2]);
    g = EHF_DIV256(cx.mul[1] * p->mul[1]);
    a = EHF_DIV256(cx.mul[3] * p->mul[3]);
    ab = cx.add[2] + EHF_DIV256(cx.mul[2] * p->add[2]);
    ag = cx.add[1] + EHF_DIV256(cx.mul[1] * p->add[1]);
    ar = cx.add[0] + EHF_DIV256(cx.mul[0] * p->add[0]);
    aa = cx.add[3] + EHF_DIV256(cx.mul[3] * p->add[3]);
    r = EHF_DIV256(cx.mul[0] * p->mul[0]);
    cx.mul[0] = r;
    cx.mul[1] = g;
    cx.mul[2] = b;
    cx.mul[3] = a;
    cx.add[0] = ar;
    cx.add[1] = ag;
    cx.add[2] = ab;
    cx.add[3] = aa;
    cx.mul[2] = ALLEGREX_MIN(ALLEGREX_MAX(cx.mul[2], 0), 0xFF);
    cx.mul[1] = ALLEGREX_MIN(ALLEGREX_MAX(cx.mul[1], 0), 0xFF);
    cx.mul[0] = ALLEGREX_MIN(ALLEGREX_MAX(cx.mul[0], 0), 0xFF);
    cx.mul[3] = ALLEGREX_MIN(ALLEGREX_MAX(cx.mul[3], 0), 0xFF);
    list = EhPckt_GuAmbient(list, cx.mul[0] + ((cx.mul[1] << 8) + ((cx.mul[3] << 24) + (cx.mul[2] << 16))));
    EhfGeom_TransMatrix(m, ((float *)shape)[1], ((float *)shape)[2]);
    EhfGeom_ScaleMatrix(m, ((float *)shape)[3], ((float *)shape)[3]);
    sceVfpuMatrix4Mul(m, mtx, m);
    list = EhPckt_GuSetMatrix(list, 1, m);
    if (ratio >= 0) {
        w = (float)ratio;
        list = EhPckt_GuMorphWeight(1.0f - w * (1.0f / 65535.0f), list, 0);
        list = EhPckt_GuMorphWeight(w * (1.0f / 65535.0f), list, 1);
    }
    cur = 0xFFFFFFFF;
    if (o->flags & 0x100) {
        list = EhPckt_GuBlendFunc(list, 0, 2, 10, 0xFFFFFFFF, 0xFFFFFFFF);
    } else {
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    }
    mh = (EhfMesh *)((char *)shape + shape[4]);
    end = (EhfMesh *)((char *)mh + shape[5]);
    for (; mh < end; mh++) {
        if (mh->tex != 0) {
            if (cur != (mh->tex & 0xFFFF)) {
                list = EhPckt_GuEnable(list, 9);
                cur = (unsigned short)mh->tex;
                tex = (EhfTex *)((char *)e->file + e->hdr->tex + cur);
                list = EhPckt_GuTexFunc(list, 0, 1);
                if (o->tex_cb == 0) {
                    list = EhGimPckt_SetTextureSimple(list, tex->gim);
                } else {
                    list = o->tex_cb(list, o->tex_arg, tex, cur);
                }
                if ((o->flags & 0x100) || (tex->flags & 1)) {
                    list = EhPckt_GuBlendFunc(list, 0, 2, 10, 0xFFFFFFFF, 0xFFFFFFFF);
                } else {
                    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
                }
                if ((tex->flags & 0x10) || (o->flags & 0x400)) {
                    list = EhPckt_GuTexFilter(list, 1, 1);
                } else {
                    list = EhPckt_GuTexFilter(list, 0, 0);
                }
            }
        } else {
            cur = 0xFFFFFFFF;
            list = EhPckt_GuDisable(list, 9);
        }
        cx.add[2] = ALLEGREX_MIN(ALLEGREX_MAX(cx.add[2], 0), 0xFF);
        cx.add[1] = ALLEGREX_MIN(ALLEGREX_MAX(cx.add[1], 0), 0xFF);
        cx.add[0] = ALLEGREX_MIN(ALLEGREX_MAX(cx.add[0], 0), 0xFF);
        cx.add[3] = ALLEGREX_MIN(ALLEGREX_MAX(cx.add[3], 0), 0xFF);
        col = cx.add[0] + ((cx.add[1] << 8) + ((cx.add[3] << 24) + (cx.add[2] << 16)));
        list = EhPckt_GuModelColor(list, col, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
        list = EhPckt_GuMaterial(list, 1, ((unsigned char)mh->alpha << 24) + (mh->color & 0xFFFFFF));
        zero[0] = 0.0f;
        zero[1] = 0.0f;
        zero[2] = 0.0f;
        list = EhPckt_GuLightColor(list, 0, 2, col);
        list = EhPckt_GuLightColor(list, 0, 4, col);
        list = EhPckt_GuLight(list, 0, 0, 6, zero);
        lpos[0] = ehf_light_pos[0];
        lpos[1] = ehf_light_pos[1] * -1.0f;
        lpos[2] = ehf_light_pos[2];
        list = EhPckt_GuLightColor(list, 1, 2, col);
        list = EhPckt_GuLightColor(list, 1, 4, col);
        list = EhPckt_GuLight(list, 1, 0, 6, lpos);
        list = EhPckt_GuEnable(list, 0xB);
        list = EhPckt_GuLightMode(list, 1);
        list = EhPckt_GuDrawArray(list, (mh->prim >> 16) & 7, mh->vtype & 0xFFFFFF, mh->prim & 0xFFFF, 0,
                             (char *)shape + shape[6] + mh->verts);
    }
    return list;
}

typedef struct EhfGlyph {              /* 0x14 per glyph of a text */
    float x, y;
    float scale;
    unsigned int color;                /* +0x0C */
    int chr;                           /* +0x10 offset of the glyph shape in the character blob */
} EhfGlyph;

/* A text: one glyph shape per character, placed by its own offset and scale. */
void *lEhfDraw_SetupFont(void *list, EhfInst *e, EhfClip *c, unsigned int frame, float *mtx, EhfColor *p)
{
    int *txt = c->chr;
    EhfGlyph *gl = (EhfGlyph *)((char *)txt + txt[1]);
    EhfGlyph *end = (EhfGlyph *)((char *)gl + txt[2]);
    float base[16];
    float g2[16];
    float m[16];
    EhfColor cx;
    int mr, mg, mb, ma;
    int ar, ag, ab, aa;
    float *r;
    int *shape;
    EhfMesh *mh;
    EhfMesh *mend;

    lEhfDraw_GetAnimMatrix(m, &cx, 0, c->track, c->start, frame);
    r = (float *)txt;
    mb = EHF_DIV256(cx.mul[2] * p->mul[2]);
    mg = EHF_DIV256(cx.mul[1] * p->mul[1]);
    ma = EHF_DIV256(cx.mul[3] * p->mul[3]);
    ab = cx.add[2] + EHF_DIV256(cx.mul[2] * p->add[2]);
    ag = cx.add[1] + EHF_DIV256(cx.mul[1] * p->add[1]);
    ar = cx.add[0] + EHF_DIV256(cx.mul[0] * p->add[0]);
    aa = cx.add[3] + EHF_DIV256(cx.mul[3] * p->add[3]);
    mr = EHF_DIV256(cx.mul[0] * p->mul[0]);
    cx.mul[0] = mr;
    cx.mul[1] = mg;
    cx.mul[2] = mb;
    cx.mul[3] = ma;
    cx.add[0] = ar;
    cx.add[1] = ag;
    cx.add[2] = ab;
    cx.add[3] = aa;
    base[0] = r[5];
    base[1] = r[6];
    base[2] = 0.0f;
    base[3] = 0.0f;
    base[4] = r[7];
    base[5] = r[8];
    base[6] = 0.0f;
    base[7] = 0.0f;
    base[8] = 0.0f;
    base[9] = 0.0f;
    base[10] = 1.0f;
    base[11] = 0.0f;
    base[12] = r[9];
    base[13] = r[10];
    base[14] = 0.0f;
    base[15] = 1.0f;
    sceVfpuMatrix4Mul(m, m, base);
    sceVfpuMatrix4Mul(m, mtx, m);
    for (; gl < end; gl++) {
        g2[0] = m[0];
        g2[1] = m[1];
        g2[2] = m[2];
        g2[3] = m[3];
        g2[4] = m[4];
        g2[5] = m[5];
        g2[6] = m[6];
        g2[7] = m[7];
        g2[8] = m[8];
        g2[9] = m[9];
        g2[10] = m[10];
        g2[11] = m[11];
        g2[12] = m[12];
        g2[13] = m[13];
        g2[14] = m[14];
        g2[15] = m[15];
        EhfGeom_TransMatrix(g2, gl->x, gl->y);
        EhfGeom_ScaleMatrix(g2, gl->scale, gl->scale);
        shape = (int *)((char *)e->file + e->hdr->chars + gl->chr);
        EhfGeom_TransMatrix(g2, ((float *)shape)[1], ((float *)shape)[2]);
        list = EhPckt_GuSetMatrix(list, 1, g2);
        list = EhPckt_GuMaterial(list, 1, gl->color);
        mh = (EhfMesh *)((char *)shape + 0x20);
        mend = (EhfMesh *)((char *)mh + shape[3]);
        for (; mh < mend; mh++) {
            list = EhPckt_GuDrawArray(list, (mh->prim >> 16) & 7, mh->vtype & 0xFFFFFF, mh->prim & 0xFFFF, 0,
                                 (char *)shape + shape[4] + mh->verts);
        }
    }
    return list;
}

/* Rewinds `e` to frame 0 of `f` and replays up to the target frame (`keep`: called from the
   timeline at the end of the movie). */
int lEhfDraw_Restart(EhfInst *e, EhfFile *f, int keep)
{
    EhfClip *root;
    char *cmds;

    e->file = f;
    e->hdr = &f->h;
    e->movie = (EhfMovie *)((char *)f + f->h.movie);
    e->wait = 0;
    e->root.frame = 0;
    root = &e->root;
    cmds = (char *)f + e->hdr->cmds;
    e->root.cmd = (EhfCmd *)cmds;
    e->root.cmd_end = (EhfCmd *)(cmds + e->hdr->cmds_size);
    e->root.wait = 0;
    e->root.child = 0;
    e->root.frames = e->movie->frames;
    memset(root + 1, 0, e->hdr->inst_size - 0x50);
    if (keep) {
        while (root->frame != e->target) {
            root->frame--;
            lEhfDraw_ExecScript(e, root);
            root->frame++;
        }
    } else {
        root->frame--;
        lEhfDraw_ExecScript(e, root);
        while (root->frame != e->target) {
            lEhfDraw_ExecScript(e, root);
        }
    }
    e->ready = 1;
    return 1;
}

EhfClip *lEhfDraw_AllocItem(EhfInst *e)
{
    EhfClip *last = (EhfClip *)((char *)e + e->hdr->inst_size) - 1;
    EhfClip *c;

    for (c = e->pool; c <= last; c++) {
        if (c->chr == 0) {
            c->child = 0;
            return c;
        }
    }
    return 0;
}

/* Inserts `c` in the depth-sorted list `head` (replacing a clip at the same depth). */
EhfClip *lEhfDraw_InsertItem(EhfClip *head, EhfClip *c)
{
    EhfClip *k;

    if (head == 0) {
        c->prev = c;
        c->next = c;
        return c;
    }
    k = head;
    for (;;) {
        if (k->depth == c->depth) {
            if (k->child != 0) {
                lEhfDraw_RemoveChild(k);
            }
            if (k->next == k) {
                k->chr = 0;
                c->prev = c;
                c->next = c;
                return c;
            }
            k->chr = 0;
            c->prev = k->prev;
            c->next = k->next;
            c->prev->next = c;
            c->next->prev = c;
            if (k == head) {
                return c;
            }
            return head;
        }
        if (c->depth < k->depth) {
            c->prev = k->prev;
            c->next = k;
            c->prev->next = c;
            c->next->prev = c;
            if (k == head) {
                return c;
            }
            return head;
        }
        k = k->next;
        if (k == head) {
            c->next = head;
            (c->prev = head->prev)->next = c;
            c->next->prev = c;
            return head;
        }
    }
}

EhfClip *lEhfDraw_RemoveItem(EhfClip *head, unsigned int depth)
{
    EhfClip *k = head;

    do {
        if (k->depth == depth) {
            goto found;
        }
        k = k->next;
    } while (k != head);
    return head;
found:
    k->chr = 0;
    if (k->child != 0) {
        lEhfDraw_RemoveChild(k);
    }
    if (k->prev == k) {
        return 0;
    }
    k->prev->next = k->next;
    k->next->prev = k->prev;
    if (k == head) {
        head = k->next;
    }
    return head;
}

void lEhfDraw_RemoveChild(EhfClip *c)
{
    EhfClip *k = c->child;

    do {
        if (k->child != 0) {
            lEhfDraw_RemoveChild(k);
        }
        k->chr = 0;
        k = k->next;
    } while (k != c->child);
    c->child = 0;
}

void EhfGeom_ScaleMatrix(float *m, float sx, float sy)
{
    float s[16];

    sceVfpuMatrix4Unit(s);
    s[0] = sx;
    s[5] = sy;
    sceVfpuMatrix4Mul(m, m, s);
}

void EhfGeom_TransMatrix(float *m, float x, float y)
{
    float t[16];

    sceVfpuMatrix4Unit(t);
    t[12] = x;
    t[13] = y;
    sceVfpuMatrix4Mul(m, m, t);
}

void EhfGeom_RotationMatrix(float *m, int angle)
{
    float r[16];
    float a;
    float c;

    sceVfpuMatrix4Unit(r);
    a = angle * 3.1415927f / 32768.0f;
    c = sceVfpuScalarCos(a);
    r[4] = sceVfpuScalarSin(a);
    r[1] = -r[4];
    r[0] = c;
    r[5] = c;
    sceVfpuMatrix4Mul(m, m, r);
}

static float EhfGeom_DetMatrix(float *m)
{
    return m[0] * (m[5] * m[10] * m[15] + m[6] * m[11] * m[13] + m[7] * m[9] * m[14] - m[7] * m[10] * m[13] - m[6] * m[9] * m[15] - m[5] * m[11] * m[14])
         - m[1] * (m[4] * m[10] * m[15] + m[6] * m[11] * m[12] + m[7] * m[8] * m[14] - m[7] * m[10] * m[12] - m[6] * m[8] * m[15] - m[4] * m[11] * m[14])
         + m[2] * (m[4] * m[9] * m[15] + m[5] * m[11] * m[12] + m[7] * m[8] * m[13] - m[7] * m[9] * m[12] - m[5] * m[8] * m[15] - m[4] * m[11] * m[13])
         - m[3] * (m[4] * m[9] * m[14] + m[5] * m[10] * m[12] + m[6] * m[8] * m[13] - m[6] * m[9] * m[12] - m[5] * m[8] * m[14] - m[4] * m[10] * m[13]);
}

void EhfGeom_InvertMatrix(float *out, float *m)
{
    float m0 = m[0], m1 = m[1], m2 = m[2], m3 = m[3];
    float m4 = m[4], m5 = m[5], m6 = m[6], m7 = m[7];
    float m8 = m[8], m9 = m[9], m10 = m[10], m11 = m[11];
    float m12 = m[12], m13 = m[13], m14 = m[14], m15 = m[15];
    float a = m6 * m11 - m7 * m10;
    float b = m6 * m15 - m7 * m14;
    float c = m10 * m15 - m11 * m14;
    float d = m2 * m11 - m3 * m10;
    float f = m2 * m15 - m3 * m14;
    float g = m2 * m7 - m3 * m6;
    float h = m4 * m9 - m5 * m8;
    float i = m4 * m13 - m5 * m12;
    float j = m8 * m13 - m9 * m12;
    float k = m0 * m9 - m1 * m8;
    float l = m0 * m13 - m1 * m12;
    float n = m0 * m5 - m1 * m4;
    float det = 1.0f / EhfGeom_DetMatrix(m);
    float ndet = -det;

    out[0] = det * (m13 * a + (m5 * c - m9 * b));
    out[4] = ndet * (m12 * a + (m4 * c - m8 * b));
    out[8] = det * (m15 * h + (m7 * j - m11 * i));
    out[12] = ndet * (m14 * h + (m6 * j - m10 * i));
    out[1] = ndet * (m13 * d + (m1 * c - m9 * f));
    out[5] = det * (m12 * d + (m0 * c - m8 * f));
    out[9] = ndet * (m15 * k + (m3 * j - m11 * l));
    out[13] = det * (m14 * k + (m2 * j - m10 * l));
    out[2] = det * (m13 * g + (m1 * b - m5 * f));
    out[6] = ndet * (m12 * g + (m0 * b - m4 * f));
    out[10] = det * (m15 * n + (m3 * i - m7 * l));
    out[14] = ndet * (m14 * n + (m2 * i - m6 * l));
    out[3] = ndet * (m9 * g + (m1 * a - m5 * d));
    out[7] = det * (m8 * g + (m0 * a - m4 * d));
    out[11] = ndet * (m11 * n + (m3 * h - m7 * k));
    out[15] = det * (m10 * n + (m2 * h - m6 * k));
}

#include "ehfile.h"
typedef struct EhpEntry {              /* 8 bytes, after the 0x10-byte header */
    int name;                          /* offset of the name */
    int data;                          /* offset of the data */
} EhpEntry;
typedef struct EhpPack {
    int magic;                         /* "EHP" + version in the high byte */
    unsigned int size;                 /* +0x04 */
    unsigned int bind;                 /* +0x08 "BIND" once relocated */
    int count;                         /* +0x0C */
    EhpEntry e[1];                     /* +0x10 zero-terminated */
} EhpPack;
typedef void (*EhpHandler)(int load, void *data, int size, EhpPack *pack);
typedef struct EhpState {              /* 0x089048A4 */
    void (*pending)(EhpPack *pack);    /* called once the pack being loaded is relocated */
    int n;                             /* +0x04 */
    unsigned int ext[8];               /* +0x08 extension as a little-endian word (".abc") */
    EhpHandler handler[8];             /* +0x28 */
    EhpPack *cur;                      /* +0x48 pack whose TMS set is being relocated */
} EhpState;
typedef struct EhpMount {              /* 0x104 */
    EhpPack *pack;
    char path[0x100];
} EhpMount;
typedef struct EhfTexName {            /* texture entry before the GIM is bound: its name */
    int unk0;
    void *gim;
    int size;
} EhfTexName;
#define EHP_VERSION(p) ((p)->magic >> 24 & 0xFF)
#define EXT4(p) ((p)[3] * 0x1000000 + ((p)[0] + (p)[1] * 0x100 + (p)[2] * 0x10000))
extern EhpState lEhFolder_efl;             /* 0x089048A4 */
extern int lEhFolder2_FdSS;                /* 0x08903860 */
extern EhpMount lEhFolder2_FdTbl[16];     /* 0x08903864 */
int EhGum_GetCurMatrixMode(void);
void EhGum_Ortho(float l, float r, float b, float t, float n, float f);
int EhFile_Read(int dir, const char *name, void *buf, int size);
int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
int EhFile_NbReadPartially(int dir, const char *name, void *buf, int offset, int size, int (*cb)(void *, int), void *arg);
void mem_move(void *dst, void *src, unsigned int n);
char *strrchr_str(char *s, int c);
void tgMtrlAnim_Setup(void *p);
void tgMotion_Setup(void *p);
void tgMesh_RegisterTextureBindCB(void *(*fn)(char *name));
void tgMesh_Setup(void *p);
void EhGim_Setup(void *gim);
int EhFolder_CheckMagic(EhpPack *p);
EhpEntry *lEhFolder_SearchFile(EhpPack *p, const char *name);
int lEhFolder_GetFileSizeSub(EhpPack *p, EhpEntry *e);
int lEhFolder_InitializeAfterLoad(EhpPack *p, int result);
int lEhFolder_BindAddress(EhpPack *p);
char *lEhFolder_SearchSuffix(char *name);
int lEhFolder_GimInEhf(EhpPack *p, EhfTexName *t);
void *lEhFolder_TmsTexBindCB(char *name);

/* ORs one byte of `flags` into the flags of each texture entry of an EHF file. */
int EhfDraw_SetTmf(char *f, unsigned char *flags)
{
    int *h;
    char *t;
    char *end;
    int i;

    i = 0;
    h = (int *)(f + 0x10);
    if (h[8] == 0) {
        return 1;
    }
    t = f + h[8];
    end = t + h[9];
    for (; t < end; t += 0x10) {
        *(unsigned int *)(t + 0xC) |= flags[i];
        i++;
    }
    return 1;
}

/* Projection for 2D drawing: ortho 480x272, previous matrix mode saved. */
/* returns the list (the tail is jal EhGumPckt_SetCurMatrix; every caller does list = EhfDraw_SetupViewPre(list)) */
void *EhfDraw_SetupViewPre(void *list)
{
    gfx_saved_mtx_mode = EhGum_GetCurMatrixMode();
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Ortho(0.0f, 480.0f, 272.0f, 0.0f, -1000.0f, 1000.0f);
    return EhGumPckt_SetCurMatrix(list);
}

void *EhfDraw_SetupViewPost(void *list)
{
    EhGum_MatrixMode(0);
    EhGum_PopMatrix();
    list = EhGumPckt_SetCurMatrix(list);
    if (gfx_saved_mtx_mode != -1) {
        EhGum_MatrixMode(gfx_saved_mtx_mode);
        gfx_saved_mtx_mode = -1;
    }
    return list;
}
