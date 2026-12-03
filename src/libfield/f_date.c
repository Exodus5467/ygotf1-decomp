// @range 0x088274B4-0x08827C44
// @rodata 0x088398E4-0x08839924
// @data 0x0883D650-0x0883D67C
/* The date banner of a new day (field_date): the date of the story ("July 3 (Mon)", "3rd July (Mon)"
   in the western versions, "3. July - Mon" and the like in EU) over a black screen, with an
   optional second line, fading out after a second. */
#include "libfield.h"
#include "region.h"

#define MSG_WEEKDAY EUV(0x50, 0x57) /* message before the first weekday name */

FieldStory *fld_story_get(void);
#ifdef __MWERKS__
unsigned int fld_color_lerp(unsigned int a, unsigned int b, float t);
#else
unsigned int fld_color_lerp(float t, unsigned int a, unsigned int b);
#define fld_color_lerp(a, b, t) fld_color_lerp(t, a, b) /* port: argument order of the definition */
#endif
void *fld_dl_clear(void *list, short z, unsigned int color);
int YgFont_GetStrWidth(unsigned short *text);
void YgFont_SetRubyCharFlg(int on);
unsigned short *YgSys_itow10(int v, unsigned short *out);
unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
unsigned short *YgSys_wcscat(unsigned short *d, const unsigned short *s);

void fdate_nop(void);
void *fdate_text(void *list, unsigned short *text, int size, int x, int y, unsigned int color,
                 unsigned int shadow);
void fdate_text_jp(void);
void fdate_text_us(void);
#if VERSION >= VERSION_EU
void fdate_text_de(void);
void fdate_text_fr(void);
void fdate_text_it(void);
void fdate_text_es(void);
#endif
extern unsigned short field_date_space[2];

/* offsets of the 8 copies drawn in the shadow color around the text */
const FieldOff field_date_outline[8] = {
    { 0, -2 }, { 1, -1 }, { 2, 0 }, { 1, 1 }, { 0, 2 }, { -1, 1 }, { -2, 0 }, { -1, -1 },
};

void fdate_clear(void)
{
    memset(&field_date, 0, sizeof(field_date));
}

void fdate_term(void)
{
    fdate_nop();
    fdate_clear();
}

void fdate_nop(void)
{
}

void fdate_update(void)
{
    FieldDate *d = &field_date;
    float t;

    switch (field_date.state) {
    case 1:
        if (d->time < 30) {
            d->time++;
        } else {
            d->state = 2;
            d->time = 0;
        }
        break;
    case 2:
        if (d->time < 30) {
            t = (float)d->time / 30.0f;
            d->time++;
            d->bg = fld_color_lerp(0xFF000000, 0, t);
            d->shadow = fld_color_lerp(0xFF000000, 0, t);
            d->color = fld_color_lerp(0xFFFFFFFF, 0xFFFFFF, t);
        } else {
            d->time = 0;
            d->state = 0;
        }
        break;
    }
}

void fdate_draw(void)
{
    FieldDate *d = &field_date;
    void *list;
    int sub;
    unsigned short *text;
    int w;

    if (field_date.state != 0) {
        list = EhPckt_Open(4, 0);
        list = fld_dl_clear(list, 0, d->bg);
        EhPckt_Close(list);
        list = EhPckt_Open(4, 0);
        YgFont_SetShadowFlg(0);
        YgFont_SetSize(22, 22);
        YgFont_SetRubyCharFlg(0);
        w = YgFont_GetStrWidth(d->text) >> 6;
        list = fdate_text(list, d->text, 22, (int)(240.0f - (float)w * 0.5f), 110, d->color, d->shadow);
        YgFont_SetSize(15, 15);
        YgFont_SetRubyCharFlg(VER(1, YgSys_GetLang() == 0));
        sub = d->sub;
        if (sub != -1) {
            text = YgSys_GetStrFromResource(fld_gim_get(7), sub);
            w = YgFont_GetStrWidth(text) >> 6;
            list = fdate_text(list, text, 15, (int)(240.0f - (float)w * 0.5f), 150, d->color, d->shadow);
        }
        EhPckt_Close(list);
    }
}

/* shows the date of the story, with the text sub of the message table under it (-1 none) */
void fdate_start(int sub)
{
    field_date.state = 1;
    field_date.bg = 0xFF000000;
    field_date.shadow = 0xFF000000;
    field_date.color = 0xFFFFFFFF;
    field_date.time = 0;
    field_date.sub = sub;
#if VERSION >= VERSION_EU
    switch (YgSys_GetLang()) {
    default:
    case 1:
        fdate_text_us();
        break;
    case 2:
        fdate_text_de();
        break;
    case 3:
        fdate_text_fr();
        break;
    case 4:
        fdate_text_it();
        break;
    case 5:
        fdate_text_es();
        break;
    case 0:
        fdate_text_jp();
        break;
    }
#else
    switch (YgSys_GetSaleZone()) {
    case 0:
        fdate_text_jp();
        break;
    case 1:
        fdate_text_us();
        break;
    }
#endif
}

int fdate_done(void)
{
    return field_date.state == 0;
}

/* text at (x, y) with an outline in the shadow color */
void *fdate_text(void *list, unsigned short *text, int size, int x, int y, unsigned int color,
                 unsigned int shadow)
{
    int i;
    const FieldOff *o;

    YgFont_SetEhPckt(list);
    YgFont_SetSize(size, size);
    YgFont_SetDefaultColor(shadow);
    for (i = 0, o = field_date_outline; i < 8; i++, o++)
        YgFont_PrintLine64((x + o->x) * 64, (y + o->y) * 64, (480 - (x + o->x)) * 64, text);
    YgFont_SetDefaultColor(color);
    YgFont_PrintLine64(x << 6, y << 6, (480 - x) * 64, text);
    return YgFont_GetEhPckt();
}

/* "<month>月<day>日 (<weekday>)" */
void fdate_text_jp(void)
{
    FieldStory *st = fld_story_get();
    unsigned short month[4];
    unsigned short day[4];
    unsigned short open[2] = { '(', 0 };
    unsigned short close[2] = { ')', 0 };

    YgSys_itow10(*(int *)st->w[0], month);
    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(field_date.text, month);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), 0x51));
    YgSys_wcscat(field_date.text, day);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), 0x50));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, open);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
    YgSys_wcscat(field_date.text, close);
}

unsigned short field_date_space[2] = { ' ', 0 };

#if VERSION == VERSION_JP
/* "<month> <day> (<weekday>)" */
void fdate_text_us(void)
{
    FieldStory *st = fld_story_get();
    unsigned short day[4];
    unsigned short open[2] = { '(', 0 };
    unsigned short close[2] = { ')', 0 };

    YgSys_wcscpy(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[0] + 0x47));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscat(field_date.text, day);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, open);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
    YgSys_wcscat(field_date.text, close);
}
#else
/* "<day><st/nd/rd/th> <month> (<weekday>)" */
void fdate_text_us(void)
{
    FieldDate *d = &field_date;
    FieldStory *st = fld_story_get();
    unsigned short day[4];
#if VERSION >= VERSION_EU
    unsigned short dash[2] = { '-', 0 };
#else
    unsigned short open[2] = { '(', 0 };
    unsigned short close[2] = { ')', 0 };
#endif
    unsigned short sfx[4][3] = { { 's', 't', 0 }, { 'n', 'd', 0 }, { 'r', 'd', 0 }, { 't', 'h', 0 } };
    int month = *(int *)st->w[0] + 0x47; /* message of the month name */

    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(d->text, day);
    switch (*(int *)st->w[1]) {
    case 11:
    case 12:
    case 13:
        YgSys_wcscat(d->text, sfx[3]);
        break;
    default:
        switch (*(int *)st->w[1] % 10) {
        case 1:
            YgSys_wcscat(d->text, sfx[0]);
            break;
        case 2:
            YgSys_wcscat(d->text, sfx[1]);
            break;
        case 3:
            YgSys_wcscat(d->text, sfx[2]);
            break;
        default:
            YgSys_wcscat(d->text, sfx[3]);
            break;
        }
        break;
    }
    YgSys_wcscat(d->text, field_date_space);
    YgSys_wcscat(d->text, YgSys_GetStrFromResource(fld_gim_get(5), month));
    YgSys_wcscat(d->text, field_date_space);
#if VERSION >= VERSION_EU
    YgSys_wcscat(d->text, dash);
    YgSys_wcscat(d->text, field_date_space);
    YgSys_wcscat(d->text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
#else
    YgSys_wcscat(d->text, open);
    YgSys_wcscat(d->text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
    YgSys_wcscat(d->text, close);
#endif
}
#endif

#if VERSION >= VERSION_EU
/* "<day>. <month> - <weekday>" */
void fdate_text_de(void)
{
    FieldStory *st = fld_story_get();
    unsigned short day[4];
    unsigned short dash[2] = { '-', 0 };
    unsigned short dot[2] = { '.', 0 };
    int month = *(int *)st->w[0] + 0x47;

    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(field_date.text, day);
    YgSys_wcscat(field_date.text, dot);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), month));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, dash);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
}

/* "<day> <month> - <weekday>" */
void fdate_text_fr(void)
{
    FieldStory *st = fld_story_get();
    unsigned short day[4];
    unsigned short dash[2] = { '-', 0 };
    int month = *(int *)st->w[0] + 0x47;

    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(field_date.text, day);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), month));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, dash);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
}

/* "<day> <month> - <weekday>" */
void fdate_text_it(void)
{
    FieldStory *st = fld_story_get();
    unsigned short day[4];
    unsigned short dash[2] = { '-', 0 };
    int month = *(int *)st->w[0] + 0x47;

    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(field_date.text, day);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), month));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, dash);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
}

/* "<day> de <month> - <weekday>" */
void fdate_text_es(void)
{
    FieldStory *st = fld_story_get();
    unsigned short day[4];
    unsigned short dash[2] = { '-', 0 };
    unsigned short de[3] = { 'd', 'e', 0 };
    int month = *(int *)st->w[0] + 0x47;

    YgSys_itow10(*(int *)st->w[1], day);
    YgSys_wcscpy(field_date.text, day);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, de);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), month));
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, dash);
    YgSys_wcscat(field_date.text, field_date_space);
    YgSys_wcscat(field_date.text, YgSys_GetStrFromResource(fld_gim_get(5), *(int *)st->w[2] + MSG_WEEKDAY));
}
#endif
