// @range 0x0884D488-0x0884D65C
/* Fade of the duel character (layer 11 draw callback): the model is drawn with an alpha that
   grows over `len` frames after `delay` frames, with the sound 0x6225 when it starts. */
#include "libduel_draw.h"

void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuAmbient(void *list, unsigned int color);
float dd_ease_lin(int t, int len);
int dd_cue_se(int se, int t, int at, unsigned int *flags, unsigned int bit);
void *dd_blend_enable(void *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb);

typedef struct DdFxFade {              /* 0x08C5ABE0 */
    int wait;                          /* +0x00 */
    int delay;                         /* +0x04 */
    int t;                             /* +0x08 */
    int len;                           /* +0x0C */
    unsigned int se;                   /* +0x10 */
} DdFxFade;

extern DdFxFade dd_fx_fade;

void dd_fx_fade_set(int delay, int len)
{
    DdFxFade *const f = &dd_fx_fade;

    f->delay = delay;
    f->len = len;
    f->wait = 0;
    f->t = 0;
    f->se = 0;
}

int dd_fx_fade_cb(void **plist, int a, int layer, int b, int pass)
{
    void *list;
    DdFxFade *f;
    unsigned int alpha;
    int r = 0;

    if (layer == 11) {
        list = *plist;
        f = &dd_fx_fade;
        if (pass == 0) {
            alpha = dd_ease_lin(f->t, f->len) * 255.0f;
            list = EhPckt_GuEnable(list, 10);
            list = EhPckt_GuDisable(list, 11);
            list = EhPckt_GuDisable(list, 12);
            list = EhPckt_GuDisable(list, 13);
            list = EhPckt_GuDisable(list, 14);
            list = EhPckt_GuAmbient(list, alpha << 24 | 0xFFFFFF);
            list = dd_blend_enable(list, 1, 0, 2, 3, 0, 0xFFFFFFFF);
            dd_cue_se(0x6225, f->wait, f->delay, &f->se, 1);
        } else {
            list = EhPckt_GuDisable(list, 10);
            list = EhPckt_GuAmbient(list, 0xFFFFFFFF);
            list = dd_blend_enable(list, 0, 0, 2, 3, 0, 0xFFFFFFFF);
            if (f->wait < f->delay)
                f->wait++;
            else if (f->t < f->len)
                f->t++;
        }
        *plist = list;
        r = 1;
    }
    return r;
}
