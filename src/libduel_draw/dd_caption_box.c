// @range 0x088587EC-0x088589FC
// @data 0x08877878-0x08877880
/* Caption box of the duel: an entry of a text table shown in a dark box centred at the bottom
   of the screen while enabled. */
#include "dd_duelui.h"

typedef struct CaptionBox {            /* 0x08C5B2C4, 0xC */
    int on;
    void *texts;
    int index;
} CaptionBox;

extern CaptionBox caption_box;

int caption_max_w = 384;               /* box text area */
int caption_max_h = 217;

unsigned short YgFont_GetDrawOption(void);
void YgFont_SetDrawOption(unsigned short flags);
unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
void *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(void *list);

void caption_init(void)
{
    memset(&caption_box, 0, sizeof(caption_box));
}

void caption_term(void)
{
    memset(&caption_box, 0, sizeof(caption_box));
}

void caption_draw(void)
{
    CaptionBox *c = &caption_box;
    unsigned short *text;
    void *dl;
    unsigned int size;
    int w, h, x, y;
    int flags;

    if (caption_box.on == 0 || c->texts == 0)
        return;
    text = YgSys_GetStrFromResource(c->texts, c->index);
    if (text == 0)
        return;
    dl = EhPckt_Open(8, 0);
    flags = YgFont_GetDrawOption();
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    size = YgFont_GetStrBoxSize(caption_max_w << 6, caption_max_h << 6, text);
    w = size >> 16;
    h = size & 0xFFFF;
    x = (0x7800 - w) / 2;
    y = 0x4000 - h;
    dl = EhPckt_GuDisable(dl, 0);
    dl = EhPckt_GuDisable(dl, 1);
    dl = EhPckt_GuEnable(dl, 4);
    dl = EhPckt_GuBlendFunc(dl, 0, 10, 10, 0, 0x80808080);
    dl = EhPckt_GuSpriteMode(dl, 0, 0, (w >> 6) + 8, (h >> 6) + 8);
    dl = EhPckt_GuDrawSprite(dl, (x >> 6) - 4, (y >> 6) - 4, 0, 0, 0, 0, 0);
    YgFont_SetEhPckt(dl);
    YgFont_PrintBox64(x, y, w, h, text, -1);
    dl = YgFont_GetEhPckt();
    YgFont_SetDrawOption(flags);
    EhPckt_Close(dl);
}

void caption_set(void *texts, int index)
{
    caption_box.index = index;
    caption_box.texts = texts;
}

void caption_enable(int on)
{
    caption_box.on = on;
}
