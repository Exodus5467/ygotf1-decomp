// @range 0x08804000-0x08804AD0
// @data 0x08809290-0x08809664
/* Scene 9 "Labo Debug Menu": a development menu left in the final game that loads each sub-screen
   gmodule on demand (password machine, card shop, album, duelist list, ...) or opens the voice test. */
#include "psp.h"
#include "ehsys.h"
#include "region.h"

typedef int (*EhfileCallback)(void *arg, int result);

void YgSys_SetLoading(int on);
void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames);
void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames);
int YgFade_IsFadeFinish(void);
unsigned short YgSys_GetAssignButton(int flag);
int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg);
void YgSys_ModeShift_Return(unsigned short from, unsigned short arg);
void *memset(void *, int, unsigned int);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
int YgFont_SetPckt(char layer);
unsigned int *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(unsigned int *list);
void YgFont_SetSize(int w, int h);
unsigned int YgFont_SetDefaultColor(unsigned int c);
void YgFont_Printf(int x, int y, const char *fmt, ...);
unsigned int *EhGe_GetInfo(void);
int YgFade_Draw(void **list);

/* sub-screen gmodules, imported by NID (stub names come from tools/link_map.py):
   init / update (nonzero = finished) / draw */
void password_init(void);
int password_update(void);
void password_draw(void);
void libselect_card_08804008(int a, int b, int c, int d);
int libselect_card_088041C4(void);
void libselect_card_08807630(void);
void conv_init(void);
int conv_update(void);
void conv_draw(void);
void cardalbum_init(int a, int b);
int cardalbum_update(void);
void cardalbum_draw(void);
void charalist_init(int a, int b);
int charalist_update(void);
void charalist_draw(void);
void duelrecord_init(int a);
int duelrecord_update(void);
void duelrecord_draw(void);
void limitlist_init(int a, int b);
int limitlist_update(void);
void limitlist_draw(void);
void tlist_init(int a, int b);
int tlist_update(void);
void tlist_draw(void);

void voicetest_load(void);
int voicetest_update(void);
void voicetest_draw(void);

typedef struct LaboState {
    int state;     /* 1 = menu, 2..9 = sub-screen (cursor + 2), 10 = voice test, 11 = leaving */
    int load;      /* 0 = loading the gmodule, 1 = loaded (call init), 2 = running */
    int cursor;    /* 0..8, 8 = voice test */
    int modid;     /* loaded gmodule */
    int unused[3];
} LaboState;

extern LaboState labo;            /* .bss 0x0890A624 */
extern char labo_scene_data[];    /* .bss 0x0880A600 */

static const char labo_module_names[9][32];
static void (*const labo_draw_table[12])(void);
static const char labo_menu_items[9][64];
static const char labo_title[VER(24, 16)];
static const char labo_cursor_mark[3];

void labo_main(void);
void labo_exit(void);
void labo_draw(void);
void labo_draw_exit(void);
void labo_menu_draw(void);
int labo_module_loaded(void *arg, int modid);

int module_entry(void)
{
    EhScript_RegisterScript((int (*)(void))labo_main, (int (*)(void))labo_exit, labo_scene_data);
    return 0;
}

void labo_main(void)
{
    PadState *pad;

    YgSys_SetLoading(0);
    EhSys_ChangeMode(9, (int (*)(void))labo_draw, (int (*)(void))labo_draw_exit);
    YgFade_FadeIn(1, 0xFF000000, 16);
    memset(&labo, 0, sizeof labo);
    labo.state = 1;
    for (;;) {
        blkVSync();
        switch (labo.state) {
        case 1:
            pad = EhPad_Get();
            if (pad->b.trig & VER(0x4000, YgSys_GetAssignButton(1))) {
                YgFade_FadeOut(1, 0xFF000000, 16);
                labo.state = 11;
            } else if (pad->b.trig & VER(0x2000, YgSys_GetAssignButton(0))) {
                int arg = 1;
                if (labo.cursor == 8) {
                    voicetest_load();
                    labo.state = 10;
                    labo.load = 2;
                } else {
                    labo.state = 0;
                    labo.load = 0;
                    YgSys_SetLoading(arg);
                    if (EhFile_NbReadModule(2, labo_module_names[labo.cursor], labo_module_loaded, 0) == 0)
                        return;
                    while (labo.load == 0)
                        blkVSync();
                    sceKernelStartModule(labo.modid, 4, &arg, 0, 0);
                    labo.state = labo.cursor + 2;
                }
            } else if (pad->b.dir_rep & 0x10) {
                labo.cursor = (labo.cursor + 8) % 9;
            } else if (pad->b.dir_rep & 0x40) {
                labo.cursor = (labo.cursor + 1) % 9;
            }
            break;
        case 2:
            switch (labo.load) {
            case 1:
                password_init();
                labo.load = 2;
                break;
            case 2:
                if (password_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 3:
            switch (labo.load) {
            case 1:
                libselect_card_08804008(0, 0, 0, 0);
                labo.load = 2;
                break;
            case 2:
                if (libselect_card_088041C4()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 4:
            switch (labo.load) {
            case 1:
                conv_init();
                labo.load = 2;
                break;
            case 2:
                if (conv_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 5:
            switch (labo.load) {
            case 1:
                cardalbum_init(0, 0);
                labo.load = 2;
                break;
            case 2:
                if (cardalbum_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 6:
            switch (labo.load) {
            case 1:
                charalist_init(0, 0);
                labo.load = 2;
                break;
            case 2:
                if (charalist_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 7:
            switch (labo.load) {
            case 1:
                duelrecord_init(0);
                labo.load = 2;
                break;
            case 2:
                if (duelrecord_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 8:
            switch (labo.load) {
            case 1:
                limitlist_init(0, 0);
                labo.load = 2;
                break;
            case 2:
                if (limitlist_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 9:
            switch (labo.load) {
            case 1:
                tlist_init(0, 0);
                labo.load = 2;
                break;
            case 2:
                if (tlist_update()) {
                    sceKernelStopModule(labo.modid, 0, 0, 0, 0);
                    sceKernelUnloadModule(labo.modid);
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 10:
            switch (labo.load) {
            case 1:
                voicetest_load();
                labo.load = 2;
                break;
            case 2:
                if (voicetest_update()) {
                    YgFade_FadeIn(1, 0xFF000000, 16);
                    YgSys_SetLoading(0);
                    labo.state = 1;
                    labo.load = 0;
                    labo.modid = 0;
                }
                break;
            }
            break;
        case 11:
            if (YgFade_IsFadeFinish()) {
                EhSys_ChangeMode(0, 0, 0);
                YgSys_SetLoading(1);
                blkVSync();
                YgSys_ModeShift_Return(9, 0);
                return;
            }
            break;
        }
    }
}

void labo_exit(void)
{
}

/* per-frame draw: the active screen's draw function, or a black clear while a gmodule loads */
void labo_draw(void)
{
    unsigned int *dl;

    if (labo_draw_table[labo.state]) {
        labo_draw_table[labo.state]();
    } else {
        dl = EhPckt_Open(0, 0);
        dl = EhPckt_GuClearColor(dl, 0xFF000000);
        dl = EhPckt_GuClearStencil(dl, 0);
        dl = EhPckt_GuClearDepth(dl, 0);
        dl = EhPckt_GuClear(dl, 0x17);
        EhPckt_Close(dl);
    }
}

void labo_draw_exit(void)
{
}

void labo_menu_draw(void)
{
    unsigned int *dl;
    int i;
    const char *item;
    int y;

    dl = EhPckt_Open(0, 0);
    dl = EhPckt_GuClearColor(dl, 0xFF404000);
    dl = EhPckt_GuClearStencil(dl, 0);
    dl = EhPckt_GuClearDepth(dl, 0);
    dl = EhPckt_GuClear(dl, 0x17);
    EhPckt_Close(dl);
    YgFont_SetPckt(4);
    YgFont_SetSize(20, 20);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_Printf(24, 2, labo_title);
    if ((*EhGe_GetInfo() >> 3) & 1)  /* cursor blink */
        YgFont_Printf(0, labo.cursor * 24 + 48, labo_cursor_mark);
    for (i = 0, item = labo_menu_items[0], y = 48; i < 9; i++, item += 64, y += 24)
        YgFont_Printf(24, y, item);
    dl = EhPckt_Open(4, 0);
    YgFade_Draw((void **)&dl);
    EhPckt_Close(dl);
}

/* EhFile_NbReadModule callback: the gmodule is loaded */
int labo_module_loaded(void *arg, int modid)
{
    int loaded = modid > 0;

    if (loaded) {
        labo.load = 1;
        labo.modid = modid;
    }
    return loaded;
}

static const char labo_module_names[9][32] = {
    "libpassword.prx", "libselect_card.prx", "libconv_machine.prx", "libcardalbum.prx",
    "libcharalist.prx", "libduelrecord.prx", "liblimitlist.prx", "libtutoriallist.prx", "",
};

static void (*const labo_draw_table[12])(void) = {
    0, labo_menu_draw, password_draw, libselect_card_08807630, conv_draw,
    cardalbum_draw, charalist_draw, duelrecord_draw, limitlist_draw,
    tlist_draw, voicetest_draw, labo_menu_draw,
};

static const char labo_menu_items[9][64] = {
#if VERSION == VERSION_JP
    "\x83\x70\x83\x58\x83\x8f\x81\x5b\x83\x68\x83\x7d\x83\x56\x81\x5b\x83\x93", /* パスワードマシーン */
    "\x83\x8c\x83\x93\x83\x5e\x83\x8b\x83\x4a\x83\x45\x83\x93\x83\x5e\x81\x5b", /* レンタルカウンター */
    "\x83\x4a\x81\x5b\x83\x68\x95\xcf\x8a\xb7\x83\x7d\x83\x56\x81\x5b\x83\x93", /* カード変換マシーン */
    "\x83\x4a\x81\x5b\x83\x68\x83\x41\x83\x8b\x83\x6f\x83\x80", /* カードアルバム */
    "\x83\x4c\x83\x83\x83\x89\x83\x4e\x83\x5e\x81\x5b\x96\xbc\x8a\xd3", /* キャラクター名鑑 */
    "\x83\x66\x83\x85\x83\x47\x83\x8a\x83\x58\x83\x67\x94\xd4\x95\x74", /* デュエリスト番付 */
    "\x8b\xd6\x8e\x7e\x81\x45\x90\xa7\x8c\xc0\x83\x4a\x81\x5b\x83\x68\x83\x8a\x83\x58\x83\x67", /* 禁止・制限カードリスト */
    "\x83\x60\x83\x85\x81\x5b\x83\x67\x83\x8a\x83\x41\x83\x8b\x83\x8a\x83\x58\x83\x67", /* チュートリアルリスト */
    "\x91\xe4\x8e\x8c\x83\x60\x83\x46\x83\x62\x83\x4e", /* 台詞チェック */
#else
    "Password Machine", "Rental", "Card Convert Machine", "Card Album", "List of Duelists",
    "Duel Ranking", "Forbidden/Limited Card List", "Tutorial", "Japanese Only",
#endif
};

#if VERSION == VERSION_JP
static const char labo_title[24] = "\x8c\xa4\x8b\x86\x8f\x8a\x83\x66\x83\x6f\x83\x62\x83\x4f\x83\x81\x83\x6a\x83\x85\x81\x5b"; /* 研究所デバッグメニュー */
#else
static const char labo_title[16] = "Labo Debug Menu";
#endif
static const char labo_cursor_mark[3] = "\x81\x9f";
