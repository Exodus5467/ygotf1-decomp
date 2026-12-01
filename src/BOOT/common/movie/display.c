// @range 0x088532D4-0x08853A2C
// @data 0x088EF23C-0x088EF28C
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of movie.c: the display buffers */

#define sceIoLseek sceIoLseek_int32 /* psp.h declares the int-returning form used by ehfile.c */
#include "psp.h"
#include "libc.h"
#include "movie.h"
#undef sceIoLseek
long long sceIoLseek(SceUID fd, long long offset, int whence);
int dbg_printf(const char *fmt, ...);
int memcmp2(const void *a, const void *b, unsigned int n);
int sceDisplaySetVblankCallback(int sub, void *handler, void *arg);   /* returns the register/enable or release result (BOOT libgu_ctx.c) */
int sceWaveInit(void);
int sceWaveAudioSetSample(int ch, int samples);
int sceWaveExit(void);
int sceWaveAudioWriteBlocking(int ch, int vol_l, int vol_r, void *buf);
int sceWaveAudioGetRestSample(int ch);
/* threads and shared state (bss) */
extern SceUID dispThread, readThread, movie_snd_thread;
extern MovieCtrl **lg_ppCtrl;      /* &ctrl of the running movie_play_simple2, 0 when idle */
extern unsigned int lg_MovieFlag;        /* 1 mute, 2 any key skips, 4 not skippable */
extern unsigned int lg_nMovieWorkAreaSize, lg_pvMovieWorkAreaTop;
extern int movie_result;                /* 1 restart requested, 10 skipped */
extern int audioFlag;
extern unsigned int snd_out[2];
extern int soundIntervalSize, soundframeDelay, soundframeCount;
extern int videoIntervalSize;
extern void *avc_frame_ptr;
extern void *disp_vram_back, *disp_vram_front;
extern int frameLoss, frameCount;
/* forward declarations (definition order follows the binary) */
int setPlayerEndCondition(MovieCtrl *c);
int checkDecodeEnd(MovieCtrl *c);
int checkPlayerErrCondition(MovieCtrl *c);
int control_create(MovieCtrl *c);
int control_delete(MovieCtrl *c);
int control_reset(MovieCtrl *c);
int control_waitDisp(MovieCtrl *c);
int control_waitDecode(MovieCtrl *c);
int control_waitConditionDispStart(MovieCtrl *c);
int control_waitConditionSoundStart(MovieCtrl *c);
int strFileUmdReadBreak(void);
int startCheck(MovieVid *vid, PmfReader *reader, MovieCtrl *ctrl);
int playMovie(void *mpeg, void *rb, int packets, MovieAu *au, PmfReader *reader, MovieVid *vid, MovieCtrl *ctrl);
int readHeader(void *mpeg, MovieFile *file, int *size, int *offset);
int pad_read();
int strFileAssign(MovieFile *f, const char *path);
int strFileOpenCB(MovieFile *f, const char *path, int flags);
int strFileClose(MovieFile *f);
int strFileUnassign(MovieFile *f);
int strFileReadCB(MovieFile *f, void *buf, int size);
long long strFileLseek(MovieFile *f, long long offset, int whence);
int decode_audioDecode(void *mpeg, MovieAu *au, MovieVid *vid, int init);
int decode_videoDecode(void *mpeg, MovieAu *au, MovieVid *vid);
int decode_videoDecodeEnd(void *mpeg, MovieVid *vid);
int decode_setStreamData(MovieAu *a, void *avc_stream, void *avc_au, void *atrac_stream, void *atrac_au);
int soundbuf_create(MovieSnd *s, int bufsize, int nbufs, MovieCtrl *ctrl, unsigned int *mem, int mute);
int soundbuf_reset(MovieSnd *s);
int soundbuf_delete(MovieSnd *s, int mute);
void soundbuf_getDrawbuf(MovieSnd *s, void **out);
int soundbuf_setPts(MovieSnd *s, int pts);
int soundbuf_getPts(MovieSnd *s, int *out);
int soundbuf_setBuf(MovieSnd *s);
int soundbuf_getCapacity(MovieSnd *s);
int soundbuf_getCurrentCount(MovieSnd *s);
int soundbuf_checkDecodeEnd(MovieSnd *s);
int soundbuf_func(SceSize args, void *argp);
int soundbuf_swapbuf(MovieSnd *s, void *buf);
int soundbuf_output(MovieSnd *s);
void soundbuf_setVolume(int v);
int avsync_create(MovieVid *v, MovieDisp *disp, MovieSnd *snd, int n, unsigned int *mem);
int avsync_reset(MovieVid *v);
int avsync_delete(MovieVid *v);
int avsync_init_video(MovieVid *v);
int avsync_video_setPts(MovieVid *v, int pts);
int avsync_video_getPts(MovieVid *v, int *out);
int avsync_Compare(MovieVid *v);
int vblankHandler(int sub, MovieCtrl *c);
int dispbuf_create(MovieDisp *d, int framesize, int nframes, MovieCtrl *ctrl, unsigned int *mem);
int swap_buffer(void *frame);
int dispbuf_reset(MovieDisp *d);
int dispbuf_delete(MovieDisp *d);
void dispbuf_getDrawbuf(MovieDisp *d, void **out);
int dispbuf_setPts(MovieDisp *d, int pts);
int dispbuf_getPts(MovieDisp *d, int *out);
int dispbuf_dataSet(MovieDisp *d);
int dispbuf_getCapacity(MovieDisp *d);
int dispbuf_getCurrentCount(MovieDisp *d);
int dispbuf_checkDecodeEnd(MovieDisp *d);
int dispbuf_setMode(MovieDisp *d, int state);
int dispbuf_getMode(MovieDisp *d);
void dispbuf_setPlayMode(MovieDisp *d);
int dispbuf_checkDelayMode(MovieDisp *d);
int dispbuf_func(SceSize args, void *argp);
int dispbuf_show(MovieDisp *d);

int dispbuf_create(MovieDisp *d, int framesize, int nframes, MovieCtrl *ctrl, unsigned int *mem)
{
    int r, i;
    unsigned int vram;

    d->frames = 0;
    d->pts = 0;
    d->nframes = nframes;
    d->ctrl = ctrl;
    r = sceDisplaySetMode(0, 480, 272);
    if (r >= 0) {
        d->sema = sceKernelCreateSema("display_lockSema", 0, 1, 1, 0);
        d->delay_flag = sceKernelCreateEventFlag("display_delay_flag", 0x200, 0, 0);
        d->frames = (void **)*mem;
        *mem = (*mem + d->nframes * 4 + 0x3F) & ~0x3F;
        for (i = 0; i < d->nframes; i++)
            d->frames[i] = 0;
        for (i = 0; i < d->nframes; i++) {
            d->frames[i] = (void *)*mem;
            *mem = (*mem + framesize + 0x3F) & ~0x3F;
        }
        d->pts = (int *)*mem;
        *mem = (*mem + d->nframes * 4 + 0x3F) & ~0x3F;
        vram = (unsigned int)sceGeEdramGetAddr();
        disp_vram_back = (void *)(vram + 0x88000);
        disp_vram_front = (void *)(vram + 0x110000);
    } else {
        if (d->frames != 0) {
            for (i = 0; i < d->nframes; i++) {
                if (d->frames[i] != 0)
                    d->frames[i] = 0;
            }
            d->frames = 0;
        }
        if (d->pts != 0)
            d->pts = 0;
    }
    return r;
}

int swap_buffer(void *frame)
{
    void *t;

    sceDmacMemcpy(disp_vram_back, frame, 0x88000);
    sceDisplaySetFrameBuf(disp_vram_back, 0x200, 3, 1);
    t = disp_vram_back;
    disp_vram_back = disp_vram_front;
    disp_vram_front = t;
    return 0;
}

int dispbuf_reset(MovieDisp *d)
{
    int r;

    frameCount = 0;
    frameLoss = 0;
    d->wr = 0;
    d->rd = 0;
    d->count = 0;
    dispbuf_setMode(d, 1);
    sceKernelClearEventFlag(d->delay_flag, 0);
    r = sceDisplaySetMode(0, 480, 272);
    if (r < 0)
        return r;
    sceDisplaySetFrameBuf(0, 0x200, 3, 1);
    return 0;
}

int dispbuf_delete(MovieDisp *d)
{
    int i;

    if (d->frames != 0) {
        for (i = 0; i < d->nframes; i++) {
            if (d->frames[i] != 0)
                d->frames[i] = 0;
        }
        d->frames = 0;
    }
    if (d->pts != 0)
        d->pts = 0;
    sceKernelDeleteSema(d->sema);
    sceKernelDeleteEventFlag(d->delay_flag);
    return 0;
}

void dispbuf_getDrawbuf(MovieDisp *d, void **out)
{
    if (dispbuf_getCapacity(d) > 0)
        *out = d->frames[d->wr];
    else
        *out = 0;
}

int dispbuf_setPts(MovieDisp *d, int pts)
{
    d->pts[d->wr] = pts;
    return 0;
}

int dispbuf_getPts(MovieDisp *d, int *out)
{
    *out = d->pts[d->rd];
    return 0;
}

int dispbuf_dataSet(MovieDisp *d)
{
    sceKernelWaitSema(d->sema, 1, 0);
    d->count++;
    d->wr = (d->wr + 1) % d->nframes;
    sceKernelSignalSema(d->sema, 1);
    return 0;
}

int dispbuf_getCapacity(MovieDisp *d)
{
    return d->nframes - d->count;
}

int dispbuf_getCurrentCount(MovieDisp *d)
{
    return d->count;
}

int dispbuf_checkDecodeEnd(MovieDisp *d)
{
    unsigned int st;
    int r;

    control_getCondition(d->ctrl, &st);
    if ((st & 8) == 8) {
        dispbuf_setMode(d, 0xFF);
        return 1;
    }
    return 0;
}

int dispbuf_setMode(MovieDisp *d, int state)
{
    d->state = state;
    return 0;
}

int dispbuf_getMode(MovieDisp *d)
{
    return d->state;
}

void dispbuf_setPlayMode(MovieDisp *d)
{
    sceKernelClearEventFlag(d->delay_flag, 0);
}

int dispbuf_checkDelayMode(MovieDisp *d)
{
    unsigned int info[13];
    int r = 0;

    info[0] = 0x34;
    sceKernelReferEventFlagStatus(d->delay_flag, info);
    if (info[11] == 1)
        r = 1;
    return r;
}

/* displayThread: shows one decoded frame per vblank, dropping or holding to follow the sound. */
int dispbuf_func(SceSize args, void *argp)
{
    MovieVid *vid = *(MovieVid **)argp;
    MovieDisp *d = vid->disp;

    control_waitConditionDispStart(d->ctrl);
    for (;;) {
        if (dispbuf_checkDecodeEnd(d) == 1 && dispbuf_getCurrentCount(d) == 0)
            break;
        if (dispbuf_checkDelayMode(d) == 1) {
            sceKernelDelayThread(1000000);
            dispbuf_setPlayMode(d);
        }
        dispbuf_setMode(d, avsync_Compare(vid));
        if (dispbuf_getCurrentCount(d) > 0) {
            if (dispbuf_getMode(d) != 4) {
                dispbuf_show(d);
                sceKernelWaitSema(d->sema, 1, 0);
                d->count--;
                sceKernelSignalSema(d->sema, 1);
                frameCount++;
            }
        } else {
            frameLoss++;
        }
        control_setCondition(d->ctrl, 2);
        control_waitDisp(d->ctrl);
    }
    sceDisplaySetFrameBuf(0, 0x200, 3, 1);
    dbg_printf("frame count = %d\n", frameCount);
    dbg_printf("frame loss  = %d\n", frameLoss);
    control_setCondition(d->ctrl, 0x10);
    sceKernelExitThread(0);
    return 0;
}

int dispbuf_show(MovieDisp *d)
{
    if (dispbuf_getMode(d) == 1 || dispbuf_getMode(d) == 0xFF) {
        swap_buffer(d->frames[d->rd]);
        d->rd = (d->rd + 1) % d->nframes;
        control_waitDisp(d->ctrl);
    } else {
        d->rd = (d->rd + 1) % d->nframes;
    }
    return 0;
}
