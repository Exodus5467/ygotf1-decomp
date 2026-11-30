// @range 0x088B3360-0x088B4560
/* Candidate lists: cards of a pile offered for selection (duel_088BFC64(p, zone, i)), after effects_088B2D0C.c. */
#include "duel.h"

void duel_088BFC64(unsigned int, int, unsigned int);
int CARD_IsMonster(int id);
int CARD_GetDef2(int id);
int CARD_GetAtk2(int id);
int CARD_GetAttr(int id);
unsigned int CARD_GetType(int);
int CARD_IsThisSameCard(int id, int name);
int CARD_IsAbleToSpecialSummon(int id);
int CARD_IsAbleToSpecialSummonFromFusion(int id);
int duel_slot_effect_with(unsigned int, int, int, int);
int duel_card_dfac8(unsigned int p, int id, int field);
int duel_088A6B5C(unsigned int p, int id);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i);

void duel_088B3360(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisSameCard(duel.players[p & 1].grave[i].id, 0x12E5)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B340C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        int id = duel.players[p & 1].zone_c[i].id;

        if (CARD_IsAbleToSpecialSummon(id) && CARD_IsAbleToSpecialSummonFromFusion(id)) {
            duel_088BFC64(p, 0xC, i);
        }
    }
}

void duel_088B34D0(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        duel_088BFC64(p, 0xC, i);
    }
}

void duel_088B354C(unsigned int p, int id)
{
    unsigned int i;
    int name;

    switch (id) {
    case 0x1308:
        name = 0x12E5;
        break;
    case 0x1293:
        name = 0x1291;
        break;
    case 0x139D:
        name = 0xFE4;
        break;
    case 0x1807:
        name = 0x180B;
        break;
    case 0x180B:
        name = 0x180C;
        break;
    case 0x180C:
        name = 0x1807;
        break;
    case 0x189F:
        name = 0x18A3;
        break;
    default:
        name = id;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_IsThisSameCard(duel.players[p & 1].zone_d[i].id, name)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B36A0(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0x16) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B374C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_IsMonster(duel.players[p & 1].zone_d[i].id) &&
            CARD_GetDef2(duel.players[p & 1].zone_d[i].id) < 0x5DD &&
            duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i])) == 0) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B3844(unsigned int p, int id)
{
    int names[2];
    unsigned int i;
    int k;

    switch (id) {
    case 0x1294:
        names[0] = 0x1291;
        names[1] = 0x1293;
        break;
    case 0x1631:
        names[0] = 0xFC9;
        names[1] = 0x1377;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        for (k = 0; k < 2; k++) {
            if (CARD_IsThisSameCard(duel.players[p & 1].grave[i].id, names[k])) {
                duel_088BFC64(p, 0xE, i);
                break;
            }
        }
    }
}

void duel_088B3960(unsigned int p, int id, int i)
{
    int c = duel.players[p & 1].hand[i].id;

    if (CARD_GetType(c) == CARD_GetType(id) && duel_card_dfac8(p, c, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B3A10(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        DuelCard *c = &duel.players[p & 1].zone_d[i];
        if (c->id != 0x12A1) {
            continue;
        }
        if (duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(*c)) != 0) {
            continue;
        }
        duel_088BFC64(p, 0xD, i);
    }
}

void duel_088B3AEC(unsigned int p, int id)
{
    unsigned int i;
    int name;

    switch (id) {
    case 0x1232:
        name = 0x1117;
        break;
    case 0x12DE:
        name = 0xFC9;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (CARD_IsThisSameCard(duel.players[p & 1].zone_d[i].id, name)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B3BC0(unsigned int p, int id, int i)
{
    int c = duel.players[p & 1].hand[i].id;

    if (CARD_GetType(c) == 1 && duel_card_dfac8(p, c, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088B3C5C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        if (duel_088A6B5C(p, duel.players[p & 1].zone_c[i].id)) {
            duel_088BFC64(p, 0xC, i);
        }
    }
}

void duel_088B3D08(unsigned int p)
{
    unsigned int i;
    int k;
    unsigned int q;

    for (k = 0; k < 2; k++) {
        q = p ^ k;
        for (i = 0; i < duel.players[q & 1].n_grave; i++) {
            if (CARD_IsMonster(duel.players[q & 1].grave[i].id) && duel_grave_card_usable(p, q, i)) {
                duel_088BFC64(q, 0xE, i);
            }
        }
    }
}

void duel_088B3DE4(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[(1 - p) & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[(1 - p) & 1].grave[i].id)) {
            duel_088BFC64(1 - p, 0xE, i);
        }
    }
}

void duel_088B3E90(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < (unsigned int)duel.players[(1 - p) & 1].n_d && (int)i < 5; i++) {
        duel_088BFC64(1 - p, 0xD, i);
    }
}

void duel_088B3F18(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[(1 - p) & 1].n_grave; i++) {
        duel_088BFC64(1 - p, 0xE, i);
    }
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        duel_088BFC64(p, 0xE, i);
    }
}

void duel_088B3FF0(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        int id = duel.players[p & 1].zone_d[i].id;

        if (CARD_IsMonster(id) && CARD_GetAtk2(id) < 0x5DD && duel_card_dfac8(p, id, 1) &&
            duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i])) == 0) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B4108(unsigned int p, int id, int b)
{
    unsigned int i;
    int k;

    if (b != 0) {
        for (k = 0; k < 5; k++) {
            for (i = 0; i < duel.players[(1 - p) & 1].n_d; i++) {
                if (duel.unk3832[k - 8] /* duel +0x3822: 5 card ids [?] */ == duel.players[(1 - p) & 1].zone_d[i].id) {
                    break;
                }
            }
            duel_088BFC64(1 - p, 0xD, i);
        }
    } else {
        for (i = 0; i < duel.players[p & 1].n_d; i++) {
            if (duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i])) == 0) {
                duel_088BFC64(p, 0xD, i);
            }
        }
    }
}

void duel_088B426C(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        if (!CARD_IsMonster(duel.players[p & 1].zone_d[i].id)) {
            switch (duel.players[p & 1].zone_d[i].id) {
            case 0x1497:
            case 0x1498:
            case 0x1499:
            case 0x149A:
            case 0x17AD:
            case 0x17AE:
                break;
            default:
                duel_088BFC64(p, 0xD, i);
                break;
            }
        }
    }
}

void duel_088B4368(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[(1 - p) & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[(1 - p) & 1].grave[i].id) == 0x16) {
            duel_088BFC64(1 - p, 0xE, i);
        }
    }
}

void duel_088B4418(unsigned int p, int id)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        int c = duel.players[p & 1].zone_d[i].id;

        if (CARD_IsMonster(c) && CARD_GetAtk2(c) < 0x5DD) {
            if (CARD_GetAttr(c) == CARD_GetAttr(id) && duel_card_dfac8(p, c, 1) &&
                duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i])) == 0) {
                duel_088BFC64(p, 0xD, i);
            }
        }
    }
}
