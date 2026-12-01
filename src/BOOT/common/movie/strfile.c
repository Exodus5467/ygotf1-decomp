// @range 0x088527E8-0x08852BCC
// @data 0x088EF11C-0x088EF1A0
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of movie.c: the stream file */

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

char movie_dev_host0[] = "host0:";

char movie_dev_disc0[] = "disc0:";

char movie_msg_umd_activate[] = "fatal error : sceUmdActivate() 0x%x\n";

char movie_dev_ms0[] = "ms0:";

char movie_msg_bad_device[] = "fatal error : non-supported device\n";

/* Records the device prefix of path; activates the UMD for disc0:. */

int strFileAssign(MovieFile *f, const char *path)
{
    int r;

    if (memcmp2(path, movie_dev_host0, 6) == 0) {
        strcpy(f->dev, movie_dev_host0);
    } else if (memcmp2(path, movie_dev_disc0, 6) == 0) {
        strcpy(f->dev, movie_dev_disc0);
        r = sceUmdActivate(1, movie_dev_disc0);
        if (r < 0) {
            dbg_printf(movie_msg_umd_activate, r);
            goto end;
        }
        DvdUmdIoInit();
    } else if (memcmp2(path, movie_dev_ms0, 4) == 0) {
        strcpy(f->dev, movie_dev_ms0);
    } else {
        dbg_printf(movie_msg_bad_device);
        r = -1;
        f->fd = r;
        goto end;
    }
    r = 0;
end:
    return r;
}

int strFileOpenCB(MovieFile *f, const char *path, int flags)
{
    int r = 0;
    int fd, ret;
    long long res;

    if (memcmp2(path, movie_dev_host0, 6) == 0 || memcmp2(path, movie_dev_ms0, 4) == 0) {
        fd = sceIoOpenAsync(path, flags, 0);
        if (fd < 0) {
            f->fd = fd;
        } else {
            ret = sceIoWaitAsyncCB(fd, &res);
            fd = (ret == 0) ? (int)res : ret;
            f->fd = fd;
        }
        if (fd < 0) {
            dbg_printf("fatal error : sceIoOpen() 0x%x\n", fd);
            r = f->fd;
        }
    } else if (memcmp2(path, movie_dev_disc0, 6) == 0) {
        fd = DvdUmdRetryOpenCB(path, flags, 0);
        f->fd = fd;
        if (fd < 0) {
            dbg_printf("fatal error : sceIoOpen() 0x%x\n", fd);
            r = f->fd;
        }
    } else {
        dbg_printf(movie_msg_bad_device);
        r = -1;
        f->fd = r;
    }
    return r;
}

int strFileClose(MovieFile *f)
{
    if (f->fd >= 0)
        return sceIoClose(f->fd);
    return -1;
}

int strFileUnassign(MovieFile *f)
{
    if (strcmp(f->dev, movie_dev_disc0) == 0)
        DvdUmdIoTerm();
    return 0;
}

int strFileRead(MovieFile *f, void *buf, int size)
{
    if (strcmp(f->dev, movie_dev_disc0) == 0)
        return DvdUmdRetryRead(f->fd, buf, size);
    return sceIoRead(f->fd, buf, size);
}

int strFileReadCB(MovieFile *f, void *buf, int size)
{
    int r;
    SceUID fd;
    long long res;

    if (strcmp(f->dev, movie_dev_disc0) == 0)
        return DvdUmdRetryReadCB(f->fd, buf, size);
    fd = f->fd;
    r = sceIoReadAsync(fd, buf, size);
    if (r < 0)
        return r;
    r = sceIoWaitAsyncCB(fd, &res);
    if (r == 0)
        return (int)res;
    return r;
}

long long strFileLseek(MovieFile *f, long long offset, int whence)
{
    return sceIoLseek(f->fd, offset, whence);
}

int strFileUmdReadBreak(void)
{
    DvdUmdIoTerm();
    return 0;
}
