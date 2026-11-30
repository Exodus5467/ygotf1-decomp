#ifndef MOVIE_H
#define MOVIE_H
/* PMF (PSMF) movie player, from Sony's sample code: a control block followed by the display,
   sound, reader and video objects, all carved from the memory block set by movie_set_workarea. */
#include "psp.h"

typedef struct MovieCtrl {      /* first object of the movie block; every object is 64-byte aligned */
    SceUID control_flag;        /* 1 start display, 2 start sound, 4 pause, 8 stop, 0x10/0x20 thread done, 0x800 error, 0xFF abort */
    SceUID wait_flag;           /* bits 1|2 set by the vblank handler, waited by the display/main loops */
} MovieCtrl;

typedef struct MovieDisp {      /* decoded frame ring (0x28) */
    SceUID sema;
    SceUID delay_flag;
    void **frames;              /* +08 nframes pointers to 512x272x4 buffers */
    int *pts;                   /* +0C */
    int wr;                     /* +10 */
    int rd;                     /* +14 */
    int count;                  /* +18 */
    int nframes;                /* +1C */
    int state;                  /* +20 1 normal, 2 ahead, 4 behind, 0xFF abort (avsync_Compare) */
    MovieCtrl *ctrl;            /* +24 */
} MovieDisp;

typedef struct MovieSnd {       /* decoded Atrac3+ frame ring (0x28) */
    SceUID sema;
    void **bufs;                /* +04 */
    int *pts;                   /* +08 */
    int wr;                     /* +0C */
    int rd;                     /* +10 */
    int count;                  /* +14 */
    int nbufs;                  /* +18 */
    unsigned int bufsize;       /* +1C */
    MovieCtrl *ctrl;            /* +20 */
    int last_pts;               /* +24 */
} MovieSnd;

typedef struct PmfReader {      /* ring-buffer feeder state (0x10, pmf_umd.c) */
    int total;                  /* bytes to feed (stream size) */
    int state;                  /* 0 idle, 1 running, 2 error, 3 done */
    void *rb;                   /* SceMpegRingbuffer */
    MovieCtrl *ctrl;
} PmfReader;

typedef struct MovieVid {       /* video pts queue and A/V sync (0x20) */
    MovieDisp *disp;
    MovieSnd *snd;
    int *pts;                   /* +08 */
    int wr;                     /* +0C */
    int rd;                     /* +10 */
    int count;                  /* +14 */
    int n;                      /* +18 */
    int last_pts;               /* +1C */
} MovieVid;

typedef struct MovieFile {
    SceUID fd;
    char dev[12];               /* "host0:", "disc0:" or "ms0:" */
} MovieFile;

typedef struct MovieAu {        /* at the start of the memory block, before MovieCtrl */
    void *avc_stream;
    void *avc_au;
    void *atrac_stream;
    void *atrac_au;
} MovieAu;

/* pmf_umd.c */
int read_create(PmfReader *s, void *rb, MovieCtrl *ctrl);
int read_reset(PmfReader *s, int total);
int read_delete(PmfReader *s);
int read_getStatus(PmfReader *s);
int read_setStatus(PmfReader *s, int state);
int read_isEnd(PmfReader *s);
int read_isFull(PmfReader *s);
int read_getCapacity(PmfReader *s);
int read_func(SceSize args, void *argp);
int DvdUmdIoInit(void);
int DvdUmdIoTerm(void);
int DvdUmdRetryOpenCB(const char *path, int flags, int mode);
int DvdUmdRetryRead(SceUID fd, void *buf, SceSize size);
int DvdUmdRetryReadCB(SceUID fd, void *buf, SceSize size);
int ringbufferCallBack(void *buf, int blocks, void *file);
void movie_set_workarea(unsigned int base, unsigned int size);

/* movie.c */
int control_getCondition(MovieCtrl *c, unsigned int *out);
int control_setCondition(MovieCtrl *c, unsigned int bits);
int strFileRead(MovieFile *f, void *buf, int size);
int movie_play_simple2(const char *path, unsigned int flags, int volume, int packets);
void movie_destroy_force(void);

#endif
