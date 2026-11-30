// @range 0x08850A70-0x0885133C
// @data 0x088EEF50-0x088EF098
// @rodata 0x088AEBB4-0x088AEBEC
/* Sony sample code kept by the game: the PMF ring-buffer feeder thread (sceMpegRingbufferPut from
   the read thread) and the "DvdUmdRetry*" wrappers that retry sceIo calls while the UMD is not
   ready. Also the codec module load/unload pairs used around a movie. */
#include "psp.h"
#include "movie.h"


int dbg_printf(const char *fmt, ...);
int EhModule_Load(int id);
int EhModule_Unload(int id);

int read_create(PmfReader *s, void *rb, MovieCtrl *ctrl)
{
    s->rb = rb;
    s->ctrl = ctrl;
    return 0;
}

int read_reset(PmfReader *s, int total)
{
    s->state = 1;
    s->total = total;
    return 0;
}

int read_delete(PmfReader *s)
{
    return 0;
}

int read_getStatus(PmfReader *s)
{
    return s->state;
}

int read_setStatus(PmfReader *s, int state)
{
    s->state = state;
    return 0;
}

int read_isEnd(PmfReader *s)
{
    unsigned int st;

    control_getCondition(s->ctrl, &st);
    return (st & 4) == 4;
}

int read_isFull(PmfReader *s)
{
    unsigned int st;
    int n;

    control_getCondition(s->ctrl, &st);
    if (read_isEnd(s) == 1)
        return 1;
    n = read_getCapacity(s);
    return n == 0;
}

int read_getCapacity(PmfReader *s)
{
    return sceMpegRingbufferAvailableSize(s->rb);
}

int read_sendErrCondition(PmfReader *s)
{
    control_setCondition(s->ctrl, 0xC00);
    return 0;
}

int read_sendEndCondition(PmfReader *s)
{
    control_setCondition(s->ctrl, 4);
    return 0;
}

int read_checkConditionEnd(PmfReader *s)
{
    unsigned int st;

    control_getCondition(s->ctrl, &st);
    if ((unsigned char)st == 0xFF)
        read_setStatus(s, 3);
    return 0;
}

/* readThread: keeps the ring buffer full until the whole file has been fed. */
int read_func(SceSize args, void *argp)
{
    PmfReader *s = *(PmfReader **)argp;
    int total = 0;
    int avail, n;

    for (;;) {
        read_checkConditionEnd(s);
        if (read_getStatus(s) == 3)
            break;
        avail = sceMpegRingbufferAvailableSize(s->rb);
        if (read_getStatus(s) == 1) {
            n = sceMpegRingbufferPut(s->rb, 32, avail);
            if (n < 0) {
                dbg_printf("fatal error: sceMpegRingbufferPut 0x%x total = %d\n", n, total);
                read_setStatus(s, 2);
                read_sendErrCondition(s);
                n = 0;
            }
            total += n << 11;
        }
        if (total == s->total && read_getStatus(s) == 1) {
            read_setStatus(s, 3);
            read_sendEndCondition(s);
            break;
        }
        sceKernelDelayThread(100);
    }
    sceKernelExitThread(0);
    return 0;
}

SceUID gDvdUmdIoSemaphoreId = -1;

int DvdUmdIoInit(void)
{
    SceUID sema;

    if (gDvdUmdIoSemaphoreId >= 0)
        return 0;
    sema = sceKernelCreateSema("UMD_SAMPLE_IO_SEMA", 0, 1, 1, 0);
    if (sema < 0)
        return sema;
    gDvdUmdIoSemaphoreId = sema;
    return 0;
}

int DvdUmdIoTerm(void)
{
    SceUID sema;

    if (gDvdUmdIoSemaphoreId >= 0) {
        sceUmdCancelWaitDriveStat();
        sema = gDvdUmdIoSemaphoreId;
        gDvdUmdIoSemaphoreId = -1;
        dbg_printf("POLL SEMA\n");
        sceKernelDeleteSema(sema);
    }
    return 0;
}

int DvdUmdRetryOpenCB(const char *path, int flags, int mode)
{
    int ret;

    for (;;) {
        if ((sceUmdGetDriveStat() & 0x20) == 0) {
            dbg_printf("WAITTING: %s(%d)\n", __FUNCTION__, 401);
            ret = sceUmdWaitDriveStatCB(0x20, 0);
            if (ret < 0)
                break;
        }
        if ((ret = sceKernelWaitSemaCB(gDvdUmdIoSemaphoreId, 1, 0)) < 0)
            break;
        ret = sceIoOpen(path, flags, mode);
        sceKernelSignalSema(gDvdUmdIoSemaphoreId, 1);
        if (ret >= 0)
            break;
        if (ret == 0x8001B002 || ret == 0x80010013 || ret == 0x8001000C || ret == 0x80010016 || ret == 0x8001005B)
            dbg_printf("ERROR: CRITICAL ERROR [0x%x] !!\n", ret);
    }
    return ret;
}

int DvdUmdRetryRead(SceUID fd, void *buf, SceSize size)
{
    int ret, result;

    for (;;) {
        if ((sceUmdGetDriveStat() & 0x20) == 0) {
            dbg_printf("WAITTING: %s(%d)\n", __FUNCTION__, 459);
            ret = sceUmdWaitDriveStat(0x20);
            if (ret < 0)
                break;
        }
        result = sceKernelWaitSema(gDvdUmdIoSemaphoreId, 1, 0);
        ret = result;
        if (result < 0) {
            dbg_printf("CANCEL WAIT: %s(%x)\n", __FUNCTION__, result);
            break;
        }
        ret = sceIoRead(fd, buf, size);
        sceKernelSignalSema(gDvdUmdIoSemaphoreId, 1);
        if (ret >= 0)
            break;
        if (ret == 0x80010016 || ret == 0x80010013 || ret == 0x8001B003 || ret == 0x8001000E || ret == 0x80210002 ||
            ret == 0x8001B001 || ret == 0x8001005B)
            dbg_printf("ERROR: CRITICAL ERROR [0x%x] !!\n", ret);
        dbg_printf("*** %s(0x%08x) *** \n", __FUNCTION__, ret);
        if (ret == 0x80010009)
            dbg_printf("WARNING: INVALID DISC ACCESS !!\n");
    }
    return ret;
}

int DvdUmdRetryReadCB(SceUID fd, void *buf, SceSize size)
{
    int ret, result;
    long long res;

    for (;;) {
        if ((sceUmdGetDriveStat() & 0x20) == 0) {
            dbg_printf("WAITTING: %s(%d)\n", __FUNCTION__, 525);
            ret = sceUmdWaitDriveStatCB(0x20, 0);
            if (ret < 0) {
                dbg_printf("CANCEL WAIT: %s(%x)\n", __FUNCTION__, ret);
                break;
            }
        }
        result = sceKernelWaitSemaCB(gDvdUmdIoSemaphoreId, 1, 0);
        ret = result;
        if (result < 0) {
            dbg_printf("CANCEL SEMA: %s(%x)\n", __FUNCTION__, result);
            break;
        }
        result = sceIoReadAsync(fd, buf, size);
        if (result < 0) {
            ret = result;
        } else {
            result = sceIoWaitAsyncCB(fd, &res);
            if (result == 0)
                ret = (int)res;
            else
                ret = result;
        }
        sceKernelSignalSema(gDvdUmdIoSemaphoreId, 1);
        if (ret >= 0)
            break;
        if (ret == 0x80010016 || ret == 0x80010013 || ret == 0x8001B003 || ret == 0x8001000E || ret == 0x80210002 ||
            ret == 0x8001B001 || ret == 0x8001005B)
            dbg_printf("ERROR: CRITICAL ERROR [0x0x%x] !!\n", ret);
        dbg_printf("*** %s(0x%08x) *** \n", __FUNCTION__, ret);
        if (ret == 0x80010009)
            dbg_printf("WARNING: INVALID FILE DESCRIPTOR !!\n");
    }
    return ret;
}

/* Reads whole 2 KB blocks; returns the block count, or -1 when a partial block came back. */
int ringbufferCallBack(void *buf, int blocks, void *file)
{
    int n = strFileRead((MovieFile *)file, buf, blocks << 11);

    if (n < 0)
        return n;
    if (n % 0x800 != 0)
        return -1;
    return n / 0x800;
}

int movie_load_prx(void)
{
    EhModule_Load(2);
    EhModule_Load(3);
    EhModule_Load(4);
    EhModule_Load(5);
    return 0;
}

int EhModule_IsAllLoaded(void);

int movie_is_loaded_prx(void)
{
    return EhModule_IsAllLoaded();
}

int movie_unload_prx(void)
{
    EhModule_Unload(5);
    EhModule_Unload(4);
    EhModule_Unload(3);
    EhModule_Unload(2);
    return 0;
}

extern unsigned int lg_pvMovieWorkAreaTop, lg_nMovieWorkAreaSize;

void movie_set_workarea(unsigned int base, unsigned int size)
{
    lg_pvMovieWorkAreaTop = base;
    lg_nMovieWorkAreaSize = size;
}
