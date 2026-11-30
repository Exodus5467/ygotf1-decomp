// @range 0x08833420-0x0883451C
// @data 0x088ED9A8-0x088ED9CC
/* EHP packs: name lookup (binary search over the sorted entry table), relocation after loading
   (ptrs.txt pointer lists, TGMA/TGMT models, TMS sets, EHF animations with their GIM textures,
   GIM images, and handlers registered by extension), the pending load callback, the table of
   mounted pack directories, plus the 2D projection push/pop. */
#include "psp.h"
#include "libc.h"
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
extern int gfx_saved_mtx_mode;         /* 0x0890385C */

int EhGum_GetCurMatrixMode(void);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Ortho(float l, float r, float b, float t, float n, float f);
void *EhGumPckt_SetCurMatrix(void *list);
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
int EhfDraw_EnumTextures(void *f, unsigned char *flags, int (*cb)(EhpPack *pack, EhfTexName *t), void *arg);
#ifdef __MWERKS__
void *ehf_inst_init(float w, float h, float cx, float cy, void *f, void *e);
#else
void *ehf_inst_init(float w, float h, void *f, void *e);
#define ehf_inst_init(w, h, cx, cy, f, e) ehf_inst_init(w, h, f, e) /* port: cx, cy: the definition takes only w, h (the original also loads f14/f15, which it never reads) */
#endif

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

/* Registers a handler for entries with extension `ext` (".abc"); 0 if already registered. */
int EhFolder_RegistTriggerFunction(unsigned char *ext, EhpHandler fn)
{
    EhpState *st = &lEhFolder_efl;
    unsigned int key = EXT4(ext);
    int i;

    for (i = 0; i < st->n; i++) {
        if (st->ext[i] == key) {
            return 0;
        }
    }
    st->ext[st->n] = key;
    st->handler[st->n] = fn;
    st->n++;
    return 1;
}

/* Loads `dir`.ehp into `buf` (a trailing slash is replaced by the extension). Synchronous when
   `cb` is 0, otherwise asynchronous with `cb` called once relocated. */
int EhFolder_Create(int dev, const char *dir, void (*cb)(EhpPack *p), void *buf, int size)
{
    char path[0x80];

    if (lEhFolder_efl.pending != 0) {
        return 0;
    }
    if (buf == 0) {
        return 0;
    }
    strcpy(path, dir);
    if (path[strlen(path) - 1] == '/' || path[strlen(path) - 1] == '\\') {
        strcpy(path + strlen(path) - 1, ".ehp");
    } else {
        strcat(path, ".ehp");
    }
    if (cb != 0) {
        lEhFolder_efl.pending = cb;
        EhFile_NbRead(dev, path, buf, size, (int (*)(void *, int))lEhFolder_InitializeAfterLoad, buf);
        return 1;
    }
    do {
    } while (EhFile_Read(dev, path, buf, size) <= 0);
    lEhFolder_InitializeAfterLoad(buf, 1);
    return 1;
}

int EhFolder_CreateFromMemory(void (*cb)(EhpPack *p), EhpPack *pack)
{
    if (lEhFolder_efl.pending != 0) {
        return 0;
    }
    lEhFolder_efl.pending = cb;
    lEhFolder_InitializeAfterLoad(pack, 1);
    return 1;
}

/* Calls the handlers of the pack's entries with load 0, then marks the pack invalid. */
int EhFolder_Destroy(EhpPack *p)
{
    EhpState *st = &lEhFolder_efl;
    EhpEntry *e;
    unsigned int *size;
    unsigned char *ext;
    unsigned int key;
    int data;
    char *ptr;
    int i;
    int len;

    e = p->e;
    if (e->name != 0) {
        size = &p->size;
        do {
            ext = (unsigned char *)lEhFolder_SearchSuffix((char *)p + *(int *)e);
            if (ext != 0) {
                key = EXT4(ext);
                if (key != 0x6D69672E && key != 0x6668652E && key != 0x736D742E && key != 0x746D742E && key != 0x616D742E) {
                    data = e->data;
                    ptr = (char *)p + data;
                    for (i = 0; i < st->n; i++) {
                        if (key == st->ext[i]) {
                            if (st->handler[i] != 0) {
                                if (e[1].name == 0) {
                                    len = *size - data;
                                } else {
                                    len = e[1].data - data;
                                }
                                st->handler[i](0, ptr, len, p);
                            }
                            break;
                        }
                    }
                }
            }
            e++;
        } while (e->name != 0);
    }
    *(unsigned int *)p = 0;
    return 1;
}

/* Load completion: relocates the pack once (version 2+ packs are marked BIND) and calls the
   pending callback. */
int lEhFolder_InitializeAfterLoad(EhpPack *p, int result)
{
    void (*cb)(EhpPack *p);
    int reloc;
    unsigned int *bind;

    if (result < 0) {
        return 0;
    }
    reloc = 1;
    if (EHP_VERSION(p) >= 2) {
        bind = &p->bind;
        if (*bind != 0x444E4942) {
            *bind = 0x444E4942;
        } else {
            reloc = 0;
        }
    }
    if (reloc) {
        lEhFolder_BindAddress(p);
    }
    cb = lEhFolder_efl.pending;
    lEhFolder_efl.pending = 0;
    if (cb != 0) {
        cb(p);
    }
    return 1;
}

/* Binary search of the entry table, by name (case-insensitive) or by data pointer. */
EhpEntry *lEhFolder_SearchFileSub(EhpPack *p, const void *key, int by_name)
{
    EhpEntry *tbl = (EhpEntry *)&p->bind;
    int lo;
    int hi;
    int mid;
    int c;
    EhpEntry *e;

    hi = p->count + 1;
    lo = 0;
    mid = hi / 2;
    if (mid > 0) {
        do {
            e = &tbl[mid];
            if (by_name) {
                c = stricmp((char *)p + e->name, key);
            } else {
                c = (char *)p + e->data - (char *)key;
            }
            if (c == 0) {
                return e;
            }
            if (c < 0) {
                lo = mid;
            } else {
                hi = mid;
            }
            mid = (lo + hi) / 2;
        } while (lo < mid);
    }
    return 0;
}

EhpEntry *lEhFolder_SearchFile(EhpPack *p, const char *name)
{
    return lEhFolder_SearchFileSub(p, name, 1);
}

EhpEntry *lEhFolder_SearchPtr(EhpPack *p, void *data)
{
    return lEhFolder_SearchFileSub(p, data, 0);
}

void *EhFolder_SearchFile(EhpPack *p, const char *name, int *size)
{
    EhpEntry *e;

    if (p == 0 || EhFolder_CheckMagic(p) == 0) {
        return 0;
    }
    if ((e = lEhFolder_SearchFile(p, name)) != 0) {
        if (size != 0) {
            *size = lEhFolder_GetFileSizeSub(p, e);
        }
        return (char *)p + e->data;
    }
    return 0;
}

char *EhFolder_SearchFileName(EhpPack *p, void *data)
{
    EhpEntry *e = lEhFolder_SearchPtr(p, data);

    if (e != 0) {
        return (char *)p + e->name;
    }
    return 0;
}

int EhFolder_CheckMagic(EhpPack *p)
{
    return (*(unsigned int *)p & 0xFFFFFF) == 0x504845;
}

/* Relocates the entries of a freshly loaded pack by extension. */
int lEhFolder_BindAddress(EhpPack *p)
{
    char buf[0x100];
    EhpState *st = &lEhFolder_efl;
    int len = strlen("ptrs.txt");
    EhpEntry *e = p->e;
    int *data;
    char *name;
    unsigned char *ext;
    unsigned int key;
    int i;

    while (e->name != 0) {
        name = (char *)p + e->name;
        data = (int *)((char *)p + e->data);
        if (stricmp(name + strlen(name) - len, "ptrs.txt") == 0) {
            while (*data != -1) {
                if (*data != 0) {
                    *data += (int)p;
                }
                data++;
            }
        } else {
            ext = (unsigned char *)lEhFolder_SearchSuffix(name);
            if (ext != 0) {
                key = EXT4(ext);
                switch (key) {
                case 0x6D69672E:
                    EhGim_Setup(data);
                    break;
                case 0x6668652E:
                    strcpy(buf, name);
                    strcpy(buf + strlen(name) - 4, ".tmf");
                    EhfDraw_EnumTextures(data, EhFolder_SearchFile(p, buf, 0), lEhFolder_GimInEhf, p);
                    ehf_inst_init(480.0f, 272.0f, 240.0f, 136.0f, data, 0);
                    break;
                case 0x736D742E:
                    st->cur = p;
                    tgMesh_RegisterTextureBindCB(lEhFolder_TmsTexBindCB);
                    tgMesh_Setup(data);
                    break;
                case 0x746D742E:
                    tgMotion_Setup(data);
                    break;
                case 0x616D742E:
                    tgMtrlAnim_Setup(data);
                    break;
                default:
                    for (i = 0; i < st->n; i++) {
                        if (key == st->ext[i]) {
                            st->handler[i](1, data, lEhFolder_GetFileSizeSub(p, e), p);
                            break;
                        }
                    }
                    break;
                }
            }
        }
        e++;
    }
    return 1;
}

int lEhFolder_GetFileSizeSub(EhpPack *p, EhpEntry *e)
{
    unsigned char *s;

    if (EHP_VERSION(p) >= 3) {
        s = (unsigned char *)p + e->name;
        s += strlen((char *)s) + 1;
        return EXT4(s);
    }
    if (e[1].name == 0) {
        return p->size - e->data;
    }
    return e[1].data - e->data;
}

int EhFolder_GetFileSize(EhpPack *p, const char *name)
{
    EhpEntry *e = lEhFolder_SearchFile(p, name);

    if (e != 0) {
        return lEhFolder_GetFileSizeSub(p, e);
    }
    return -1;
}

int EhFolder_GetFileSizeFromPtr(EhpPack *p, void *data)
{
    EhpEntry *e = lEhFolder_SearchPtr(p, data);

    if (e != 0) {
        return lEhFolder_GetFileSizeSub(p, e);
    }
    return -1;
}

void *EhFolder_EnumFiles(EhpPack *p, int index, char *out)
{
    EhpEntry *e = p->e;
    int i;

    for (i = 0; e->name != 0 && i < index; i++, e++) {
    }
    if (e->name == 0) {
        return 0;
    }
    strcpy(out, (char *)p + e->name);
    return (char *)p + e->data;
}

/* Last '.' of `name` (not the first character), or 0. */
char *lEhFolder_SearchSuffix(char *name)
{
    char *s = name + strlen(name) - 1;

    while (s > name && *s != '.') {
        s--;
    }
    if (s == name) {
        return 0;
    }
    return s;
}

/* EhfDraw_EnumTextures callback: binds "<name>.gim" of the pack to a texture entry. */
int lEhFolder_GimInEhf(EhpPack *p, EhfTexName *t)
{
    char buf[0x100];
    int size;
    void *gim;

    strcpy(buf, (char *)t);
    strcat(buf, ".gim");
    gim = EhFolder_SearchFile(p, buf, &size);
    t->unk0 = -1;
    t->gim = gim;
    t->size = size;
    return 1;
}

void EhFolder2_Init(void)
{
    memset(lEhFolder2_FdTbl, 0, sizeof(lEhFolder2_FdTbl));
    lEhFolder2_FdSS = 0;
}

int EhFolder2_AddHeader(const char *dir, EhpPack *pack)
{
    char path[0x3C];

    if (lEhFolder2_FdSS >= 16) {
        return 0;
    }
    strcpy(path, dir);
    if (path[strlen(path) - 1] == '/' || path[strlen(path) - 1] == '\\') {
        strcpy(path + strlen(path) - 1, ".ehp");
    } else {
        strcat(path, ".ehp");
    }
    strcpy(lEhFolder2_FdTbl[lEhFolder2_FdSS].path, path);
    lEhFolder2_FdTbl[lEhFolder2_FdSS].pack = pack;
    lEhFolder2_FdSS++;
    return 1;
}

void EhFolder2_DeleteHeader(EhpPack *pack)
{
    int i;
    int n;

    for (i = 0; i < lEhFolder2_FdSS; i++) {
        if (lEhFolder2_FdTbl[i].pack == pack) {
            break;
        }
    }
    n = lEhFolder2_FdSS - 1 - i;
    if (n > 0) {
        mem_move(&lEhFolder2_FdTbl[i], &lEhFolder2_FdTbl[i + 1], (unsigned int)(n * sizeof(EhpMount)) >> 2);
    }
    lEhFolder2_FdSS--;
}

/* Reads one entry of a mounted pack from disc into `buf` (asynchronously when `cb` is set). */
int EhFolder2_ReadFile(int dev, EhpPack *pack, const void *key, int by_name, void *buf, void *arg, int (*cb)(void *, int))
{
    int ret = 0;
    int i;
    EhpEntry *e;
    int size;
    EhpMount *m;

    for (i = 0, m = lEhFolder2_FdTbl; i < lEhFolder2_FdSS; i++) {
        if (m->pack == pack) {
            break;
        }
        m++;
    }
    if ((e = lEhFolder_SearchFileSub(pack, key, by_name)) != 0) {
        size = lEhFolder_GetFileSizeSub(pack, e);
        if (cb == 0) {
            while (EhFile_ReadPartially(dev, m->path, buf, e->data, size) <= 0) {
            }
            ret = 1;
        } else {
            EhFile_NbReadPartially(dev, m->path, buf, e->data, size, cb, arg);
            ret = 1;
        }
    }
    return ret;
}

/* TMS callback: the texture "<name>.gim" (name up to 0x20 chars) of the pack being relocated. */
void *lEhFolder_TmsTexBindCB(char *name)
{
    EhpState *st = &lEhFolder_efl;
    char buf[0x20];
    char *dot;

    dot = strrchr_str(name, '.');
    if ((unsigned int)(dot + 5 - name) >= 0x20) {
        return 0;
    }
    strcpy(buf, name);
    dot = strrchr_str(buf, '.');
    if (dot != 0) {
        strcpy(dot, ".gim");
    }
    return EhFolder_SearchFile(st->cur, buf, 0);
}
