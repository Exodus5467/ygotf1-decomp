// @range 0x0885133C-0x08853A2C
// @data 0x088EF098-0x088EF28C
// @bss 0x08BE8ED4-0x08BE8EFC
/* PMF movie player (Sony PSMF sample code): movie_play_simple2() builds the sceMpeg ring buffer and decoder
   in the block set by movie_set_workarea, starts the display/read/sound threads and runs the decode
   loop until the stream ends or the user skips. Control flow between threads uses two event flags
   (MovieCtrl) and per-ring semaphores. */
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

/* Called before sceKernelExitGame: aborts a running movie and joins its threads. */
void movie_destroy_force(void)
{
    if (lg_ppCtrl != 0) {
        if (*lg_ppCtrl != 0)
            setPlayerEndCondition(*lg_ppCtrl);
        strFileUmdReadBreak();
        if (audioFlag == 1 && movie_snd_thread > 0)
            sceKernelWaitThreadEnd(movie_snd_thread, 0);
        if (dispThread > 0)
            sceKernelWaitThreadEnd(dispThread, 0);
        if (readThread > 0)
            sceKernelWaitThreadEnd(readThread, 0);
    }
}

int movie_play_simple(const char *path, unsigned int flags, int volume)
{
    return movie_play_simple2(path, flags, volume, 32);
}

/* .data objects shared with the functions kept in asm (thread names, volume, device prefixes) */
char movie_name_disp_thread[] = "displayThread";
char movie_name_read_thread[] = "readThread";
char movie_name_snd_thread[] = "soundThread";
int lgSoundBuf_Volume = 0x8000;

#define ALIGN64(x) (((x) + 0x3F) & ~0x3F)

/* Plays a .pmf: returns 0 at the end, 1 when skipped. flags: 1 mute, 2 any key skips, 4 no skip. */

int movie_play_simple2(const char *path, unsigned int flags, int volume, int packets)
{
    void *mpeg;
    unsigned char rb[0x80];
    unsigned char avc_au[64];
    unsigned char atrac_au[64];
    MovieFile file;
    int stream_size;
    int es_size;
    int out_size;
    int offset;
    PmfReader *reader;
    MovieVid *vid;
    MovieCtrl *ctrl;
    unsigned int mem;
    unsigned int mpeg_data;
    int prio;
    int sampling;
    int result;
    MovieDisp *disp;
    MovieSnd *snd;
    void *avc_es;
    void *atrac_stream;
    void *avc_stream;
    int rb_packets;
    int rb_size;
    int mpeg_size;
    MovieAu *au;
    int r;
    unsigned int rb_data;
    unsigned int atrac_es;

    mem = lg_pvMovieWorkAreaTop;
    avc_es = 0;
    lg_MovieFlag = flags;
    audioFlag = 1;
    reader = 0;
    vid = 0;
    ctrl = 0;
    result = 0;
    avc_stream = 0;
    atrac_stream = 0;
    if (strFileAssign(&file, path) < 0)
        goto done;
    soundbuf_setVolume(volume);
    lg_ppCtrl = &ctrl;
    if (sceMpegInit() != 0)
        goto cleanup;
    rb_packets = packets << 2;
    rb_size = sceMpegRingbufferQueryMemSize(rb_packets);
    if (rb_size < 0)
        goto cleanup;
    mpeg_size = sceMpegQueryMemSize(0);
    if (mpeg_size < 0)
        goto cleanup;
    au = (MovieAu *)mem;
    ctrl = (MovieCtrl *)ALIGN64(mem + 0x10);
    disp = (MovieDisp *)ALIGN64((unsigned int)ctrl + 8);
    snd = (MovieSnd *)ALIGN64((unsigned int)disp + 0x28);
    reader = (PmfReader *)ALIGN64((unsigned int)snd + 0x28);
    vid = (MovieVid *)ALIGN64((unsigned int)reader + 0x10);
    rb_data = ALIGN64((unsigned int)vid + 0x20);
    mpeg_data = ALIGN64(rb_data + rb_size);
    atrac_es = ALIGN64(mpeg_data + mpeg_size);
    mem = ALIGN64(atrac_es);
    if (sceMpegRingbufferConstruct(rb, rb_packets, (void *)rb_data, rb_size, ringbufferCallBack, &file) != 0)
        goto cleanup;
    if (sceMpegCreate(&mpeg, (void *)mpeg_data, mpeg_size, rb, 0x200, 0, 0) != 0)
        goto cleanup;
    if (strFileOpenCB(&file, path, 1) < 0)
        goto cleanup;
    if (readHeader(&mpeg, &file, &stream_size, &offset) != 0)
        goto cleanup;
    avc_stream = sceMpegRegistStream(&mpeg, 0, 0);
    if (avc_stream == 0)
        goto cleanup;
    if (audioFlag == 1) {
        atrac_stream = sceMpegRegistStream(&mpeg, 1, 0);
        if (atrac_stream == 0)
            goto cleanup;
    }
    avc_es = sceMpegMallocAvcEsBuf(&mpeg);
    if (avc_es == 0)
        goto cleanup;
    if (sceMpegInitAu(&mpeg, avc_es, avc_au) != 0)
        goto cleanup;
    if (audioFlag == 1) {
        if (sceMpegQueryAtracEsSize(&mpeg, &es_size, &out_size) != 0)
            goto cleanup;
        mem = ALIGN64((int)mem + es_size);
        if (sceMpegInitAu(&mpeg, (void *)atrac_es, atrac_au) != 0)
            goto cleanup;
    }
    sampling = sceCtrlSetSamplingMode(0);
    decode_setStreamData(au, avc_stream, avc_au, atrac_stream, atrac_au);
    if (control_create(ctrl) < 0)
        goto free;
    if (dispbuf_create(disp, 0x88000, 2, ctrl, &mem) < 0)
        goto free;
    if (audioFlag == 1) {
        if (soundbuf_create(snd, out_size, 2, ctrl, &mem, flags & 1) < 0)
            goto free;
    }
    if (read_create(reader, rb, ctrl) < 0)
        goto free;
    if (avsync_create(vid, disp, snd, 4, &mem) < 0)
        goto free;
    prio = sceKernelGetThreadCurrentPriority();
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), 0x3F);
    dispThread = sceKernelCreateThread(movie_name_disp_thread, dispbuf_func, 0x3E, 0x800, 0, 0);
    readThread = sceKernelCreateThread(movie_name_read_thread, read_func, 0x40, 0x800, 0, 0);
    if (audioFlag == 1)
        movie_snd_thread = sceKernelCreateThread(movie_name_snd_thread, soundbuf_func, 0x3D, 0x800, 0, 0);
    movie_result = 0;
    if (strFileLseek(&file, offset, 0) >= 0) {
        if (audioFlag == 1)
            soundbuf_reset(snd);
        dispbuf_reset(disp);
        read_reset(reader, stream_size);
        avsync_reset(vid);
        control_reset(ctrl);
        if (audioFlag == 1)
            sceKernelStartThread(movie_snd_thread, 4, &vid);
        sceKernelStartThread(dispThread, 4, &vid);
        sceKernelStartThread(readThread, 4, &reader);
        r = playMovie(&mpeg, rb, packets, au, reader, vid, ctrl);
        if (r == 0) {
            if (audioFlag == 1)
                sceKernelWaitThreadEnd(movie_snd_thread, 0);
            sceKernelWaitThreadEnd(dispThread, 0);
            sceKernelWaitThreadEnd(readThread, 0);
        } else if (r >= 0) {
            if (movie_result == 1) {
                if (audioFlag == 1)
                    sceKernelWaitThreadEnd(movie_snd_thread, 0);
                sceKernelWaitThreadEnd(dispThread, 0);
                sceKernelWaitThreadEnd(readThread, 0);
                if (sceMpegFlushAllStream(&mpeg) == 0)
                    movie_result = 0;
            } else if (movie_result == 10) {
                result = 1;
            }
        }
    }
    if (audioFlag == 1)
        sceKernelWaitThreadEndCB(movie_snd_thread, 0);
    sceKernelWaitThreadEndCB(dispThread, 0);
    sceKernelWaitThreadEndCB(readThread, 0);
    if (audioFlag == 1)
        sceKernelDeleteThread(movie_snd_thread);
    sceKernelDeleteThread(dispThread);
    sceKernelDeleteThread(readThread);
free:
    if (reader != 0) {
        read_delete(reader);
        reader = 0;
    }
    if (vid != 0) {
        avsync_delete(vid);
        vid = 0;
    }
    if (snd != 0)
        soundbuf_delete(snd, flags & 1);
    if (disp != 0)
        dispbuf_delete(disp);
    if (ctrl != 0) {
        control_delete(ctrl);
        ctrl = 0;
    }
cleanup:
    if (avc_es != 0)
        sceMpegFreeAvcEsBuf(&mpeg, avc_es);
    if (avc_stream != 0)
        sceMpegUnRegistStream(&mpeg, avc_stream);
    if (audioFlag == 1 && atrac_stream != 0)
        sceMpegUnRegistStream(&mpeg, atrac_stream);
    strFileClose(&file);
    sceMpegDelete(&mpeg);
    sceMpegRingbufferDestruct(rb);
    sceMpegFinish();
done:
    strFileUnassign(&file);
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), prio);
    sceCtrlSetSamplingMode(sampling);
    memset(sceGeEdramGetAddr(), 0, 0x110000);
    lg_ppCtrl = 0;
    return result;
}

/* 0 once every ring is drained (or stop was requested), else -1. */
int startCheck(MovieVid *vid, PmfReader *reader, MovieCtrl *ctrl)
{
    if (audioFlag == 1) {
        if ((dispbuf_getCapacity(vid->disp) == 0 && soundbuf_getCapacity(vid->snd) == 0 && read_isFull(reader) != 0) ||
            checkDecodeEnd(ctrl) == 1) {
            control_setCondition(ctrl, 1);
            return 0;
        }
        return -1;
    }
    if ((dispbuf_getCapacity(vid->disp) == 0 && read_isFull(reader) != 0) || checkDecodeEnd(ctrl) == 1) {
        control_setCondition(ctrl, 1);
        return 0;
    }
    return -1;
}

int checkDecodeEnd(MovieCtrl *c)
{
    unsigned int st;

    control_getCondition(c, &st);
    if ((st & 8) == 8)
        return 1;
    return -1;
}

int checkPlayerErrCondition(MovieCtrl *c)
{
    unsigned int st;

    control_getCondition(c, &st);
    return -(int)((st & 0x800) != 0);
}

int setPlayerEndCondition(MovieCtrl *c)
{
    control_setCondition(c, 0xFF);
    return 0;
}

/* Decode loop of the main thread. Returns 0 at the end of the stream, 1 when skipped, <0 on error. */

/* Bate com #pragma opt_lifetimes off (uma variável por registrador) e um único bloco `return r` (rótulo `out`)
   alcançado pelas três saídas: com `return r` repetido o mwcc copiava o `move v0,s0` para os dois `b`. */
#ifdef __MWERKS__
#pragma opt_lifetimes off
#endif
int playMovie(void *mpeg, void *rb, int packets, MovieAu *au, PmfReader *reader, MovieVid *vid, MovieCtrl *ctrl)
{
    int r;
    int init = 1;
    int ended = -1;

    while (read_isFull(reader) != 1) { /* wait for the ring buffer to fill */
        if ((r = checkPlayerErrCondition(ctrl)) != 0)
            goto fail;
        control_waitDecode(ctrl);
        sceKernelDelayThreadCB(1000);
    }
    for (;;) {
        if (ended != 0) {
            ended = startCheck(vid, reader, ctrl);
        } else {
#ifdef __MWERKS__
            r = pad_read(vid->disp); /* the original loads vid->disp into a0; the callee ignores it */
#else
            r = pad_read(); /* the original loads vid->disp into a0; the callee ignores it */
#endif
            if (r != 0) {
                sceMpegAvcDecodeFlush(mpeg);
                setPlayerEndCondition(ctrl);
                goto out;
            }
        }
        if (read_isEnd(reader) == 1 && packets << 2 == sceMpegRingbufferAvailableSize(rb))
            break;
        if ((r = checkPlayerErrCondition(ctrl)) != 0)
            goto fail;
        if (audioFlag == 1) {
            if ((r = decode_audioDecode(mpeg, au, vid, init)) >= 0) {
                init = 0;
            } else if (r != 0x80618001) {
                goto fail;
            }
        }
        if ((r = decode_videoDecode(mpeg, au, vid)) != 0x80618001 && r < 0)
            goto fail;
        control_waitDecode(ctrl);
        sceKernelCheckCallback();
        sceKernelPowerTick(6);
    }
    control_setCondition(ctrl, 8);
    do {
        if ((r = decode_videoDecodeEnd(mpeg, vid)) < 0)
            goto fail;
        control_waitDecode(ctrl);
    } while (r != 0);
    setPlayerEndCondition(ctrl);
    goto out;
fail:
    setPlayerEndCondition(ctrl);
out:
    return r;
}
#ifdef __MWERKS__
#pragma opt_lifetimes reset
#endif

/* Reads the first 2 KB to get the stream offset and size, then rewinds. */
int readHeader(void *mpeg, MovieFile *file, int *size, int *offset)
{
    unsigned char buf[0x800];
    int r;

    if (strFileLseek(file, 0, 0) < 0)
        r = -1;
    else if (strFileReadCB(file, buf, 0x800) < 0x800)
        r = -1;
    else if (sceMpegQueryStreamOffset(mpeg, buf, offset) != 0)
        r = -1;
    else if (sceMpegQueryStreamSize(buf, size) != 0)
        r = -1;
    else if (strFileLseek(file, 0, 0) < 0)
        r = -1;
    else
        r = 0;
    return r;
}

/* 1 when the user skipped the movie (movie_result = 10). */

int pad_read(void)
{
    unsigned int pad[4];
    unsigned int pressed;
    static unsigned int pad_prev, pad_cur; /* 0x08BE8ED4, 0x08BE8ED8 (@bss) */

    pad_prev = pad_cur;
    sceCtrlReadBufferPositive(pad, 1);
    pad_cur = pad[1];
    if (lg_MovieFlag & 4)
        return 0;
    if ((lg_MovieFlag & 2) && (pad_cur & ~pad_prev) != 0) {
        movie_result = 10;
        return 1;
    }
    pressed = pad_cur & ~pad_prev;
    if (pressed & 1) {
        movie_result = 10;
        return 1;
    }
    if (pressed & 8) {
        movie_result = 10;
        return 1;
    }
    return 0;
}

/* .bss of this object after the statics of pad_read (0x08BE8EDC-0x08BE8EF8); `= 0` keeps them in
   source order (see docs/matching.md, "static em .bss") */
MovieCtrl **lg_ppCtrl = 0;
unsigned int lg_MovieFlag = 0;
unsigned int lg_nMovieWorkAreaSize = 0;
unsigned int lg_pvMovieWorkAreaTop = 0;
int movie_result = 0;
int movie_bss_08BE8EF0 = 0;             /* no reference found */
int audioFlag = 0;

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
        snd_out[0] = *mem;
        *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
        snd_out[1] = *mem;
        *mem = (*mem + s->bufsize + 0x3F) & ~0x3F;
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

int avsync_create(MovieVid *v, MovieDisp *disp, MovieSnd *snd, int n, unsigned int *mem)
{
    v->disp = disp;
    v->snd = snd;
    v->pts = 0;
    v->pts = (int *)*mem;
    *mem = (unsigned int)((int)*mem + n * 4 + 0x3F) & ~0x3F;
    v->n = n;
    videoIntervalSize = (int)((90000.0f / sceDisplayGetFramePerSec()) * 2.0f);
    return 0;
}

int avsync_reset(MovieVid *v)
{
    v->last_pts = 0;
    avsync_init_video(v);
    return 0;
}

int avsync_delete(MovieVid *v)
{
    if (v->pts != 0)
        v->pts = 0;
    return 0;
}

int avsync_init_video(MovieVid *v)
{
    v->wr = 0;
    v->rd = 0;
    v->count = 0;
    return 0;
}

int avsync_video_setPts(MovieVid *v, int pts)
{
    if (pts == -1) {
        v->last_pts += (unsigned int)videoIntervalSize;
        pts = v->last_pts;
    } else {
        v->last_pts = pts;
    }
    v->pts[v->wr] = pts;
    v->count++;
    v->wr = (v->wr + 1) % v->n;
    return 0;
}

int avsync_video_getPts(MovieVid *v, int *out)
{
    *out = v->pts[v->rd];
    v->count--;
    v->rd = (v->rd + 1) % v->n;
    return 0;
}

/* A/V sync: 1 in sync, 2 video ahead of the sound (hold), 4 video behind (drop). */
int avsync_Compare(MovieVid *v)
{
    int spts;
    int vpts;
    int d;

    if (v->snd == 0)
        return 1;
    if (soundbuf_getCurrentCount(v->snd) == 0 || dispbuf_getCurrentCount(v->disp) == 0)
        return 1;
    soundbuf_getPts(v->snd, &spts);
    dispbuf_getPts(v->disp, &vpts);
    d = spts - vpts;
    if (d >= -videoIntervalSize * 2 && d <= videoIntervalSize * 2)
        return 1;
    if (videoIntervalSize * 2 < d)
        return 2;
    return 4;
}

int vblankHandler(int sub, MovieCtrl *c)
{
    return sceKernelSetEventFlag(c->wait_flag, 3);
}

int control_create(MovieCtrl *c)
{
    c->control_flag = sceKernelCreateEventFlag("controlFlag", 0x200, 0, 0);
    c->wait_flag = sceKernelCreateEventFlag("waitFlag", 0x200, 0, 0);
    sceDisplaySetVblankCallback(0, vblankHandler, c);
    return 0;
}

int control_delete(MovieCtrl *c)
{
    sceDisplaySetVblankCallback(0, 0, 0);
    sceKernelDeleteEventFlag(c->control_flag);
    sceKernelDeleteEventFlag(c->wait_flag);
    return 0;
}

int control_reset(MovieCtrl *c)
{
    sceKernelClearEventFlag(c->control_flag, 0);
    sceKernelClearEventFlag(c->wait_flag, 0);
    return 0;
}

int control_waitDisp(MovieCtrl *c)
{
    sceKernelWaitEventFlag(c->wait_flag, 1, 0x21, 0, 0);
    return 0;
}

int control_waitDecode(MovieCtrl *c)
{
    sceKernelWaitEventFlag(c->wait_flag, 2, 0x21, 0, 0);
    return 0;
}

int control_setCondition(MovieCtrl *c, unsigned int bits)
{
    return sceKernelSetEventFlag(c->control_flag, bits);
}

int control_getCondition(MovieCtrl *c, unsigned int *out)
{
    unsigned int info[13]; /* SceKernelEventFlagInfo: size, name[32], attr, init, current, waiting */

    info[0] = 0x34;
    sceKernelReferEventFlagStatus(c->control_flag, info);
    *out = info[11];
    return 0;
}

int control_waitConditionDispStart(MovieCtrl *c)
{
    sceKernelWaitEventFlag(c->control_flag, 1, 0, 0, 0);
    return 0;
}

int control_waitConditionSoundStart(MovieCtrl *c)
{
    sceKernelWaitEventFlag(c->control_flag, 2, 0, 0, 0);
    return 0;
}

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
