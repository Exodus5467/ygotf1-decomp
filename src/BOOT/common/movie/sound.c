// @range 0x08852144-0x088527E8
// @data 0x088EF0C0-0x088EF11C
// @bss 0x08BE8EF8-0x08BE8EFC
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of movie.c: the audio ring buffer */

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

int lgSoundBuf_Volume = 0x8000;

int soundbuf_create(MovieSnd *s, int bufsize, int nbufs, MovieCtrl *ctrl, unsigned int *mem, int mute)
{
    int r;
    int i;

    s->bufs = 0;
    s->pts = 0;
    s->bufsize = bufsize;
    s->nbufs = nbufs;
    s->ctrl = ctrl;
    snd_out[0] = 0;
    snd_out[1] = 0;
    r = 0;
    if (mute == 0 && sceWaveInit() != 0) {
        r = -1;
        dbg_printf("fatal error : sceWaveInit()\n");
    } else if (sceWaveAudioSetSample(0, 0x800) != 0) {
        r = -1;
    } else {
        s->sema = sceKernelCreateSema("sound_lockSema", 0, 1, 1, 0);
        s->bufs = (void **)*mem;
        *mem = (*mem + s->nbufs * 4 + 0x3F) & ~0x3F;
        for (i = 0; i < s->nbufs; i++)
            s->bufs[i] = 0;
        for (i = 0; i < s->nbufs; i++) {
            s->bufs[i] = (void *)*mem;
            *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
        }
        s->pts = (int *)*mem;
        *mem = (*mem + s->nbufs * 4 + 0x3F) & ~0x3F;
#if VERSION >= VERSION_EU
        for (i = 0; i < 2; i++) {
            snd_out[i] = *mem;
            *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
        }
#else
        snd_out[0] = *mem;
        *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
        snd_out[1] = *mem;
        *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
#endif
        soundIntervalSize = 0x1053;
        goto done;
    }
    if (s->bufs != 0) {
        for (i = 0; i < s->nbufs; i++) {
            if (s->bufs[i] != 0)
                s->bufs[i] = 0;
        }
        s->bufs = 0;
    }
    if (s->pts != 0)
        s->pts = 0;
    for (i = 0; i < 2; i++) {
        if (snd_out[i] != 0)
            snd_out[i] = 0;
    }
done:
    return r;
}

int soundbuf_reset(MovieSnd *s)
{
    soundframeCount = 0;
    soundframeDelay = 0;
    s->wr = 0;
    s->rd = 0;
    s->count = 0;
    return 0;
}

int soundbuf_delete(MovieSnd *s, int mute)
{
    int i;

    if (mute == 0)
        sceWaveExit();
    sceKernelDeleteSema(s->sema);
    if (s->bufs != 0) {
        for (i = 0; i < s->nbufs; i++) {
            if (s->bufs[i] != 0)
                s->bufs[i] = 0;
        }
        s->bufs = 0;
    }
    if (s->pts != 0)
        s->pts = 0;
    for (i = 0; i < 2; i++) {
        if (snd_out[i] != 0)
            snd_out[i] = 0;
    }
    return 0;
}

void soundbuf_getDrawbuf(MovieSnd *s, void **out)
{
    if (soundbuf_getCapacity(s) > 0)
        *out = s->bufs[s->wr];
    else
        *out = 0;
}

int soundbuf_setPts(MovieSnd *s, int pts)
{
    if (pts == -1) {
        s->last_pts += (unsigned int)soundIntervalSize;
        pts = s->last_pts;
    } else {
        s->last_pts = pts;
    }
    s->pts[s->wr] = pts;
    return 0;
}

int soundbuf_getPts(MovieSnd *s, int *out)
{
    *out = s->pts[s->rd];
    return 0;
}

int soundbuf_setBuf(MovieSnd *s)
{
    sceKernelWaitSema(s->sema, 1, 0);
    s->count++;
    sceKernelSignalSema(s->sema, 1);
    s->wr = (s->wr + 1) % s->nbufs;
    return 0;
}

int soundbuf_getCapacity(MovieSnd *s)
{
    return s->nbufs - s->count;
}

int soundbuf_getCurrentCount(MovieSnd *s)
{
    return s->count;
}

int soundbuf_checkDecodeEnd(MovieSnd *s)
{
    unsigned int st;

    control_getCondition(s->ctrl, &st);
    return (st & 8) == 8;
}

/* soundThread: feeds decoded Atrac frames to the wave output. */
int soundbuf_func(SceSize args, void *argp)
{
    MovieSnd *s = (*(MovieVid **)argp)->snd;

    control_waitConditionSoundStart(s->ctrl);
    for (;;) {
        if (soundbuf_checkDecodeEnd(s) == 1 && soundbuf_getCurrentCount(s) == 0)
            break;
        if (soundbuf_getCurrentCount(s) > 0) {
            soundbuf_output(s);
            sceKernelWaitSema(s->sema, 1, 0);
            s->count--;
            sceKernelSignalSema(s->sema, 1);
            soundframeCount++;
        } else {
            soundframeDelay++;
            sceKernelDelayThread(1000);
        }
    }
    while (sceWaveAudioGetRestSample(0) != 0)
        sceKernelDelayThread(1000);
    dbg_printf("sound count = %d\n", soundframeCount);
    dbg_printf("sound delay = %d\n", soundframeDelay);
    control_setCondition(s->ctrl, 0x20);
    sceKernelExitThread(0);
    return 0;
}

/* snd_out_idx is a static of this function (0x08BE8EF8, @bss): its lui comes before the `sw ra` */
int soundbuf_swapbuf(MovieSnd *s, void *buf)
{
    static int snd_out_idx;
    int n = s->bufsize;

    memcpy((void *)snd_out[snd_out_idx], buf, n);
    s->rd = (s->rd + 1) % s->nbufs;
    sceWaveAudioWriteBlocking(0, lgSoundBuf_Volume, lgSoundBuf_Volume, (void *)snd_out[snd_out_idx]);
    snd_out_idx ^= 1;
    return 0;
}

int soundbuf_output(MovieSnd *s)
{
    soundbuf_swapbuf(s, s->bufs[s->rd]);
    return 0;
}

void soundbuf_setVolume(int v)
{
    lgSoundBuf_Volume = v;
}
