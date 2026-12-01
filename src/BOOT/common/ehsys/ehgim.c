// @range 0x08835650-0x088362E8
// @rodata 0x0887536C-0x08875390
/* common\ehsys\ehgim.c (original path, from the JP BOOT's debug info: symbols/jp/BOOT.files.tsv).
   GIM textures: block search in the GIM tree, texture setup (format, image of a frame, CLUT of
   the palette block), sprite-sheet cells, and binding a texture from outside a display list. A
   GIM loaded in VRAM records the address and the frame there in place of the "PSP" signature.
   Then the VRAM texture area after the framebuffers (0x158000 bytes of EDRAM): a bump allocator, upload
   of a GIM image frame into it, and a walk over the GIM blocks whose per-type handling was compiled out. */
#include "psp.h"
#include "libc.h"

typedef struct GimBlock {
    unsigned short id;                 /* 4 image, 5 palette */
    unsigned short unk2;
    unsigned int size;                 /* +0x04 */
    unsigned int child;                /* +0x08 offset of the first child */
    unsigned int data;                 /* +0x0C offset of the data */
} GimBlock;

typedef struct GimImage {              /* image or palette data */
    unsigned short hsize;
    unsigned short unk2;
    unsigned short format;             /* +0x04 */
    unsigned short order;              /* +0x06 swizzle */
    unsigned short width;              /* +0x08 */
    unsigned short height;             /* +0x0A */
    unsigned short bpp;                /* +0x0C */
    unsigned short align;              /* +0x0E pitch alignment in bytes */
    unsigned char pad10[8];
    int offsets;                       /* +0x18 offset of the per-frame offsets */
    unsigned char pad1c[0xE];
    unsigned short cells;              /* +0x2A cells per frame */
    unsigned short type;               /* +0x2C 3 sequence */
    unsigned short frames;             /* +0x2E */
} GimImage;

typedef struct Gim {
    char magic[8];                     /* "MIG.00.1" */
    unsigned int vram;                 /* +0x08 "PSP", or the VRAM address of the image */
    int vram_frame;                    /* +0x0C frame resident in VRAM */
    GimBlock root;                     /* +0x10 */
} Gim;

void *EhPckt_GetCurType(void);
void EhPckt_Close(void *p);
void *EhPckt_Open(void *layer, unsigned int *size);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void *EhPckt_GuTexMode(void *list, int psm, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexImage(void *list, int mip, int w, int h, int tbw, void *addr);
void *EhPckt_GuClutMode(void *list, int psm, int shift, int mask, int start);
void *EhPckt_GuClutLoad(void *list, int n, void *clut);

GimBlock *lEhGim_SearchChunk(GimBlock *b, GimBlock *end, unsigned int id, int nth);
void *EhGimPckt_SetTextureFrame(void *list, Gim *g, int frame);

void EhGim_Setup(Gim *g)
{
    g->vram = 0;
    g->vram_frame = 0;
}

/* Sets the texture of `g` in the current GE list outside of the drawing code: closes the
   sub-list, emits the texture, reopens it. */
void EhGim_SetTextureSimple(Gim *g)
{
    void *layer;
    void *base;
    int n;
    void *list;
    void *layer2;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhGimPckt_SetTextureFrame(EhPckt_Open(layer, 0), g, 0);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

void *EhGimPckt_SetTextureSimple(void *list, Gim *g)
{
    return EhGimPckt_SetTextureFrame(list, g, 0);
}

void EhGim_SetTextureFrame(Gim *g, int frame)
{
    void *layer;
    void *base;
    int n;
    void *list;
    void *layer2;
    void *buf;
    unsigned int size;

    layer = EhPckt_GetCurType();
    base = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)base + n - 8);
    list = EhGimPckt_SetTextureFrame(EhPckt_Open(layer, 0), g, frame);
    layer2 = EhPckt_GetCurType();
    EhPckt_Close(list);
    EhPckt_SetPtr(buf = EhPckt_Open(layer2, &size));
    sceGuStart(2, buf, size);
}

/* Texture mode and image of `frame` of the GIM's image, then its CLUT when it has a palette. */
void *EhGimPckt_SetTextureFrame(void *list, Gim *g, int frame)
{
    GimBlock *root = &g->root;
    unsigned int *sz = &root->size;
    GimBlock *pal = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 5, 0);
    GimBlock *blk = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 4, 0);
    GimImage *img = (GimImage *)((char *)blk + blk->data);
    GimImage *clut;
    int off;
    int mask;
    int n;

    if (img->type == 3) {
        off = ((int *)((char *)img + img->offsets))[frame % img->frames];
    } else {
        off = *(int *)((char *)img + img->offsets);
    }
    list = EhPckt_GuTexMode(list, img->format, 0, 0, img->order);
    mask = (img->align << 3) / img->bpp - 1;
    if (g->vram != 0 && g->vram != 0x505350 && g->vram_frame == frame) {
        list = EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (void *)g->vram);
    } else {
        list = EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (char *)img + off);
    }
    if (pal != 0) {
        clut = (GimImage *)((char *)pal + pal->data);
        if (clut->format == 3) {
            switch (img->format) {
            case 4:
                n = 2;
                break;
            case 5:
                n = 0x20;
                break;
            }
        } else {
            switch (img->format) {
            case 4:
                n = 1;
                break;
            case 5:
                n = 0x10;
                break;
            }
        }
        if (clut->type == 3) {
            off = ((int *)((char *)clut + clut->offsets))[frame % clut->frames];
        } else {
            off = *(int *)((char *)clut + clut->offsets);
        }
        list = EhPckt_GuClutMode(list, clut->format, 0, 0xFF, 0);
        list = EhPckt_GuClutLoad(list, n, (char *)clut + off);
    }
    return list;
}

/* Same with a cell of a sprite sheet: image cell `cell` of `frame`, palette cell `pcell` of
   palette frame `pframe` (cells clamped to the sheet). */
void *EhGimPckt_SetTextureFrameLevel(void *list, Gim *g, int frame, int cell, int pframe, int pcell)
{
    GimBlock *root = &g->root;
    unsigned int *sz = &root->size;
    GimBlock *pal = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 5, 0);
    GimBlock *blk = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 4, 0);
    GimImage *img = (GimImage *)((char *)blk + blk->data);
    GimImage *clut;
    int off;
    int mask;
    int n;

    if (img->type == 3) {
        if (cell < 0) {
            cell = 0;
        } else if (cell >= img->cells) {
            cell = img->cells - 1;
        }
        off = ((int *)((char *)img + img->offsets))[cell + img->cells * (frame % img->frames)];
    } else {
        off = *(int *)((char *)img + img->offsets);
    }
    list = EhPckt_GuTexMode(list, img->format, 0, 0, img->order);
    mask = (img->align << 3) / img->bpp - 1;
    if (g->vram != 0 && g->vram != 0x505350 && g->vram_frame == frame) {
        list = EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (void *)g->vram);
    } else {
        list = EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (char *)img + off);
    }
    if (pal != 0) {
        clut = (GimImage *)((char *)pal + pal->data);
        if (clut->format == 3) {
            switch (img->format) {
            case 4:
                n = 2;
                break;
            case 5:
                n = 0x20;
                break;
            }
        } else {
            switch (img->format) {
            case 4:
                n = 1;
                break;
            case 5:
                n = 0x10;
                break;
            }
        }
        if (clut->type == 3) {
            if (pcell < 0) {
                pcell = 0;
            } else if (pcell >= clut->cells) {
                pcell = clut->cells - 1;
            }
            off = ((int *)((char *)clut + clut->offsets))[pcell + clut->cells * (pframe % clut->frames)];
        } else {
            off = *(int *)((char *)clut + clut->offsets);
        }
        list = EhPckt_GuClutMode(list, clut->format, 0, 0xFF, 0);
        list = EhPckt_GuClutLoad(list, n, (char *)clut + off);
    }
    return list;
}

/* Image only, no CLUT. */
void *EhGimPckt_SetTextureFrame_NoClutLoad(void *list, Gim *g, int frame)
{
    GimBlock *root = &g->root;
    GimBlock *blk = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + root->size), 4, 0);
    GimImage *img = (GimImage *)((char *)blk + blk->data);
    int off;
    int mask;

    if (img->type == 3) {
        off = ((int *)((char *)img + img->offsets))[frame % img->frames];
    } else {
        off = *(int *)((char *)img + img->offsets);
    }
    list = EhPckt_GuTexMode(list, img->format, 0, 0, img->order);
    mask = (img->align << 3) / img->bpp - 1;
    if (g->vram != 0 && g->vram != 0x505350 && g->vram_frame == frame) {
        return EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (void *)g->vram);
    }
    return EhPckt_GuTexImage(list, 0, img->width, img->height, ~mask & img->width + mask, (char *)img + off);
}

/* `nth` block with `id` among the siblings from `b` (depth first). */
GimBlock *lEhGim_SearchChunk(GimBlock *blk, GimBlock *end, unsigned int id, int nth)
{
    GimBlock *r;
    GimBlock *b = blk;

    for (;;) {
        if (b->id == id) {
            if (nth == 0) {
                return b;
            }
            nth--;
        }
        if (b->child < b->size) {
            r = lEhGim_SearchChunk((GimBlock *)((char *)b + ((volatile GimBlock *)b)->child), end, id, nth);  /* reloaded */
            if (r != 0) {
                return r;
            }
        }
        b = (GimBlock *)((char *)b + b->size);
        if (b >= end) {
            break;
        }
    }
    return 0;
}

/* Data of the image (4) or palette (5) block. */
void *EhGim_GetTextureInfo(Gim *g, int id)
{
    GimBlock *root = &g->root;
    unsigned int *sz = &root->size;
    GimBlock *pal = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 5, 0);
    GimBlock *blk = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 4, 0);

    if (id == 4) {
        return (char *)blk + blk->data;
    }
    if (id == 5) {
        return (char *)pal + pal->data;
    }
    return 0;
}

typedef struct VramArea {              /* 0x08905098 */
    char *base;
    char *next;
    int size;
} VramArea;

extern VramArea lg_EhGimMng_Local;

void *sceGeEdramGetAddr(void);
int sceGeEdramGetSize(void);
int lEhGim_PrintChunk(GimBlock *b, Gim *g, GimBlock *end);

void EhGimMng_Init(void)
{
    char *edram = sceGeEdramGetAddr();
    int size = sceGeEdramGetSize();

    lg_EhGimMng_Local.base = edram + 0x158000;
    lg_EhGimMng_Local.next = lg_EhGimMng_Local.base;
    lg_EhGimMng_Local.size = size - (lg_EhGimMng_Local.base - edram);
}

void EhGimMng_SetCacheAreaSize(int size)
{
    sceGeEdramGetSize();
    lg_EhGimMng_Local.size = size;
}

void EhGimMng_ClearVramTex(void)
{
    lg_EhGimMng_Local.next = lg_EhGimMng_Local.base;
}

void *EhGimMng_ReserveCacheArea(int size)
{
    VramArea *va = &lg_EhGimMng_Local;
    char *end = va->next + size;

    if ((unsigned int)(lg_EhGimMng_Local.base + lg_EhGimMng_Local.size) < (unsigned int)end) {
        return 0;
    }
    end = va->next;
    va->next = end + size;
    return end;
}

/* Copies image frame `frame` of `g` into VRAM; -1 when the area is full. */
int EhGimMng_CacheGimTexture(Gim *g, int frame)
{
    GimBlock *root = &g->root;
    unsigned int *sz = &root->size;
    GimBlock *blk;
    GimImage *img;
    int off;
    int size;
    void *p;

    lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 5, 0);
    blk = lEhGim_SearchChunk(root, (GimBlock *)((char *)root + *sz), 4, 0);
    img = (GimImage *)((char *)blk + blk->data);
    if (img->type == 3) {
        off = ((int *)((char *)img + img->offsets))[frame % img->frames];
    } else {
        off = *(int *)((char *)img + img->offsets);
    }
    size = img->width * img->height;
    switch (img->format) {
    case 4:
    case 8:
        size /= 2;
        break;
    case 0:
    case 1:
    case 2:
    case 6:
        size *= 2;
        break;
    case 3:
    case 7:
        size *= 4;
        break;
    case 5:
        break;
    }
    p = EhGimMng_ReserveCacheArea(size);
    if (p == 0) {
        return -1;
    }
    g->vram = (unsigned int)p;
    g->vram_frame = frame;
    memcpy((void *)g->vram, (char *)img + off, size);
    return 0;
}

int EhGimMng_Dbg_GetCacheAreaSize(void)
{
    return lg_EhGimMng_Local.size;
}

int EhGimMng_Dbg_GetUsedCacheSize(void)
{
    return lg_EhGimMng_Local.next - lg_EhGimMng_Local.base;
}

void EhGim_PrintInfo(Gim *g)
{
    GimBlock *root = &g->root;

    lEhGim_PrintChunk(root, g, (GimBlock *)((char *)root + g->root.size));
}

/* O tratamento por tipo saiu na compilação, mas a chamada (sem uso do resultado) de um `static inline` com
   `if (b == 0) return 0; return 1;` não gera código e deixa a função no modo sem limpeza: a cópia morta
   `lw v0,12(s0)` do destino do case 0xFF fica depois do `b` (rodada 35). As releituras de child/size são volatile. */
static inline int gim_block_ok(GimBlock *b)
{
    if (b == 0) {
        return 0;
    }
    return 1;
}

/* Visits every block; the file info block (0xFF) holds three aligned strings. */
int lEhGim_PrintChunk(GimBlock *start, Gim *g, GimBlock *end)
{
    GimBlock *b = start;
    char *s;
    int n;

    do {
        switch (b->id) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            gim_block_ok(b);
            break;
        case 6:
            gim_block_ok(b);
            break;
        case 0xFF:
            s = (char *)b + b->data;
            n = strlen(s) + 1;
            s = (char *)((unsigned int)(s + n) + 0xF & ~0xF);
            n = strlen(s) + 1;
            s = (char *)((unsigned int)(s + n) + 0xF & ~0xF);
            strlen(s);
            break;
        }
        if (b->child < b->size) {
            lEhGim_PrintChunk((GimBlock *)((char *)b + ((volatile GimBlock *)b)->child), g, (GimBlock *)((char *)b + ((volatile GimBlock *)b)->size));
        }
        b = (GimBlock *)((char *)b + b->size);
    } while (!(b >= end));
    return 1;
}
