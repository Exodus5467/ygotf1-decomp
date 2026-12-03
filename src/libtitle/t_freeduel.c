// @range 0x08813AC4-0x0881494C
// @rodata 0x0882AF38-0x0882AF94
/* Free duel setup (state 3 and its sub-screens): the player list, the deck list, the options panel. */
#include "libtitle.h"
#include "region.h"

/* layout checks (check_file masks relocated offsets) */
#if VERSION != VERSION_US
#define TFD_AT(t, f, off) typedef char t##_##f##_at[1] /* non-US: layout checked by the byte compare */
#else
#define TFD_AT(t, f, off) typedef char t##_##f##_at[(int)&((t *)0)->f == (off) ? 1 : -1]
#endif
TFD_AT(Title, duel, 0x974);
TFD_AT(TDuelCfg, list, 0x8);
TFD_AT(TDuelCfg, opts, 0xEB4);
TFD_AT(TDuelCfg, host, 0xEC4);
TFD_AT(TDuelCfg, uf00, 0xF00);
TFD_AT(TDuelCfg, send, 0xF68);
TFD_AT(TDuelCfg, anim, 0x1178);
TFD_AT(TDuelCfg, tail, 0x1180);
TFD_AT(TFdList, deck, 0x94);
TFD_AT(TFdList, imps, 0x514);
TFD_AT(TFdList, pkt, 0x978);
TFD_AT(TFdList, recv, 0xA80);
TFD_AT(TFdTail, decks, 0xFF0);
TFD_AT(TFdDeck, type, 0x74);

unsigned short *YgSys_GetChrNameFromID(int set, int id);
void *tfd_icon_setup(void *list, MenuWidget *w, int x, int y, int cw, int ch);
int tfd_evt_handler(int a, int b);
#ifdef __MWERKS__
void tfd_comm_machine(int a, int b);
#else
int tfd_comm_machine(void);
#define tfd_comm_machine(a, b) tfd_comm_machine() /* port: the definition takes no argument */
#endif
void tfd_show_msgbox(MenuWidget *w, int msg);
void text_ext_reset(void);
unsigned short *YgSys_GetUserName(void);
unsigned short *YgSys_wcsncpy(unsigned short *dst, const unsigned short *src, int n);
void YgAdh_Child_Cancel(void);
void YgAdh_Term(void);
void YgAdh_Lobby_GetGroupList(TFdImpList *out);
void YgAdh_Lobby_CreateGroup(TFdImp *me);
void YgAdh_Lobby_EnterGroup(int i, TFdScanEnt *me);
int YgAdh_Lobby_EnterGroup2(int i, void *me);
void YgAdh_Parent_GetMemberList(TFdScan *out);
void YgAdh_Parent_LockOnMember(int i);
void YgAdh_Parent_EnterGameGroup(void);
void YgAdh_Child_GetMemberList(TFdScan *out);
void YgAdh_Child_GetParentInfo(TFdImp *out);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
int YgAdh_Game_GetMyID(void);
void YgAdh_Game_Send(TFdPacket *p);
void tfd_entry_update(void);
void YgAdh_Init(void);
int YgAdh_GetState(void);
void YgAdh_ChangeState(int s);
void tfd_vscpu_update(void);
void tfd_cursor_update(void);
void tfd_regulation_update(void);
void tfd_duelist_update(void);
void tfd_adhoctop_update(void);
void tfd_pass_init(void);
void tfd_pass_setup_init(void);
void tfd_pass_join_init(void);
void tfd_pass_select_init(void);
void tfd_lobby_update(void);
void tfd_net_event_handler(void);
void tfd_vscpu_entry_update(void);

void tfd_clear(void)
{
    memset(&title.duel.list, 0, sizeof(TFdList));
}

int tfd_populate_import(int mode)
{
    TFdList *const l = &title.duel.list;
    TFdImpList *ip = &l->imps;
    TFdImp *e;
    TFdSeat *s;
    int i;

    if (mode == TSUB(4)) {
        for (i = 0; i < 9; i++) {
            s = &l->seat[i];
            e = &ip->e[i];
            l->seat[i].side = e->side;
            l->seat[i].kind = e->kind;
            l->seat[i].b5 = e->b5;
            l->seat[i].b6 = e->b6;
            l->seat[i].lo = e->lo;
            l->seat[i].hi = e->hi;
            l->seat[i].name = e->name;
            l->seat[i].st = 1;
            if (e->kind == 1) {
                s->card = e->card;
                s->card_name = CARD_GetCardName(s->card);
            }
            if (s->side != 0)
                l->n++;
        }
        if (l->n < 5)
            l->n = 5;
    } else {
        int n;
        l->n = 9;
        n = l->n;
        for (i = 0; i < n; i++)
            l->seat[i].name = YgSys_GetChrNameFromID(0, i + 1);
    }
    return 1;
}

void tfd_populate_config(TFdScan *src)
{
    TFdList *const l = &title.duel.list;
    TFdScanEnt *d;
    int i;

    memset(l->deck, 0, sizeof(l->deck));
    l->n = 9;
    for (i = 0; i < 9; i++) {
        d = &src->e[i];
        l->deck[i].on = d->valid;
        l->deck[i].name = d->name;
        l->deck[i].kind = d->joined;
    }
}

void tfd_memset_big(void *p)
{
    memset(p, 0, (int)&((TDuelCfg *)0)->tail);
}

void tfd_config_init(int state, int sub)
{
    TPanel *const p = &title.panel;
    MenuWidget *w = &p->mw;
    TBox *b = &p->box;
    TDuelCfg *d = &title.duel;
    MenuItemDef *def = &w->def;

    title.state = state;
    title.sub = sub;
    title.step = 0;
    title.step2 = 0;
    title.frame = 0;
    title.u86c = 0;
    title.u86d = 2;
    title.color0 = 0xFFFFFFFF;
    title.color1 = 0xFFFFFFFF;
    d->anim = 0;
    tpanel_init(p, title.heap);
    p->f0 = 0;
    p->n = 1;
    b->x = 4;
    def->x = 4;
    b->y = 52;
    def->y = 52;
    b->w = 305;
    b->h = 42;
    def->h = 42;
    w->item_h = b->h + 1;
    def->color = 0xFFFFFF;
    w->count = 20;
    w->rows = 5;
    w->draw_cursor = (MenuDrawCursorFn)tfd_icon_setup;
    def->pad_l = 0;
    def->pad_r = 0;
    def->pad_t = 0;
    def->pad_b = 0;
    w->item_w = 305 - (def->pad_l + def->pad_r);
    w->item_y = 0;
    def->w = 305;
    w->cursor_w = w->item_w;
    w->cursor_h = b->y - 8 - w->item_y * 2;
    b->count = w->count;
    b->n = w->rows;
    w->draw_cursor_post = 0;
    w->item_x = 0;
    b->text = 0;
    b->draw = 0;
    tpartner_init(title.heap, title_pack(), 5);
    memset(d->uf00, 0, sizeof(d->uf00));
    memset(d->uf4c, 0, sizeof(d->uf4c));
}

void tfd_update(void)
{
    Title *t = &title;
    TDuelCfg *d = &title.duel;

    if (t->sub < TSUB(22)) {
        if (t->sub >= TSUB(3)) {
            if (!tfd_evt_handler(0, 0))
                t->busy = 1;
            else
                t->busy = 0;
        }
        if (!t->busy) {
            switch (t->sub) {
#if VERSION >= VERSION_US
            case 0:
                tfd_entry_update();
                break;
#endif
            case TSUB(1):
            case TSUB(2):
                YgAdh_Init();
                t->sub = TSUB(3);
                break;
            case TSUB(4):
                tfd_vscpu_update();
                break;
            case TSUB(5):
                tfd_cursor_update();
                break;
            case TSUB(6):
            case TSUB(7):
                tfd_regulation_update();
                break;
            case TSUB(8):
                tfd_duelist_update();
                break;
            case TSUB(9):
                tfd_adhoctop_update();
                break;
            case TSUB(10):
                tfd_pass_init();
                break;
            case TSUB(11):
                tfd_pass_setup_init();
                break;
            case TSUB(12):
                tfd_pass_join_init();
                break;
            case TSUB(13):
                tfd_pass_select_init();
                break;
            case TSUB(14):
                tfd_lobby_update();
                break;
            case TSUB(15):
                tfd_net_event_handler();
                break;
            case TSUB(16):
            case TSUB(17):
            case TSUB(18):
            case TSUB(19):
                tfd_vscpu_entry_update();
                break;
            case TSUB(20):
                if (t->b3038_5)
                    break;
                t->sub = TSUB(21);
            case TSUB(21):
                tpartner_free();
                title_module_stop();
                tdl_ext_free(0);
                title_goto_fade(1, 9, 7);
                t->sub = TSUB(22);
                break;
            case TSUB(22):
                break;
            }
        }
    }
    t->prev_sub = t->sub;
    d->blink++;
    if (d->blink >= 30)
        d->blink = 0;
}

/* the host entries are indexed by byte offset in the original (pointer first in the address sum) */
#define TFD_HOST(l, i) ((TFdImp *)((char *)(l) + (i) * sizeof(TFdImp) + 4))

int tfd_evt_handler(int a, int b)
{
    TFdImp me;
    TFdScanEnt se;
    struct {
        unsigned short tag;
        unsigned short pad;
        unsigned short name[EUV(0x18, 0x19)];
    } jt;
    int r;
    Title *t = &title;
    TDuelCfg *d = &title.duel;
    TFdList *l = &d->list;
    TFdImpList *imps = &l->imps;
    TFdScan *scan = &l->scan;
    TDuelOpts *o = &d->opts;
    TBox *box = &title.panel.box;
    MenuWidget *win = &title.win[1];
    int m;

    r = 1;
    if (a == 8)
        YgAdh_ChangeState(11);
    if (a == 9)
        YgAdh_Child_Cancel();
    switch (YgAdh_GetState()) {
    case 10:
        return 0;
    case -1:
        YgAdh_Term();
        d->anim = 0;
        t->sub = TSUB(20);
        break;
    case 0:
        if (t->sub == TSUB(3))
            YgAdh_ChangeState(4);
        else if (t->sub == TSUB(20))
            YgAdh_Term();
        break;
    case 5:
        break;
    case 11:
        if (a == 2) {
            YgAdh_ChangeState(0x21);
        } else if (a == 0) {
            title.duel.list.n = imps->n;
            switch (t->sub) {
            case TSUB(3):
                t->sub = TSUB(4);
                break;
            case TSUB(20):
                YgAdh_ChangeState(0x13);
                break;
            }
            YgAdh_Lobby_GetGroupList(imps);
            tfd_populate_import(TSUB(4));
        } else if (a == 3) {
            me.kind = o->kind;
            me.b5 = o->tag;
            me.b6 = o->swap;
            me.lo = o->lp;
            me.hi = o->time;
            YgSys_wcsncpy(me.name, o->name, 15);
            YgAdh_Lobby_CreateGroup(&me);
        } else if (a == 4) {
            if (TFD_HOST(imps, box->pos)->side) {
                YgSys_wcsncpy(se.name, YgSys_GetUserName(), 15);
                YgAdh_Lobby_EnterGroup(box->pos, &se);
            }
        } else if (a == 5) {
            if (TFD_HOST(imps, box->pos)->side) {
                jt.tag = b;
                YgSys_wcsncpy(jt.name, YgSys_GetUserName(), 15);
                r = YgAdh_Lobby_EnterGroup2(box->pos, &jt);
            }
        }
        break;
    case 0x1E:
        if (a == 0) {
            YgAdh_Parent_GetMemberList(scan);
            tfd_populate_config(scan);
            if (t->sub == TSUB(3))
                YgAdh_ChangeState(0x13);
        } else if (a == 6) {
            YgAdh_Parent_LockOnMember(b);
            tfd_populate_config(scan);
        } else if (a == 7) {
            YgAdh_Parent_EnterGameGroup();
        }
        break;
    case 0x15:
        if (t->sub == TSUB(4) && t->step == 12) {
            t->step = 0x1D;
        } else if (t->sub == TSUB(7)) {
            YgAdh_Child_GetParentInfo(&d->host);
            o->name = d->host.name;
            o->kind = d->host.kind;
            o->tag = d->host.b5;
            o->swap = d->host.b6;
            o->lp = d->host.lo;
            o->time = d->host.hi;
            if (a == 2)
                YgAdh_Child_Cancel();
        } else {
            YgAdh_Child_GetMemberList(scan);
            if (a == 2)
                YgAdh_Child_Cancel();
        }
        break;
    case 14:
    case 15:
    case 16:
    case 17:
        switch (t->step) {
        case 11:
        case 12:
            t->step = 20;
            m = EUV(0x72, 0x73);
            YgSys_SndPlaySE(0x621A);
            if (t->next_sub == TSUB(0x13))
                m = EUV(0x77, 0x78);
            tfd_show_msgbox(win, m);
            break;
        case 20:
            break;
        case 0x16:
            YgAdh_ChangeState(11);
            switch (t->sub) {
            case TSUB(4):
                t->step = 11;
                break;
            case TSUB(5):
            case TSUB(7):
                t->step = 0x1B;
                break;
            }
            break;
        }
        break;
    case 0x23:
        if (t->step == 0x16) {
            YgAdh_ChangeState(0x13);
            t->step = 0x1B;
        } else if (t->step != 20) {
            t->step = 20;
            YgSys_SndPlaySE(0x621A);
            tfd_show_msgbox(win, EUV(0x73, 0x74));
        }
        break;
    case 8:
        d->u005 = 0;
        if (d->u001 && t->step == 11) {
            t->step = 0x1D;
            if (!o->tag)
                t->next_sub = TSUB(8);
            else
                t->next_sub = TSUB(9);
            text_ext_reset();
        }
        break;
    case 0x1F:
        switch (t->sub) {
        case TSUB(6):
            if (t->step == 0x1C)
                t->step = 0x1D;
            break;
        default:
            if (t->step == 0)
                t->step++;
            tfd_comm_machine(a, b);
            if (a == 2)
                YgAdh_ChangeState(0x21);
            break;
        }
        break;
    case 7:
        break;
    case 9:
        break;
    default:
        if (a == 2)
            YgAdh_ChangeState(0x21);
        break;
    }
    return r;
}

unsigned short *tfd_partner_by_type(short who, short kind, int i)
{
    TFdTail *q = &title.duel.tail;
    TExtList *e = &q->ext;
    SaveRec *r;

    if (kind == 0) {
        if (i == 0) {
            YgSys_GetDeckName(e->deckname);
            return e->deckname;
        }
        r = YgSys_GetUserRecipePtr((short)i - 1);
        if (r->used != 0)
            return r->name;
    } else if (kind == 1) {
        return YgSys_Recipe_GetNameFromID((short)i);
    } else if (kind == 2) {
        if (who == 1)
            return q->decks[0].name;
        return q->decks[1].name;
    }
    return 0;
}
