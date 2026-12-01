// @range 0x0880C998-0x0880D454
// @rodata 0x0882AD68-0x0882ADC8
/* Options screen of the main menu (state 17): enter/update/draw, the edit state (tcfg) and the copy
   of the system options in and out of it. */
#include "libtitle.h"
#include "region.h"

int tcfg_update(void);
void *tcfg_draw(void *list);
void tcfg_create(void *heap, void *pack, int mode);
void tcfg_read(TCfgVals *v);
void tcfg_free(void);
void tcfg_write(TCfgVals *v);

void tcfg_enter(short state, short sub)
{
    title_goto_fade(0, 0xFFF, 0xFFE);
    title.state = state;
    title.sub = sub;
    title.step = 0;
    title.frame = 0;
    title.color0 = 0xFFFFFFFF;
    title.color1 = 0xFFFFFFFF;
    tcfg_create(title.heap, title_pack(), 0);
    title_ehf_load(5, 2, 0, 480);
    title_ehf_load(6, 2, 0, 480);
    title_ehf_load(13, 2, 0, 16);
}

void tcfg_screen_update(void)
{
    Title *const t = &title;

    switch (title.sub) {
    case 0:
        t->sub = 1;
        break;
    case 1:
        break;
    case 2:
        switch (title_ehf_frame(13)) {
        case 16:
            title_ehf_anim(13, 2, 17, 96);
            t->sub++;
            break;
        default:
            return;
        }
        break;
    case 3:
        switch (tcfg_update()) {
        case 0:
        case 1:
            break;
        case 2:
            title_goto_fade(1, 0xFFF, 5);
            t->sub = 4;
            break;
        }
        break;
    case 4:
        break;
    case 5:
        tcfg_free();
        title_set_state(9, 8);
        break;
    }
}

void *tcfg_screen_draw(void *list)
{
    Title *const t = &title;

    list = title_ehf_draw(list, 6);
    list = title_ehf_draw(list, 5);
    if (title.sub >= 2) {
        list = title_ehf_draw(list, 13);
        list = title_screen_label(list);
    }
    list = tcfg_draw(list);
    t->frame++;
    return list;
}

void tcfg_create(void *heap, void *pack, int mode)
{
    TCfg *c = tcfg = EhHeap_Alloc(heap, sizeof(TCfg));

    memset(c, 0, sizeof(TCfg));
    c->heap = heap;
    c->pack = pack;
    c->mode = mode;
    tcfg_read(&c->cur);
    tcfg_read(&c->orig);
    if (mode == 0) {
        c->step = 0;
        c->color = 0xFFFFFFFF;
        c->color2 = 0xFF000000;
    } else {
        c->step = VER(2, 3);
        c->color = 0xFF000000;
        c->color2 = 0xFF000000;
    }
}

void tcfg_read(TCfgVals *v)
{
    v->mode1 = YgSys_IsTutolial();
    v->speed = YgSys_GetMessageSpeed();
    v->vol[0] = YgSys_SndGetVolume(2);
    v->vol[1] = YgSys_SndGetVolume(0);
    v->vol[2] = YgSys_SndGetVolume(1);
    v->b134 = YgSys_GetDuelActionSpeed();
    v->flag2 = YgSys_IsDuelOption(2);
    v->flag0 = YgSys_IsDuelOption(0);
    v->flag3 = YgSys_IsDuelOption(3);
}

void tcfg_write(TCfgVals *v)
{
    YgSys_SetTutolial(v->mode1);
    YgSys_SetMessageSpeed(v->speed);
    YgSys_SndSetVolume(2, v->vol[0]);
    YgSys_SndSetVolume(0, v->vol[1]);
    YgSys_SndSetVolume(1, v->vol[2]);
    YgSys_SetDuelActionSpeed(v->b134);
    YgSys_SetDuelOption(2, v->flag2);
    YgSys_SetDuelOption(0, v->flag0);
    YgSys_SetDuelOption(3, v->flag3);
}

void tcfg_free(void)
{
    EhHeap_Free(tcfg->heap, tcfg);
}

/* input of the options screen; 2 when it is closed (accepted or cancelled), 1 otherwise */
int tcfg_update(void)
{
    TCfg *c = tcfg;
    TCfgVals *v = &tcfg->cur;
    PadState *pad = EhPad_Get();
    unsigned int rep;
    unsigned int trig;
    int first;

    c->active = 1;
    first = 0;
    if (c->mode == 1)
        first = VER(2, 3);
    rep = pad->b.rep;
    trig = pad->b.trig;
    if (rep & YgSys_GetAssignButton(0)) {
        YgSys_SndPlaySE(0x6213);
        tcfg_write(v);
        return 2;
    }
    if (rep & YgSys_GetAssignButton(1)) {
        YgSys_SndPlaySE(0x6214);
        c->cur = c->orig;
        tcfg_write(v);
        return 2;
    }
    if (rep & 0x80) {
        switch (c->step) {
        case 0:
            YgSys_SndPlaySE(0x6212);
            v->mode1 = 1;
            break;
        case 1:
            if (v->speed != 0) {
                YgSys_SndPlaySE(0x6212);
                v->speed--;
            }
            break;
        case 2:
            if (v->vol[0] != 0) {
                YgSys_SndPlaySE(0x6218);
                v->vol[0]--;
            }
            YgSys_SndSetVolume(2, v->vol[0]);
            break;
        case 3:
            if (v->vol[1] != 0) {
                YgSys_SndPlaySE(0x6212);
                v->vol[1]--;
            }
            YgSys_SndSetVolume(0, v->vol[1]);
            break;
        case 4:
            if (v->vol[2] != 0) {
                YgSys_SndPlaySE(0x6212);
                v->vol[2]--;
            }
            YgSys_SndSetVolume(1, v->vol[2]);
            break;
        case 5:
            if (v->b134 != 0) {
                YgSys_SndPlaySE(0x6212);
                v->b134--;
            }
            break;
        case 6:
            YgSys_SndPlaySE(0x6212);
            v->flag0 = 1;
            break;
        case 7:
            YgSys_SndPlaySE(0x6212);
            v->flag2 = 1;
            break;
        case 8:
            YgSys_SndPlaySE(0x6212);
            v->flag3 = 1;
            break;
        }
    } else if (rep & 0x20) {
        switch (c->step) {
        case 0:
            YgSys_SndPlaySE(0x6212);
            v->mode1 = 0;
            break;
        case 1:
            if (v->speed < 2) {
                YgSys_SndPlaySE(0x6212);
                v->speed++;
            }
            break;
        case 2:
            if (v->vol[0] < 15) {
                YgSys_SndPlaySE(0x6218);
                v->vol[0]++;
            }
            YgSys_SndSetVolume(2, v->vol[0]);
            break;
        case 3:
            if (v->vol[1] < 15) {
                YgSys_SndPlaySE(0x6212);
                v->vol[1]++;
            }
            YgSys_SndSetVolume(0, v->vol[1]);
            break;
        case 4:
            if (v->vol[2] < 15) {
                YgSys_SndPlaySE(0x6212);
                v->vol[2]++;
            }
            YgSys_SndSetVolume(1, v->vol[2]);
            break;
        case 5:
            if (v->b134 < 3) {
                YgSys_SndPlaySE(0x6212);
                v->b134++;
            }
            break;
        case 6:
            YgSys_SndPlaySE(0x6212);
            v->flag0 = 0;
            break;
        case 7:
            YgSys_SndPlaySE(0x6212);
            v->flag2 = 0;
            break;
        case 8:
            YgSys_SndPlaySE(0x6212);
            v->flag3 = 0;
            break;
        }
    } else if ((trig & 0x10) || (rep & 0x10)) {
        if (c->step > first) {
#if VERSION == VERSION_JP
            YgSys_SndPlaySE(0x6212);
            c->step--;
            if (YgSys_GetLang() != 0 && c->step == 2)
                c->step--;
#else
            if (c->step == 3) {
                YgSys_SndPlaySE(0x6212);
                c->step -= 2;
            } else {
                YgSys_SndPlaySE(0x6212);
                c->step--;
            }
#endif
        } else if (trig & 0x10) {
            YgSys_SndPlaySE(0x6212);
            c->step = 8;
        }
    } else if ((trig & 0x40) || (rep & 0x40)) {
        if (c->step < 8) {
            YgSys_SndPlaySE(0x6212);
            c->step++;
            if (YgSys_GetLang() != 0 && c->step == 2)
                c->step++;
        } else if (trig & 0x40) {
            YgSys_SndPlaySE(0x6212);
            c->step = first;
        }
    }
    c->blink++;
    c->blink %= 0x1000000;
    return 1;
}
