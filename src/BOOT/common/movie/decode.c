// @range 0x08853008-0x088532D4
// @data 0x088EF1B8-0x088EF23C
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of movie.c: decoding */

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

int decode_setStreamData(MovieAu *a, void *avc_stream, void *avc_au, void *atrac_stream, void *atrac_au)
{
    a->avc_stream = avc_stream;
    a->atrac_stream = atrac_stream;
    a->avc_au = avc_au;
    a->atrac_au = atrac_au;
    return 0;
}

int decode_audioDecode(void *mpeg, MovieAu *au, MovieVid *vid, int init)
{
    int ret;
    int attr;
    void *buf;

    if (soundbuf_getCapacity(vid->snd) == 0) {
        ret = 1;
    } else {
        if ((ret = sceMpegGetAtracAu(mpeg, au->atrac_stream, au->atrac_au, &attr)) == 0) {
            soundbuf_getDrawbuf(vid->snd, &buf);
            if ((ret = sceMpegAtracDecode(mpeg, au->atrac_au, buf, init)) != 0) {
                dbg_printf("fatal error : sceMpegAtracDecode() 0x%x\n", ret);
            } else {
                soundbuf_setPts(vid->snd, ((int *)au->atrac_au)[1]);
                if (init == 0)
                    soundbuf_setBuf(vid->snd);
                ret = 0;
            }
        }
    }
    return ret;
}

int decode_videoDecode(void *mpeg, MovieAu *au, MovieVid *vid)
{
    int ret;
    void *frame;
    int pts;
    int got;
    int attr;

    if (dispbuf_getCapacity(vid->disp) == 0) {
        ret = 1;
    } else {
        if ((ret = sceMpegGetAvcAu(mpeg, au->avc_stream, au->avc_au, &attr)) == 0) {
            dispbuf_getDrawbuf(vid->disp, &frame);
            avc_frame_ptr = frame;
            if ((ret = sceMpegAvcDecode(mpeg, au->avc_au, 0x200, &avc_frame_ptr, &got)) != 0) {
                dbg_printf("fatal error : sceMpegAvcDecode() 0x%x\n", ret);
            } else {
                avsync_video_setPts(vid, ((int *)au->avc_au)[1]);
                if (got == 1) {
                    avsync_video_getPts(vid, &pts);
                    dispbuf_setPts(vid->disp, pts);
                    dispbuf_dataSet(vid->disp);
                }
                ret = 0;
            }
        }
    }
    return ret;
}

int decode_videoDecodeEnd(void *mpeg, MovieVid *vid)
{
    int ret;
    void *frame;
    int pts;
    int got;

    if (dispbuf_getCapacity(vid->disp) == 0) {
        ret = 1;
    } else {
        dispbuf_getDrawbuf(vid->disp, &frame);
        avc_frame_ptr = frame;
        if ((ret = sceMpegAvcDecodeStop(mpeg, 0x200, &avc_frame_ptr, &got)) != 0) {
            dbg_printf("fatal error : sceMpegGetAvcDecodeStop() 0x%x\n", ret);
        } else {
            if (got >= 1) {
                avsync_video_getPts(vid, &pts);
                dispbuf_setPts(vid->disp, pts);
                dispbuf_dataSet(vid->disp);
            }
            ret = 0;
        }
    }
    return ret;
}
