// @range 0x0882A3A8-0x0882A918
// @rodata 0x08839A4C-0x08839A74
/* Menu of five choices of the scene commands (field_choice): a title window and a list of the
   texts 0x2B..0x2F of the field table; returns 1..5 for the choice, 0 when cancelled. */
#include "libfield.h"

int YgFont_GetStrWidth(unsigned short *text);

void fcho_title_setup(void);
void fcho_list_setup(void);
int fcho_list_width(void);
void *fcho_list_item(void *list, unsigned int i, int x, int y);

const unsigned short fcho_texts[5] = { 0x2B, 0x2C, 0x2D, 0x2E, 0x2F };

void fcho_open(void)
{
    memset(&field_choice, 0, sizeof(field_choice));
    ygBasicWindow_Init(&field_choice.menu, fld_heap_get());
    fcho_title_setup();
    fcho_list_setup();
    fld_story_flag(0x6216, 0);
}

void fcho_close(void)
{
    ygBasicWindow_Term(&field_choice.menu);
    YgSelWnd_Term(&field_choice.w);
    memset(&field_choice, 0, sizeof(field_choice));
}

int fcho_update(void)
{
    FieldChoice *c = &field_choice;
    int ret = -1;
    int r = YgSelWnd_Cont(&field_choice.w);

    if (r != ret) {
        YgSelWnd_Term(&c->w);
        switch (r) {
        default:
        case -2:
        case -1:
            ret = 0;
            break;
        case 0:
            ret = 1;
            break;
        case 1:
            ret = 2;
            break;
        case 2:
            ret = 3;
            break;
        case 3:
            ret = 4;
            break;
        case 4:
            ret = 5;
            break;
        }
    }
    return ret;
}

void *fcho_draw(void *list)
{
    ygBasicWindow_Draw(&list, &field_choice.menu);
    menu_draw(&list, &field_choice.w);
    return list;
}

void fcho_title_setup(void)
{
    MenuItemDef *d = &field_choice.title;

    memset(d, 0, sizeof(*d));
    d->visible = 1;
    d->auto_size = 1;
    d->x = 0xAA;
    d->y = 0x3C;
    d->color = 0xFFFFFFFF;
    d->style = 2;
    d->text = YgSys_GetStrFromResource(fld_gim_get(5), 0x2A);
    d->font_flag4 = 1;
    d->pad_t = 1;
    d->font_size = 15;
    d->text_color = 0xFFFFFFFF;
    d->pad_b = -1;
    d->pad_l = 3;
    d->pad_r = 2;
    d->font_flag8000 = 0;
    ygBasicWindow_Create(&field_choice.menu, d);
    d->x = 240.0f - d->w * 0.5f;
}

void fcho_list_setup(void)
{
    MenuWidget *w = &field_choice.w;
    MenuItemDef *d = &field_choice.w.def;

    memset(w, 0, sizeof(*w));
    d->visible = 1;
    d->auto_size = 1;
    d->open_anim = 1;
    d->close_anim = 1;
    d->pad_t = 1;
    d->pad_b = 1;
    d->pad_l = 1;
    d->pad_r = 1;
    d->x = 0xAA;
    d->y = 0x55;
    d->color = 0xFFFFFFFF;
    w->no_cancel = 1;
    w->style = 2;
    w->buttons = 0;
    w->count = 5;
    w->item_w = fcho_list_width() + 8;
    /* the second test of the language is in the original */
    w->item_h = YgSys_GetLang() == 0 ? 0x19 : YgSys_GetLang() == 0 ? 0x11 : 0x13;
    w->cursor_h = YgSys_GetLang() == 0 ? 0x17 : YgSys_GetLang() == 0 ? 0xF : 0x11;
    w->draw_item = (MenuDrawItemFn)fcho_list_item;
    w->heap = fld_heap_get();
    YgSelWnd_Init(w);
    d->x = 240.0f - d->w * 0.5f;
}

int fcho_list_width(void)
{
    int i;
    int max = 0;
    int n;
    const unsigned short *t;

    YgFont_SetSize(15, 15);
    YgFont_SetShadowFlg(1);
    for (i = 0, t = fcho_texts; i < 5; i++, t++) {
        n = YgFont_GetStrWidth(YgSys_GetStrFromResource(fld_gim_get(5), *t)) >> 6;
        if (max < n)
            max = n;
    }
    return max + 1;
}

void *fcho_list_item(void *list, unsigned int i, int x, int y)
{
    int id = ((unsigned short *)fcho_texts)[i & 0xFFFF];

    YgFont_SetRubyCharFlg(YgSys_GetLang() == 0);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(15, 15);
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLine64((x + 4) << 6, (y + 1) << 6, (0x1E0 - (x + 4)) << 6, YgSys_GetStrFromResource(fld_gim_get(5), id));
    return YgFont_GetEhPckt();
}
