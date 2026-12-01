// @range 0x08851240-0x08852144
// @data 0x088EF098-0x088EF0C0
// @bss 0x08BE8ED4-0x08BE8EF8
/* original file: common\movie$1.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of pmf_umd.c and the start of movie.c: PRX loading and the play loop */

#include "psp.h"
#include "movie.h"
int dbg_printf(const char *fmt, ...);
int EhModule_Load(int id);
int EhModule_Unload(int id);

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

#include "libc.h"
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
