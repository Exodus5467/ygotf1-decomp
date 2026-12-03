// @range 0x0880F9C0-0x08815888
// @data 0x0881B9B0-0x0881BC88
// @rodata 0x0881A0D0-0x0881A14C
/* Result screen after a duel: bonus points, records and titles earned (three scrolling pages over a
   summary), the money paid out, the series score of a match and the continue / net wait dialogs. */
#include "allegrex.h"
#include "libduel_mgr.h"

/* BOOT */
int YgSys_GetLang(void);
int sprintf(char *buf, const char *fmt, ...);
void *EhFolder_SearchFile(void *pack, const char *name, int *size);
int EhFolder_CreateFromMemory(void *cb, void *pack);
int EhfDraw_SetLoopRange(void *e, int target, int limit);
void EhfDraw_GetLoopRange(void *e, int *target, int *limit);
int EhfDraw_GetCurrentFrame(void *e);
int YgFade_IsFadeFinish(void);
unsigned short *YgSys_GetStrFromResource(void *t, unsigned int i);
unsigned short YgSys_GetAssignButton(int flag);
void YgSys_SndPlaySE(int id);
int YgAdh_Game_GetAliveMembers(void);
void YgAdh_Game_SetKeepAliveCheck(int on);
int YgAdh_Game_IsSync(int a, int b, int c);
int YgAdh_Game_GetMemberTotal(void);
void YgAdh_Game_Send(unsigned char *rec);
void YgSys_UpdateDuelPoint(int delta);
SaveExtra *YgSys_GetDuelRecordPtr(void);
void YgFont_SetJpnTabooFlg(int on);
void YgFont_SetChColorFlg(int on);
void YgFont_SetShadowFlg(int on);
void YgFont_SetWordSeparateFlg(int on);
void YgFont_SetSize(unsigned char w, unsigned char h);
int YgFont_GetStrHeight(void);
int YgFont_GetStrBoxHeight(int w, void *text);
int YgFont_GetStrWidth(void *text);
int YgFont_GetFontSizeFit64(int w, void *text);
void YgFont_SetLinePitch(int n);
void YgFont_SetEhPckt(void *list);
unsigned int *YgFont_GetEhPckt(void);
int YgFont_PrintLineFit64(int x, int y, int w, void *text);
int YgFont_PrintBox64(int x, int y, int w, int h, void *text, unsigned int color);
int YgFont_PrintLine64(int x, int y, int w, void *text);
void *EhGe_GetInfo(void);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *e, void *opts);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *g);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
void *dd_heap_get(void);

/* this module */
void dmgr_res_free(void);
void dmgr_res_bg_anim(unsigned short mode);
int dmgr_res_bg_done(void);
void dmgr_res_result_anim(unsigned short mode);
int dmgr_res_result_done(void);
unsigned short dmgr_res_series(void);
void dmgr_res_input(void);
void dmgr_res_slide(void);
void dmgr_res_measure(void);
void dmgr_res_menu_open(unsigned short kind);
void dmgr_res_send(unsigned char a, unsigned char b);
void *dmgr_res_load(void);
int dmgr_res_load_done(void *pack, int r);
void *dmgr_res_file(unsigned short i);
unsigned int *dmgr_res_draw_bg(unsigned int *list);
unsigned int *dmgr_res_draw_bar(unsigned int *list);
unsigned int *dmgr_res_draw_result(unsigned int *list);
unsigned int *dmgr_res_draw_footer(unsigned int *list);
unsigned int *dmgr_res_draw_page(unsigned int *list);
unsigned int *dmgr_res_page_summary(unsigned int *list, int x);
unsigned int *dmgr_res_summary_row(unsigned int *list, int x, int y, int page);
unsigned int *dmgr_res_page_bonus(unsigned int *list, int x);
unsigned int *dmgr_res_bonus_row(unsigned int *list, int x, int y, int i);
unsigned int *dmgr_res_page_records(unsigned int *list, int x);
unsigned int *dmgr_res_record_row(unsigned int *list, int x, int y, int i);
unsigned int *dmgr_res_page_titles(unsigned int *list, int x);
unsigned int *dmgr_res_title_row(unsigned int *list, int x, int y, int i);
unsigned int *dmgr_res_draw_series(unsigned int *list);
unsigned int *dmgr_res_page_frame(unsigned int *list, int x, int u, int v);
unsigned int *dmgr_res_page_header(unsigned int *list, int x, int page);
unsigned int *dmgr_res_draw_box(unsigned int *list, int x, int y, int w, int h, int u, int v);
unsigned int *dmgr_res_draw_number(unsigned int *list, short x, short y, int n, unsigned short step,
                                   unsigned short digits, int pad);
unsigned int *dmgr_res_draw_arrow(unsigned int *list, int x, int y, unsigned char down, unsigned int period, int blink,
                                  int on, unsigned int frame, void *gim);
unsigned int *dmgr_res_draw_scrollbar(unsigned int *list, int x, int y, int h, int pos, int rows, int count);
void dmgr_res_text_fit(int x, int y, int w, int sw, int sh, void *text);
unsigned int *dmgr_res_series_name(unsigned int *list, int x, int y, int partner, void *name);
unsigned int *dmgr_res_series_mark(unsigned int *list, int x, int y, unsigned short result);

unsigned short dmgr_res_rec_text[40] = {
    0x13, 0x15, 0x17, 0x19, 0x1B, 0x1D, 0x1F, 0x21, 0x23, 0x25, 0x27, 0x29, 0x2B, 0x2D, 0x1DD, 0x2F,
    0x31, 0x33, 0x35, 0x37, 0x39, 0x3B, 0x3D, 0x3F, 0x41, 0x43, 0x45, 0x47, 0x49, 0x4A, 0x4D, 0x4F,
    0x51, 0x53, 0x55, 0x57, 0x20B, 0x59, 0x5B, 0x5D,
};
unsigned short dmgr_res_bonus_text[0x53] = {
    0x5F, 0x61, 0x63, 0x65, 0x67, 0x69, 0x1E1, 0x6B, 0x6D, 0x6F, 0x1E3, 0x71, 0x73, 0x75, 0x77,
    0x79, 0x7B, 0x7D, 0x7F, 0x81, 0x83, 0x85, 0x87, 0x89, 0x8B, 0x8D, 0x8F, 0x91, 0x93, 0x95, 0x97,
    0x99, 0x9B, 0x9D, 0x9F, 0xA1, 0xA3, 0xA5, 0xA7, 0xA9, 0xAB, 0xAD, 0xAF, 0xB1, 0xB3, 0xB5, 0xB7,
    0xB9, 0xBB, 0xBD, 0xBF, 0x20D, 0xC1, 0xC3, 0xC5, 0xC7, 0xC9, 0xCB, 0xCD, 0xCF, 0xD1, 0xD3, 0xD5,
    0xD7, 0xD9, 0xDB, 0xDD, 0xDF, 0xE1, 0x20F, 0x211, 0xE3, 0xE5, 0xE7, 0xE9, 0xEB, 0xED, 0xEF,
    0xF1, 0xF3, 0x213, 0x215, 0x1DF,
};
unsigned short dmgr_res_title_text[0x76] = {
    0xF5, 0xF7, 0xF9, 0xFB, 0xFD, 0xFF, 0x101, 0x103, 0x105, 0x107, 0x109, 0x10B, 0x10D, 0x10F,
    0x111, 0x113, 0x115, 0x117, 0x119, 0x11B, 0x11D, 0x11F, 0x121, 0x123, 0x125, 0x127, 0x129,
    0x12B, 0x12D, 0x12F, 0x131, 0x133, 0x135, 0x137, 0x139, 0x13B, 0x13D, 0x13F, 0x141, 0x143,
    0x145, 0x147, 0x149, 0x14B, 0x14D, 0x14F, 0x151, 0x153, 0x217, 0x155, 0x157, 0x159, 0x15B,
    0x15D, 0x15F, 0x161, 0x219, 0x163, 0x165, 0x167, 0x169, 0x16B, 0x16D, 0x16F, 0x171, 0x173,
    0x175, 0x177, 0x179, 0x17B, 0x17D, 0x17F, 0x181, 0x183, 0x185, 0x187, 0x189, 0x18B, 0x18D,
    0x18F, 0x191, 0x193, 0x195, 0x197, 0x199, 0x19B, 0x19D, 0x19F, 0x1A1, 0x1A3, 0x1A5, 0x1A7,
    0x1A9, 0x1AB, 0x1AD, 0x1AF, 0x1B1, 0x1B3, 0x1B5, 0x1B7, 0x1B9, 0x1BB, 0x1BD, 0x1BF, 0x1C1,
    0x1C3, 0x1C5, 0x1C7, 0x1C9, 0x1CB, 0x1CD, 0x1CF, 0x1D1, 0x1D3, 0x1D5, 0x1D7, 0x1D9, 0x1DA,
};
char *dmgr_res_files[8] = {
    "menu_bg.ehf", "menu_bar.ehf", "win.ehf", "lose.ehf", "draw.ehf", "menu01.gim", "menu02.gim", "strTbl.bin",
};
unsigned short dmgr_res_pt[4] = { 'D', 'P', 0, 0 };


void dmgr_result_init(void)
{
    void *heap = dd_heap_get();
    DmgrResTab *t;
    DmgrResItem *it;
    SaveExtra *ex;
    int total;
    int pay;
    int i;
    int n;
#if VERSION >= VERSION_EU
    int partners;
#else
    int k;
#endif

    dmgr_res = EhHeap_Alloc(heap, sizeof *dmgr_res);
    memset(dmgr_res, 0, sizeof *dmgr_res);
    dmgr_res->heap = heap;
    t = &dmgr_res->tabs[1];
    t->ids = EhHeap_Alloc(heap, 0xA6);
    t->lines = EhHeap_Alloc(heap, 0xA6);
    t = &dmgr_res->tabs[2];
    t->ids = EhHeap_Alloc(heap, 0x50);
    t->lines = EhHeap_Alloc(heap, 0x50);
    t = &dmgr_res->tabs[3];
    t->ids = EhHeap_Alloc(heap, 0xEC);
    t->lines = EhHeap_Alloc(heap, 0xEC);
    dmgr_res->rec = (DmgrResRec *)((char *)YgSys_GetDuelResultLatestPtr() + 0x3C);
    t = &dmgr_res->tabs[1];
    n = 0;
    for (i = 0; i < 0x53; i++) {
        if (((DmgrResItem *)dmgr_res_bonus_text)[i].on && dmgr_res->rec->bonus[i] != 0) {
            dmgr_res->total[0] += dmgr_res->rec->bonus[i];
            t->ids[n++] = i;
        }
    }
    t->count = n;
    for (i = 0; i < 0x28; i++) {
        if (((DmgrResItem *)dmgr_res_rec_text)[i].on && dmgr_res->rec->rec[i] != 0) {
            dmgr_res->total[1] += 20;
        }
    }
    t = &dmgr_res->tabs[3];
    n = 0;
    for (i = 0; i < 0x76; i++) {
        if (((DmgrResItem *)dmgr_res_title_text)[i].on && dmgr_res->rec->title[i] == 1) {
            dmgr_res->total[2] += 30;
            t->ids[n++] = i;
        }
    }
    t->count = n;
    {
#if VERSION >= VERSION_EU
    partners = 0;
    for (i = 0; i < YgSys_GetRentalCount(); i++) {
        switch (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->extra[i]) {
        case 1:
        case 3:
            partners++;
            break;
        }
    }
#else
    /* the loop has its own counter c and offset off, with off created before partners: mwcc then puts
       off/partners/c in s2/s1/s0 as the original does (extra[i] puts the induction variable below partners) */
    int off;
    int partners;
    int c;
    partners = 0;
    c = 0;
    if (c < YgSys_GetRentalCount()) {
        off = 0;
        do {
            k = *(unsigned short *)((char *)YgSys_GetDuelSettingPtr() + 0x108 + off);
            switch (k) {
            case 1:
            case 3:
                partners++;
            }
            off += 2;
            c++;
        } while (c < YgSys_GetRentalCount());
    }
#endif

    {
    unsigned short div[4] = { 0, 5, 6, 8 };
    ex = YgSys_GetDuelRecordPtr();
    total = 0;
    for (i = 0; i < 4; i++) {
        total += dmgr_res->total[i];
    }
    if (partners == 0) {
        pay = total;
    } else {
        pay = total * 4 / div[partners];
    }
    if (total < 0) {
        total = 0;
    }
    if (*(int *)&ex->unk0[8] < pay) {
        total += 20;
        dmgr_res->total[1] += 20;
        if (partners == 0) {
            pay = total;
        } else {
            pay = total * 4 / div[partners];
        }
        dmgr_res->rec->rec[2] = pay;
        *(int *)&ex->unk0[8] = pay;
        ex->unk0[0xA2] = 1;
    }
    YgSys_UpdateDuelPoint(pay);
    dmgr_res->total[3] = -(total - pay);
    t = &dmgr_res->tabs[2];
    n = 0;
    for (i = 0; i < 0x28; i++) {
        if (dmgr_res->rec->rec[i] != 0) {
            t->ids[n++] = i;
        }
    }
    t->count = n;
    dmgr_res_load();
    dmgr_res->result_ehf = -1;
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    if (YgSys_IsNetActive() != 0) {
        dmgr_res->n_peers = YgAdh_Game_GetMemberTotal();
        YgAdh_Game_SetKeepAliveCheck(0);
        dmgr_res_send(1, 0);
        dmgr_res->net = 1;
    }
    }
    }
}

typedef struct DmgrResMf {             /* DmgrRes +0x178 */
    unsigned char menu_kind : 2;
    unsigned char menu_done : 1;
    unsigned char b178 : 5;
} DmgrResMf;

int dmgr_result_update(void)
{
    DmgrRes *r;
    PadState *pad;
    int ret;
    int s;
    int ask;
    DmgrResMf *m;

    r = dmgr_res;
    m = (DmgrResMf *)&r->pad179 - 1;
    if (m->menu_kind != 0) {
        ret = YgSelWnd_Cont(&r->menu);
        r = dmgr_res;
        m = (DmgrResMf *)&r->pad179 - 1;
        switch (m->menu_kind) {
        case 1:
            if (ret != -1) {
                m->menu_kind = 0;
                YgSelWnd_Term(&dmgr_res->menu);
                if (ret == 2) {
                    dmgr_res->menu_done = 1;
                    if (YgSys_IsNetActive() != 0) {
                        if (dmgr_res->n_peers == YgAdh_Game_GetAliveMembers()) {
                            dmgr_res_menu_open(2);
                            dmgr_res_send(2, 0);
                        } else {
                            dmgr_res_menu_open(3);
                        }
                    }
                }
            } else if (YgSys_IsNetActive() != 0 && dmgr_res->n_peers > YgAdh_Game_GetAliveMembers()) {
                dmgr_res_menu_open(3);
            }
            return 0;
        case 2:
            if (YgAdh_Game_GetAliveMembers() < r->n_peers) {
                YgSelWnd_Term(&r->menu);
                dmgr_res_menu_open(3);
            } else if (YgAdh_Game_IsSync(8, 2, 0xFF) != 0) {
                dmgr_res->menu_done = 1;
                YgSelWnd_Term(&dmgr_res->menu);
                dmgr_res->menu_kind = 0;
            }
            return 0;
        case 3:
            if (ret != -1) {
                m->menu_done = 0;
                dmgr_res->menu_kind = 0;
                dmgr_res->net = 0;
                YgSelWnd_Term(&dmgr_res->menu);
            }
            return 0;
        }
    }
    switch (r->state) {
    case 0:
        if (!r->loading) {
            YgSys_SetLoading(0);
            dmgr_res_measure();
            YgFade_FadeIn(1, 0xFF000000, 0x10);
            dmgr_res_bg_anim(0);
            dmgr_res->state = 1;
        }
        break;
    case 1:
        if (YgFade_IsFadeFinish() != 0) {
            dmgr_res_bg_anim(1);
            dmgr_res->state = 2;
        }
        break;
    case 2:
        if (dmgr_res_bg_done() != 0) {
            dmgr_res_bg_anim(2);
            dmgr_res->state = 3;
        }
        break;
    case 3:
        dmgr_res_input();
        break;
    case 4:
        dmgr_res_slide();
        break;
    case 5:
        switch (r->sub) {
        case 0:
            dmgr_res_bg_anim(3);
            dmgr_res->sub++;
            break;
        case 1:
            if (dmgr_res_bg_done() != 0) {
                dmgr_res_bg_anim(0);
                YgFade_FadeOut(1, 0xFF000000, 0x10);
                if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 != 2) {
                    YgSys_SndStopBGMAll_FadeOut(600);
                }
                dmgr_res->sub++;
            }
            break;
        case 2:
            if (YgFade_IsFadeFinish() != 0) {
                dmgr_res->sub++;
            }
            break;
        case 3:
            if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 != 2) {
                dmgr_res->state = 10;
            } else {
                if (dmgr_res_series() == 0) {
                    dmgr_res->bar = 4;
                    YgFade_FadeIn(1, 0xFF000000, 0x10);
                    dmgr_res->state = 6;
                } else {
                    switch (dmgr_res_series()) {
                    case 1:
                        dmgr_res->result_ehf = 2;
                        break;
                    case 2:
                        dmgr_res->result_ehf = 3;
                        break;
                    case 3:
                        dmgr_res->result_ehf = 4;
                        break;
                    }
                    dmgr_res->bar = 5;
                    YgFade_FadeIn(1, 0xFF000000, 0x10);
                    dmgr_res->state = 6;
                }
            }
            dmgr_res->sub = 0;
            break;
        }
        break;
    case 6:
        switch (r->sub) {
        case 0:
            if (YgFade_IsFadeFinish() != 0) {
                dmgr_res_bg_anim(1);
                dmgr_res->sub++;
            }
            break;
        case 1:
            if (dmgr_res_bg_done() != 0) {
                dmgr_res_bg_anim(2);
                if (dmgr_res->result_ehf < 0) {
                    dmgr_res->sub = 3;
                } else {
                    dmgr_res_result_anim(1);
                    dmgr_res->sub++;
                }
            }
            break;
        case 2:
            if (dmgr_res_result_done() != 0) {
                dmgr_res_result_anim(2);
                dmgr_res->sub++;
            }
            break;
        case 3:
            r->state = 7;
            dmgr_res->sub = 0;
            break;
        }
        break;
    case 7:
        pad = EhPad_Get();
        if (pad->b.trig & YgSys_GetAssignButton(0)) {
            s = dmgr_res_series();
            ask = 0;
            if (s != 0) {
                switch (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->rematch) {
                case 1:
                    if (s != 1) {
                        ask = 1;
                    }
                    break;
                case 2:
                    ask = 1;
                    break;
                }
            }
            if (ask) {
                dmgr_res_menu_open(1);
                YgSys_SndPlaySE(0x621A);
            } else {
                YgSys_SndPlaySE(0x6213);
            }
            dmgr_res->state = 8;
            dmgr_res->sub = 0;
        }
        break;
    case 8:
        switch (r->sub) {
        case 0:
            dmgr_res_bg_anim(3);
            dmgr_res_result_anim(3);
            dmgr_res->sub++;
            break;
        case 1:
            if (dmgr_res_result_done() != 0) {
                dmgr_res_result_anim(0);
                dmgr_res->sub++;
            }
        case 2:
            if (dmgr_res_bg_done() != 0) {
                dmgr_res_bg_anim(0);
                dmgr_res_result_anim(0);
                YgFade_FadeOut(1, 0xFF000000, 0x10);
                YgSys_SndStopBGMAll_FadeOut(600);
                dmgr_res->state = 9;
                dmgr_res->sub = 0;
            }
            break;
        }
        break;
    case 9:
        if (YgFade_IsFadeFinish() != 0) {
            dmgr_res->state = 10;
        }
        break;
    case 10:
        if (m->menu_done) {
            ret = 2;
        } else {
            ret = 1;
        }
        if (YgSys_IsNetActive() != 0 && dmgr_res->net) {
            YgAdh_Game_SetKeepAliveCheck(1);
        }
        dmgr_res_free();
        return ret;
    }
    return 0;
}

void dmgr_result_draw(void)
{
    unsigned int *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    if (dmgr_res->state != 10 && dmgr_res->state != 0) {
        list = EhPckt_Open(4, 0);
        list = dmgr_res_draw_bg(list);
        list = dmgr_res_draw_bar(list);
        list = dmgr_res_draw_page(list);
        if (dmgr_res->result_on) {
            list = dmgr_res_draw_result(list);
        }
        list = dmgr_res_draw_footer(list);
        if (dmgr_res->menu_kind != 0) {
            menu_draw((void **)&list, &dmgr_res->menu);
        }
        YgFade_Draw(&list);
        EhPckt_Close(list);
    }
}

void dmgr_res_free(void)
{
    void *heap = dmgr_res->heap;
    DmgrResTab *t;
    int i;

    for (i = 0; i < 4; i++) {
        t = &dmgr_res->tabs[i];
        if (t->ids != 0) {
            EhHeap_Free(heap, t->ids);
        }
        if (t->lines != 0) {
            EhHeap_Free(heap, t->lines);
        }
    }
    if (dmgr_res->pack != 0) {
        EhHeap_Free(heap, dmgr_res->pack);
    }
    EhHeap_Free(heap, dmgr_res);
    dmgr_res = 0;
}

void dmgr_res_bg_anim(unsigned short mode)
{
    void *e = dmgr_res_file(1);
    int from;
    int to;

    if (e != 0) {
        switch (mode) {
        case 1:
            from = 0;
            to = 0x10;
            break;
        case 2:
            from = 0x10;
            to = 0x60;
            break;
        case 3:
            from = 0x60;
            to = 0x65;
            break;
        default:
            to = 0;
            from = 0;
            mode = 0;
            break;
        }
        EhfDraw_SetLoopRange(e, from, to + 1);
        dmgr_res->bg = mode;
    }
}

int dmgr_res_bg_done(void)
{
    void *e;
    int target;
    int limit;
    int n;

    e = dmgr_res_file(1);
    if (e != 0) {
        EhfDraw_GetLoopRange(e, &target, &limit);
        n = EhfDraw_GetCurrentFrame(e);
        if (limit > 0 && n >= limit - 1) {
            return 1;
        }
    }
    return 0;
}

void dmgr_res_result_anim(unsigned short mode)
{
    void *e;
    int from = 0;
    int to = 0;

    if (dmgr_res->result_ehf < 0) {
        return;
    }
    e = dmgr_res_file(dmgr_res->result_ehf);
    if (e == 0) {
        return;
    }
    switch (mode) {
    case 1:
        from = 0;
        switch (dmgr_res->result_ehf) {
        case 2:
            to = 0x31;
            break;
        case 3:
            to = 0x1B;
            break;
        case 4:
            to = 0x14;
            break;
        }
        dmgr_res->result_on = 1;
        break;
    case 2:
        to = 0x32;
        from = 0x32;
        dmgr_res->result_on = 1;
        break;
    case 3:
        from = 0x46;
        to = 0x4A;
        dmgr_res->result_on = 1;
        break;
    default:
        from = 0;
        dmgr_res->result_on = 0;
        break;
    }
    EhfDraw_SetLoopRange(e, from, to + 1);
}

int dmgr_res_result_done(void)
{
    void *e;
    int target;
    int limit;
    int n;

    if (dmgr_res->result_ehf < 0) {
        return 1;
    }
    e = dmgr_res_file(dmgr_res->result_ehf);
    if (e != 0) {
        EhfDraw_GetLoopRange(e, &target, &limit);
        n = EhfDraw_GetCurrentFrame(e);
        if (limit > 0 && n >= limit - 1) {
            return 1;
        }
    }
    return 0;
}

unsigned short dmgr_res_series(void)
{
    int n;
    int sum;
    int i;

    if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->mode == 8) {
        return ((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[((DuelResults *)YgSys_GetDuelResultLatestPtr())->n_duels - 1];
    }
    switch (((DuelResults *)YgSys_GetDuelResultLatestPtr())->n_duels) {
    case 0:
    case 1:
        return 0;
    case 2:
        if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[0] == 1 && ((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[1] == 1) {
            return 1;
        }
        if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[0] == 2 && ((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[1] == 2) {
            return 2;
        }
        return 0;
    case 3:
        sum = 0;
        for (i = 0; i < 3; i++) {
            if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[i] == 1) {
                sum++;
            } else if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[i] == 2) {
                sum--;
            }
        }
        if (sum > 0) {
            return 1;
        }
        if (sum < 0) {
            return 2;
        }
        return 3;
    }
    return 0;
}

void dmgr_res_input(void)
{
    PadState *pad = EhPad_Get();
    unsigned short prev = dmgr_res->tab;
    DmgrResTab *t;
    int k;
    int sum;
    int last;
    int ask;
    int i;

    if (pad->b.trig & YgSys_GetAssignButton(0)) {
        ask = 0;
        if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->kind2 != 2) {
            switch (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->rematch) {
            case 1:
                if (((DuelResults *)YgSys_GetDuelResultLatestPtr())->result != 1) {
                    ask = 1;
                }
                break;
            case 2:
                ask = 1;
                break;
            }
        }
        if (ask) {
            dmgr_res_menu_open(1);
            YgSys_SndPlaySE(0x621A);
        } else {
            YgSys_SndPlaySE(0x6213);
        }
        dmgr_res->state = 5;
        dmgr_res->sub = 0;
        return;
    }
    if (pad->b.rep & 0x180) {
        for (i = 1; i < 4; i++) {
            k = (prev + 4 - i) % 4;
            if (k == 0) {
                dmgr_res->tab = 0;
                break;
            }
            if (dmgr_res->total[k - 1] > 0) {
                dmgr_res->tab = k;
                break;
            }
        }
        if (prev != dmgr_res->tab) {
            dmgr_res->state = 4;
            dmgr_res->slide = 0;
            dmgr_res->prev_tab = prev;
            dmgr_res->timer = 0;
            dmgr_res_bg_anim(3);
            YgSys_SndPlaySE(0x6212);
        }
    } else if (pad->b.rep & 0x220) {
        for (i = 1; i < 4; i++) {
            k = (prev + i) % 4;
            if (k == 0) {
                dmgr_res->tab = 0;
                break;
            }
            if (dmgr_res->total[k - 1] > 0) {
                dmgr_res->tab = k;
                break;
            }
        }
        if (prev != dmgr_res->tab) {
            dmgr_res->state = 4;
            dmgr_res->slide = 1;
            dmgr_res->prev_tab = prev;
            dmgr_res->timer = 0;
            dmgr_res_bg_anim(3);
            YgSys_SndPlaySE(0x6212);
        }
    } else if (pad->b.rep & 0x10) {
        k = dmgr_res->tab;
        if (k != 0) {
            t = &dmgr_res->tabs[k];
            if (t->scroll > 0) {
                t->scroll--;
            }
        }
    } else if (pad->b.rep & 0x40) {
        k = dmgr_res->tab;
        if (k != 0) {
            sum = 0;
            t = &dmgr_res->tabs[k];
#if VERSION >= VERSION_EU
            for (i = t->scroll; i < t->count; i++) {
                sum += t->lines[i];
                if (sum > 10) {
                    i--;
                    break;
                }
            }
            if (t->count - 1 > i) {
                t->scroll++;
            }
#else
            last = 0;
            for (i = t->count - 1; i >= 0; i--) {
                sum += t->lines[i];
                if (sum >= 10) {
                    last = i;
                    break;
                }
            }
            if (t->scroll < last) {
                t->scroll++;
            }
#endif
        }
    }
}

void dmgr_res_slide(void)
{
    if (dmgr_res_bg_done() != 0) {
        dmgr_res_bg_anim(0);
    }
    if (dmgr_res->timer++ >= 0x10) {
        dmgr_res_bg_anim(1);
        dmgr_res->bar = dmgr_res->tab;
        dmgr_res->state = 2;
        dmgr_res->timer = 0;
    }
}

void dmgr_res_measure(void)
{
    DmgrResTab *t;
    int lh;
    int i;

    YgFont_SetSize(0xE, 0xE);
    lh = YgFont_GetStrHeight();
    t = &dmgr_res->tabs[1];
    for (i = 0; i < t->count; i++) {
        t->lines[i] = (YgFont_GetStrBoxHeight(0x5D80, YgSys_GetStrFromResource(dmgr_res_file(7),
                                   ((DmgrResItem *)dmgr_res_bonus_text)[t->ids[i]].text)) + 0x40) / lh;
    }
    t = &dmgr_res->tabs[2];
    for (i = 0; i < t->count; i++) {
        t->lines[i] = (YgFont_GetStrBoxHeight(0x5080, YgSys_GetStrFromResource(dmgr_res_file(7),
                                   ((DmgrResItem *)dmgr_res_rec_text)[t->ids[i]].text)) + 0x40) / lh;
    }
    t = &dmgr_res->tabs[3];
    for (i = 0; i < t->count; i++) {
        t->lines[i] = (YgFont_GetStrBoxHeight(0x5F80, YgSys_GetStrFromResource(dmgr_res_file(7),
                                   ((DmgrResItem *)dmgr_res_title_text)[t->ids[i]].text)) + 0x40) / lh;
    }
}

void dmgr_res_menu_open(unsigned short kind)
{
    DmgrRes *r = dmgr_res;
    MenuWidget *w = &r->menu;
    MenuItemDef *d = &w->def;

    memset(w, 0, sizeof *w);
    d->visible = 1;
    d->style = 0;
    d->max_w = 0xF0;
    d->auto_size = 1;
    d->color = 0xFFFFFFFF;
    d->font_flag4 = 1;
    d->pad_l = 10;
    d->pad_t = 8;
    d->pad_r = 10;
    d->pad_b = 0;
    d->font_size = 0xC;
    d->text_color = 0xFF000000;
    switch (kind) {
    case 1:
        w->buttons = 3;
        w->cancel_blocked = 1;
        switch (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->rematch) {
        case 1:
            d->text = YgSys_GetStrFromResource(dmgr_res_file(7), 0x101);
            w->button = 2;
            break;
        case 2:
            d->text = YgSys_GetStrFromResource(dmgr_res_file(7), 0x102);
            w->button = 3;
            break;
        }
        break;
    case 2:
#if VERSION >= VERSION_EU
        w->no_input = 1;
#endif
        d->text = YgSys_GetStrFromResource(dmgr_res_file(7), 0x103);
        d->pad_b = 8;
        break;
    case 3:
        d->text = YgSys_GetStrFromResource(dmgr_res_file(7), 0x104);
        w->buttons = 1;
        w->initial = 1;
        w->cancel_resets = 1;
        break;
    }
    d->open_anim = 2;
    d->close_anim = 2;
    w->heap = dmgr_res->heap;
    w->no_cancel = 1;
    YgSelWnd_Init(w);
    d->x = (0x1E0 - d->w) / 2;
    d->y = (0x110 - d->h) / 2;
    dmgr_res->menu_kind = kind;
}

void dmgr_res_send(unsigned char a, unsigned char b)
{
    unsigned char rec[0x100];
    unsigned char *const p = rec;

    memset(p, 0, 0x100);
    p[0] = 8;
    p[1] = a;
    p[2] = b;
    YgAdh_Game_Send(p);
}

typedef struct DmgrLang6 { char c[6]; } DmgrLang6;

char dmgr_res_lang[8] = "jegfis";
char dmgr_res_path[28] = "duel/result/result_%c.ehp";

void *dmgr_res_load(void)
{
    char name[0x100];
    DmgrLang6 lang;
    int size;

    if (dmgr_res->pack != 0) {
        return dmgr_res->pack;
    }
    if (!dmgr_res->loading) {
        lang = *(DmgrLang6 *)dmgr_res_lang;
        dmgr_res->loading = 1;
        sprintf(name, dmgr_res_path, lang.c[YgSys_GetLang()]);
        size = EhFile_GetFileSize(3, name);
        dmgr_res->pack = EhHeap_Alloc(dmgr_res->heap, size);
        EhFile_NbRead(3, name, dmgr_res->pack, size, dmgr_res_load_done, dmgr_res->pack);
    }
    return 0;
}

int dmgr_res_load_done(void *pack, int r)
{
    int ok = r > 0;

    if (ok) {
        EhFolder_CreateFromMemory(0, pack);
    }
    dmgr_res->loading = 0;
    return ok;
}

void *dmgr_res_file(unsigned short i)
{
    if (dmgr_res->files[i] == 0) {
        dmgr_res->files[i] = EhFolder_SearchFile(dmgr_res->pack, dmgr_res_files[i], 0);
    }
    return dmgr_res->files[i];
}

unsigned int *dmgr_res_draw_bg(unsigned int *list)
{
    int opts[0x18];
    void *e;

    e = dmgr_res_file(0);
    if (e == 0) {
        return list;
    }
    memset(opts, 0, sizeof opts);
    opts[0] = *(int *)EhGe_GetInfo();
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, e, opts);
    return EhfDraw_SetupViewPost(list);
}

unsigned int *dmgr_res_draw_bar(unsigned int *list)
{
    int opts[0x18];
    void *e;
    int edge = 0;
    int f;
    int i;
    int v;

    e = dmgr_res_file(1);
    if (e == 0) {
        return list;
    }
    memset(opts, 0, sizeof opts);
    opts[0] = *(int *)EhGe_GetInfo();
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, e, opts);
    list = EhfDraw_SetupViewPost(list);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    f = EhfDraw_GetCurrentFrame(e);
    if (f < 6 || f > 0x61) {
        return list;
    }
    if (f == 6 || f == 0x61) {
        edge = 1;
    }
    e = dmgr_res_file(6);
    if (e == 0) {
        return list;
    }
    {
        {
            list = EhGimPckt_SetTextureSimple(list, e);
            list = EhPckt_GuTexFilter(list, 1, 1);
            if (edge) {
                list = EhPckt_GuAmbientColor(list, 0x80FFFFFF);
                list = EhPckt_GuSpriteMode(list, 0x40, 0x15, 0x40, 0xB);
                v = 0xD;
            } else {
                list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
                list = EhPckt_GuSpriteMode(list, 0x40, 0x15, 0x40, 0x15);
                v = 8;
            }
            for (i = 0; i < 4; i++) {
                list = EhPckt_GuDrawSprite(list, i * 0x40 + 0x70, v, 0, i * 0x40, dmgr_res->bar * 0x15, 0, 0);
            }
        }
    }
    return list;
}

unsigned int *dmgr_res_draw_result(unsigned int *list)
{
    int opts[0x18];
    void *e;

    if (dmgr_res->result_ehf < 0) {
        return list;
    }
    e = dmgr_res_file(dmgr_res->result_ehf);
    if (e == 0) {
        return list;
    }
    {
        memset(opts, 0, sizeof opts);
        opts[0] = *(int *)EhGe_GetInfo();
        list = EhfDraw_SetupViewPre(list);
        list = EhfDraw_DrawParam(list, e, opts);
        list = EhfDraw_SetupViewPost(list);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    }
    return list;
}

unsigned int *(*dmgr_res_pages[4])(unsigned int *list, int x) = {
    dmgr_res_page_summary, dmgr_res_page_bonus, dmgr_res_page_records, dmgr_res_page_titles,
};
unsigned short dmgr_res_tab_text[4] = { 0xF6, 0xF7, 0xF8, 0xF9 };

/* JP prints the footer without fitting */
#if VERSION == VERSION_JP
#define RES_PRINT YgFont_PrintLine64
#else
#define RES_PRINT YgFont_PrintLineFit64
#endif
unsigned int *dmgr_res_draw_footer(unsigned int *list)
{
    void *left = 0;
    void *right = 0;
    void *mid;
    void *g;
    int k;
    int w;
    int tw;
    int i;
    int j;

    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuTexFunc(list, 4, 0);
    list = EhPckt_GuAmbientColor(list, 0xA0000000);
    list = EhPckt_GuSpriteMode(list, 0, 0, 0x1E0, 0x11);
    list = EhPckt_GuDrawSprite(list, 0, 0xFF, 0, 0, 0, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    switch (dmgr_res->state) {
    case 1:
    case 2:
    case 3:
    case 5:
        for (i = 1; i < 4; i++) {
            k = (dmgr_res->tab + 4 - i) % 4;
            if (k == 0) {
                left = YgSys_GetStrFromResource(dmgr_res_file(7), 0xF6);
                break;
            }
            if (dmgr_res->total[k - 1] > 0) {
                left = YgSys_GetStrFromResource(dmgr_res_file(7), dmgr_res_tab_text[k]);
                break;
            }
        }
        for (i = 1; i < 4; i++) {
            k = (dmgr_res->tab + i) % 4;
            if (k == 0) {
                right = YgSys_GetStrFromResource(dmgr_res_file(7), 0xF6);
                break;
            }
            if (dmgr_res->total[k - 1] > 0) {
                right = YgSys_GetStrFromResource(dmgr_res_file(7), dmgr_res_tab_text[k]);
                break;
            }
        }

        mid = YgSys_GetStrFromResource(dmgr_res_file(7), 0xFA);
        w = 0x78;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        if (dmgr_res_series() == 0) {
            mid = YgSys_GetStrFromResource(dmgr_res_file(7), 0xFB);
        } else {
            mid = YgSys_GetStrFromResource(dmgr_res_file(7), 0xFA);
        }
        w = 0x1E0;
        break;
    case 0:
    case 4:
    default:
        return list;
    }
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    if (left != 0) {
        RES_PRINT(0x400, 0x4040, ((0x1E0 - w) / 2 - 0x10) * 0x40, left);
    }
    if (mid != 0) {
        tw = (YgFont_GetStrWidth(mid) >> 6) + 1;
        RES_PRINT((0xF0 - tw / 2) * 0x40, 0x4040, w << 6, mid);
    }
    if (right != 0) {
#if VERSION == VERSION_JP
        YgFont_PrintLine64((0x1D0 - ((YgFont_GetStrWidth(right) >> 6) + 1)) * 0x40, 0x4040,
                           ((0x1E0 - w) / 2 - 0x10) * 0x40, right);
#else
        w = ((0x1E0 - w) / 2 - 0x10) * 0x40;
        YgFont_SetSize(YgFont_GetFontSizeFit64(w, right), 0xE);
        YgFont_PrintLineFit64((0x1D0 - ((YgFont_GetStrWidth(right) >> 6) + 1)) * 0x40, 0x4040, w, right);
        YgFont_SetSize(0xE, 0xE);
#endif
    }
    list = YgFont_GetEhPckt();
    if (left != 0 || right != 0) {
        g = dmgr_res_file(5);
        if (g == 0) {
            return list;
        }
        list = EhGimPckt_SetTextureSimple(list, g);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 9, 0xD, 9, 0xD);
        if (left != 0) {
            list = EhPckt_GuDrawSprite(list, 2, 0x101, 0, 0xB8, 0x33, 0, 0);
        }
        if (right != 0) {
            list = EhPckt_GuDrawSprite(list, 0x1D3, 0x101, 0, 0xC1, 0x33, 0, 0);
        }
    }
    return list;
}

unsigned int *dmgr_res_draw_page(unsigned int *list)
{
    int x;

    switch (dmgr_res->state) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 5:
        list = dmgr_res_pages[dmgr_res->tab](list, 0);
        break;
    case 4:
        x = dmgr_res->timer * 0x1E0 / 16;
        switch (dmgr_res->slide) {
        case 0:
            list = dmgr_res_pages[dmgr_res->tab](list, x - 0x1E0);
            list = dmgr_res_pages[dmgr_res->prev_tab](list, x);
            break;
        case 1:
            list = dmgr_res_pages[dmgr_res->prev_tab](list, -x);
            list = dmgr_res_pages[dmgr_res->tab](list, 0x1E0 - x);
            break;
        }
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        list = dmgr_res_draw_series(list);
        break;
    }
    return list;
}

short dmgr_res_bob[4] = { 0, 1, 2, 1 };
typedef struct DmgrBob { unsigned short v[4]; } DmgrBob;

unsigned int *dmgr_res_page_summary(unsigned int *list, int x)
{
    void *g;
    DmgrBob bob;
    int idx[4];
    int i;
    int l;
    int sum;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    l = x + 0x3E;
    list = EhPckt_GuSpriteMode(list, 10, 0x14, 10, 0x14);
    list = EhPckt_GuDrawSprite(list, l, 0x4A, 0, 0, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15b, 0x4A, 0, 0xD, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x14, 0x106, 0x14);
    list = EhPckt_GuDrawSprite(list, l + 0xa, 0x4A, 0, 10, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 3, 0x14, 3, 0x14);
    list = EhPckt_GuDrawSprite(list, l + 0x110, 0x4A, 0, 0xF, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x113, 0x4A, 0, 0x11, 0, 1, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x14, 0x45, 0x14);
    list = EhPckt_GuDrawSprite(list, l + 0x116, 0x4A, 0, 10, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 10, 0x1B, 10, 0x1B);
    list = EhPckt_GuDrawSprite(list, l, 0xA9, 0, 0, 0x14, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15b, 0xA9, 0, 0xD, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x1B, 0x151, 0x1B);
    list = EhPckt_GuDrawSprite(list, l + 0xa, 0xA9, 0, 10, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 6, 1, 6, 0x4B);
    list = EhPckt_GuDrawSprite(list, l, 0x5E, 0, 0, 0x14, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15f, 0x5E, 0, 0x11, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 2, 2, 2);
    list = EhPckt_GuDrawSprite(list, l + 4, 0x5D, 0, 0x17, 0x10, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15e, 0x5D, 0, 0x21, 0x10, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 4, 0xA8, 0, 0x17, 0x1A, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15e, 0xA8, 0, 0x21, 0x1A, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 2, 0x158, 2);
    list = EhPckt_GuDrawSprite(list, l + 6, 0x5D, 0, 0x19, 0x10, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 6, 0xA8, 0, 0x19, 0x10, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 1, 2, 0x49);
    list = EhPckt_GuDrawSprite(list, l + 4, 0x5F, 0, 0x17, 0x12, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15e, 0x5F, 0, 0x17, 0x12, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x158, 0x49);
    list = EhPckt_GuDrawSprite(list, l + 6, 0x5F, 0, 0x19, 0x12, 0, 0);
    if (x == 0) {
        bob = *(DmgrBob *)dmgr_res_bob;

        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0xF, 0x17, 0xF, 0x17);
        list = EhPckt_GuDrawSprite(list, (unsigned short)(bob.v[*(unsigned int *)EhGe_GetInfo() >> 2 & 2] + 0x18), 0x7B, 0, 0x90, 0x18, 0, 0);
        list = EhPckt_GuDrawSprite(list, (unsigned short)(0x1BB - bob.v[*(unsigned int *)EhGe_GetInfo() >> 2 & 2]), 0x7B, 0, 0x9F, 0x18, 0, 0);
    }
    i = 0;                             /* entries of idx */
    sum = 0;
    memset(idx, -1, sizeof idx);
    {
        DmgrRes *r = dmgr_res;
        int k;

        for (k = 0; k < 4; k++) {
            if (r->total[k] != 0) {
                idx[i++] = k;
                sum += r->total[k];
            }
        }
    }
    for (i = 0; i < 4; i++) {
        list = dmgr_res_summary_row(list, l + 6, i * 0x13 + 0x5F, idx[i]);
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 1, 0x10);
    list = EhPckt_GuDrawSprite(list, l + 0x115, 0xB0, 0, 0x1A, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x15d, 0xB0, 0, 0x1C, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 0x47, 0x10);
    list = EhPckt_GuDrawSprite(list, l + 0x116, 0xB0, 0, 0x1B, 0, 0, 0);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFFFFFFFF);
#if VERSION == VERSION_JP
    YgFont_PrintLine64((l + 9) * 0x40, 0x1340, (0x1E0 - (l + 9)) * 0x40, YgSys_GetStrFromResource(dmgr_res_file(7), 2));
    YgFont_PrintLine64((l + 0x117) * 0x40, 0x1340, (0x1E0 - (l + 0x117)) * 0x40, YgSys_GetStrFromResource(dmgr_res_file(7), 3));
    YgFont_PrintLine64((l + 6) * 0x40, 0x2C40, (0x1E0 - (l + 6)) * 0x40, YgSys_GetStrFromResource(dmgr_res_file(7), 8));
#else
    YgFont_PrintLineFit64((l + 9) * 0x40, 0x1340, 0x41C0, YgSys_GetStrFromResource(dmgr_res_file(7), 2));
    YgFont_PrintLineFit64((l + 0x117) * 0x40, 0x1340, 0x11C0, YgSys_GetStrFromResource(dmgr_res_file(7), 3));
    YgFont_PrintLineFit64((l + 6) * 0x40, 0x2C40, 0x41C0, YgSys_GetStrFromResource(dmgr_res_file(7), 8));
#endif
    YgFont_SetDefaultColor(0xFF00FFFF);
    YgFont_SetSize(0xC, 0xC);
    YgFont_PrintLine64((l + 0x14b) * 0x40, 0x2D00, (0x1E0 - (l + 0x14b)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    YgFont_SetSize(0xE, 0xF);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    return dmgr_res_draw_number(list, (short)(l + 0x14a), 0xB1, sum, 10, 5, 0);
}

unsigned short dmgr_res_page_text[4] = { 4, 5, 6, 7 };

unsigned int *dmgr_res_summary_row(unsigned int *list, int x, int y, int page)
{
    void *g;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 1, 0x10);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x17, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x10C, y, 0, 0x19, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 0x10B, 0x10);
    list = EhPckt_GuDrawSprite(list, x + 1, y, 0, 0x18, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 1, 0x10);
    list = EhPckt_GuDrawSprite(list, x + 0x10F, y, 0, 0x1A, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x157, y, 0, 0x1C, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x10, 0x47, 0x10);
    list = EhPckt_GuDrawSprite(list, x + 0x110, y, 0, 0x1B, 0, 0, 0);
    /* one chain with list still in v0: this is what turns on the dead copies after each b (no-cleanup mode) */
    if (page < 0 || page >= 4)
        return list;

    {
        YgFont_SetEhPckt(list);
        YgFont_SetSize(0xE, 0xE);
        YgFont_SetDefaultColor(0xFF000000);
        YgFont_PrintLine64((x + 1) * 0x40, (y + 2) * 0x40, (0x1E0 - (x + 1)) * 0x40,
                       YgSys_GetStrFromResource(dmgr_res_file(7), dmgr_res_page_text[page]));
        YgFont_SetDefaultColor(0xFF00FFFF);
        YgFont_SetSize(0xC, 0xC);
        YgFont_PrintLine64((x + 0x145) * 0x40, (y + 4) * 0x40, (0x1E0 - (x + 0x145)) * 0x40, dmgr_res_pt);
        list = YgFont_GetEhPckt();
        YgFont_SetSize(0xE, 0xF);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        list = dmgr_res_draw_number(list, (short)(x + 0x144), (short)(y + 1), dmgr_res->total[page], 10, 5, 0);
    }
    return list;
}

/* the scrolling list of a page between x + 0x17 and the right edge (written out in each page) */
#define DMGR_RES_PAGE_LIST(list, x, t, row)                                                                \
    do {                                                                                                  \
        int l_ = ALLEGREX_MIN(ALLEGREX_MAX((x) + 0x17, 0), 0x1E0);                                        \
        int w_ = ALLEGREX_MIN(ALLEGREX_MAX(0x1AA, 0), 0x1E0 - l_);                                        \
        int n_;                                                                                           \
        int i_;                                                                                           \
        int k_;                                                                                           \
        if (l_ > 0 && l_ < 0x1E0) {                                                                       \
            list = EhPckt_GuScissor(list, l_, 0x3D, w_, 0xA0);                                                  \
            list = EhPckt_GuEnable(list, 2);                                                                    \
        }                                                                                                 \
        for (i_ = 0, n_ = 0; n_ < 10; i_++) {                                                             \
            k_ = (t)->scroll + i_;                                                                        \
            if (k_ >= (t)->count) {                                                                       \
                k_ = -1;                                                                                  \
            }                                                                                             \
            list = row(list, (x) + 0x17, n_ * 0x10 + 0x3D, k_);                                           \
            if (k_ < 0) {                                                                                 \
                n_++;                                                                                     \
            } else {                                                                                      \
                n_ += (t)->lines[k_];                                                                     \
            }                                                                                             \
        }                                                                                                 \
    } while (0)

unsigned int *dmgr_res_page_bonus(unsigned int *list, int x)
{
    DmgrResTab *t;
    int bx = x + 0x11;

    t = &dmgr_res->tabs[1];
    list = dmgr_res_page_frame(list, x, 0x48, 0);
    list = dmgr_res_draw_box(list, bx + 9, 0x2B, 0x177, 0xE, 0x50, 3);
    list = dmgr_res_draw_box(list, bx + 0x183, 0x2B, 0x2D, 0xE, 0x65, 0);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64((bx + 0x18F) * 0x40, 0xB00, (0x1E0 - (bx + 0x18F)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    list = dmgr_res_page_header(list, x, 0);
    DMGR_RES_PAGE_LIST(list, bx - 0x11, t, dmgr_res_bonus_row);

    return EhPckt_GuDisable(list, 2);
}

unsigned int *dmgr_res_bonus_row(unsigned int *list, int x, int y, int i)
{
    DmgrResTab *t = &dmgr_res->tabs[1];
    void *g;
    int h;
    int id;
    int n;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (i < 0) {
        h = 0xE;
    } else {
        h = t->lines[i] * 14 + (t->lines[i] - 1) * 2;
    }
    id = t->ids[i];
    list = dmgr_res_draw_box(list, x, y, 0x17A, h, 0x5F, 0);
    list = dmgr_res_draw_box(list, x + 0x17C, y, 0x2E, h, 0x62, 0);
    if (i < 0) {
        return list;
    }
    {
        YgFont_SetLinePitch(0x40);
        YgFont_SetSize(0xE, 0xE);
        YgFont_SetEhPckt(list);
        YgFont_SetDefaultColor(0xFF000000);
        YgFont_PrintBox64((x + 2) * 0x40, y << 6, 0x5D80, (h + 2) * 0x40,
                           YgSys_GetStrFromResource(dmgr_res_file(7), ((DmgrResItem *)dmgr_res_bonus_text)[id].text),
                           0xFFFFFFFF);
        y = y + h / 2 - 7;
        YgFont_SetDefaultColor(0xFF00FFFF);
        YgFont_SetSize(0xB, 0xB);
        YgFont_PrintLine64((x + 0x198) * 0x40, (y + 3) * 0x40, (0x1E0 - (x + 0x198)) * 0x40, dmgr_res_pt);
        list = YgFont_GetEhPckt();
        YgFont_SetSize(0xC, 0xD);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        n = dmgr_res->rec->bonus[id];
        if (n > 999) {
            n = 999;
        }
        list = dmgr_res_draw_number(list, (short)(x + 0x198), (short)(y + 1)
, n, 9, 3, 0);
        YgFont_SetLinePitch(0);
    }
    return list;
}

unsigned int *dmgr_res_page_records(unsigned int *list, int x)
{
    DmgrResTab *t;
    int bx = x + 0x11;

    t = &dmgr_res->tabs[2];
    list = dmgr_res_page_frame(list, x, 0x24, 0);
    list = dmgr_res_draw_box(list, bx + 9, 0x2B, 0x143, 0xE, 0x2C, 3);
    list = dmgr_res_draw_box(list, bx + 0x14E, 0x2B, 0x3A, 0xE, 0x3E, 0);
    list = dmgr_res_draw_box(list, bx + 0x18A, 0x2B, 0x26, 0xE, 0x41, 0);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_SetEhPckt(list);
    dmgr_res_text_fit(bx + EUV(0x14F, 0x14E), 0x2B, EUV(0x38, 0x3A), 0xE, 0xE, YgSys_GetStrFromResource(dmgr_res_file(7), 0xF2));
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLine64((bx + 0x193) * 0x40, 0xB00, (0x1E0 - (bx + 0x193)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    list = dmgr_res_page_header(list, x, 1);
    DMGR_RES_PAGE_LIST(list, bx - 0x11, t, dmgr_res_record_row);

    return EhPckt_GuDisable(list, 2);
}

unsigned short dmgr_res_colon[2] = { ':', 0 };
typedef struct DmgrResColon { unsigned short c[2]; } DmgrResColon;

unsigned int *dmgr_res_record_row(unsigned int *list, int x, int y, int i)
{
    DmgrResTab *t = &dmgr_res->tabs[2];
    void *g;
    int h;
    int id;
    int n;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (i < 0) {
        h = 0xE;
    } else {
        h = t->lines[i] * 14 + (t->lines[i] - 1) * 2;
    }
    id = t->ids[i];
    list = dmgr_res_draw_box(list, x, y, 0x146, h, 0x3B, 0);
    list = dmgr_res_draw_box(list, x + 0x148, y, 0x3A, h, 0x3E, 0);
    list = EhPckt_GuSpriteMode(list, 0xC, 0xC, 0xC, 0xC);
    list = EhPckt_GuDrawSprite(list, x + 0x14A, y + 1, 0, 0x3B, 0x1D, 0, 0);
    list = dmgr_res_draw_box(list, x + 0x184, y, 0x26, h, 0x3E, 0);
    if (i < 0) {
        return list;
    }
    YgFont_SetLinePitch(0x40);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintBox64((x + 2) * 0x40, y << 6, 0x5080, (h + 2) * 0x40,
                       YgSys_GetStrFromResource(dmgr_res_file(7), ((DmgrResItem *)dmgr_res_rec_text)[id].text),
                       0xFFFFFFFF);
    y = y + h / 2 - 7;
    YgFont_SetDefaultColor(0xFF00FFFF);
    YgFont_SetSize(0xB, 0xB);
    YgFont_PrintLine64((x + 0x198) * 0x40, (y + 3) * 0x40, (0x1E0 - (x + 0x198)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    YgFont_SetSize(0xC, 0xD);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    list = dmgr_res_draw_number(list, (short)(x + 0x198), (short)(y + 1), 20, 9, 3, 0);
    YgFont_SetLinePitch(0);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    n = dmgr_res->rec->rec[id];
    if (n > 999999999) {
        n = 999999999;
    }
    if (id == 0x25) {
        DmgrResColon colon = *(DmgrResColon *)dmgr_res_colon;

        YgFont_SetSize(0xB, 0xD);
        list = dmgr_res_draw_number(list, (short)(x + 0x180), (short)(y + 1), n % 60, 8, 2, 1);
        YgFont_SetEhPckt(list);
        YgFont_PrintLine64((x + 0x16B) * 0x40, y * 0x40, (0x1E0 - (x + 0x16B)) * 0x40, colon.c);
        list = YgFont_GetEhPckt();
        list = dmgr_res_draw_number(list, (short)(x + 0x168), (short)(y + 1), n / 60, 8, 2, 0);
    } else if (n > 99999) {

        YgFont_SetSize(6, 0xD);
        list = dmgr_res_draw_number(list, (short)(x + 0x182), (short)(y + 1), n, 5, 9, 0);
    } else {
        YgFont_SetSize(0xB, 0xD);
        list = dmgr_res_draw_number(list, (short)(x + 0x180), (short)(y + 1), n, 8, 5, 0);
    }
    return list;
}

unsigned int *dmgr_res_page_titles(unsigned int *list, int x)
{
    DmgrResTab *t;
    int bx = x + 0x11;

    t = &dmgr_res->tabs[3];
    list = dmgr_res_page_frame(list, x, 0x6C, 0);
    list = dmgr_res_draw_box(list, bx + 9, 0x2B, 0x17F, 0xE, 0x74, 3);
    list = dmgr_res_draw_box(list, bx + 0x18A, 0x2B, 0x26, 0xE, 0x89, 0);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    YgFont_PrintLine64((bx + 0x193) * 0x40, 0xB00, (0x1E0 - (bx + 0x193)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    list = dmgr_res_page_header(list, x, 2);
    DMGR_RES_PAGE_LIST(list, bx - 0x11, t, dmgr_res_title_row);

    return EhPckt_GuDisable(list, 2);
}

unsigned int *dmgr_res_title_row(unsigned int *list, int x, int y, int i)
{
    DmgrResTab *t = &dmgr_res->tabs[3];
    void *g;
    int h;
    int id;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (i < 0) {
        h = 0xE;
    } else {
        h = t->lines[i] * 14 + (t->lines[i] - 1) * 2;
    }
    id = t->ids[i];
    list = dmgr_res_draw_box(list, x, y, 0x182, h, 0x83, 0);
    list = dmgr_res_draw_box(list, x + 0x184, y, 0x26, h, 0x86, 0);
    if (i < 0) {
        return list;
    }
    {
        YgFont_SetLinePitch(0x40);

        YgFont_SetSize(0xE, 0xE);
        YgFont_SetEhPckt(list);
        YgFont_SetDefaultColor(0xFF000000);
        YgFont_PrintBox64((x + 2) * 0x40, y << 6, 0x5F80, (h + 2) * 0x40,
                           YgSys_GetStrFromResource(dmgr_res_file(7), ((DmgrResItem *)dmgr_res_title_text)[id].text),
                           0xFFFFFFFF);
        y = y + h / 2 - 7;
        YgFont_SetDefaultColor(0xFF00FFFF);
        YgFont_SetSize(0xB, 0xB);
        YgFont_PrintLine64((x + 0x198) * 0x40, (y + 3) * 0x40, (0x1E0 - (x + 0x198)) * 0x40, dmgr_res_pt);
        list = YgFont_GetEhPckt();
        YgFont_SetSize(0xC, 0xD);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        list = dmgr_res_draw_number(list, (short)(x + 0x198), (short)(y + 1)
, 30, 9, 2, 0);
        YgFont_SetLinePitch(0);
    }
    return list;
}

unsigned int *dmgr_res_draw_series(unsigned int *list)
{
    void *g;
    unsigned short side = 0;
    unsigned int other;
    unsigned short mine;
    int i;
    unsigned short r;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 10, 0x14, 10, 0x14);
    list = EhPckt_GuDrawSprite(list, 0x52, 0x4A, 0, 0, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, 0x185, 0x4A, 0, 0xD, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x14, 0x129, 0x14);
    list = EhPckt_GuDrawSprite(list, 0x5C, 0x4A, 0, 10, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 10, 0x12, 10, 0x12);
    list = EhPckt_GuDrawSprite(list, 0x52, 0xA9, 0, 0, 0x1D, 0, 0);
    list = EhPckt_GuDrawSprite(list, 0x185, 0xA9, 0, 0xD, 0x1D, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x12, 0x129, 0x12);
    list = EhPckt_GuDrawSprite(list, 0x5C, 0xA9, 0, 10, 0x1D, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 1, 4, 0x4B);
    list = EhPckt_GuDrawSprite(list, 0x52, 0x5E, 0, 0, 0x14, 0, 0);
    list = EhPckt_GuDrawSprite(list, 0x18B, 0x5E, 0, 0x13, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x135, 0x27);
    list = EhPckt_GuDrawSprite(list, 0x56, 0x5E, 0, 10, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x135, 0x1C);
    list = EhPckt_GuDrawSprite(list, 0x56, 0x8E, 0, 10, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 3, 9, 3, 9);
    list = EhPckt_GuDrawSprite(list, 0x56, 0x85, 0, 4, 0x14, 0, 0);
    list = EhPckt_GuDrawSprite(list, 0x188, 0x85, 0, 0x10, 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 9, 0x12F, 9);
    list = EhPckt_GuDrawSprite(list, 0x59, 0x85, 0, 7, 0x14, 0, 0);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_PrintLine64(0x1700, 0x1340, 0x6100, YgSys_GetStrFromResource(dmgr_res_file(7), 0xFD));
    YgFont_SetSize(0xE, 0xE);
    dmgr_res_text_fit(0xDC, 0x4D, 0x37, 0xE, 0xE, YgSys_GetStrFromResource(dmgr_res_file(7), 0xFE));
    YgFont_SetSize(0xE, 0xE);
    dmgr_res_text_fit(0x117, 0x4D, 0x37, 0xE, 0xE, YgSys_GetStrFromResource(dmgr_res_file(7), 0xFF));
    YgFont_SetSize(0xE, 0xE);
    dmgr_res_text_fit(0x152, 0x4D, 0x37, 0xE, 0xE, YgSys_GetStrFromResource(dmgr_res_file(7), 0x100));
    list = YgFont_GetEhPckt();
    if (YgSys_IsNetActive() != 0 && YgAdh_Game_GetMyTeam() != 0) {
        side = 1;
    }
    if (((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->partner_mode == 2) {
        other = (side + 1) & 1;
        list = dmgr_res_series_name(list, 0x57, 0x5F, 1, ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[other].name);
        list = dmgr_res_series_name(list, 0x57, 0x73, 1, ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[other + 2].name);
        list = dmgr_res_series_name(list, 0x57, 0x8E, 0, ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[side].name);
        list = dmgr_res_series_name(list, 0x57, 0xA2, 0, ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[side + 2].name);
    } else {
        list = dmgr_res_series_name(list, 0x57, 0x69, 1,
                                    ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[(side + 1) & 1].name);
        list = dmgr_res_series_name(list, 0x57, 0x98, 0, ((DmgrGameHdr *)YgSys_GetDuelSettingPtr())->slot[side].name);
    }
    for (i = 0; i < 3; i++) {
        r = ((DuelResults *)YgSys_GetDuelResultLatestPtr())->duels[i];
        mine = r;
        switch (r) {
        case 1:
            mine = 2;
            break;
        case 2:
            mine = 1;
            break;
        }
        list = dmgr_res_series_mark(list, 0xDC + i * 0x3B, 0x5F, mine);
        list = dmgr_res_series_mark(list, 0xDC + i * 0x3B, 0x8E, r);
    }
    return list;
}

unsigned int *dmgr_res_page_frame(unsigned int *list, int x, int u, int v)
{
    void *g;
    int l;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    l = x + 0x11;
    list = EhPckt_GuSpriteMode(list, 9, 0x14, 9, 0x14);
    list = EhPckt_GuDrawSprite(list, l, 0x28, 0, u, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0xD, 0x14, 0xD, 0x14);
    list = EhPckt_GuDrawSprite(list, l + 0x1B2, 0x28, 0, u + 10, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x14, 0x1AB, 0x14);
    list = EhPckt_GuDrawSprite(list, l + 0x9, 0x28, 0, u + 0xB, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 7, 0x1A, 7, 0x1A);
    list = EhPckt_GuDrawSprite(list, l, 0xDD, 0, u, v + 0x15, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0xE, 0x1A, 0xE, 0x1A);
    list = EhPckt_GuDrawSprite(list, l + 0x1B1, 0xDD, 0, u + 9, v + 0x15, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x1A, 0x1AA, 0x1A);
    list = EhPckt_GuDrawSprite(list, l + 0x7, 0xDD, 0, u + 7, v + 0x15, 0, 0);
    list = EhPckt_GuSpriteMode(list, 7, 1, 7, 0xA1);
    list = EhPckt_GuDrawSprite(list, l, 0x3C, 0, u, v + 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0xD, 1, 0xD, 0xA1);
    list = EhPckt_GuDrawSprite(list, l + 0x1B2, 0x3C, 0, u + 10, v + 0x14, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 2, 2, 2);
    list = EhPckt_GuDrawSprite(list, l + 0x4, 0x3B, 0, u + 0x17, v + 0x11, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x4, 0xDB, 0, u + 0x17, v + 0x1B, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x1B0, 0x3B, 0, u + 8, v + 0x1E, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x1B0, 0x3B, 0, u + 0x21, v + 0x11, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x1B0, 0xDB, 0, u + 8, v + 0x1E, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x1B0, 0xDB, 0, u + 0x21, v + 0x1B, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 2, 0x1AA, 2);
    list = EhPckt_GuDrawSprite(list, l + 0x6, 0x3B, 0, u + 0x19, v + 0x11, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x6, 0xDB, 0, u + 0x19, v + 0x11, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 1, 2, 0x9E);
    list = EhPckt_GuDrawSprite(list, l + 0x4, 0x3D, 0, u + 0x17, v + 0x13, 0, 0);
    list = EhPckt_GuDrawSprite(list, l + 0x1B0, 0x3D, 0, u + 0x17, v + 0x13, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x1AA, 0x9E);
    list = EhPckt_GuDrawSprite(list, l + 0x6, 0x3D, 0, u + 0x19, v + 0x13, 0, 0);
    return dmgr_res_draw_box(list, l + 0x179, 0xE4, 0x37, 0xE, u + 0x1A, v);
}

unsigned short dmgr_res_head_text[3] = { 0xF3, 0xF4, 0xF5 };

short dmgr_res_bob2[4] = { 0, 1, 2, 1 };

unsigned int *dmgr_res_page_header(unsigned int *list, int x, int page)
{
    DmgrResTab *t = &dmgr_res->tabs[page + 1];
    int x2 = x + 0x11;
    int tw;
    int tx;
    void *s;
#if VERSION >= VERSION_EU
    int pos;
    int rows;
    int i;
#endif

    YgFont_SetSize(0xE, 0xE);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);

    s = YgSys_GetStrFromResource(dmgr_res_file(7), 2);
    tw = (0x1E0 - (x2 + 9)) * 0x40;
    tx = (x2 + 9) * 0x40;
    YgFont_PrintLine64(tx, 0xAC0, tw, s);
    YgFont_PrintLine64(tx, 0x3940, tw, YgSys_GetStrFromResource(dmgr_res_file(7), dmgr_res_head_text[page]));
    YgFont_SetDefaultColor(0xFF00FFFF);
    YgFont_SetSize(0xB, 0xB);
    YgFont_PrintLine64((x2 + 0x19E) * 0x40, 0x39C0, (0x1E0 - (x2 + 0x19E)) * 0x40, dmgr_res_pt);
    list = YgFont_GetEhPckt();
    YgFont_SetSize(0xC, 0xD);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    list = dmgr_res_draw_number(list, (short)(x2 + 0x19E), 0xE5, dmgr_res->total[page], 9, 5, 0);
#if VERSION >= VERSION_EU
    /* in text lines: an entry can take more than one */
    pos = 0;
    rows = 0;
    for (i = 0; i < t->count; i++) {
        rows += t->lines[i];
        if (t->scroll > i) {
            pos += t->lines[i];
        }
    }
    list = dmgr_res_draw_scrollbar(list, x2 + 0x1B4, 0x45, 0x8E, pos, 10, rows);
#else
    list = dmgr_res_draw_scrollbar(list, x2 + 0x1B4, 0x45, 0x8E, t->scroll, 10, t->count);
#endif
    if (x == 0) {
        DmgrBob bob = *(DmgrBob *)dmgr_res_bob2;

        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuSpriteMode(list, 0xF, 0x17, 0xF, 0x17);
        list = EhPckt_GuDrawSprite(list, (unsigned short)(bob.v[*(unsigned int *)EhGe_GetInfo() >> 2 & 2] + 1), 0x84, 0, 0x90, 0x18, 0, 0);
        list = EhPckt_GuDrawSprite(list, (unsigned short)(0x1D2 - bob.v[*(unsigned int *)EhGe_GetInfo() >> 2 & 2]), 0x84, 0, 0x9F, 0x18, 0, 0);
    }
    return list;
}

unsigned int *dmgr_res_draw_box(unsigned int *list, int x, int y, int w, int h, int u, int v)
{
    int b;
    int r;


    if (h == 0xE) {
        list = EhPckt_GuSpriteMode(list, 1, 0xE, 1, 0xE);
        list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + w - 1, y, 0, u + 2, v, 0, 0);
        list = EhPckt_GuSpriteMode(list, 1, 0xE, w - 2, 0xE);
        return EhPckt_GuDrawSprite(list, x + 1, y, 0, u + 1, v, 0, 0);
    }
    list = EhPckt_GuSpriteMode(list, 2, 2, 2, 2);
    list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
    r = x + w - 2;
    list = EhPckt_GuDrawSprite(list, r, y, 0, u + 1, v, 0, 0);
    b = y + h - 2;
    list = EhPckt_GuDrawSprite(list, x, b, 0, u, v + 0xC, 0, 0);
    list = EhPckt_GuDrawSprite(list, r, b, 0, u + 1, v + 0xC, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 2, w - 4, 2);
    list = EhPckt_GuDrawSprite(list, x + 2, y, 0, u + 1, v, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 2, b, 0, u + 1, v + 0xC, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 1, 2, h - 4);
    list = EhPckt_GuDrawSprite(list, x, y + 2, 0, u, v + 1, 0, 0);
    list = EhPckt_GuDrawSprite(list, r, y + 2, 0, u + 1, v + 1, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, w - 4, h - 4);
    return EhPckt_GuDrawSprite(list, x + 2, y + 2, 0, u + 1, v + 1, 0, 0);
}

unsigned short dmgr_res_digit[2] = { '0', 0 };
typedef struct DmgrResDigit { unsigned short c[2]; } DmgrResDigit;

unsigned int *dmgr_res_draw_number(unsigned int *list, short x0, short y, int n, unsigned short step,
                                   unsigned short digits, int pad)
{
    unsigned short x = x0;   /* callers pass a short, the body works on it unsigned */
    DmgrResDigit ch = *(DmgrResDigit *)dmgr_res_digit;
    int neg = 0;
    int i;

    if (n < 0) {
        n = -n;
        neg = 1;
    }
    YgFont_SetEhPckt(list);
    for (i = digits - 1; i >= 0; i--) {
        x -= step;
        ch.c[0] = n % 10 + '0';
        YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) * 0x40, ch.c);
        n /= 10;
        if (pad == 0 && n == 0) {
            break;
        }
    }
    if (neg) {
        x -= (unsigned short)(step + 2);
        ch.c[0] = 0xFF0D;
        YgFont_PrintLine64(x << 6, y << 6, (0x1E0 - x) * 0x40, ch.c);
    }
    return YgFont_GetEhPckt();
}

unsigned int *dmgr_res_draw_arrow(unsigned int *list, int x, int y, unsigned char down, unsigned int period, int blink,
                                  int on, unsigned int frame, void *gim)
{
    unsigned int half = period >> 1;
    int v;
    float a;

    if (down == 1) {
        v = 8;
    } else {
        v = 0;
    }
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuTexFilter(list, 0, 0);
    if (on != 0) {
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuSpriteMode(list, 8, 8, 8, 8);
        list = EhPckt_GuDrawSprite(list, x, y, 0, 0xEE, v + 0x30, 0, 0);
    }
    if (blink == 0) {
        return list;
    }
    {
        frame %= period;
        if (frame < half) {
            a = (float)frame / (float)half;
        } else {
            a = (float)(period - frame) / (float)half;
        }
        if (a < 0.0f) {
            a = 0.0f;
        }
        if (a > 1.0f) {
            a = 1.0f;
        }
        list = EhPckt_GuAmbientColor(list, (unsigned int)(a * 255.0f) << 24 | 0xFFFFFF);
        list = EhPckt_GuSpriteMode(list, 8, 8, 8, 8);
        list = EhPckt_GuDrawSprite(list, x, y, 0, 0xEE, v, 0, 0);
    }
    return list;
}

unsigned int *dmgr_res_draw_scrollbar(unsigned int *list, int x, int y, int h, int pos, int rows, int count)
{
    int track = h - 2;
    void *g = dmgr_res_file(5);
    int len;
    int period_up;
    int period_down;

    if (g == 0) {
        return list;
    }
    if (count <= rows) {
        len = track;
        track = 0;
    } else {
        len = ALLEGREX_MAX(rows * track / count, 10);
        track = ALLEGREX_MIN(ALLEGREX_MAX(pos * (track - len) / (count - rows), 0), h - 2 - len);
    }
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuSpriteMode(list, 8, 5, 8, 5);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xF7, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y + h - 5, 0, 0xF7, 0xF, 0, 0);
    list = EhPckt_GuSpriteMode(list, 8, 5, 8, h - 10);
    list = EhPckt_GuDrawSprite(list, x, y + 5, 0, 0xF7, 5, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 5, 4, 5);
    list = EhPckt_GuDrawSprite(list, x + 2, y + track + 2, 0, 0xF7, 0x28, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 2, len + (y + track - 3), 0, 0xF7, 0x37, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 5, 4, len - 10);
    list = EhPckt_GuDrawSprite(list, x + 2, y + track + 7, 0, 0xF7, 0x2D, 0, 0);
    period_up = ((unsigned int *)EhGe_GetInfo())[1];
    list = dmgr_res_draw_arrow(list, x, y - 7, 0, period_up, pos > 0, 1, *(unsigned int *)EhGe_GetInfo(), g);
    period_down = ((unsigned int *)EhGe_GetInfo())[1];
    return dmgr_res_draw_arrow(list, x, y + h + 2, 1, period_down, pos < count - rows, 1,
                               *(unsigned int *)EhGe_GetInfo(), g);
}

void dmgr_res_text_fit(int x, int y, int w, int sw, int sh, void *text)
{
    unsigned char h = sh;

    YgFont_SetSize(sw, h);
    YgFont_SetSize((int)YgFont_GetFontSizeFit64(w << 6, text), h);
    w -= (YgFont_GetStrWidth(text) >> 6) + 1;
    x += w / 2;
    YgFont_PrintLine64(x * 0x40, y << 6, (0x1E0 - x) * 0x40, text);
}

unsigned int *dmgr_res_series_name(unsigned int *list, int x, int y, int partner, void *name)
{
    void *g;
    int u;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 3, 0x12, 3, 0x12);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xD8, 0, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x7F, y, 0, 0xE1, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x12, 0x7C, 0x12);
    list = EhPckt_GuDrawSprite(list, x + 3, y, 0, 0xDB, 0, 0, 0);
    if (partner != 0) {
        u = 0xAD;
    } else {
        u = 0xA2;
    }
    list = EhPckt_GuSpriteMode(list, 0xB, 0x11, 0xB, 0x11);
    list = EhPckt_GuDrawSprite(list, x + 4, y + 1, 0, u, 0x2F, 0, 0);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetEhPckt(list);
    YgFont_PrintLineFit64((x + 0x11) * 0x40, (y + 3) * 0x40, 0x1BC0, name);
    return YgFont_GetEhPckt();
}

unsigned int *dmgr_res_series_mark(unsigned int *list, int x, int y, unsigned short result)
{
    void *g;
    int u;
    int u2;

    g = dmgr_res_file(5);
    if (g == 0) {
        return list;
    }
    list = EhGimPckt_SetTextureSimple(list, g);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 2, 2, 2);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x17, 0x1C, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x35, y, 0, 0x18, 0x1C, 0, 0);
    list = EhPckt_GuDrawSprite(list, x, y + 0x24, 0, 0x17, 0x1D, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x35, y + 0x24, 0, 0x18, 0x1D, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 2, 0x33, 2);
    list = EhPckt_GuDrawSprite(list, x + 2, y, 0, 0x18, 0x1C, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 2, y + 0x24, 0, 0x18, 0x1D, 0, 0);
    list = EhPckt_GuSpriteMode(list, 2, 1, 2, 0x22);
    list = EhPckt_GuDrawSprite(list, x, y + 2, 0, 0x17, 0x1D, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0x35, y + 2, 0, 0x18, 0x1D, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0x33, 0x22);
    list = EhPckt_GuDrawSprite(list, x + 2, y + 2, 0, 0x18, 0x1D, 0, 0);
    switch (result) {
    case 1:
        u = 0x90;
        u2 = 0;
        break;
    case 2:
        u = 0xA8;
        u2 = 0x6C;
        break;
    case 3:
        u = 0xC0;
        u2 = 0x36;
        break;
    default:
        return list;
    }
    list = EhPckt_GuSpriteMode(list, 0x18, 0x18, 0x18, 0x18);
    list = EhPckt_GuDrawSprite(list, x + 0xF, y, 0, u, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x36, 0x10, 0x36, 0x10);
    return EhPckt_GuDrawSprite(list, x + EUV(0, 1), y + 0x16, 0, u2, 0x2F, 0, 0);
}
