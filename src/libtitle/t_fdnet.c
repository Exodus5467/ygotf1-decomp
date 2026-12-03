// @range 0x0881494C-0x088162CC
// @rodata 0x0882AF94-0x0882AFD8
/* Free duel over ad hoc: the player entries exchanged with the other machines. */
#include "libtitle.h"

unsigned short *tfd_partner_by_type();
unsigned short *YgSys_GetChrNameFromID(int set, int id);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
unsigned short *YgSys_wcsncpy(unsigned short *dst, const unsigned short *src, int n);
int YgAdh_Game_GetMyID(void);
void YgAdh_Game_Send(TFdPacket *p);
TFdPacket *YgAdh_Game_GetRcvPtr(int i);
int YgAdh_Game_GetMemberTotal(void);
int YgAdh_Game_GetMyState(void);
int tfd_get_seat(int i);
void tpt_set_name(short i, int kind, int type2, int src, int deck, void *name);
void tpt_set_all(short i, int kind, int type2, int src, int deck, void *name, void *deckname);
unsigned short *YgSys_GetUserName(void);
int YgAdh_Game_IsSync(int a, int b, int c);
int YgAdh_Game_GetMyStep(void);
int YgAdh_Game_GetParentStep(void);
void tfd_import_populate(TFdPacket *p);
int tfd_all_ready(TFdPacket *p);
int title_lp_level(int x);
void tfd_chr_copy_draw(RecipeData *dst, TFdDeck *src);
void YgAdh_Game_ReqTrans128(void *buf, void *src, int size);
int YgAdh_Game_ActTrans128(void);

void tfd_pt_send_packet(TFdPacket *pk, short who, short type, short type2, short kind, short deck, short side)
{
    TDuelCfg *d = &title.duel;
    TFdList *l = &d->list;
    TFdDeck *peer = &l->deck[d->u001];
    TFdDeck *own = &l->deck[d->u004];
    unsigned short *name;
    unsigned short otype;
    unsigned short ou76;
    unsigned short odk;
    unsigned short odeck;

    memset(pk, 0, sizeof(TFdPacket));
    pk->kind = 2;
    pk->ver = 2;
    pk->b2 = 0;
    if (who == YgAdh_Game_GetMyID()) {
        otype = own->type;
        ou76 = own->u76;
        odk = own->dk;
        odeck = own->deck;
        name = tfd_partner_by_type(type, kind, deck);
        if (name != 0) {
            YgSys_wcsncpy(pk->name, name, 0x18);
#if VERSION >= VERSION_US
            memset(&pk->name[0x17], 0, 2);
#endif
        }
        YgSys_wcsncpy(&pk->w38, (unsigned short *)&side, 1);
        YgSys_wcsncpy(&pk->w3a, &otype, 1);
        YgSys_wcsncpy(&pk->w3c, &ou76, 1);
        YgSys_wcsncpy(&pk->w3e, &odk, 1);
        YgSys_wcsncpy(&pk->w40, &odeck, 1);
        YgSys_wcsncpy(pk->name2, own->deckname, 0x18);
#if VERSION >= VERSION_US
        memset(&pk->name2[0x17], 0, 2);
#endif
    } else {
        name = tfd_partner_by_type((short)peer->type, peer->dk, (short)peer->deck);
        YgSys_wcsncpy(&pk->w38, (unsigned short *)&side, 1);
        if (name != 0) {
            YgSys_wcsncpy(pk->name, name, 0x18);
#if VERSION >= VERSION_US
            memset(&pk->name[0x17], 0, 2);
#endif
        }
        if (kind != 1 && (name = tfd_partner_by_type(type, kind, deck)) != 0) {
            YgSys_wcsncpy(pk->name2, name, 0x18);
#if VERSION >= VERSION_US
            memset(&pk->name2[0x17], 0, 2);
#endif
        }
        YgSys_wcsncpy(&pk->w3a, (unsigned short *)&type, 1);
        YgSys_wcsncpy(&pk->w3c, (unsigned short *)&type2, 1);
        YgSys_wcsncpy(&pk->w3e, (unsigned short *)&kind, 1);
        YgSys_wcsncpy(&pk->w40, (unsigned short *)&deck, 1);
    }
    YgAdh_Game_Send(pk);
}

void tfd_pt_recv_packet(void)
{
    TDuelCfg *d = &title.duel;
    TFdList *l = &d->list;
    Title *t = &title;
    short type;
    short type2;
    short kind;
    short deck;
    short side;
    int i;
    int skip;
    TFdPacket *pk;
    TFdDeck *dk;
    int seat;
    unsigned short *name;

    type = 0;
    type2 = 0;
    kind = 0;
    deck = 0;
    side = 0;
    skip = 0;
    if (d->opts.tag == 1) {
        switch (t->step) {
        case 11:
            if (t->step2 == 0)
                skip = 1;
            break;
        case 14:
            skip = 1;
            break;
        case 15:
            if (YgAdh_Game_GetMyState() != 2)
                skip = 1;
            break;
        default:
            if (t->step < 11)
                skip = 1;
            break;
        }
    }
    for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++) {
        if (!skip || (skip && i != YgAdh_Game_GetMyID())) {
            pk = YgAdh_Game_GetRcvPtr(i);
            dk = &l->deck[i];
            if (pk->kind == 2) {
                YgSys_wcsncpy((unsigned short *)&side, &pk->w38, 1);
                dk->side = side;
                dk->type = 1;
                dk->u76 = i;
                seat = tfd_get_seat(i);
                YgSys_wcsncpy(dk->deckname, pk->name, 0x18);
                tpt_set_all(seat, 1, i, 3, -1, dk->nick, dk->deckname);
                YgSys_wcsncpy((unsigned short *)&type, &pk->w3a, 1);
                if (type != 0 && i < 2) {
                    dk = &l->deck[i + 2];
                    name = 0;
                    YgSys_wcsncpy((unsigned short *)&type2, &pk->w3c, 1);
                    YgSys_wcsncpy((unsigned short *)&kind, &pk->w3e, 1);
                    YgSys_wcsncpy((unsigned short *)&deck, &pk->w40, 1);
                    if (kind == 0 || kind == 2) {
                        YgSys_wcsncpy(dk->deckname, pk->name2, 0x18);
                        name = dk->deckname;
                    }
                    dk->side = (side + 2) % 4;
                    dk->type = type;
                    dk->u76 = type2;
                    dk->dk = kind;
                    dk->deck = deck;
                    seat = (seat + 2) % 4;
                    if (kind == 0 || kind == 2)
                        kind = 3;
                    if (kind == 3)
                        tpt_set_all(seat, type, type2, kind, deck, 0, name);
                    else
                        tpt_set_name(seat, type, type2, kind, deck, 0);
                }
            }
        }
    }
}

int tfd_comm_machine(void)
{
    Title *t = &title;
    TDuelCfg *d = &title.duel;
    TFdList *l = &d->list;
    TDuelOpts *o = &d->opts;
    TFdPacket *pk = &l->pkt;
    TFdDeck *e;
    int i;
    int n;

    EhPad_Get();
    d->u001 = YgAdh_Game_GetMyID();
    title.duel.list.n = YgAdh_Game_GetMemberTotal();
    switch (d->u005) {
    case 0:
        memset(pk, 0, sizeof(TFdPacket));
        pk->kind = 1;
        pk->ver = 1;
        pk->b2 = 0;
        YgSys_wcsncpy(pk->name, YgSys_GetUserName(), 15);
        YgAdh_Game_Send(pk);
        d->u005++;
        break;
    case 1:
        if (YgAdh_Game_IsSync(1, 4, 0xFF)) {
            tfd_import_populate(pk);
            pk->ver = 2;
            YgAdh_Game_Send(pk);
            d->u005++;
        }
        break;
    case 2:
        if (o->kind == 0) {
            if (!o->tag) {
                if (YgAdh_Game_GetMyID() == 0) {
                    if (YgAdh_Game_IsSync(1, 2, 0xFF)) {
                        pk->kind = 2;
                        pk->ver = 1;
                        YgAdh_Game_Send(pk);
                        d->u005 = 3;
                    }
                } else if (YgAdh_Game_GetRcvPtr(0)->kind == 2) {
                    pk->kind = 2;
                    pk->ver = 1;
                    YgAdh_Game_Send(pk);
                    d->u005 = 3;
                }
            } else {
                if (YgAdh_Game_GetMyID() == 0) {
                    if (YgAdh_Game_IsSync(1, 2, 0xFF)) {
                        pk->kind = 2;
                        pk->ver = 1;
                        YgAdh_Game_Send(pk);
                        d->u005 = 4;
                    }
                } else if (YgAdh_Game_GetRcvPtr(0)->kind == 2) {
                    pk->kind = 2;
                    pk->ver = 1;
                    YgAdh_Game_Send(pk);
                    d->u005 = 4;
                }
            }
        }
        break;
    case 3:
        tfd_pt_send_packet(pk, d->u001, l->deck[d->u001].type, l->deck[d->u001].u76, l->deck[d->u001].dk,
                           (short)l->deck[d->u001].deck, l->deck[d->u001].side);
        d->u005 = 4;
        break;
    case 4:
        tfd_pt_recv_packet();
        tfd_all_ready(pk);
        if (t->step == 14) {
            tfd_pt_send_packet(pk, d->u001, l->deck[d->u001].type, l->deck[d->u001].u76, l->deck[d->u001].dk,
                               (short)l->deck[d->u001].deck, l->deck[d->u001].side);
            t->step = 15;
        } else if (t->step == 15) {
            if (YgAdh_Game_GetMyState() == 2) {
                pk->kind = 2;
                pk->ver = 1;
                YgAdh_Game_Send(pk);
                t->step = 16;
            }
        } else if (t->step == 0x2B || t->step == 0x11) {
            tfd_get_seat(d->u000);
            tfd_pt_send_packet(pk, d->u000, l->sel.type, l->sel.u02, l->sel.dk, (short)l->sel.deck,
                               l->deck[d->u001].side);
            if (t->step == 0x2B)
                t->step = 0x2C;
            else
                t->step = 0x12;
        } else if (t->step == 0x2C || t->step == 0x12) {
            if (YgAdh_Game_GetMyState() == 2) {
                tfd_get_seat(d->u000);
                e = &l->deck[d->u000];
                e->type = l->sel.type;
                e->u76 = l->sel.u02;
                e->dk = l->sel.dk;
                e->deck = l->sel.deck;
                pk->kind = 2;
                pk->ver = 1;
                YgAdh_Game_Send(pk);
                if (t->step == 0x2C)
                    t->step = 0x2D;
                else
                    t->step = 0x13;
            }
        } else if (t->step == 0x2F) {
            tfd_get_seat(d->u000);
            tfd_pt_send_packet(pk, d->u000, l->sel.type, l->sel.u02, l->sel.dk, (short)l->sel.deck,
                               l->deck[d->u001].side);
            t->step = 0x30;
        } else if (t->step == 0x30) {
            if (YgAdh_Game_GetMyState() == 2) {
                tfd_get_seat(d->u000);
                e = &l->deck[d->u000];
                e->type = l->sel.type;
                e->u76 = l->sel.u02;
                e->dk = l->sel.dk;
                e->deck = l->sel.deck;
                pk->kind = 2;
                pk->ver = 1;
                YgAdh_Game_Send(pk);
                t->step = 0x31;
            }
        } else if (t->step == 0x16) {
            pk->ver = 2;
            pk->b2 = 1;
            YgAdh_Game_Send(pk);
            t->step = 0x17;
        } else if (t->step == 0x17) {
            pk->ver = 2;
            pk->b2 = 1;
            YgAdh_Game_Send(pk);
            if (YgAdh_Game_GetMyState() == 2 && YgAdh_Game_GetMyStep() == 1) {
                t->step = 0x18;
                d->u005 = 5;
            }
        }
        break;
    case 5:
        pk->ver = 2;
        pk->b2 = 1;
        YgAdh_Game_Send(pk);
        tfd_pt_recv_packet();
        if (tfd_all_ready(pk)) {
            d->u002 = d->u001;
            d->u005 = 7;
        }
        break;
    case 6:
        if (YgAdh_Game_GetMyID() == 0) {
            if (YgAdh_Game_IsSync(2, 2, 2)) {
                pk->b2 = 3;
                YgAdh_Game_Send(pk);
                d->u002 = d->u001;
                d->u005++;
            }
        } else if (YgAdh_Game_GetParentStep() == 3) {
            pk->b2 = 3;
            YgAdh_Game_Send(pk);
            d->u002 = d->u001;
            d->u005++;
        }
        break;
    case 7:
        e = &l->deck[d->u002];
        l->mark = EhHeap_Alloc(t->heap, 0x300);
        l->buf = EhHeap_Alloc(t->heap, 0xC00);
        tfd_chr_copy_draw(&d->send[0], e);
        if (o->tag && d->u004b4 == 1)
            tfd_chr_copy_draw(&d->send[1], &l->deck[d->u004]);
        YgAdh_Game_ReqTrans128(l->buf, d->send, 0x300);
        d->u005++;
        break;
    case 8:
        if (YgAdh_Game_ActTrans128()) {
            for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++)
                memcpy(&l->recv[i], l->buf + i * 0x300, sizeof(RecipeData));
            for (i = YgAdh_Game_GetMemberTotal(); i < 4; i++)
                memcpy(&l->recv[i], l->buf + ((i - 2) * 0x300 + sizeof(RecipeData)), sizeof(RecipeData));
            EhHeap_Free(t->heap, l->mark);
            EhHeap_Free(t->heap, l->buf);
            d->u005 = 15;
        }
        break;
    case 9:
        pk->kind = 2;
        pk->ver = 2;
        pk->b2 = 12;
        YgAdh_Game_Send(pk);
        if (YgAdh_Game_IsSync(2, 2, 12))
            d->u005 = 10;
        break;
    case 10:
        if (o->tag) {
            if (d->u004b4 == 1) {
                d->u002 = d->u004;
                d->u005 = 11;
            } else {
                pk->ver = 1;
                pk->kind = 7;
                pk->b2 = 0;
                YgAdh_Game_Send(pk);
                d->u005 = 12;
            }
        } else {
            d->u005 = 15;
        }
        break;
    case 11:
        l->mark = EhHeap_Alloc(t->heap, 0x180);
        l->buf = EhHeap_Alloc(t->heap, 0x600);
        d->u005++;
        break;
    case 12:
        if (YgAdh_Game_ActTrans128()) {
            for (n = YgAdh_Game_GetMemberTotal(); n < 4; n++)
                memcpy(&l->recv[n], l->buf + (n - 2) * 0x180, sizeof(RecipeData));
            EhHeap_Free(t->heap, l->mark);
            EhHeap_Free(t->heap, l->buf);
            d->u005 = 13;
        }
        break;
    case 13:
        pk->kind = 2;
        pk->ver = 2;
        pk->b2 = 14;
        YgAdh_Game_Send(pk);
        if (YgAdh_Game_IsSync(2, 2, 14))
            d->u005 = 15;
        break;
    case 14:
    case 15:
    case 16:
        break;
    }
    return 0;
}

void tfd_chr_copy_draw(RecipeData *dst, TFdDeck *src)
{
    Title *t = &title;
    TDuelOpts *o = &title.duel.opts;
    TGameHdr *gs = (TGameHdr *)YgSys_GetDuelSettingPtr();
    PlayerSlot *p;
    TFdTail *q;
    int swap;

    gs->rematch = 2;
    gs->kind = 1;
    gs->partner_mode = 1;
    gs->kind2 = 1;
    swap = 0;
    gs->lp_level = title_lp_level(o->lp);
    gs->time_level = o->time;
    gs->bgm_set = 1;
    gs->mode = rand_next();
    gs->side = (unsigned char)((int)rand_next() % 2);
    p = &gs->slot[0];
    p->type = src->type;
    p->type2 = src->u76;
    if (p->type == 1 || p->type == 41) {
        switch (src->dk) {
        case 0:
            if (src->deck == 0) {
                p->deck_id = 0x162;
                p->rec_index = 0;
            } else {
                int n = src->deck;
                p->deck_id = 0x160;
                p->rec_index = n - 1;
            }
            break;
        case 1:
            p->deck_id = src->deck;
            p->rec_index = 0;
            break;
        case 2:
        case 3:
            swap = 1;
            break;
        }
    } else {
        p->deck_id = src->deck;
        p->rec_index = 0;
    }
    YgSys_DuelOrder(gs);
    *dst = gs->slot[0].recipe;
    if (swap) {
        q = &t->duel.tail;
        if (p->type == 1)
            *dst = q->decks[0].recipe;
        else
            *dst = q->decks[1].recipe;
    }
}

void tfd_chr_setup(void)
{
    TDuelCfg *d = &title.duel;
    TFdList *l = &d->list;
    TDuelOpts *o = &d->opts;
    TFdDeck *e = &l->deck[0];
    TGameHdr *gs = (TGameHdr *)YgSys_GetDuelSettingPtr();
    SysSave *ss = YgSys_GetPersonalInfoPtr();
    PlayerSlot *p;
    int j;
    int n;
    int i;

    YgAdh_Game_GetMemberTotal();
    YgAdh_Game_GetMemberTotal();
#if VERSION >= VERSION_US
    gs->slot[0].type = 0;
    gs->slot[1].type = 0;
    gs->slot[2].type = 0;
    gs->slot[3].type = 0;
#endif
    n = 2;
    gs->rematch = 2;
    gs->kind = 1;
    if (o->tag) {
        gs->partner_mode = 2;
        n = 4;
    } else {
        gs->partner_mode = 1;
    }
    if (o->swap)
        gs->kind2 = 2;
    else
        gs->kind2 = 1;
    gs->lp_level = title_lp_level(o->lp);
    gs->time_level = o->time;
    gs->bgm_set = 1;
    gs->mode = 123;
    gs->side = 0;
    if (YgAdh_Game_GetMemberTotal() < 3) {
        for (i = 0; i < n; i++) {
            int side;
            e = &l->deck[i];
            side = e->side;
            if (i % 2 != 0)
                side++;
            e->side = side;
        }
    }
    for (i = 0; i < n; i++) {
        p = &gs->slot[i];
        for (j = 0; j < n; j++) {
            e = &l->deck[j];
            if (e->side == i)
                break;
        }
        memcpy(&p->recipe, &l->recv[j], sizeof(RecipeData));
        if (e->type == 1) {
            YgFont_DelRubyFromText(p->name, e->nick);
        } else {
            YgFont_DelRubyFromText(e->nick, YgSys_GetChrNameFromID(0, e->type));
            YgFont_DelRubyFromText(p->name, e->nick);
        }
        if (e->type == 1) {
            memcpy(p->deck_name, e->deckname, sizeof(p->deck_name));
        } else if (e->type == 41) {
            if (e->dk == 1) {
                memcpy(e->deckname, YgSys_Recipe_GetNameFromID(e->deck), sizeof(e->deckname));
                memcpy(p->deck_name, e->deckname, sizeof(p->deck_name));
            } else {
                memcpy(p->deck_name, e->deckname, sizeof(p->deck_name));
            }
        } else {
            memcpy(e->deckname, YgSys_Recipe_GetNameFromID(e->deck), sizeof(e->deckname));
            memcpy(p->deck_name, e->deckname, sizeof(p->deck_name));
        }
        p->deck_id = 0x15F;
        p->rec_index = 0;
        p->voice_obj = 0;
        if (YgAdh_Game_GetMemberTotal() < 3)
            p->net_id = i % 2;
        else
            p->net_id = e->side;
        if (e->type == 1)
            p->type2 = p->net_id;
        else
            p->type2 = e->u76;
        if (e->type == 1) {
            if (j == YgAdh_Game_GetMyID()) {
                if (e->type == 1)
                    p->type = 1;
                else
                    p->type = 41;
                if (e->dk == 0 && e->deck == 0) {
                    YgSys_CopyDeck(&gs->deck);
                    memcpy(gs->partner_state, ss->partner_state, sizeof(gs->partner_state));
                } else {
                    memcpy(&gs->deck, &p->recipe, sizeof(RecipeData));
                    gs->partner_state[0] = 4;
                    gs->partner_state[1] = 4;
                    gs->partner_state[2] = 4;
                }
                {
                    int side = 0;
                    if (gs->kind2 == 2)
                        side = 1;
                    YgSys_Recipe_SetRentalCardInDuel(&p->recipe, side);
                }
            } else {
                p->type = 0;
            }
        } else {
            p->type = e->type;
        }
    }
    title_scene_push(6, 0);
}

void tfd_import_populate(TFdPacket *unused)
{
    TFdList *l = &title.duel.list;
    TFdPacket *pk;
    TFdDeck *e;
    int i;

    memset(l->deck, 0, sizeof(l->deck));
    for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++) {
        pk = YgAdh_Game_GetRcvPtr(i);
        e = &l->deck[i];
        YgSys_wcsncpy(e->nick, pk->name, 15);
        e->name = e->nick;
    }
}

int tfd_all_ready(TFdPacket *unused)
{
    TDuelCfg *d = &title.duel;
    TDuelOpts *o = &d->opts;
    TFdPacket *pk;
    int seat;
    int i;

    for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++) {
        pk = YgAdh_Game_GetRcvPtr(i);
        seat = tfd_get_seat(i);
        if ((pk->kind == 2 && pk->ver == 2 && pk->b2 > 0) || pk->kind == 7) {
            d->ready[seat].on = 1;
            if (YgAdh_Game_GetMemberTotal() < 3) {
                seat = (seat + 2) % 4;
                d->ready[seat].on = 1;
            }
        } else if (pk->kind == 2 && pk->b2 == 0) {
            d->ready[seat].on = 0;
            if (YgAdh_Game_GetMemberTotal() < 3)
                d->ready[(seat + 2) % 4].on = 0;
        }
    }
    if (o->tag) {
        int k = 0;
        int j;
        for (j = 0; j < 4; j++)
            if (d->ready[j].on)
                k++;
        if (k >= 4)
            return 1;
    } else {
        int k = 0;
        int j;
        for (j = 0; j < 2; j++)
            if (d->ready[j].on)
                k++;
        if (k >= 2)
            return 1;
    }
    return 0;
}

int tfd_get_seat(int i)
{
    int s;
    int r;

    if (title.sub == TSUB(8)) {
        r = i != YgAdh_Game_GetMyID();
    } else if (YgAdh_Game_GetMemberTotal() < 3) {
        if (i == YgAdh_Game_GetMyID()) {
            r = title.duel.list.deck[i].side;
        } else {
            s = (i + 2) % 4;
            if (s == YgAdh_Game_GetMyID())
                r = title.duel.list.deck[i].side;
            else
                r = title.duel.list.deck[i].side + 1;
        }
    } else {
        r = title.duel.list.deck[i].side;
    }
    return r;
}
