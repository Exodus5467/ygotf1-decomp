// @range 0x08850CF0-0x08851240
// @data 0x088EEF84-0x088EF098
// @rodata 0x088AEBB4-0x088AEBEC
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of pmf_umd.c: UMD I/O with retries */

#include "psp.h"
#include "movie.h"
int dbg_printf(const char *fmt, ...);
int EhModule_Load(int id);
int EhModule_Unload(int id);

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
