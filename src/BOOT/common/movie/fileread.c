// @range 0x08850A70-0x08850CF0
// @data 0x088EEF50-0x088EEF84
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of pmf_umd.c: the stream read thread */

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
