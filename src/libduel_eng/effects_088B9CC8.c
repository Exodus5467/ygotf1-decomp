// @range 0x088B9CC8-0x088BB8C0
/* Card effect handlers: candidate lists for duel_088BFC64 (after effects_088B7D94.c). */
#include "duel.h"

int duel_list_card_level(unsigned int p, int i);
int duel_card_dfac8(unsigned int p, int id, int field);
void duel_088BFC64(unsigned int, int, unsigned int);
int CARD_IsMonster(int id);
int CARD_GetLevel(int);
unsigned int CARD_GetType(int);
int CARD_GetIcon(int);
int CARD_GetFrame(int id);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i);
int CARD_IsThisReverseMonster(int);
int CARD_GetAtk2(int id);
int duel_slot_effect_with(unsigned int, int, int, int);
int CARD_GetAttr(int id);
int CARD_IsNamedLevel(int id);
void duel_088B5588(unsigned int p, int b, int c);
void duel_088B2F34(unsigned int p, int b, int c);
int CARD_GetAtk2(int id);
int duel_card_has_attribute(int id, int a);
int CARD_IsThisSameCard(int id, int id2);
int duel_tributable(unsigned int p, unsigned int q, int z);
int CARD_IsAbleToSpecialSummon(int id);
int CARD_IsAbleToSpecialSummonFromFusion(int id);
int duel_088A6300(int id);
int duel_088A6360(int id, int i);
int duel_088A62AC(int id, unsigned int p, unsigned int z);
int CARD_IsThisRitualMonster(int id);
int CARD_IsThisFusionMonster(int);
int CARD_IsNamedMachiners(int id);
int duel_0884E948(DuelAct *a, unsigned int p);
int CARD_IsNamedBattery(int);
int duel_088DFCC8(unsigned int uid);
extern DuelAct *duel_w_089147DC;

void duel_088B9CC8(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0x16 && CARD_GetIcon(duel.players[p & 1].grave[i].id) == 4) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B9D8C(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && CARD_GetFrame(id) == 0 && CARD_GetLevel(id) < 4 && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088B9E7C(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetFrame(id) == 0 && CARD_GetLevel(id) < 4) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088B9F54(unsigned int p, int b, int uid)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisReverseMonster(duel.players[p & 1].grave[i].id) == 1 && uid != CARD_UID(duel.players[p & 1].grave[i])) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BA034(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisReverseMonster(duel.players[p & 1].grave[i].id) == 1) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BA0E0(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetLevel(id) < 3 && CARD_GetFrame(id) == 0 && duel_card_dfac8(p, id, 0)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088BA1D0(unsigned int p, int b, int c)
{
    if (c != 0) {
        duel_088B5588(p, b, c);
    } else {
        duel_088B2F34(p, b, c);
    }
}

void duel_088BA200(unsigned int p, int b)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetAtk2(id) < 0x5DD && CARD_GetType(id) == CARD_GetType(b) && duel_card_dfac8(p, id, 1) &&
            !duel_slot_effect_with(p, 0xB, 0x12A1, CARD_UID(duel.players[p & 1].zone_d[i]))) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088BA348(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetFrame(duel.players[p & 1].grave[i].id) == 0) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BA3F0(unsigned int p, int b, unsigned int c)
{
    unsigned int i;
    int id;
    int id2;

    for (i = 0; i < duel.players[p & 1].n_hand; i++) {
        id = duel.players[p & 1].hand[i].id;
        if (((unsigned short)c >> 8 & 0xFF) == CARD_GetType(id) && (c & 0xFF) == CARD_GetAttr(id)) {
            duel_088BFC64(p, 0xB, i);
        }
    }
    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id2 = duel.players[p & 1].zone_d[i].id;
        if (((unsigned short)c >> 8 & 0xFF) == CARD_GetType(id2) && (c & 0xFF) == CARD_GetAttr(id2)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088BA564(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsNamedLevel(duel.players[p & 1].grave[i].id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BA60C(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsMonster(id) && CARD_GetFrame(id) == 0 && duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) == 4 &&
        duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088BA6F0(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_hand; i++) {
        id = duel.players[p & 1].hand[i].id;
        if (CARD_IsMonster(id) && duel_card_has_attribute(id, 3) && duel_card_dfac8(p, id, 0)) {
            duel_088BFC64(p, 0xB, i);
        }
    }
}

void duel_088BA7D0(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetAtk2(id) < 0x7D1 && CARD_GetType(id) == 0x12 && duel_card_dfac8(p, id, 0)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088BA8C4(unsigned int p, int id)
{
    unsigned int i;
    int k;

    switch (id) {
    case 0x183D:
        k = 0x1782;
        break;
    case 0x1A42:
        k = 0xFE4;
        break;
    }
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisSameCard(duel.players[p & 1].grave[i].id, k) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BA9B0(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsMonster(duel.players[p & 1].grave[i].id)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BAA58(unsigned int p, int b, int i)
{
    if (duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) >= 7) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088BAAE8(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_GetType(duel.players[p & 1].grave[i].id) == 0xB) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BAB94(unsigned int p, int b)
{
    unsigned int i;
    int id;
    int n;
    int n_ok;
    int j;

    int z;
    unsigned int *l;
    int k;
    int n_locs;
    unsigned int locs[10];
    int mats[3];

    n_locs = 0;
    for (j = 0, l = locs; j < 2; j++) {
        for (z = 0; z <= 4; z++) {
            if (duel_tributable(p, j, z) && (j == p || duel.players[j & 1].field[z].faceup)) {
                *l++ = (unsigned short)((unsigned char)j | (unsigned char)z << 8);
                n_locs++;
            }
        }
    }
    for (i = 0; i < duel.players[p & 1].n_18; i++) {
        id = duel.players[p & 1].zone_c[i].id;
        if (CARD_IsAbleToSpecialSummon(id) && CARD_IsAbleToSpecialSummonFromFusion(id) && duel_card_has_attribute(id, CARD_GetAttr(b))) {
            n = duel_088A6300(id);
            n_ok = 0;
            for (j = 0; j < n; j++) {
                mats[j] = duel_088A6360(id, j);
            }
            for (k = 0; k < n_locs; k++) {
                for (j = 0; j < n; j++) {
                    if (mats[j] && duel_088A62AC(mats[j], locs[k] & 0xFF, (unsigned short)locs[k] >> 8 & 0xFF)) {
                        mats[j] = 0;
                        n_ok++;
                        break;
                    }
                }
            }
            if (n_ok + 1 >= n) {
                duel_088BFC64(p, 0xC, i);
            }
        }
    }
}

void duel_088BAE0C(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_d; i++) {
        id = duel.players[p & 1].zone_d[i].id;
        if (CARD_IsMonster(id) && CARD_GetType(id) == 0xB && CARD_GetLevel(id) < 4 && duel_card_dfac8(p, id, 0)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

void duel_088BAF00(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        duel_088BFC64(p, 0xE, i);
    }
}

void duel_088BAF7C(unsigned int p, int b, unsigned int c)
{
    int i;
    int j;
    int n;

    n = duel_088A6300(c);
    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        int id = duel.players[p & 1].grave[i].id;

        for (j = 0; j < n; j++) {
            if (CARD_IsThisSameCard(duel_088A6360(c, j), id) && duel_grave_card_usable(p, p, i)) {
                duel_088BFC64(p, 0xE, i);
                break;
            }
        }
    }
}

void duel_088BB0A0(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisRitualMonster(duel.players[p & 1].grave[i].id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BB160(unsigned int p)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        if (CARD_IsThisFusionMonster(duel.players[p & 1].grave[i].id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}

void duel_088BB220(unsigned int p, int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsMonster(id) && CARD_GetType(id) == 0xB &&
        duel_w_089147DC->w[2] == duel_list_card_level(p, CARD_UID(duel.players[p & 1].hand[i])) && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088BB310(unsigned int p, int b, int i)
{
    int lv = duel_w_089147DC->w[2];
    int id;
    unsigned int j;
    unsigned int k;
    int id2;

    if (lv == 0) {
        id = duel.players[p & 1].hand[i].id;
        if (CARD_IsMonster(id) && CARD_GetType(id) == 2 && CARD_GetLevel(id) > 1 &&
            duel_088DFCC8(CARD_UID(duel.players[p & 1].hand[i]))) {
            id = CARD_GetLevel(id);
            for (j = 0; j < duel.players[p & 1].n_grave; j++) {
                lv = duel.players[p & 1].grave[j].id;
                if (CARD_GetType(lv) == 2 && CARD_GetLevel(lv) < id && duel_grave_card_usable(p, p, j)) {
                    duel_088BFC64(p, 0xB, i);
                    return;
                }
            }
        }
    } else {
        for (k = 0; k < duel.players[p & 1].n_grave; k++) {
            id2 = duel.players[p & 1].grave[k].id;
            if (CARD_IsMonster(id2) && CARD_GetType(id2) == 2 && CARD_GetLevel(id2) < lv && duel_grave_card_usable(p, p, k)) {
                duel_088BFC64(p, 0xE, k);
            }
        }
    }
}

void duel_088BB56C(unsigned int p, unsigned int b, int i)
{
    int id = duel.players[p & 1].hand[i].id;

    if (CARD_IsNamedMachiners(id) && id != b && duel_card_dfac8(p, id, 0)) {
        duel_088BFC64(p, 0xB, i);
    }
}

void duel_088BB618(unsigned int p, int b, int uid)
{
    unsigned int i;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        switch (duel.players[p & 1].grave[i].id) {
        case 0xFBE:
        case 0x18C5:
            if (uid != CARD_UID(duel.players[p & 1].grave[i])) {
                duel_088BFC64(p, 0xE, i);
            }
            break;
        }
    }
}

void duel_088BB708(unsigned int p, int b, int i)
{
    int uid = CARD_UID(duel.players[p & 1].hand[i]);

    if (CARD_IsMonster(duel.players[p & 1].hand[i].id) && duel_088DFCC8(uid)) {
        duel_w_089147DC->w[2] = duel_list_card_level(p, uid);
        if (duel_0884E948(duel_w_089147DC, p)) {
            duel_088BFC64(p, 0xB, i);
        }
    }
}

void duel_088BB7E4(unsigned int p)
{
    unsigned int i;
    int id;

    for (i = 0; i < duel.players[p & 1].n_grave; i++) {
        id = duel.players[p & 1].grave[i].id;
        if (CARD_IsMonster(id) && CARD_IsNamedBattery(id) && duel_grave_card_usable(p, p, i)) {
            duel_088BFC64(p, 0xE, i);
        }
    }
}
