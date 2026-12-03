// @range 0x08824028-0x08825F7C
// @data 0x0883D530-0x0883D630
/* Pages of the PDA (field_pda, the menu opened on the map): the options page, the save prompt, the
   event log with its scrolling voiced reader, the calendar, the files of the PDA pack and the 3D cover
   drawn behind the pages. */
#include "libfield.h"

int YgSys_IsTutolial(void);
unsigned int YgSys_GetMessageSpeed(void);
int YgSys_SndGetVolume(int i);
unsigned int YgSys_GetDuelActionSpeed(void);
unsigned int YgSys_IsDuelOption(int which);
void YgSys_SetTutolial(int on);
void YgSys_SetMessageSpeed(int v);
void YgSys_SetDuelActionSpeed(int v);
void YgSys_SetDuelOption(int which, int on);
void YgSys_SndSetVolume(int channel, int vol);
unsigned short YgSys_GetAssignButton(int flag);
void YgSelWnd_Term(MenuWidget *w);
void YgSelWnd_Init(MenuWidget *w);
unsigned int YgSys_SndGetPlayingInfo(int id);
void YgSys_SndStop(int id);
void YgFont_SetLinePitch(int v);
void YgFont_SetRubyCharFlg(int on);
int YgFont_GetStrBoxHeight(int w, unsigned short *text);
unsigned int YgFont_GetRepresentFontSize(void);
unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
unsigned short *YgSys_wcscat(unsigned short *d, const unsigned short *s);
void *tgModel_Create(void *data, void **anims);
void tgModel_SetUniqueMotion(void *m, void *data);
int tgModel_GetCurrentFrameEnd(void *m);
void EhGum_Translate(Vec4 *v);
void EhGum_Scale(Vec3 *s);
void tgCamera_SetParams(Vec4 *eye, Vec4 *target, Vec4 *up);
void tgCamera_SetCurMatrix(void);
void *tgLight_DisableLighting(void *list);
void *EhPckt_GuOffset(void *list, int x, int y);
void *EhPckt_GuViewport(void *list, int cx, int cy, int w, int h);
void *EhPckt_GuDepthRange(void *list, int near, int far);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuAlphaFunc(void *list, int func, int ref, int mask);
void *EhPckt_GuDepthFunc(void *list, int func);
void *EhPckt_GuFrontFace(void *list, int cw);
void *EhPckt_GuShadeModel(void *list, int mode);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuFog(float near, float far, void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
/* voice player of the event reader (libfield, outside this file) */
void *fface_new(void *heap, int id);
int fface_ready(void *voice);
void fface_set(void *voice, int a, int b, int part);
void fface_free(void *voice);

void fpda_options_menu(void);
void fpda_options_apply(void);
void fpda_reader_open(void);
int fpda_cal_cell(unsigned char month, unsigned char day);
void *fpda_cover_model(void *pack);
void *fpda_option_msgs(void *pack);

/* message of each option (option_msg_?.bin) */
unsigned short field_pda_opt_msg[16] = { 0x13, 0x14, 0x15, 0x17, 0x16, 0x18, 0x19, 0x1A, 0x1B };
/* highest value of each option */
unsigned char field_pda_opt_max[16] = { 1, 2, 15, 15, 15, 3, 1, 1, 1 };
/* calendar: weekday of the 1st and length of the 4 months */
short field_pda_wday[8] = { 0, -3, -5, -1 };
short field_pda_mdays[4] = { 31, 30, 31, 31 };

unsigned char fpda_opt_max(int i)
{
    if (i < 0 || i >= 9)
        return 0;
    return field_pda_opt_max[i];
}

/* options page: up/down choose, left/right change, the sound volumes apply at once */
void fpda_options_update(void)
{
    PadState *pad = EhPad_Get();
    int d = 0;
    short v;
    unsigned char max;

    if (pad->b.rep & 0x10) {
        field_pda->cursor = (field_pda->cursor + 8) % 9;
#if VERSION >= VERSION_US
        if (YgSys_GetLang() != 0 && field_pda->cursor == 2)
            field_pda->cursor--;
#endif
        YgSelWnd_Term(&field_pda->menu);
        fpda_options_menu();
        YgSys_SndPlaySE(0x6212);
    }
    if (pad->b.rep & 0x40) {
        field_pda->cursor = (field_pda->cursor + 1) % 9;
#if VERSION >= VERSION_US
        if (YgSys_GetLang() != 0 && field_pda->cursor == 2)
            field_pda->cursor++;
#endif
        YgSelWnd_Term(&field_pda->menu);
        fpda_options_menu();
        YgSys_SndPlaySE(0x6212);
    }
    if (pad->b.rep & 0x80)
        d = -1;
    if (pad->b.rep & 0x20)
        d = 1;
    if (d != 0) {
        max = field_pda_opt_max[field_pda->cursor];
        v = (short)field_pda->opt[field_pda->cursor];
        v += (short)d;
        if (v < 0)
            v = 0;
        if (v > max)
            v = max;
        switch (field_pda->cursor) {
        case 2:
            YgSys_SndSetVolume(2, v);
            YgSys_SndPlaySE(0x6218);
            break;
        case 3:
            YgSys_SndSetVolume(0, v);
            YgSys_SndPlaySE(0x6212);
            break;
        case 4:
            YgSys_SndSetVolume(1, v);
            YgSys_SndPlaySE(0x6212);
            break;
        default:
            YgSys_SndPlaySE(0x6212);
            break;
        }
        field_pda->opt[field_pda->cursor] = v;
    }
    if (pad->b.trig & YgSys_GetAssignButton(1)) {
        memcpy(field_pda->opt, field_pda->saved, 9);
        fpda_options_apply();
        field_pda->state = 2;
        YgSelWnd_Term(&field_pda->menu);
        YgSys_SndPlaySE(0x6214);
    } else if (pad->b.trig & YgSys_GetAssignButton(0)) {
        fpda_options_apply();
        field_pda->state = 2;
        YgSelWnd_Term(&field_pda->menu);
        YgSys_SndPlaySE(0x6213);
    }
}

/* reads the options from the system config */
void fpda_options_load(void)
{
    if (field_pda != 0) {
        if (YgSys_IsTutolial())
            field_pda->opt[0] = 0;
        else
            field_pda->opt[0] = 1;
        field_pda->opt[1] = YgSys_GetMessageSpeed();
#if VERSION >= VERSION_US
        if (YgSys_GetLang() == 0)
#endif
            field_pda->opt[2] = YgSys_SndGetVolume(2);
        field_pda->opt[3] = YgSys_SndGetVolume(0);
        field_pda->opt[4] = YgSys_SndGetVolume(1);
        field_pda->opt[5] = YgSys_GetDuelActionSpeed();
        if (YgSys_IsDuelOption(0))
            field_pda->opt[6] = 0;
        else
            field_pda->opt[6] = 1;
        if (YgSys_IsDuelOption(2))
            field_pda->opt[7] = 0;
        else
            field_pda->opt[7] = 1;
        if (YgSys_IsDuelOption(3))
            field_pda->opt[8] = 0;
        else
            field_pda->opt[8] = 1;
        memcpy(field_pda->saved, field_pda->opt, 9);
    }
}

/* writes the options back to the system config */
void fpda_options_apply(void)
{
    if (field_pda != 0) {
        if (field_pda->opt[0])
            YgSys_SetTutolial(0);
        else
            YgSys_SetTutolial(1);
        if (field_pda->opt[1] <= field_pda_opt_max[1])
            YgSys_SetMessageSpeed(field_pda->opt[1]);
#if VERSION == VERSION_JP
        if (field_pda->opt[2] <= field_pda_opt_max[2])
#else
        if (YgSys_GetLang() == 0 && field_pda->opt[2] <= field_pda_opt_max[2])
#endif
            YgSys_SndSetVolume(2, field_pda->opt[2]);
        if (field_pda->opt[3] <= field_pda_opt_max[3])
            YgSys_SndSetVolume(0, field_pda->opt[3]);
        if (field_pda->opt[4] <= field_pda_opt_max[4])
            YgSys_SndSetVolume(1, field_pda->opt[4]);
        if (field_pda->opt[5] <= field_pda_opt_max[5])
            YgSys_SetDuelActionSpeed(field_pda->opt[5]);
        if (field_pda->opt[6])
            YgSys_SetDuelOption(0, 0);
        else
            YgSys_SetDuelOption(0, 1);
        if (field_pda->opt[7])
            YgSys_SetDuelOption(2, 0);
        else
            YgSys_SetDuelOption(2, 1);
        if (field_pda->opt[8])
            YgSys_SetDuelOption(3, 0);
        else
            YgSys_SetDuelOption(3, 1);
    }
}

/* two-choice page: returns 3 or 4 a moment after the choice 0 or 1 is confirmed */
int fpda_choice_update(void)
{
    PadState *pad = EhPad_Get();

    if (field_pda->leaving) {
        if (field_pda->wait++ >= 12) {
            field_pda->leaving = 0;
            field_pda->wait = 0;
            switch (field_pda->cursor) {
            case 0:
                return 3;
            case 1:
                return 4;
            }
        }
        return 0;
    }
    if (pad->b.trig & YgSys_GetAssignButton(1)) {
        field_pda->state = 2;
        YgSys_SndPlaySE(0x6214);
        return 0;
    }
    if (pad->b.trig & YgSys_GetAssignButton(0)) {
        field_pda->leaving = 1;
        field_pda->wait = 0;
        YgSys_SndPlaySE(0x6213);
        return 0;
    }
    if (pad->b.rep & 0x10) {
        field_pda->cursor = (field_pda->cursor + 1) % 2;
        YgSys_SndPlaySE(0x6212);
    }
    if (pad->b.rep & 0x40) {
        field_pda->cursor = (field_pda->cursor + 1) % 2;
        YgSys_SndPlaySE(0x6212);
    }
    return 0;
}

/* event log: a list of 5 visible events, accept opens the reader */
void fpda_events_update(void)
{
    PadState *pad = EhPad_Get();
    int n;

    if (pad->b.rep & 0x10) {
        if (field_pda->sel > 0) {
            field_pda->sel--;
            YgSys_SndPlaySE(0x6212);
        } else if (field_pda->top > 0) {
            field_pda->top--;
            YgSys_SndPlaySE(0x6212);
        }
    }
    if (pad->b.rep & 0x40) {
        n = field_pda->count > 5 ? 5 : field_pda->count;
        if (field_pda->sel < n - 1) {
            field_pda->sel++;
            YgSys_SndPlaySE(0x6212);
        } else if (field_pda->top < field_pda->count - 5) {
            field_pda->top++;
            YgSys_SndPlaySE(0x6212);
        }
    }
    pad = EhPad_Get();
    if (pad->b.trig & YgSys_GetAssignButton(1)) {
        field_pda->state = 2;
        YgSys_SndPlaySE(0x6214);
        return;
    }
    pad = EhPad_Get();
    if (pad->b.trig & YgSys_GetAssignButton(0)) {
        if (field_pda->top + field_pda->sel < field_pda->count) {
            fpda_reader_open();
            field_pda->state = 7;
            YgSys_SndPlaySE(0x6262);
        } else {
            YgSys_SndPlaySE(0x6215);
        }
    }
}

/* event reader: the text scrolls with the voice (sub 0 wait, 1 playing, 2 free scroll) */
void fpda_reader_update(void)
{
    int quit = 0;
    int lim;
    PadState *pad;
    int step;

    switch (field_pda->sub) {
    case 0:
        if (fface_ready(field_pda->voice) == 0)
            return;
        fface_set(field_pda->voice, 1, 1, field_pda->lines[0].part);
        field_pda->sub++;
        break;
    case 1:
        field_pda->read_x += field_pda->speed;
        field_pda->frame++;
        if (field_pda->frame >= field_pda->frames) {
            field_pda->pos = field_pda->max;
            field_pda->read_y = 0x1500;
            field_pda->frame = field_pda->frames;
            fface_set(field_pda->voice, 0, 0, 0);
            field_pda->sub++;
            YgSys_SndStop(0x6262);
        } else if (field_pda->read_x + field_pda->speed > 0x2780) {
            lim = 0x1500 - field_pda->lh;
            field_pda->read_x = 0;
            field_pda->read_y += field_pda->lh;
            if (lim < field_pda->read_y) {
                if (field_pda->pos + (field_pda->read_y - lim) < field_pda->max) {
                    field_pda->pos += field_pda->read_y - lim;
                    field_pda->read_y = lim;
                }
            }
            if (field_pda->line_end[field_pda->line] <= field_pda->pos + field_pda->read_y) {
                field_pda->line++;
                fface_set(field_pda->voice, 1, 1, field_pda->lines[field_pda->line].part);
            }
        }
        if (field_pda->read_y >= 0x1500 - field_pda->lh * 2) {
            if (field_pda->max < field_pda->pos + field_pda->lh / (0x2780 / field_pda->speed)) {
                unsigned short d = field_pda->max - field_pda->pos;

                field_pda->pos = field_pda->max;
                field_pda->read_y -= d;
            } else {
                field_pda->pos = field_pda->pos + field_pda->lh / (0x2780 / field_pda->speed);
                field_pda->read_y -= (unsigned short)(field_pda->lh / (0x2780 / field_pda->speed));
            }
        }
        if (EhPad_Get()->b.trig & YgSys_GetAssignButton(0)) {
            field_pda->pos = field_pda->max;
            field_pda->read_y = 0x1500;
            field_pda->frame = field_pda->frames;
            fface_set(field_pda->voice, 0, 0, 0);
            field_pda->sub = 2;
            YgSys_SndStop(0x6262);
        }
        break;
    case 2: {
        pad = EhPad_Get();
        step = field_pda->lh / 6;

        if (pad->b.trig & YgSys_GetAssignButton(0)) {
            quit = 1;
        } else if (pad->b.dir & 0x10) {
            if (field_pda->pos <= step)
                field_pda->pos = 0;
            else
                field_pda->pos -= step;
        } else if (pad->b.dir & 0x40) {
            field_pda->pos += step;
            if (field_pda->pos > field_pda->max)
                field_pda->pos = field_pda->max;
        }
        break;
    }
    }
    if (EhPad_Get()->b.trig & YgSys_GetAssignButton(1))
        quit = 1;
    if (quit) {
        if (YgSys_SndGetPlayingInfo(0x6262) & 0x21)
            YgSys_SndStop(0x6262);
        if (field_pda->line_end != 0) {
            EhHeap_Free(field_pda->heap, field_pda->line_end);
            field_pda->line_end = 0;
        }
        if (field_pda->lines != 0) {
            EhHeap_Free(field_pda->heap, field_pda->lines);
            field_pda->lines = 0;
        }
        fface_free(field_pda->voice);
        field_pda->voice = 0;
        field_pda->state = 6;
        field_pda->sub = 0;
        YgSys_SndPlaySE(0x6214);
    }
}

/* loads the lines of the chosen event and lays them out */
void fpda_reader_open(void)
{
    FieldPdaLine tmp[100];
    FieldPdaLine *d;
    FieldPdaLine *src;
    FieldPdaEvent *ev;
    int total;
    int n = 0;
    int i;
    unsigned int g;

    ev = &field_pda->events[field_pda->top + field_pda->sel];
    field_pda->voice = fface_new(field_pda->heap, ev->voice & 0x3FF);
    src = field_pda_event_get(ev->id);
    ev->read = 1;
    if (src->text != 0) {
        d = tmp;
        do {
            memcpy(d, src, sizeof(FieldPdaLine));
            src++;
            d++;
            n++;
        } while (src->text != 0);
    }
    field_pda->lines = EhHeap_Alloc(field_pda->heap, n * 8);
    memcpy(field_pda->lines, tmp, n * 8);
    field_pda->n_lines = n;
    field_pda->line_end = EhHeap_Alloc(field_pda->heap, n * 4);
    memset(field_pda->line_end, 0, n * 4);
    field_pda->line = 0;
    YgFont_SetSize(14, 14);
    YgFont_SetLinePitch(0x80);
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(1);
    total = 0;
    for (i = 0; i < n; i++) {
        total += YgFont_GetStrBoxHeight(0x2780, field_pda->lines[i].text);
        total += 0x40;
        field_pda->line_end[i] = total;
    }
    g = YgFont_GetRepresentFontSize();
    field_pda->speed = ((g >> 16) & 0xFFFF) >> 2;
    field_pda->lh = (g & 0xFFFF) + 0x80;
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(0);
    YgFont_SetLinePitch(0);
    field_pda->pos = 0;
    if (total - 0x40 < 0x1500)
        field_pda->max = 0;
    else
        field_pda->max = total - 0x1540;
    total -= 0x40;
    field_pda->frames = (0x2780 / field_pda->speed) * ((total + field_pda->lh - 1) / field_pda->lh);
    field_pda->frame = 0;
    field_pda->read_x = 0;
    field_pda->read_y = 0;
    field_pda->timer = 0;
    field_pda->sub = 0;
}

/* calendar: L/R change the month, the d-pad moves the day across the months */
void fpda_calendar_update(void)
{
    PadState *pad = EhPad_Get();
    int day = field_pda->day;
    int moved = 0;
    int month, first, last, over;

    if (pad->b.trig & 0x6000) {
        field_pda->state = 2;
        YgSys_SndPlaySE(0x6214);
        return;
    }
    if (pad->b.trig & 0x100) {
        field_pda->month = (field_pda->month + 3) % 4;
        moved = 1;
    }
    if (pad->b.trig & 0x200) {
        field_pda->month = (field_pda->month + 1) % 4;
        moved = 1;
    }
    if (moved) {
        first = 1 - field_pda_wday[field_pda->month];
        last = first + field_pda_mdays[field_pda->month] - 1;
        if (field_pda->day < first)
            field_pda->day = first;
        else if (last < field_pda->day)
            field_pda->day = last;
        YgSys_SndPlaySE(0x621B);
    } else {
        if (pad->b.rep & 0x10) {
            day -= 7;
            YgSys_SndPlaySE(0x6212);
        }
        if (pad->b.rep & 0x40) {
            day += 7;
            YgSys_SndPlaySE(0x6212);
        }
        if (pad->b.rep & 0x80) {
            day -= 1;
            YgSys_SndPlaySE(0x6212);
        }
        if (pad->b.rep & 0x20) {
            day += 1;
            YgSys_SndPlaySE(0x6212);
        }
        if (day != field_pda->day) {
            month = field_pda->month;
            first = 1 - field_pda_wday[month];
            last = first + field_pda_mdays[month] - 1;
            if (day < first) {
                if (month > 0) {
                    field_pda->month = month - 1;
                    over = first - day;
                    first = 1 - field_pda_wday[field_pda->month];
                    last = first + field_pda_mdays[field_pda->month] - 1;
                    field_pda->day = last - over + 1;
                }
            } else if (last < day) {
                if (month < 3) {
                    field_pda->month = month + 1;
                    over = day - (last + 1);
                    first = 1 - field_pda_wday[field_pda->month];
                    field_pda->day = first + over;
                }
            } else {
                field_pda->day = day;
            }
        }
    }
}

/* day of the calendar cell (row, col) of a month, -1 outside the month */
int fpda_cal_day(unsigned char month, unsigned char row, unsigned char col)
{
    int d = col + (field_pda_wday[month] + row * 7);

    if (d > 0) {
        if (field_pda_mdays[month] < d)
            d = -1;
    } else {
        d = -1;
    }
    return d;
}

/* cell of a day cell index, 0xFF outside the month */
int fpda_cal_cell(unsigned char month, unsigned char day)
{
    int c = day - field_pda_wday[month];
    unsigned int r;

    if (c > 0) {
        if (field_pda_mdays[month] - field_pda_wday[month] < c)
            r = 0xFF;
        else
            r = c & 0xFF;
    } else {
        r = 0xFF;
    }
    return r;
}

unsigned char fpda_cal_mark(unsigned char month, unsigned char day)
{
    unsigned char c = fpda_cal_cell(month, day);

    if (c < 42)
        return *(&field_pda->marks[0][c] + month * 42);
    return 0;
}

/* help window of the options page */
void fpda_options_menu(void)
{
    MenuWidget *w = &field_pda->menu;
    MenuItemDef *d = &w->def;
    unsigned short pad[6] = { ' ', ' ', ' ', ' ', ' ', 0 };

    YgSys_wcscpy(field_pda->title, pad);
    YgSys_wcscat(field_pda->title, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x1C));
    memset(w, 0, sizeof(MenuWidget));
    d->visible = 1;
    d->style = 0;
    d->x = 0x10F;
    d->y = 0xC5;
    d->max_w = 200;
    d->min_w = 200;
    d->min_h = 0x40;
    d->auto_size = 1;
    d->color = 0xFFFFFFFF;
    d->font_flag4 = 1;
    d->pad_l = 6;
    d->pad_t = 6;
    d->pad_r = 6;
    d->pad_b = 6;
    d->font_size = 12;
    d->text_color = 0xFF000000;
    d->text = YgSys_GetStrFromResource(fpda_option_msgs(0), field_pda_opt_msg[field_pda->cursor]);
    d->show_title = 1;
    d->auto_title = 1;
    d->title = field_pda->title;
    d->style2 = 2;
    d->title_font_size = 12;
    d->title_color = 0xFFFFFFFF;
    w->heap = field_pda->heap;
    w->no_cancel = 1;
    w->no_input = 1;
    YgSelWnd_Init(w);
}

/* YES/NO window of the save prompt, centered */
void fpda_save_menu(void)
{
    MenuWidget *w = &field_pda->menu;
    MenuItemDef *d = &w->def;

    memset(w, 0, sizeof(MenuWidget));
    d->visible = 1;
    d->style = 0;
#if VERSION >= VERSION_US
    d->max_w = 0x140;
#endif
    d->min_w = 0xF0;
    d->min_h = 0x5A;
    d->auto_size = 1;
    d->color = 0xFFFFFFFF;
    d->font_flag4 = 1;
    d->pad_l = 10;
    d->pad_t = 8;
    d->pad_r = 10;
    d->pad_b = 0;
    d->font_size = 12;
    d->text_color = 0xFF000000;
    d->text = YgSys_GetStrFromResource(fld_gim_get(5), 100);
    d->open_anim = 2;
    d->close_anim = 2;
    w->heap = field_pda->heap;
    w->no_cancel = 1;
    w->buttons = 3;
    w->initial = 3;
    w->cancel_resets = 1;
    w->button = 3;
    YgSelWnd_Init(w);
    d->x = (480 - d->w) / 2;
    d->y = (272 - d->h) / 2;
    field_pda->dlg = 1;
}

void *fpda_pack_gim(void *pack)
{
    if (pack == 0)
        return 0;
    return EhFolder_SearchFile(pack, "pda_pack01.gim", 0);
}

/* model of the PDA cover, loaded once */
void *fpda_cover_model(void *pack)
{
    void *tms;
    int *tmt;

    if (field_pda_cover != 0)
        return field_pda_cover;
    if (pack != 0) {
        tms = EhFolder_SearchFile(pack, "gx_pda_cover01.tms", 0);
        tmt = EhFolder_SearchFile(pack, "gx_pda_cover01.tmt", 0);
        if (tmt == 0) {
            field_pda_cover = tgModel_Create(tms, 0);
        } else if (*tmt != 0x544D4754) {
            field_pda_cover = tgModel_Create(tms, (void **)tmt);
        } else {
            field_pda_cover = tgModel_Create(tms, 0);
            tgModel_SetUniqueMotion(field_pda_cover, tmt);
        }
        return field_pda_cover;
    }
    return 0;
}

void *fpda_event_names(void *pack)
{
    if (field_pda_names != 0)
        return field_pda_names;
    if (pack != 0) {
        field_pda_names = EhFolder_SearchFile(pack, "event_name.bin", 0);
        return field_pda_names;
    }
    return 0;
}

/* option_msg_<lang>.bin */
void *fpda_option_msgs(void *pack)
{
    if (field_pda_msgs != 0)
        return field_pda_msgs;
    if (pack != 0) {
        unsigned char lang[6] = "jegfis";
        char name[256];

        sprintf(name, "option_msg_%c.bin", lang[YgSys_GetLang()]);
        field_pda_msgs = EhFolder_SearchFile(pack, name, 0);
        return field_pda_msgs;
    }
    return 0;
}

void fpda_cover_free(void)
{
    if (field_pda_cover != 0) {
        tgModel_Free(field_pda_cover);
        field_pda_cover = 0;
    }
}

/* scale and camera of the cover */
Vec3 field_pda_cover_scale = { 66.0f, 66.0f, 66.0f };
Vec4 field_pda_cover_eye = { 0.0f, 0.0f, 20.0f, 1.0f };
Vec4 field_pda_cover_target = { 0.0f, 0.0f, 0.0f, 1.0f };
Vec4 field_pda_cover_up = { 0.0f, 1.0f, 0.0f, 0.0f };

/* render state, orthographic projection and camera of the cover */
void fpda_cover_begin(void)
{
    Vec3 scale;
    Vec4 eye;
    Vec4 target;
    Vec4 up;
    void *list;

    EhGum_PushMatrix();
    list = EhPckt_Open(4, 0);
    list = tgLight_DisableLighting(list);
    list = EhPckt_GuOffset(list, 0x710, 0x778);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    list = EhPckt_GuDepthRange(list, 0xFFFF, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuEnable(list, 2);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDepthFunc(list, 7);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuColor(list, 0xFF0000FF);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuTexFilter(list, 1, 1);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Ortho(-240.0f, 240.0f, -136.0f, 136.0f, -10000.0f, 10000.0f);
    scale = field_pda_cover_scale;
    EhGum_Scale(&scale);
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(1);
    up = field_pda_cover_up;
    target = field_pda_cover_target;
    eye = field_pda_cover_eye;
    tgCamera_SetParams(&eye, &target, &up);
    tgCamera_SetCurMatrix();
    EhPckt_Close(EhPckt_GuTexFilter(list, 1, 1));
}

/* draws the cover, opened once the PDA is past its opening (cover_x slides it) */
void fpda_cover_draw(void)
{
    Vec3 pos;
    ModelDrawOpts opts;
    float dt[4];
    void *m;

    EhGum_MatrixMode(2);
    memset(dt, 0, sizeof(dt));
    if (field_pda->state < 2)
        dt[0] = 0.0f;
    else
        dt[0] = 1.0f;
    memset(&opts, 0, sizeof(opts));
    opts.a = 4;
    opts.b = 5;
    EhGum_LoadIdentity();
    pos.x = field_pda->x * 0.01532f + -3.36f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    m = fpda_cover_model(0);
    EhGum_Translate((Vec4 *)&pos);
    tgModel_Animate(m, dt);
    tgModel_Draw(m, &opts);
    EhGum_PopMatrix();
}

/* sets the cover animation to its last frame (closed) */
void fpda_cover_close(void)
{
    void *m = fpda_cover_model(0);

    if (m != 0)
        *(float *)((char *)m + 0x20) = (float)tgModel_GetCurrentFrameEnd(m);
}
