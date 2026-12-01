// @range 0x0886C904-0x0886CF50
// @asm 0x0886C904-0x0886C9FC
/* original file: src\main\ygsys_sysmsg.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was msgbox.c */
/* In-game message box: a centred window with UCS-2 text, either plain (closes on demand,
   type 0) or with buttons through the menu widget (type 1 OK, type 2 YES/NO). One box at a
   time; YgSys_SysMsg_Draw returns 1 while it is open, then 2 closed, 3 yes/ok, 4 no, 5 other. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "menu.h"

typedef struct MsgBox {                /* 0x1E8 */
    int kind;                          /* +0x000 0 plain menu item, 1 widget with buttons */
    Menu menu;                         /* +0x004 */
    MenuItemDef def;                   /* +0x050 */
    MenuWidget widget;                 /* +0x0C8 */
} MsgBox;

extern int g_bActive;              /* 0x08E34A00 */
extern MsgBox msgbox;                  /* 0x08E34A04 */

void *EhPckt_Open(int layer, int flags);
void EhPckt_Close(void *dl);
int YgSys_GetSaleZone(void);
void YgFont_SetJpnTabooFlg(int v);
void YgFont_SetWordSeparateFlg(int v);
void YgSys_SndPlaySE(int id);

int lYgSys_SysMsg_WndTypeToWndValue(int type);
void lYgSys_SysMsg_CreateBasicWindow(void *heap, unsigned short *text);
void lYgSys_SysMsg_CreateSelWindow(void *heap, unsigned short *text, int buttons, int initial);
int lYgSys_SysMsg_DrawBasicWindow(void **dl);
int lYgSys_SysMsg_DrawSelWindow(void **dl);

#ifdef NON_MATCHING /* 2 palavras (rodada 42): o original faz `li v0,2; beql s2,v0` no teste do tipo; com `type != 2` o
   mwcc junta esse 2 com o 2 do 4º argumento em a3 (36 palavras). `type - 2 != 0` mais `init = flag != 1 ? 2 : 3;`
   num comando à parte deixa tudo igual menos o teste (`addiu v0,s2,-2; beqzl v0`). Sem efeito no 2 do teste: 2U,
   2L, (short), helpers inline do teste e do valor, switch em todas as ordens de case, `two` local, enum, tipos. */
int YgSys_SysMsg_Init(unsigned short *text, void *heap, int type, int flag)
{
    MsgBox *m = &msgbox;
    int init;

    if (g_bActive != 0) {
        return 0;
    }
    memset(m, 0, 0x1E8);
    m->kind = lYgSys_SysMsg_WndTypeToWndValue(type);
    if (type - 2 != 0) {
        if (type != 1) {
            lYgSys_SysMsg_CreateBasicWindow(heap, text);
        } else {
            lYgSys_SysMsg_CreateSelWindow(heap, text, 1, 0);
        }
    } else {
        init = flag != 1 ? 2 : 3;
        lYgSys_SysMsg_CreateSelWindow(heap, text, 3, init);
    }
    g_bActive = 1;
    YgSys_SndPlaySE(0x621A);
    return 1;
}
#endif

/* `dl` 0: draw into a list of layer 4 of our own. */
int YgSys_SysMsg_Draw(void **dl)
{
    MsgBox *m = &msgbox;
    int r;
    int mine = 0;
    void *own = 0;

    if (g_bActive == 0) {
        return 0;
    }
    if (dl == 0) {
        own = EhPckt_Open(4, 0);
        dl = &own;
        mine = 1;
    }
    if (m->kind != 1) {
        r = lYgSys_SysMsg_DrawBasicWindow(dl);
    } else {
        r = lYgSys_SysMsg_DrawSelWindow(dl);
    }
    if (mine) {
        EhPckt_Close(own);
    }
    return r;
}

/* Starts closing a plain box (button boxes close themselves). */
int YgSys_SysMsg_FinishRequest(void)
{
    MsgBox *m = &msgbox;

    int r = 0;

    if (m->kind != 1) {
        ygBasicWindow_ReqestCloseAnim(&m->menu, &m->def);
        r = 1;
    }
    return r;
}

int lYgSys_SysMsg_WndTypeToWndValue(int type)
{
    switch (type) { default: return 0; case 1: return 1; case 2: return 1; }
}

void lYgSys_SysMsg_CreateBasicWindow(void *heap, unsigned short *text)
{
    MenuItemDef *d = &msgbox.def;

    ygBasicWindow_Init(&msgbox.menu, heap);
    memset(d, 0, 0x78);
    d->visible = 1;
    d->font_flag4 = 1;
    d->open_anim = 1;
    d->close_anim = 1;
    d->auto_size = 1;
    d->style = 2;
    d->color = 0xFFFFFFFF;
    d->text_color = 0xFFFFFFFF;
    d->pad_t = 8;
    d->pad_b = 8;
    d->pad_l = 10;
    d->pad_r = 10;
    d->font_size = 13;
    d->max_w = 400;
    d->min_w = 100;
    d->x = 0;
    d->y = 0;
    d->text = text;
    ygBasicWindow_Create(&msgbox.menu, d);
    ygBasicWindow_ReqestOpenAnim(&msgbox.menu, d);
    d->x = 240.0f - d->w * 0.5f;
    d->y = 136.0f - d->h * 0.5f;
}

int lYgSys_SysMsg_DrawBasicWindow(void **dl)
{
    MsgBox *m = &msgbox;
    MenuItemDef *d = &msgbox.def;
    int r = 1;

    switch (YgSys_GetSaleZone()) {
    case 1:
    default:
        YgFont_SetWordSeparateFlg(1);
        break;
    case 0:
        YgFont_SetJpnTabooFlg(1);
        break;
    }
    ygBasicWindow_Draw(dl, &m->menu);
    if (ygBasicWindow_GetWndState(&m->menu, d) != 2) {
        if (ygBasicWindow_IsFinishAnim(&m->menu, d) != 0) {
            r = 2;
            ygBasicWindow_Term(&m->menu);
            g_bActive = 0;
        }
    }
    return r;
}

void lYgSys_SysMsg_CreateSelWindow(void *heap, unsigned short *text, int buttons, int initial)
{
    MenuWidget *w = &msgbox.widget;
    MenuItemDef *d = &msgbox.widget.def;

    memset(w, 0, 0x120);
    d->visible = 1;
    d->open_anim = 1;
    d->close_anim = 1;
    d->font_flag4 = 1;
    d->auto_size = 1;
    d->style = 2;
    d->pad_t = 8;
    d->pad_l = 10;
    d->pad_r = 10;
    d->color = 0xFFFFFFFF;
    d->text_color = 0xFFFFFFFF;
    d->font_size = 13;
    d->max_w = 400;
    d->min_w = 100;
    w->no_cancel = 1;
    w->cancel_blocked = 1;
    w->buttons = buttons;
    w->button = initial;
    d->x = 0;
    d->y = 0;
    d->pad_b = 0;
    d->text = text;
    w->heap = heap;
    YgSelWnd_Init(w);
    d->x = 240.0f - d->w * 0.5f;
    d->y = 136.0f - d->h * 0.5f;
}

int lYgSys_SysMsg_DrawSelWindow(void **dl)
{
    MenuWidget *w = &msgbox.widget;
    MsgBox *m = &msgbox;
    int r = 1;
    int res = YgSelWnd_Cont(w);

    if (res != -1) {
        YgSelWnd_Term(w);
        g_bActive = 0;
        switch (res) {
        case 1:
        default:
            r = 5;
            break;
        case 2:
            r = 3;
            break;
        case 3:
            r = 4;
            break;
        }
    }
    menu_draw(dl, &m->widget);
    return r;
}
