// @range 0x08812FBC-0x08813308
// @rodata-eu 0x08839BD0-0x08839BE8
/* HUD parts: the room name and the clock sliding in, and the clock drawing dispatch. */
#include "libfield.h"

int fld_day_part(void);
void *fld_hud_clock_draw_a(void *list);
void *fld_hud_clock_draw_b(void *list);
#if VERSION >= VERSION_EU
void *fld_hud_clock_draw_de(void *list);
void *fld_hud_clock_draw_fr(void *list);
void *fld_hud_clock_draw_it(void *list);
void *fld_hud_clock_draw_es(void *list);
#endif
void *fld_hud_clock_time(void *list);
void *fld_hud_clock_mark(void *list);

extern Vec2 field_name_from;                   /* 0x0883C7CC */
extern Vec2 field_name_to;                     /* 0x0883C7D4 */
extern Vec2 field_clock_from;                  /* 0x0883C7DC */
extern Vec2 field_clock_to;                    /* 0x0883C7E4 */
extern Vec2 field_clock_night;                 /* 0x0883C7EC */

void fld_hud_name_update(void)
{
    FieldHudName *s = &field_hud.name;
    Vec2 from = field_name_from;
    Vec2 to = field_name_to;

    switch (s->state) {
    case 1:
        vec2_lerp(&s->pos, &from, &to, s->t);
        if (s->t >= 1.0f) {
            s->state = 2;
        } else {
            s->t = s->t + (0.1f + 0.1f * s->t);
            if (s->t > 1.0f)
                s->t = 1.0f;
        }
        break;
    case 2:
        break;
    }
    s->item.x = s->pos.x;
    s->item.y = s->pos.y;
}

void *fld_hud_name_draw(void *list)
{
    return list;
}

void fld_hud_clock_free(void)
{
}

void fld_hud_clock_open(void)
{
    field_hud.clock.state = 1;
}

void fld_hud_clock_update(void)
{
    FieldHudSlide *s = &field_hud.clock;
    Vec2 from = field_clock_from;
    Vec2 to = field_clock_to;

    switch (s->state) {
    case 1:
        vec2_lerp(&s->pos, &from, &to, s->t);
        switch (fld_day_part()) {
        case 2:
        case 3: {
            Vec2 d = field_clock_night;
            sceVfpuVector2Add(&s->pos, &s->pos, &d);
            break;
        }
        }
        if (s->t >= 1.0f) {
            s->state = 2;
        } else {
            s->t = s->t + (0.1f + 0.1f * s->t);
            if (s->t > 1.0f)
                s->t = 1.0f;
        }
        break;
    case 2:
        break;
    }
}

void *fld_hud_clock_draw(void *list)
{
    FieldHud *h = &field_hud;

    if (field_hud.clock.state == 0)
        return list;
#if VERSION >= VERSION_EU
    /* EU: one date layout per language (defined in f_hud3) */
    switch (YgSys_GetLang()) {
    case 1:
    default:
        list = fld_hud_clock_draw_b(list);
        break;
    case 2:
        list = fld_hud_clock_draw_de(list);
        break;
    case 3:
        list = fld_hud_clock_draw_fr(list);
        break;
    case 4:
        list = fld_hud_clock_draw_it(list);
        break;
    case 5:
        list = fld_hud_clock_draw_es(list);
        break;
    case 0:
        list = fld_hud_clock_draw_a(list);
        break;
    }
#else
    switch (YgSys_GetSaleZone()) {
    case 1:
    default:
        list = fld_hud_clock_draw_b(list);
        break;
    case 0:
        list = fld_hud_clock_draw_a(list);
        break;
    }
#endif
    switch (fld_day_part()) {
    case 2:
    case 3:
        return list;
    }
    if (h->blink_kind != 3 || !h->blink_on || !h->blink)
        list = fld_hud_clock_mark(list);
    if (h->blink_kind != 4 || !h->blink_on || !h->blink)
        list = fld_hud_clock_time(list);
    return list;
}
