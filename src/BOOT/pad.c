// @range 0x08839A8C-0x08839F50
// @rodata 0x08875390-0x0887539C
/* Controller: one sample per frame (the previous one is reused when reading fails), edge and
   auto-repeat masks per button, the stick folded into d-pad bits with its own repeat, repeat
   timings scaled to the frame rate, and the stick (or d-pad) direction as an angle. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"

typedef struct GfxState {
    unsigned int frame;
    int fps;
} GfxState;

extern PadState lEhPad_epl;             /* 0x08905534 */
extern signed char nRepInterval;    /* 0x08905530 */
extern signed char nRepStart;   /* 0x08905531 */
extern signed char nRepStatus[32]; /* 0x08905510 */

int sceCtrlSetSamplingMode(int mode);
int sceCtrlPeekBufferPositive(PadCtrl *data, int count);
GfxState *EhGe_GetInfo(void);
int int_abs(int x);
float atan2f(float y, float x);
float sceFpuPositiveQNaN(void);

unsigned int lEhPad_CheckRepeat(unsigned int down);
void EhPad_SetRepCountDefault(void);

int EhPad_Init(void)
{
    memset(&lEhPad_epl, 0, sizeof(lEhPad_epl));
    sceCtrlSetSamplingMode(1);
    EhPad_SetRepCountDefault();
    return 1;
}

int EhPad_VSync(void)
{
    PadState *s = &lEhPad_epl;
    PadBits p;
    PadCtrl ctrl;

    if (sceCtrlPeekBufferPositive(&ctrl, 1) <= 0) {
        ctrl = s->last;
    }
    if (s->ignore_hold != 0 && (ctrl.buttons & 0x20000)) {
        ctrl.ly = 0x80;
        ctrl.lx = 0x80;
    }
    p.analog_x = ctrl.lx;
    p.analog_y = ctrl.ly;
    p.down = ctrl.buttons;
    p.release = ~ctrl.buttons & s->b.down;
    p.trig = ctrl.buttons & ~s->b.down;
    p.rep = p.trig | lEhPad_CheckRepeat(p.down);
    p.dir = p.down;
    if (p.analog_x < 0x21) {
        p.dir = p.down | 0x80;
    } else if (p.analog_x >= 0xDF) {
        p.dir = p.down | 0x20;
    }
    if (p.analog_y < 0x21) {
        p.dir |= 0x10;
    } else if (p.analog_y >= 0xDF) {
        p.dir |= 0x40;
    }
    p.dir_trig = p.dir & ~s->b.dir;
    p.dir_release = ~p.dir & s->b.dir;
    if (p.dir == 0) {
        p.dir_rep = 0;
        s->dir_count = 0;
    } else if (s->dir_count == 0) {
        p.dir_rep = p.dir;
        s->dir_count = 1;
    } else if (p.dir != s->b.dir) {
        p.dir_rep = p.dir;
        s->dir_count = 1;
    } else {
        if (s->dir_count >= 0xF && (s->dir_count & 3) == 0) {
            p.dir_rep = p.dir;
        } else {
            p.dir_rep = 0;
        }
        s->dir_count++;
    }
    s->b = p;
    s->last = ctrl;
    return 1;
}

PadState *EhPad_Get(void)
{
    return &lEhPad_epl;
}

/* Buttons whose repeat counter elapsed this frame (first repeat after the delay). */
unsigned int lEhPad_CheckRepeat(unsigned int down)
{
    unsigned int out;
    signed char rate;
    unsigned int bit;
    int start;
    unsigned int i;
    signed char *c;

    out = 0;
    rate = nRepInterval;
    i = 0;
    bit = 1;
    start = nRepStart - nRepInterval;
    c = nRepStatus;
    do {
        if (!(down & bit)) {
            *c = -start;
        } else if (++*c >= rate) {
            *c = 0;
            out |= bit;
        }
        i++;
        c++;
        bit <<= 1;
    } while (i < 32);
    return out;
}

void EhPad_SetRepCountDefault(void)
{
    int fps = EhGe_GetInfo()->fps;

    nRepStart = fps * 30 / 60;
    nRepInterval = fps * 8 / 60;
}

void EhPad_SetRepCount(int delay, int rate)
{
    if (delay >= 0) {
        nRepStart = delay;
    }
    if (rate > 0) {
        nRepInterval = rate;
    }
}

unsigned int EhPad_GetRepCount(void)
{
    return nRepStart << 16 | nRepInterval & 0xFFFF;
}

/* Direction of the stick (atan2 of the offsets from the center), or of the d-pad in steps of
   pi/4 when the stick is centered; NaN when nothing is pressed. */
float EhPad_GetDirection(PadBits *p)
{
    static const signed char dir_steps[9] = { -3, -4, 3, -2, 0, 2, -1, 0, 1 };
    int dx = p->analog_x - 0x80;
    int dy = p->analog_y - 0x80;
    int moved;
    int d;

    moved = !(int_abs(dx) < 0x20 && int_abs(dy) < 0x20);
    if (moved) {
        return atan2f(dx, dy);
    }
    d = 4;
    if (p->down & 0x40) {
        d += 3;
    } else if (p->down & 0x10) {
        d -= 3;
    }
    if (p->down & 0x20) {
        d++;
    } else if (p->down & 0x80) {
        d--;
    }
    if (d == 4) {
        return sceFpuPositiveQNaN();
    }
    return dir_steps[d] * 0.7853982f;
}
