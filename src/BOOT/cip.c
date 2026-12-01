// @range 0x08853A2C-0x08854920
// @data 0x088EF28C-0x088EF468
// @rodata 0x088B4960-0x088B499C
/* Scene stack (push/pop/reset of gmodule scenes by id, with the transition record the scene reads
   on start) and the CIP/CPM card image reader: slot ring filled by EhFile_NbReadPartially callbacks,
   either on demand (YgSysCIP_GetGimImage/YgSysCIP_SetCardTexture) or sequentially 10 slots at a time (prefetch). */
#include "psp.h"
#include "libc.h"
#include "game.h"
#include "ehfile.h"
#include "ehsys.h"
#include "cip.h"
int EhFile_NbReadPartially(int dir, const char *name, void *buf, int offset, int size, EhfileCallback cb, void *arg);

unsigned char *lYgSys_GetModeShiftWorkPtr(void);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexImage(void *list, int mip, int w, int h, int stride, const void *data);

int lCIP_Header1stReadEnd(void *handle, int n);
int lCIP_HeaderAllReadEnd(Cip *c, int n);
int lCIP_BackReadNextCard(Cip *c);
unsigned char *lCIP_GetUnusedImageArea(Cip *c);
static CipEntry *lCIP_GetOffsetTableTop(Cip *c);
int lCIP_CardImageReadEnd(Cip *c, int n);
void lCIP_AllReadStart(Cip *c, int idx);
int lCIP_AllReadReadEnd(void *handle, int n);
static int lCIP_IsMiddle(Cip *c);             /* static: lets the compiler keep t-registers live across the call in lCIP_SetCardTexture */
void *lCIP_SetCardTexture(void *list, Cip *c, void *data);

const char *lYgSys_ModeShift_GetPrxName(int id)
{
    switch (id) {
    case 1: return "libdebug_menu";
    case 2: return "libstory";
    case 3: return "libduel_draw";
    case 4: return "libdeck";
    case 5: return "libfield";
    case 6: return "libduel_mgr";
    case 7: return "libshop";
    case 8: return "libsdchr_viewer";
    case 9: return "liblabo";
    case 10: return "libmovie_viewer";
    case 11: return "libcutin_viewer";
    case 12: return "libsand_box";
    case 13: return "libtitle";
    case 14: return "libhtml_view";
    default: return "unknown";
    }
}

void YgSys_ModeShift_Call(unsigned short from, unsigned short scene, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e = &s->stack[s->count++];

    e->type = 1;
    e->from = from;
    e->scene = scene;
    e->arg = arg;
    memcpy(&s->cur, e, sizeof(SceneTrans));
    EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(scene));
}

/* Returns to the scene recorded by the last YgSys_ModeShift_Call (its `from`). */
void YgSys_ModeShift_Return(unsigned short from, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e = &s->stack[s->count - 1];

    s->cur.type = 2;
    s->cur.from = from;
    s->cur.scene = e->from;
    s->cur.arg = arg;
    s->count--;
    EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(s->cur.scene));
}

/* The `from` of the top entry when it was pushed for `scene`, else 0xF. */
unsigned short YgSys_ModeShift_GetFromID(unsigned short scene)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e;

    if (s->count == 0)
        return 0xF;
    e = &s->stack[s->count - 1];
    if (e->scene != scene)
        return 0xF;
    return e->from;
}

void YgSys_ModeShift_GetLatestInfo(SceneTrans *out)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    memcpy(out, &s->cur, sizeof(SceneTrans));
}

/* Sem propagação de cópias: o original mantém (int)scene num 5º $s através do memset (rodada 28). */
#ifdef __MWERKS__
#pragma opt_propagation off
#endif
void YgSys_ModeShift_ForceJump(unsigned short from, unsigned short scene, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();

    {
        int id = scene;
        memset(s, 0, sizeof(SceneStack));
        s->cur.type = 3;
        s->cur.from = from;
        s->cur.scene = scene;
        s->cur.arg = arg;
        EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(id));
    }
}
#ifdef __MWERKS__
#pragma opt_propagation reset
#endif

const char *lg_apchCIPName[6] = {
#if VERSION == VERSION_JP
    "card/cardh_j.cip", "card/cardh_e.cip", "card/cardh_j.cip",
    "card/cardh_j.cip", "card/cardh_j.cip", "card/cardh_j.cip",
#else
    "card/cardh_j.cip", "card/cardh_e.cip", "card/cardh_g.cip",
    "card/cardh_f.cip", "card/cardh_i.cip", "card/cardh_s.cip",
#endif
};

void *YgSysCIP_CreateHandle(void *handle, int bufsize, int prefetch)
{
    Cip *c = (Cip *)handle;

    memset(c, 0, sizeof(Cip));
    c->dir = 3;
    c->bufsize = bufsize;
    c->prefetch = prefetch;
    strcpy(c->path, lg_apchCIPName[YgSys_GetLang()]);
    EhFile_NbReadPartially(c->dir, c->path, &c->hdr, 0, 0x800, (EhfileCallback)lCIP_Header1stReadEnd, c);
    return c;
}

const char *lg_apchCIPmName[6] = {
#if VERSION == VERSION_JP
    "card/cardm_j.cip", "card/cardm_e.cip", "card/cardm_j.cip",
    "card/cardm_j.cip", "card/cardm_j.cip", "card/cardm_j.cip",
#else
    "card/cardm_j.cip", "card/cardm_e.cip", "card/cardm_g.cip",
    "card/cardm_f.cip", "card/cardm_i.cip", "card/cardm_s.cip",
#endif
};

void *YgSysCIP_CreateMiddleHandle(void *handle, int bufsize, int prefetch)
{
    Cip *c = (Cip *)handle;

    memset(c, 0, sizeof(Cip));
    c->dir = 3;
    c->bufsize = bufsize;
    c->prefetch = prefetch;
    strcpy(c->path, lg_apchCIPmName[YgSys_GetLang()]);
    EhFile_NbReadPartially(c->dir, c->path, &c->hdr, 0, 0x800, (EhfileCallback)lCIP_Header1stReadEnd, c);
    return c;
}

int YgSysCIP_IsCreated(Cip *c)
{
    return c->ready;
}

void YgSysCIP_DestroyHandle(Cip *c)
{
    c->closed = 1;
}

/* Nonzero when no read is in flight (and, in prefetch mode, the whole file has been read). */
int YgSysCIP_IsDestroyed(Cip *c)
{
    if (c->busy)
        return 0;
    if (c->prefetch && c->prefetch_idx >= 0)
        return 0;
    return 1;
}

/* Returns the image pointer when card `id` (variant `variant`) is loaded, else queues it and returns 0. */
unsigned int YgSysCIP_GetGimImage(void *handle, int id, int variant)
{
    Cip *c = (Cip *)handle;
    CipEntry *e;
    unsigned char *base;
    int i, idx;

    if (c == 0 || !c->ready || c->closed)
        return 0;
    if (id < c->hdr.first_id || c->hdr.last_id < id)
        return 0;
    if (lCIP_IsMiddle(c))
        return 0;
    idx = id - c->hdr.first_id;
    base = (unsigned char *)&c->hdr;
    e = &lCIP_GetOffsetTableTop(c)[idx];
    if (e->chunk == 0)
        return 0;
    if (e->chunk & 0x80000000) {
        e = (CipEntry *)(base + (e->chunk & 0x7FFFFFFF));
        for (i = 0; i < variant && !(e->chunk & 0x80000000); i++)
            e++;
    }
    if (e->data > 0x10)
        return e->data;
    if (e->data == 2)
        return 0;
    e->data = 1;
    if (!c->busy) {
        c->busy = 1;
        if (lCIP_BackReadNextCard(c) == 0)
            c->busy = 0;
    }
    return 0;
}

/* Appends the texture commands for card `id` to the display list when loaded (queues it otherwise). */
unsigned int *YgSysCIP_SetCardTexture(unsigned int *list, void *handle, int id, int variant, int *loaded_out)
{
    Cip *c = (Cip *)handle;
    CipEntry *e;
    unsigned char *base;
    int i, first;

    if (loaded_out != 0)
        *loaded_out = 0;
    if (c == 0 || !c->ready || c->closed)
        return list;
    first = c->hdr.first_id;
    if (id < first || c->hdr.last_id < id)
        return list;
    base = (unsigned char *)&c->hdr;
    e = &lCIP_GetOffsetTableTop(c)[id - first];
    if (e->chunk == 0) {
        *list = 0;
        return list + 1;
    }
    if (e->chunk & 0x80000000) {
        e = (CipEntry *)(base + (e->chunk & 0x7FFFFFFF));
        for (i = 0; i < variant && !(e->chunk & 0x80000000); i++)
            e++;
    }
    if (e->data > 0x10) {
        if (loaded_out != 0)
            *loaded_out = 1;
        return lCIP_SetCardTexture(list, c, (void *)e->data);
    }
    if (e->data == 2)
        return list;
    e->data = 1;
    if (!c->busy) {
        c->busy = 1;
        if (lCIP_BackReadNextCard(c) == 0)
            c->busy = 0;
    }
    return list;
}

/* 1 when the image is not loaded yet, 0 when it is; negative on bad arguments. */
int YgSysCIP_GetCardStatus(void *handle, int id, int variant)
{
    Cip *c = (Cip *)handle;
    CipEntry *e;
    int i, first;

    if (handle == 0 || c->closed)
        return -1;
    if (!YgSysCIP_IsCreated(c))
        return -2;
    first = c->hdr.first_id;
    if (id < first || c->hdr.last_id < id)
        return -3;
    e = &lCIP_GetOffsetTableTop(c)[id - first];
    if (e == 0 || e->chunk == 0)
        return -3;
    if ((e->chunk & 0x80000000) == 0) {
        if (variant != 0)
            return -4;
    } else {
        e = (CipEntry *)((unsigned char *)&c->hdr + (e->chunk & 0x7FFFFFFF));
        for (i = 0; i < variant && !(e->chunk & 0x80000000); i++)
            e++;
        if (i != variant)
            return -4;
    }
    if (e->data < 0x11)
        return 1;
    return 0;
}

/* ehfile callback for the first 0x800 bytes: fetch the rest of the table if it is larger. */
int lCIP_Header1stReadEnd(void *handle, int n)
{
    Cip *c;

    if (n <= 0)
        return 0;
    c = (Cip *)handle;
    if (c->hdr.table_size <= 0x800)
        return lCIP_HeaderAllReadEnd(c, n);
    EhFile_NbReadPartially(c->dir, c->path, (unsigned char *)&c->hdr + 0x800, 0x800, c->hdr.table_size - 0x800,
                      (EhfileCallback)lCIP_HeaderAllReadEnd, c);
    return 1;
}

int lCIP_HeaderAllReadEnd(Cip *c, int n)
{
    if (n <= 0)
        return 0;
    c->slots = (unsigned char *)c + c->hdr.table_size + 0xAC;
    c->slots = (unsigned char *)(((int)c->slots + 15) & ~15);
    c->nslots = (unsigned int)(c->bufsize - (int)c->slots + (int)c) / (unsigned int)(c->hdr.chunks << 11);
    c->next_slot = 0;
    c->unka0 = 0;
    c->ready = 1;
    if (c->prefetch)
        lCIP_AllReadStart(c, 0);
    return 1;
}

/* Starts reading the first requested entry; 0 when there is none. */
int lCIP_BackReadNextCard(Cip *c)
{
    CipEntry *e;
    unsigned char *buf;

    if (c->closed)
        return 0;
    for (e = lCIP_GetOffsetTableTop(c); e->chunk != 0xFFFFFFFF; e++) {
        if (e->data == 1)
            break;
    }
    if (e->chunk == 0xFFFFFFFF)
        return 0;
    if (c->prefetch)
        buf = c->slots + (((e->chunk & 0x7FFFFFFF) - (((c->hdr.table_size + 0x7FF) & ~0x7FF) >> 11)) << 11);
    else
        buf = lCIP_GetUnusedImageArea(c);
    c->cur = e;
    c->cur_buf = buf;
    e->data = 2;
    EhFile_NbReadPartially(c->dir, c->path, buf, (e->chunk & 0x7FFFFFFF) << 11, c->hdr.chunks << 11,
                      (EhfileCallback)lCIP_CardImageReadEnd, c);
    return 1;
}

/* Next slot of the ring; any entry still pointing at it is unloaded. */
unsigned char *lCIP_GetUnusedImageArea(Cip *c)
{
    CipEntry *e;
    unsigned char *buf;

    buf = c->slots + ((c->next_slot * c->hdr.chunks) << 11);
    c->next_slot++;
    if (c->next_slot >= c->nslots)
        c->next_slot = 0;
    for (e = lCIP_GetOffsetTableTop(c); e->chunk != 0xFFFFFFFF; e++) {
        if (e->data == (unsigned int)buf)
            e->data = 0;
    }
    return buf;
}

static CipEntry *lCIP_GetOffsetTableTop(Cip *c)
{
    return (CipEntry *)((unsigned char *)&c->hdr + c->hdr.table_off);
}

int lCIP_CardImageReadEnd(Cip *c, int n)
{
    if (n <= 0) {
        if (!c->closed)
            return 0;
    } else {
        c->cur->data = (unsigned int)c->cur_buf;
        c->cur = 0;
        c->cur_buf = 0;
        if (lCIP_BackReadNextCard(c) != 0)
            goto done;                  /* the original shares one `busy = 0` block between both paths */
    }
    c->busy = 0;
done:
    return 1;
}

/* Reads 10 slots starting at slot `idx` straight into the ring (prefetch mode). */
void lCIP_AllReadStart(Cip *c, int idx)
{
    int off;

    if (c->closed) {
        c->prefetch_idx = -1;
        return;
    }
    c->prefetch_idx = idx;
    off = (idx * c->hdr.chunks) << 11;
    EhFile_NbReadPartially(c->dir, c->path, c->slots + off, ((c->hdr.table_size + 0x7FF) & ~0x7FF) + off,
                      c->hdr.chunks * 0x5000, (EhfileCallback)lCIP_AllReadReadEnd, c);
}

int lCIP_AllReadReadEnd(void *handle, int n)
{
    Cip *c = (Cip *)handle;
    CipEntry *e;
    unsigned char *chunk;              /* a chunk number; pointer-typed so mwcc allocates it like the original */
    unsigned int buf, base;
    int nread, slot, i;
    unsigned int chunks;

    if (n < 0) {
        if (!c->closed)
            return 0;
    } else {
        base = ((c->hdr.table_size + 0x7FF) & ~0x7FF) >> 11;
        nread = n / (unsigned int)(c->hdr.chunks << 11);
        for (i = 0; i < nread; i++) {
            chunks = c->hdr.chunks;
            slot = c->prefetch_idx + i;
            buf = (unsigned int)(c->slots + slot * (chunks << 11));
            chunk = (unsigned char *)(base + chunks * slot);
            for (e = lCIP_GetOffsetTableTop(c); e->chunk != 0xFFFFFFFF; e++) {
                if ((e->chunk & 0x7FFFFFFF) == (unsigned int)chunk) {
                    e->data = buf;
                    break;
                }
            }
        }
        if (nread == 10) {
            lCIP_AllReadStart(c, c->prefetch_idx + 10);
            return 1;
        }
    }
    c->prefetch_idx = -1;
    return 1;
}


static int lCIP_IsMiddle(Cip *c)
{
    return c->hdr.magic == 0x1A4D5043;   /* "CPM\x1a" */
}

/* CIP images are GIMs; CPM images are raw 64x64 CLUT textures. */
void *lCIP_SetCardTexture(void *list, Cip *c, void *data)
{
    if (!lCIP_IsMiddle(c))
        return EhGimPckt_SetTextureSimple(list, data);
    list = EhPckt_GuTexMode(list, 8, 0, 0, 0);
    return EhPckt_GuTexImage(list, 0, 0x40, 0x40, 0x40, data);
}
