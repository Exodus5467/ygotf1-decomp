// @range 0x0882ECAC-0x0882FC3C
// @data 0x088ED900-0x088ED954
/* original file: common\ehsys\ehfile.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was ehfile.c */
/* ehfile: worker thread serving a 16-slot ring of read/load requests, path building from the
   per-context directory table, and the UMD LBN table (ISO9660 directory walk of umd1:) that
   turns "disc0:/..." paths into "disc0:/sce_lbn0x%04x_size0x%04x" for direct sector reads. */
#include "psp.h"
#include "libc.h"
#include "ehfile.h"
#include "allegrex.h"

#define SECTOR 0x800

/* ISO9660 directory record (unaligned fields -> packed) */
#pragma pack(1)
typedef struct IsoDirRec {
    unsigned char len;
    unsigned char ext_attr_len;
    unsigned int extent;
    unsigned int extent_be;
    unsigned int size;
    unsigned int size_be;
    unsigned char date[7];
    unsigned char flags;
    unsigned char unit_size;
    unsigned char gap_size;
    unsigned short volseq, volseq_be;
    unsigned char name_len;
    char name[1];
} IsoDirRec;
#pragma pack()

int sceGzipDecompress(void *dst, int dst_len, const void *src, int *out_size);
int sceGzipIsValid(const void *p);

int EhFile_Term(void);
int EhFile_NbReadPartially(int dir, const char *name, void *buf, int offset, int size, EhfileCallback cb, void *arg);
int EhFile_ReadModule(int dir, const char *name);
int lEhFile_ThreadMain(SceSize args, void *argp);
void lEhFileUMD_Recursive_AnalyzeDirectoryRecord(int fd, const char *prefix, int lbn, int size);
int lEhFileUMD_CompareFileInfo(const void *a, const void *b);
static int lEhFileUMD_RetryReadPartially(const char *path, void *buf, int offset, int size);
static int lEhFileUMD_RetryOpen(const char *path, int flags, int mode);
static int lEhFileUMD_RetryRead(int fd, void *buf, int size);
static SceOff lEhFileUMD_RetryLseek(int fd, SceOff offset, int whence);
static int lEhFileUMD_RetryGetstat(const char *path, SceIoStat *st);
static void lEhFileUMD_RetryClose(int fd);

int EhFile_Init(const char ***dirs)
{
    memset(&lEhFile_efl, 0, sizeof lEhFile_efl);
    lEhFile_efl.dirs = *dirs;
    lEhFile_efl.thread = sceKernelCreateThread("", lEhFile_ThreadMain, 0x6f, 0x2000, 0, 0);
    sceKernelStartThread(lEhFile_efl.thread, 0, 0);
    lEhFile_efl.sema = sceKernelCreateSema("ehfile_sema", 0, 1, 1, 0);
    lEhFile_efl.queue_sema = sceKernelCreateSema("ehfile_queue", 0, 0, 16, 0);
    return 1;
}

int EhFile_Term(void)
{
    EhfileState *const s = &lEhFile_efl; /* `const` keeps the base in a register (matches) */

    if (s->queue_sema > 0)
        sceKernelDeleteSema(s->queue_sema);
    if (s->sema > 0)
        sceKernelDeleteSema(s->sema);
    memset(s, 0, sizeof *s);
    return 1;
}

int EhFile_Read(int dir, const char *name, void *buf, int size)
{
    return EhFile_ReadPartially(dir, name, buf, 0, size);
}

int EhFile_NbRead(int dir, const char *name, void *buf, int size, EhfileCallback cb, void *arg)
{
    return EhFile_NbReadPartially(dir, name, buf, 0, size, cb, arg);
}

int EhFile_ReadPartially(int dir, const char *name, void *buf, int offset, int size)
{
    char path[128];
    int fd, r;

    lEhFile_MakeFileName(path, dir, name, 0);
    if (lEhFile_IsUMDPath(path))
        return lEhFileUMD_RetryReadPartially(path, buf, offset, size);
    fd = sceIoOpen(path, 1, 0);
    if (fd < 0)
        return -1;
    if (offset > 0 && sceIoLseek(fd, offset, 0) < 0) {
        sceIoClose(fd);
        return -2;
    }
    r = sceIoRead(fd, buf, size);
    sceIoClose(fd);
    return r;
}

int EhFile_NbReadPartially(int dir, const char *name, void *buf, int offset, int size, EhfileCallback cb, void *arg)
{
    EhfileState *s = &lEhFile_efl;
    SceUInt timeout = 100;
    EhfileReq *req;
    unsigned int next;

    sceKernelWaitSema(s->sema, 1, &timeout);
    req = &s->queue[s->head];
    next = s->head + 1;
    if (next >= 16)
        next = 0;
    s->head = next;
    sceKernelSignalSema(s->sema, 1);
    req->active = 1;
    req->type = 0;
    req->dir = dir;
    req->buf = buf;
    req->offset = offset;
    req->size = size;
    req->cb = cb;
    req->arg = arg;
    strncpy(req->name, name, 31);
    sceKernelSignalSema(s->queue_sema, 1);
    return 1;
}

const char *EhFile_GetDevicePrefix(int dir)
{
    return lEhFile_efl.dirs[dir];
}

int EhFile_MakeFileName(char *out, int dir, const char *name)
{
    return lEhFile_MakeFileName(out, dir, name, 0);
}

int lEhFile_MakeFileName(char *out, int dir, const char *name, int raw)
{
    EhfileLbn *lbn = &lg_EhFileUMD_Local;
    unsigned int size;
    int sector;

    strcpy(out, lEhFile_efl.dirs[dir]);
    strcat(out, name);
    if (raw)
        return 1;
    if (lEhFile_IsUMDPath(out)) {
        if (lbn->ready) {
            sector = lEhFileUMD_GetFileLBA(out + 6, &size);
            if (sector >= 0)
                sprintf(out, "disc0:/sce_lbn0x%04x_size0x%04x", sector, size);
        }
    }
    return 1;
}

int EhFile_ReadModule(int dir, const char *name)
{
    char path[256];

    lEhFile_MakeFileName(path, dir, name, 0);
    return sceKernelLoadModule(path, 0, 0);
}

int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg)
{
    EhfileState *s = &lEhFile_efl;
    SceUInt timeout = 100;
    EhfileReq *req;
    unsigned int next;

    sceKernelWaitSema(s->sema, 1, &timeout);
    req = &s->queue[s->head];
    next = s->head + 1;
    if (next >= 16)
        next = 0;
    s->head = next;
    sceKernelSignalSema(s->sema, 1);
    req->active = 1;
    req->type = 1;
    req->dir = dir;
    req->buf = 0;
    req->offset = 0;
    req->size = 0;
    req->cb = cb;
    req->arg = arg;
    strncpy(req->name, name, 31);
    sceKernelSignalSema(s->queue_sema, 1);
    return 1;
}

int EhFile_GetFileSize(int dir, const char *name)
{
    EhfileLbn *lbn = &lg_EhFileUMD_Local;
    SceIoStat st;
    char path[128];
    unsigned int size;

    lEhFile_MakeFileName(path, dir, name, 1);
    if (lEhFile_IsUMDPath(path) && lbn->ready) {
        if (lEhFileUMD_GetFileLBA(path + 6, &size) >= 0)
            return size;
        if (lEhFileUMD_RetryGetstat(path, &st) != 0)
            return -1;
        return (int)st.st_size;
    }
    if (sceIoGetstat(path, &st) != 0)
        return -1;
    return (int)st.st_size;
}

static EhfileReq *lEhFile_SearchNbInfo(void);

int lEhFile_ThreadMain(SceSize args, void *argp)
{
    EhfileState *s = &lEhFile_efl;
    EhfileReq *req;
    int r;

    for (;;) {
        do {
            sceKernelWaitSema(s->queue_sema, 1, 0);
            req = lEhFile_SearchNbInfo();
        } while (req == 0);
        switch (req->type) {
        case 0:
            for (;;) {
                r = EhFile_ReadPartially(req->dir, req->name, req->buf, req->offset, req->size);
                if (req->cb(req->arg, r))
                    break;
            }
            req->active = 0;
            break;
        case 1:
            for (;;) {
                r = EhFile_ReadModule(req->dir, req->name);
                if (req->cb(req->arg, r))
                    break;
            }
            req->active = 0;
            break;
        }
    }
}

static EhfileReq *lEhFile_SearchNbInfo(void)
{
    EhfileState *s = &lEhFile_efl;
    unsigned int head = s->head;
    unsigned int i = head;
    EhfileReq *q;

    do {
        q = &s->queue[i];
        if (q->active)
            break;
        q = 0;
        if (++i >= 16)
            i = 0;
    } while (i != head);
    return q;
}

int lEhFile_IsUMDPath(const char *path)
{
    return *(const int *)path == *(const int *)"disc";
}

int EhFile_DecompGzip(void *dst, int dst_len, const void *src)
{
    int out_size;
    return sceGzipDecompress(dst, dst_len, src, &out_size);
}

int EhFile_CheckGzip(const void *p)
{
    return sceGzipIsValid(p) != 0;
}

/* Little-endian u32 ending at p+off: the gzip ISIZE trailer (uncompressed size) of a buffer of
   `off` bytes. The original builds it with the Allegrex `ins` intrinsic. */
unsigned int EhFile_GetGzipSize(const unsigned char *p, int off)
{
    unsigned int v;

    p += off;
    v = p[-4];
    v = ALLEGREX_INS(v, p[-3], 8, 8);
    v = ALLEGREX_INS(v, p[-2], 16, 8);
    v = ALLEGREX_INS(v, p[-1], 24, 8);
    return v;
}

int EhFile_IsNbReading(void)
{
    EhfileState *s = &lEhFile_efl;
    int i;

    for (i = 0; i < 16; i++)
        if (s->queue[i].active)
            return 1;
    return 0;
}

void lEhFileUMD_Recursive_AnalyzeDirectoryRecord(int fd, const char *prefix, int lbn, int size)
{
    EhfileLbn *t = &lg_EhFileUMD_Local;
    char path[256];
    int prefix_len = strlen(prefix);
    int sub = strlen(prefix); /* path + sub: where the entry name goes */
    SceOff saved;
    unsigned char *sector;
    IsoDirRec *rec;
    char *dst;
    int total;

    saved = lEhFileUMD_RetryLseek(fd, 0, 1);
    sector = malloc(SECTOR);
    lEhFileUMD_RetryLseek(fd, lbn, 0);
    lEhFileUMD_RetryRead(fd, sector, 1);
    rec = (IsoDirRec *)sector;
    if (rec->len != 0) {
        do {
            if (rec->flags & 2) {
                if (rec->name[0] != 0 && rec->name[0] != 1) {
                    strcpy(path, prefix);
                    strncpy(path + sub, rec->name, rec->name_len);
                    path[sub + rec->name_len] = '/';
                    path[sub + rec->name_len + 1] = 0;
                    lEhFileUMD_Recursive_AnalyzeDirectoryRecord(fd, path, rec->extent, rec->size);
                }
            } else {
                total = rec->name_len + prefix_len;
                dst = t->names_end - total;
                strcpy(dst, prefix);
                strncpy(dst + prefix_len, rec->name, rec->name_len);
                *t->names_end = 0;
                t->table_end->name = dst;
                t->table_end->lbn = rec->extent;
                t->table_end->size = rec->size;
                t->table_end++;
                t->names_end -= total + 1;
            }
            rec = (IsoDirRec *)((unsigned char *)rec + rec->len);
            if (rec->len == 0) {
                size -= SECTOR;
                if (size <= 0)
                    break;
                lEhFileUMD_RetryRead(fd, sector, 1);
                rec = (IsoDirRec *)sector;
            }
        } while (rec->len != 0);
    }
    free(sector);
    lEhFileUMD_RetryLseek(fd, saved, 0);
}

int lEhFileUMD_CompareFileInfo(const void *a, const void *b)
{
    return stricmp(*(const char **)a, *(const char **)b);
}

int lEhFileUMD_GetFileLBA(const char *name, unsigned int *size_out)
{
    const char *key = name;
    LbnEntry *e;

    e = bsearch(&key, lg_EhFileUMD_Local.table, ((unsigned int)lg_EhFileUMD_Local.table_end - (unsigned int)lg_EhFileUMD_Local.table) / sizeof(LbnEntry),
                sizeof(LbnEntry), lEhFileUMD_CompareFileInfo);
    if (e == 0)
        return -1;
    if (size_out)
        *size_out = e->size;
    return e->lbn;
}

void EhFileUMD_CreatePathTable(int pool_size)
{
    unsigned char *pvd;  /* declaration order drives mwcc's saved-register assignment */
    unsigned char *ptab;
    unsigned int ptab_size;
    int ptab_lbn;
    int fd;

    lg_EhFileUMD_Local.fpl = sceKernelCreateFpl("", 2, 0, pool_size, 1, 0);
    sceKernelAllocateFpl(lg_EhFileUMD_Local.fpl, (void **)&lg_EhFileUMD_Local.buf, 0);
    fd = lEhFileUMD_RetryOpen("umd1:", 1, 0);
    pvd = malloc(SECTOR);
    lEhFileUMD_RetryLseek(fd, 16, 0);
    lEhFileUMD_RetryRead(fd, pvd, 1);
    ptab_size = (*(unsigned int *)(pvd + 0x84) + (SECTOR - 1)) & ~(SECTOR - 1);
    ptab_lbn = *(int *)(pvd + 0x8c);
    ptab = malloc(ptab_size);
    lEhFileUMD_RetryLseek(fd, ptab_lbn, 0);
    lEhFileUMD_RetryRead(fd, ptab, (int)ptab_size / SECTOR);
    lg_EhFileUMD_Local.names_end = lg_EhFileUMD_Local.buf + pool_size - 1;
    lg_EhFileUMD_Local.table_end = (LbnEntry *)lg_EhFileUMD_Local.buf;
    lg_EhFileUMD_Local.table = (LbnEntry *)lg_EhFileUMD_Local.buf;
    lEhFileUMD_Recursive_AnalyzeDirectoryRecord(fd, "/", ((IsoDirRec *)ptab)->extent, SECTOR);
    free(ptab);
    free(pvd);
    lEhFileUMD_RetryClose(fd);
    qsort(lg_EhFileUMD_Local.table, ((unsigned int)lg_EhFileUMD_Local.table_end - (unsigned int)lg_EhFileUMD_Local.table) / sizeof(LbnEntry),
          sizeof(LbnEntry), lEhFileUMD_CompareFileInfo);
    lg_EhFileUMD_Local.ready = 1;
}

static int lEhFileUMD_RetryReadPartially(const char *path, void *buf, int offset, int size)
{
    int fd, r;

    fd = lEhFileUMD_RetryOpen(path, 1, 0);
    if (fd < 0)
        return -1;
    if (offset > 0 && (int)lEhFileUMD_RetryLseek(fd, offset, 0) < 0) {
        lEhFileUMD_RetryClose(fd);
        return -2;
    }
    r = lEhFileUMD_RetryRead(fd, buf, size);
    lEhFileUMD_RetryClose(fd);
    return r;
}

static int lEhFileUMD_RetryOpen(const char *path, int flags, int mode)
{
    int r;

    do {
        if (!(sceUmdGetDriveStat() & 0x20)) {
            r = sceUmdWaitDriveStat(0x20);
            if (r < 0)
                break;
        }
        r = sceIoOpen(path, flags, mode);
    } while (r < 0 && r != (int)0x8001B002 && r != (int)0x80010013 && r != (int)0x8001000C &&
             r != (int)0x80010016 && r != (int)0x8001005B);
    return r;
}

static int lEhFileUMD_RetryRead(int fd, void *buf, int size)
{
    int r;

    do {
        if (!(sceUmdGetDriveStat() & 0x20)) {
            r = sceUmdWaitDriveStat(0x20);
            if (r < 0)
                break;
        }
        r = sceIoRead(fd, buf, size);
    } while (r < 0 && r != (int)0x80010016 && r != (int)0x80010013 && r != (int)0x8001B003 &&
             r != (int)0x8001000E && r != (int)0x80210002 && r != (int)0x8001B001 && r != (int)0x8001005B);
    return r;
}

static SceOff lEhFileUMD_RetryLseek(int fd, SceOff offset, int whence)
{
    return sceIoLseek(fd, offset, whence);
}

static int lEhFileUMD_RetryGetstat(const char *path, SceIoStat *st)
{
    int r;

    if (path == 0 || st == 0)
        return (int)0x80010016;
    do {
        if (!(sceUmdGetDriveStat() & 0x20)) {
            r = sceUmdWaitDriveStat(0x20);
            if (r < 0)
                break;
        }
        r = sceIoGetstat(path, st);
    } while (r < 0 && r != (int)0x8001B002 && r != (int)0x80010013 && r != (int)0x80010002 &&
             r != (int)0x80010016 && r != (int)0x8001005B);
    return r;
}

static void lEhFileUMD_RetryClose(int fd)
{
    sceIoClose(fd);
}
