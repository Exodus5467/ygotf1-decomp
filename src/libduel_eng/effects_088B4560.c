// @range 0x088B4560-0x088B7D94
/* Card effect handlers: candidate lists for duel_088BFC64 (player, zone, index). */
#include "duel.h"

void duel_088BFC64(unsigned int, int, unsigned int);
int CARD_IsMonster(int id);
int CARD_GetFrame(int id);
unsigned int CARD_GetType(int);
int CARD_GetIcon(int);
int CARD_IsThisMagicSetMonster(int id);
int duel_card_e59b0(int id);
int duel_pick_st_zone(unsigned int p);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i);
int CARD_GetAtk2(int id);
int CARD_IsThisEffectiveMonster(int id);
int CARD_GetLevel(int);
int duel_card_dfac8(unsigned int p, int id, int field);
int duel_slot_effect_with(unsigned int, int, int, int);
int duel_grave_find_uid(unsigned int p, int uid);
int CARD_IsThisSpecialSummonMonster(int id);
int CARD_IsThisSameCard(int id, int id2);
int CARD_IsAbleToSpecialSummon(int id);
int CARD_IsAbleToSpecialSummonFromFusion(int id);
int CARD_GetAttr(int id);
int duel_card_e5b88(int id, int a);
unsigned int duel_zone_faceup(unsigned int, int, int);
int duel_field_level(unsigned int p, int z);
int duel_list_card_level(unsigned int p, int i);
int duel_088B5F74(int k, int n);
int duel_088DFCC8(unsigned int uid);
int CARD_GetDef2(int id);
int CARD_IsNamedToon(int id);
int CARD_IsNamedGraveKeeper(int id);
int CARD_IsThisUnionMonster(int);

extern unsigned int duel_w_08914920;

typedef struct DuelCardB {             /* DuelCard with bits 15-16 as one field */
    unsigned int lo : 15;
    unsigned int b15_16 : 2;
    unsigned int hi : 15;
} DuelCardB;

void duel_088B4560(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetFrame(id) == 2) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B4628(unsigned int p, int k)
{
    unsigned int i;
    int id = k;

    switch (id) {
    case 0x15B6:
        id = 0x15B7;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (id == duel.players[p & 1].zone_d[i].id) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B46EC(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_GetType(duel.players[p & 1].zone_d[i].id) == 0x16 && CARD_GetIcon(duel.players[p & 1].zone_d[i].id) == 6) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B47B0(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if ((!CARD_IsMonster(id) || CARD_IsThisMagicSetMonster(id)) && !duel_card_e59b0(id) && (duel_pick_st_zone(p) >= 0 || CARD_GetIcon(id) == 2)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B4878(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B4938(unsigned int p, int b, int uid)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id) && duel_grave_card_usable(p, p, i) && uid != CARD_UID(duel.players[p & 1].grave[i])) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B4A2C(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && CARD_GetAtk2(id) < 0x5DD && !CARD_IsThisEffectiveMonster(id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B4B04(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetLevel(id) < 4 && duel_card_dfac8(p, id, 0) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B4C1C(unsigned int p)
{
    int i = 0;

    do {
        duel_088BFC64(1 - p, 0xB, duel.unk3822[i]);
    } while (++i < 3);
}

void duel_088B4C7C(unsigned int p)
{
    unsigned int i;
    DuelCard *c;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        c = &duel.players[p & 1].grave[i];
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id) && c->b17 && !c->b20) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

/* Cards of the graveyard named by the 0x12E5 effects of the card uid. */
void duel_088B4D54(unsigned int p, int b, int uid)
{
    extern struct { unsigned short id; unsigned short effects; } duel_cards[512];
    unsigned int k = duel_cards[uid].effects;
    DuelPlayer *pl;
    DuelEffect *e;
    int i;

#if VERSION >= VERSION_EU
    pl = &duel.players[p & 1];
    while (k != 0) {
        e = &duel.effects[k];
        k = e->next;
        if ((e->kind & 0xF) < 6 && e->src == 0x12E5) {
            i = duel_grave_find_uid(p, e->arg);
            if (i >= 0 && duel_grave_card_usable(p, p, i) && ((DuelCardB *)&pl->grave[i])->b15_16) {
                duel_088BFC64(p, 0xE, i);
            }
        }
    }
#else
    if (k == 0) {
        return;
    }
    pl = &duel.players[p & 1];
    do {
        e = &duel.effects[k];
        k = e->next;
        if ((e->kind & 0xF) < 6 && e->src == 0x12E5) {
            i = duel_grave_find_uid(p, e->arg);
            if (i >= 0 && duel_grave_card_usable(p, p, i) && ((DuelCardB *)&pl->grave[i])->b15_16) {
                duel_088BFC64(p, 0xE, i);
            }
        }
    } while (k != 0);
#endif
}

void duel_088B4E64(unsigned int p, int b, int lvl)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_GetType(id) == 10 && lvl + 1 == CARD_GetLevel(id) && duel_card_dfac8(p, id, 1) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B4F94(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[1 - p & 1].n_grave; i++) {
        id = duel.players[1 - p & 1].grave[i].id;
        if (CARD_IsMonster(id) && (!CARD_IsThisSpecialSummonMonster(id) || duel.players[1 - p & 1].grave[i].b14)) {
            duel_088BFC64(1 - p, 0xE, i);
        }
    }
}

void duel_088B5070(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        duel_088BFC64(p, 0xD, i);
    }
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        duel_088BFC64(p, 0xE, i);
    }
}

void duel_088B5150(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0xB && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B5214(unsigned int p)
{
    unsigned int i;
    DuelCard *c;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        c = &duel.players[p & 1].grave[i];
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0x16 && c->b18 && !c->b20) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

/* Card i of the hand if it has the name that card id asks for. */
void duel_088B52F0(unsigned int p, int id, int i)
{
    int c = duel.players[p & 1].hand[i].id;
    int n = id;

    switch (id) {
    case 0x1476:
        n = 0x1121;
        break;
    case 0x15D0:
        n = 0x15D1;
        break;
    case 0x15D4:
        n = 0x15D5;
        break;
    case 0x165B:
        n = 0x1645;
        break;
    case 0x16FD:
        n = id;
        break;
    case 0x17DD:
        n = 0xFF8;
        break;
    case 0x1821:
        n = 0x1820;
        break;
    case 0x189A:
        n = 0xFA7;
        break;
    }
    if (CARD_IsThisSameCard(c, n)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B5418(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B54C0(unsigned int p, int id)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == CARD_GetType(id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B5588(unsigned int p, int b, int id)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_hand; i++) {
        if (id == duel.players[p & 1].hand[i].id) {
            duel_088BFC64(p, 0xB, i);
        }
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (id == duel.players[p & 1].zone_d[i].id) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B569C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_GetType(duel.players[p & 1].zone_d[i].id) == 0x16) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B5748(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_hand; i++) {
        id = duel.players[p & 1].hand[i].id;
        if (CARD_IsMonster(id) && duel_card_dfac8(p, id, 1)) {
            duel_088BFC64(p, 0xB, i);
        }
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && duel_card_dfac8(p, id, 1) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        id = duel.players[p & 1].zone_c[i].id;
        if (CARD_IsAbleToSpecialSummon(id) && CARD_IsAbleToSpecialSummonFromFusion(id)) {
            duel_088BFC64(p, 0xC, i);
        }
    }
}

void duel_088B5944(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_IsMonster(duel.players[p & 1].zone_d[i].id) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B5A24(unsigned int p, int x)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && duel_card_e5b88(id, CARD_GetAttr(x))) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B5B00(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (((DuelCardB *)&duel.players[p & 1].grave[i])->b15_16 == 2) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B5BAC(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B5C54(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_f; i++) {
        if (CARD_IsMonster(duel.players[p & 1].zone_f[i].id) && duel_zone_faceup(p, 0xF, i)) {
            duel_088BFC64(p, 0xF, i);
        }
    }
}

/* Monsters of the graveyard that are the source of a pending 0x16 entry of the chain. */
void duel_088B5D14(unsigned int p)
{
    unsigned int i;
    struct DuelActX *x;
    int k;

    for (i = 0; i < duel_w_08914920; i++) {
        if (duel_chain.kinds[i] == 0x16) {
            x = &duel_chain.srcs[i];
            if (x->s_b16 && x->s_b15 && x->s_zone2 == 0xE) {
                k = duel_grave_find_uid(p, x->s_uid);
                if (k >= 0 && CARD_IsMonster(duel.players[p & 1].grave[k].id) && duel_grave_card_usable(p, p, k)) {
                    duel_088BFC64(p, 0xE, k);
                }
            }
        }
    }
}

/* Card i of the hand if it is not already in the current uid list of the chain. */
void duel_088B5E58(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;
    unsigned int h;
    int n;
    int j;
    int uid;

    if (CARD_IsMonster(id) && duel_card_dfac8(p, id, 0)) {
        h = duel_chain.uids_head;
        n = duel_chain.uids[h & 0x7F];
#if VERSION >= VERSION_EU
        j = 0;
        while (j < n) {
            j++;
            if (duel_chain.uids[(h + j) & 0x7F] == CARD_UID(duel.players[p & 1].hand[i])) {
                return;
            }
        }
#else
        j = 0;
        if (n > 0) {
            uid = CARD_UID(duel.players[p & 1].hand[i]);
            do {
                j++;
                if (duel_chain.uids[(h + j) & 0x7F] == uid) {
                    return;
                }
            } while (j < n);
        }
#endif
        duel_088BFC64(p, 0xB, i);
    }
}

/* Whether some of the levels stored in the chain uid list up to index k sum exactly to n. */
int duel_088B5F74(int k, int n)
{
    int v;

    for (; k >= 0; k--) {
        v = duel_chain.uids[(duel_chain.uids_head + k) & 0x7F];
        if (v < n) {
            if (k != 0 && duel_088B5F74(k - 1, n - v)) {
                return 1;
            }
        } else if (v == n) {
            return 1;
        }
    }
    return !n;
}

/* Monsters of type 3 in the graveyard whose level is a sum of levels of the player's monsters. */
void duel_088B601C(unsigned int p)
{
    int n = 0;
    int lv[13];
    int i;
    int id;
    int l;

    for (i = 1; i <= 12; i++) {
        lv[i] = 0;
    }
    for (i = 0; i <= 4; i++) {
        if (duel.players[p & 1].field[i].card.id != 0) {
            duel_chain.uids[(duel_chain.uids_head + n) & 0x7F] = duel_field_level(p, i);
            n++;
        }
    }
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        l = CARD_GetLevel(id);
        if (CARD_GetType(id) == 3 && duel_grave_card_usable(p, p, i) && (lv[l] != 0 || duel_088B5F74(n - 1, l))) {
            lv[l] = 1;
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B61D8(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsMonster(id) && duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) < 5 && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B62AC(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetLevel(id) < 5 && CARD_GetType(id) == 0xF) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B6388(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0xF) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B6434(unsigned int p, int x, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsMonster(id) && CARD_GetType(id) == CARD_GetType(x) && duel_088DFCC8(CARD_UID(duel.players[p & 1].hand[i]))) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B6510(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        duel_088BFC64(p, 0xE, i);
    }
}

void duel_088B658C(unsigned int p, int b, int lvl)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_GetType(id) == 0x11 && duel_grave_card_usable(p, p, i) && lvl == MIN(CARD_GetLevel(id), 6)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B6690(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && CARD_GetFrame(id) == 0 && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B676C(unsigned int p)
{
    if (duel.players[p & 1].n_d != 0) {
        duel_088BFC64(p, 0xD, 0);
    }
}

void duel_088B67B4(unsigned int p, int id)
{
    unsigned int i;
    int k;

    switch (id) {
    case 0x1507:
        k = 0x1508;
        break;
    case 0x1508:
        k = 0x1507;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        if (k == duel.players[p & 1].zone_c[i].id) {
            duel_088BFC64(p, 0xC, i);
        }
    }
}

void duel_088B6880(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[1 - p & 1].n_grave; i++) {
        duel_088BFC64(1 - p, 0xE, i);
    }
}

void duel_088B6900(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && duel_card_dfac8(p, id, 1) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B6A04(unsigned int p, unsigned int b, int mode)
{
    switch (mode) {
    case 0:
        for (b = 0; b < duel.players[p & 1].n_d; b++) {
            if (CARD_IsMonster(duel.players[p & 1].zone_d[b].id) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[b]))) {
                duel_088BFC64(p, 0xD, b);
            }
        }
        break;
    case 1:
        for (b = 0; b < duel.players[p & 1].n_d; b++) {
            if (CARD_GetType(duel.players[p & 1].zone_d[b].id) == 0x16) {
                duel_088BFC64(p, 0xD, b);
            }
        }
        break;
    case 2:
        for (b = 0; b < duel.players[p & 1].n_d; b++) {
            if (CARD_GetType(duel.players[p & 1].zone_d[b].id) == 0x17) {
                duel_088BFC64(p, 0xD, b);
            }
        }
        break;
    }
}

void duel_088B6BF8(unsigned int p, int x)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetDef2(id) < 0x7D1 && CARD_GetType(id) == CARD_GetType(x) && duel_card_dfac8(p, id, 1)
            && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B6D40(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_GetType(duel.players[p & 1].zone_d[i].id) == 0x16) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B6DEC(unsigned int p, int b, int mode)
{
    unsigned int i;

    if (mode == 0) {
        for (i = 0; i < duel.players[p & 1].n_grave; i++) {
            if (CARD_GetType(duel.players[p & 1].grave[i].id) == 2 && duel_grave_card_usable(p, p, i)) {
                duel_088BFC64(p, 0xE, i);
            }
        }
    } else {
        for (i = 0; i < duel.players[1 - p & 1].n_grave; i++) {
            if (CARD_IsMonster(duel.players[1 - p & 1].grave[i].id)) {
                duel_088BFC64(1 - p, 0xE, i);
            }
        }
    }
}

void duel_088B6F34(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_GetType(id) == 2 && !CARD_IsThisSpecialSummonMonster(id) && CARD_IsAbleToSpecialSummon(id)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B6FD8(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_IsNamedToon(duel.players[p & 1].zone_d[i].id)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B7080(unsigned int p, int id)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == CARD_GetType(id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B7160(unsigned int p, int id)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0xD && id != duel.players[p & 1].grave[i].id && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B7240(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (duel_card_e5b88(id, 2) && duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) < 5 && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B7318(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) == 4 && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B73D0(unsigned int p, int b, unsigned int x)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_IsThisSameCard(id, x) && duel_card_dfac8(p, id, 1) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B74F4(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetAtk2(id) < 0x5DD && CARD_IsNamedGraveKeeper(id) && duel_card_dfac8(p, id, 1)
            && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B761C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_GetType(duel.players[p & 1].zone_d[i].id) == 0x17) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B76C8(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (!duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B7794(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_GetIcon(duel.players[p & 1].zone_d[i].id) == 2) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B7840(unsigned int p, int b, int lvl)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        id = duel.players[p & 1].zone_c[i].id;
        if (lvl == CARD_GetLevel(id) && CARD_IsAbleToSpecialSummon(id) && CARD_IsAbleToSpecialSummonFromFusion(id)) {
            duel_088BFC64(p, 0xC, i);
        }
    }
}

void duel_088B7920(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && CARD_IsNamedGraveKeeper(id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B79FC(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetLevel(id) == 4 && duel_card_dfac8(p, id, 1) && !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B7B14(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetDef2(id) < 0x4B1 && CARD_GetType(id) == 2) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B7BF0(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsThisUnionMonster(id) && duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) < 5 && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B7CC4(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[1 - p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[1 - p & 1].grave[i].id) && duel_grave_card_usable(p, 1 - p, i)) {
            duel_088BFC64(1 - p, 0xE, i);
        }
    }
}
