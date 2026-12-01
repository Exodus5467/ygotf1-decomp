// @range 0x0884DF78-0x08850A70
// @rodata 0x088AEB10-0x088AEBB4
/* original file: src\duel_card\card_psp\d_card_info.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of card_db.c and card_groups.c: card tests and archetype groups */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "card_db.h"
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void EhFolder_CreateFromMemory(int slot, void *pack);
int EhFile_GetFileSize(int dir, const char *name);
void EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
unsigned short *YgSys_GetStrFromResource(void *table, int i);
int YgSys_GetLang(void);
int YgSys_IsAutoDuel(void);
int YgSys_GetLimitation(unsigned short id);         /* u16 results used unmasked here: declared int */
int YgSys_GetLimitation_Default(unsigned short id);
int YgSys_IsExtra(unsigned int bit);
void *tgModel_Create(void *data, int flags);
void tgModel_SetUniqueMotion(void *model, void *anim);
void tgModel_SetCurrentMotion(void *model, int idx, int flags);
void tgModel_SetCurrentMaterialAnimation(void *model, void *anim);
void tgModel_Animate(void *model, void *dt);
void tgModel_Draw(void *model, void *params);
int YgSys_Recipe_CompareOfQsort(const void *a, const void *b);
static int lDuelCard_CallBack(void *arg, int size);

/* Icon index for the attribute: 0 none/divine, 1 light-ish, 2 dark/earth, 3 water/fire, 4.. spells/traps. */
int CARD_GetFrame(int id)
{
    switch (CARD_GetKind(id)) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 3;
    case 3: return 3;
    case 4: return 2;
    case 5: return 2;
    case 6: return 1;
    case 7: return 1;
    case 8: return 1;
    case 9: return 0;
    case 10: return 4;
    case 11: return 5;
    case 12: return 6;
    case 13: return 7;
    case 14: return 8;
    case 15: return 9;
    default: return 0;
    }
}

/* Next card of an alternate-art cycle (Harpie Lady, Toon..., Dark Magician...). */
int CARD_GetSameCard(int id)
{
    int r;

    switch (id) {
    case 0xFA6: r = 0xFA7; break;
    case 0xFA7: r = 0xFA6; break;
    case 0x12E5: r = 0x1303; break;
    case 0x1303: r = 0x12E5; break;
    case 0xFC9: r = 0x142D; break;
    case 0x142D: r = 0xFC9; break;
    case 0xFE4: r = 0x1477; break;
    case 0x1477: r = 0x182A; break;
    case 0x182A: r = 0x182B; break;
    case 0x182B: r = 0x182C; break;
    case 0x182C: r = 0xFE4; break;
    case 0x10F4: r = 0x150B; break;
    case 0x150B: r = 0x10F4; break;
    case 0x14F9: r = 0x154F; break;
    case 0x154F: r = 0x1550; break;
    case 0x1550: r = 0x1551; break;
    case 0x1551: r = 0x14F9; break;
    case 0x1730: r = 0x1731; break;
    case 0x1731: r = 0x1730; break;
    case 0x1670: r = 0x1671; break;
    case 0x1671: r = 0x1672; break;
    case 0x1672: r = 0x1670; break;
    default: r = id; break;
    }
    return r;
}

/* Nonzero when a and b are the same card or alternate arts of each other. */
int CARD_IsThisSameCard(int a, int b)
{
    if (a == b)
        return 1;
    switch (a) {
    case 0xFA6: case 0xFA7:
        if ((unsigned int)(b - 0xFA6) < 2)
            return 1;
        break;
    case 0x12E5: case 0x1303:
        if (b == 0x12E5 || b == 0x1303)
            return 1;
        break;
    case 0xFC9: case 0x142D:
        if (b == 0xFC9 || b == 0x142D)
            return 1;
        break;
    case 0xFE4: case 0x1477: case 0x182A: case 0x182B: case 0x182C:
        if (b == 0xFE4 || b == 0x1477 || (unsigned int)(b - 0x182A) < 3)
            return 1;
        break;
    case 0x10F4: case 0x150B:
        if (b == 0x10F4 || b == 0x150B)
            return 1;
        break;
    case 0x14F9: case 0x154F: case 0x1550: case 0x1551:
        if (b == 0x14F9 || (unsigned int)(b - 0x154F) < 3)
            return 1;
        break;
    case 0x1730: case 0x1731:
        if ((unsigned int)(b - 0x1730) < 2)
            return 1;
        break;
    case 0x1670: case 0x1671: case 0x1672:
        if ((unsigned int)(b - 0x1670) < 3)
            return 1;
        break;
    }
    return 0;
}

int CARD_IsMonster(int id)
{
    int r = id != 0;

    if (r)
        r = CARD_GetAttr(id) < 8;
    return r;
}

int CARD_IsThisNormalMonster(int id)
{
    return CARD_GetKind(id) == 0;
}

/* 0 for monster attributes 0/2/4/9, 1 for the others. */
int CARD_IsThisEffectiveMonster(int id)
{
    switch (CARD_GetKind(id)) {
    case 1: case 3: case 5: case 6: case 7: case 8: case 10: case 11: case 12:
        return 1;
    default: /* 0, 2, 4, 9 */
        return 0;
    }
}

int CARD_IsThisFusionMonster(int id)
{
    return CARD_GetFrame(id) == 3;
}

int CARD_IsThisRitualMonster(int id)
{
    return CARD_GetFrame(id) == 2;
}

int CARD_IsThisToken(int id)
{
    return CARD_GetKind(id) == 9;
}

int CARD_IsThisToonMonster(int id)
{
    return CARD_GetKind(id) == 6;
}

int CARD_IsThisSpiritMonster(int id)
{
    return CARD_GetKind(id) == 7;
}

int CARD_IsThisUnionMonster(int id)
{
    return CARD_GetKind(id) == 8;
}

/* Hard-coded card families used by the story (archetype checks). */
int CARD_IsNamedToon(int id)
{
    switch (id) {
    case 0x1123: case 0x127D: case 0x127E: case 0x127F: case 0x12A5: case 0x12BE: case 0x154A:
    case 0x1561: case 0x1562: case 0x1563: case 0x1564: case 0x1565: case 0x1566:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDemon(int id)
{
    switch (id) {
    case 0xFBC: case 0x1070: case 0x107F: case 0x10AB: case 0x10D6: case 0x127F: case 0x12B5:
    case 0x13E3: case 0x1441: case 0x14B7: case 0x14CD: case 0x14DA: case 0x165A: case 0x1682:
    case 0x168C: case 0x168D: case 0x168E: case 0x168F: case 0x1690: case 0x1691: case 0x1692:
    case 0x169D: case 0x16A4: case 0x1911:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedGraveKeeper(int id)
{
    switch (id) {
    case 0x131D: case 0x1585: case 0x1586: case 0x1587: case 0x1588: case 0x1589: case 0x158A:
    case 0x158B: case 0x158C: case 0x158D:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedGuardian(int id)
{
    switch (id) {
    case 0xFFE: case 0x111C: case 0x11A7: case 0x1266: case 0x1452: case 0x164A: case 0x164B:
    case 0x164C: case 0x164D: case 0x164E: case 0x164F: case 0x18B0: case 0x18BA:
    case 0x152E: case 0x170B: /* appended after the sorted list: tests run in reverse source order */
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDarkScorpion(int id)
{
    switch (id) {
    case 0x143F: case 0x1440: case 0x1531: case 0x161E: case 0x1656: case 0x1685: case 0x1686:
    case 0x169E: case 0x16A3:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedAmazoness(int id)
{
    switch (id) {
    case 0x143E: case 0x144B: case 0x14A4: case 0x14A6: case 0x14AB: case 0x14AF: case 0x14B0:
    case 0x160D: case 0x160E: case 0x160F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedNinja(int id)
{
    switch (id) {
    case 0x117B: case 0x16B8: case 0x16B9: case 0x1754: case 0x17DF: case 0x18BE:
        return 1;
    default:
        return 0;
    }
}


int CARD_IsNamedLevel(int id)
{
    switch (id) {
    case 0x17D1: case 0x17D2: case 0x17D3: case 0x17D4: case 0x17D5: case 0x17D6: case 0x17D7:
    case 0x17D8: case 0x17D9: case 0x17DA: case 0x17DB: case 0x1812: case 0x1814: case 0x1816:
    case 0x1817: case 0x181A: case 0x1822: case 0x1823: case 0x185E: case 0x18AF: case 0x1906:
    case 0x198C:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedEHero(int id)
{
    switch (id) {
    case 0x18A6: case 0x18A7: case 0x18A8: case 0x18A9: case 0x18C8: case 0x18C9: case 0x18F9:
    case 0x1943: case 0x194D: case 0x194E: case 0x1956: case 0x1957: case 0x1958: case 0x1981:
    case 0x1987: case 0x197F: case 0x19A6: case 0x19EF: case 0x19FD: case 0x19F3: case 0x19F4:
    case 0x19FF: case 0x1A00: case 0x1A01: case 0x1A6D: case 0x1A6E: case 0x1A6F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedNeos(int id)
{
    switch (id) {
    case 0x19FD: case 0x1A6D: case 0x1A6E: case 0x1A6F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDHero(int id)
{
    switch (id) {
    case 0x1A02: case 0x1A03: case 0x1A04: case 0x1A05: case 0x1A60: case 0x1A61: case 0x1A62:
    case 0x1A63: case 0x1A64: case 0x1A65:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedOjama(int id)
{
    switch (id) {
    case 0x166A: case 0x1670: case 0x1671: case 0x1672: case 0x1681: case 0x16B3: case 0x16B4:
    case 0x16CF: case 0x17EE: case 0x1945: case 0x1946:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedBattery(int id)
{
    switch (id) {
    case 0x18C3: case 0x191C: case 0x1A2F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDarkWorld(int id)
{
    switch (id) {
    case 0x1961: case 0x1965: case 0x1966: case 0x1967: case 0x1968: case 0x1969: case 0x196A:
    case 0x1970: case 0x1973:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedBES(int id)
{
    switch (id) {
    case 0x1837: case 0x1913: case 0x1962: case 0x19BF:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedAntique(int id)
{
    switch (id) {
    case 0x18AB: case 0x18AC: case 0x18AD: case 0x19AA: case 0x19AD: case 0x19AE: case 0x19B2:
    case 0x19BB:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedSphinx(int id)
{
    switch (id) {
    case 0x152E: case 0x17C7: case 0x17C8: case 0x17C9: case 0x18B1: case 0x18B2:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedMachiners(int id)
{
    switch (id) {
    case 0x189E: case 0x189F: case 0x18A0: case 0x18A4:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedHarpie(int id)
{
    switch (id) {
    case 0xFE4: case 0xFE5: case 0x1128: case 0x1246: case 0x1477: case 0x181F: case 0x182A:
    case 0x182B: case 0x182C: case 0x183F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedRoid(int id)
{
    switch (id) {
    case 0x157B: case 0x18EF: case 0x18F0: case 0x18F1: case 0x18F2: case 0x18F3: case 0x18F4:
    case 0x18F5: case 0x18FA: case 0x18FB: case 0x19F4: case 0x1A50: case 0x1A52: case 0x1A53:
    case 0x1A56: case 0x1A58: case 0x1A59: case 0x1A5C:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedVehicloid(int id)
{
    switch (id) {
    case 0x1A53: case 0x1A5C:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedCocoon(int id)
{
    switch (id) {
    case 0x1A6C:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedNeoSpacian(int id)
{
    switch (id) {
    case 0x1A70: case 0x1A74: case 0x1A75:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedArien(int id)
{
    switch (id) {
    case 0x1A90: case 0x1A91: case 0x1A92: case 0x1A93: case 0x1A94: case 0x1A95:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedWhiteKnight(int id)
{
    switch (id) {
    case 0x1AAA: case 0x1AAB: case 0x1AAC: case 0x1AAD:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedMythicalBeast(int id)
{
    switch (id) {
    case 0x1291: case 0x1294: case 0x1B2A: case 0x1B2B: case 0x1B2C: case 0x1B2D:
        return 1;
    default:
        return 0;
    }
}

/* Alternate ids of a card (fusion material groups): writes up to 2 ids to out, returns the count.
   0x1823 and 0x1906 both break to the shared "return 0" (the delay-slot copy goes to the first branch). */
int CARD_IsTextedMonster(int id, int *out)
{
    int tmp[2];

    if (out == 0)
        out = tmp;
    switch (id) {
    case 0x17D1: out[0] = 0x1822; return 1;
    case 0x17D2: out[0] = 0x17D3; return 1;
    case 0x17D3: out[0] = 0x17D4; return 1;
    case 0x17D4: out[0] = 0x17D3; return 1;
    case 0x17D5: out[0] = 0x17D6; return 1;
    case 0x17D6: out[0] = 0x17D5; return 1;
    case 0x17D7: out[0] = 0x17D8; return 1;
    case 0x17D8: out[0] = 0x1823; return 1;
    case 0x17D9: out[0] = 0x17DA; return 1;
    case 0x17DA: out[0] = 0x17DB; return 1;
    case 0x17DB: out[0] = 0x17DA; return 1;
    case 0x1812: out[0] = 0x1814; return 1;
    case 0x1814: out[0] = 0x1816; return 1;
    case 0x1816: out[0] = 0x1814; return 1;
    case 0x1817: out[0] = 0x181A; return 1;
    case 0x181A: out[0] = 0x1817; return 1;
    case 0x1822: out[0] = 0x17D1; out[1] = 0x185E; return 2;
    case 0x1823: break;
    case 0x185E: out[0] = 0x1822; out[1] = 0x18AF; return 2;
    case 0x18AF: out[0] = 0x185E; return 1;
    case 0x1906: break;
    case 0x198C: out[0] = 0x17DB; return 1;
    case 0x1A6C: out[0] = 0x1A70; return 1;
    default: break;
    }
    return 0;
}

/* 0 none, 1 or 2: hard-coded card lists (the last id of each list was appended out of order). */
int CARD_IsThisReverseMonster(int id)
{
    switch (id) {
    case 0xFCE: case 0xFF9: case 0xFFA: case 0x100C: case 0x1051: case 0x1086: case 0x10B0:
    case 0x1152: case 0x1174: case 0x117B: case 0x1190: case 0x119B: case 0x11C2: case 0x11C3:
    case 0x11D8: case 0x11ED: case 0x11F0: case 0x11F5: case 0x1200: case 0x1209: case 0x1227:
    case 0x1280: case 0x1282: case 0x12A1: case 0x12A9: case 0x130F: case 0x1331: case 0x133B:
    case 0x1369: case 0x136A: case 0x13AB: case 0x13AD: case 0x13B0: case 0x13B4: case 0x13BD:
    case 0x1412: case 0x1413: case 0x144E: case 0x144F: case 0x1481: case 0x1489: case 0x148B:
    case 0x14C9: case 0x14CD: case 0x14CE: case 0x14EF: case 0x14FB: case 0x1525: case 0x1530:
    case 0x1585: case 0x1587: case 0x1590: case 0x1593: case 0x1595: case 0x15DD: case 0x1613:
    case 0x1618: case 0x161D: case 0x161F: case 0x1623: case 0x1647: case 0x1689: case 0x16B8:
    case 0x16BA: case 0x16C2: case 0x178E: case 0x1795: case 0x179A: case 0x17D5: case 0x17E0:
    case 0x17EA: case 0x17EC: case 0x1839: case 0x1877: case 0x189F: case 0x18B5: case 0x18BE:
    case 0x18BF: case 0x18C0: case 0x18C1: case 0x18C2: case 0x1A1B: case 0x1A29: case 0x1A2A:
    case 0x1A90:
        return 1;
    case 0x14FD: case 0x1503: case 0x1526: case 0x1527: case 0x1534: case 0x1535: case 0x1694:
    case 0x16AB: case 0x17EE:
        return 2;
    default:
        return 0;
    }
}

/* 0..5: hard-coded card classes used by the icon/group tests below. */
int CARD_GetSpecialSummonMonsterType(int id)
{
    switch (id) {
    case 0xFDE: case 0xFDF: case 0xFE9: case 0x111C: case 0x112E: case 0x128C: case 0x138A:
    case 0x127D: case 0x127E: case 0x127F: case 0x12A5: case 0x154A: case 0x146E: case 0x13E9:
    case 0x14FC: case 0x1466: case 0x1483: case 0x1484: case 0x1485: case 0x1486: case 0x1487:
    case 0x1578: case 0x16C5: case 0x16C6: case 0x16C7: case 0x16C8: case 0x16C9: case 0x16CB:
    case 0x16E4: case 0x1534:
        return 1;
    case 0x1758: case 0x176C: case 0x17C2: case 0x17C6: case 0x1894: case 0x1895: case 0x18B4:
    case 0x18B9: case 0x18E8: case 0x1982: case 0x198C: case 0x19A3: case 0x19A4: case 0x19A5:
    case 0x19A6: case 0x19C8: case 0x19CA: case 0x19F0: case 0x1A65:
        return 2;
    case 0xFE5: case 0x1117:
        return 3;
    case 0x1643: case 0x1644: case 0x1645: case 0x167C: case 0x181A: case 0x1788: case 0x17D4:
    case 0x17DB: case 0x1816: case 0x186B: case 0x1906: case 0x1951: case 0x19A8: case 0x19A9:
    case 0x19CD: case 0x19CE: case 0x18A4:
        return 4;
    case 0x17C9:
        return 5;
    default:
        return 0;
    }
}

int CARD_IsThisSpecialSummonMonster(int id)
{
    switch (CARD_GetFrame(id)) {
    case 0:
        return 0;
    case 3: case 2:
        return 1;
    default:
        return CARD_GetSpecialSummonMonsterType(id) > 0;
    }
}

int CARD_IsThisNormalSummonMonster(int id)
{
    switch (id) {
    case 0x17C4:
        return 0;
    default:
        return !CARD_IsThisSpecialSummonMonster(id);
    }
}

int CARD_IsSelfSpecialSummonMonster(int id)
{
    switch (id) {
    case 0x15B1: case 0x15B4: case 0x15F9: case 0x15FA: case 0x1953: case 0x1954: case 0x1A6D:
    case 0x1A6E: case 0x1A6F: case 0x1299: case 0x1488: case 0x164C: case 0x1806: case 0x18F6:
    case 0x18F9: case 0x196B: case 0x196C: case 0x196D: case 0x196E: case 0x19AA: case 0x19F7:
    case 0x19F8: /* first test's delay slot holds the prologue store, so the next case gets the beql */
        return 1;
    default:
        return CARD_GetSpecialSummonMonsterType(id) < 3;
    }
}

int CARD_IsAbleToSpecialSummon(int id)
{
    if (CARD_IsThisSpiritMonster(id) != 0)
        return 0;
    switch (id) {
    case 0x16EC: case 0x1725: case 0x1729: case 0x1771: case 0x17BC: case 0x18AB: case 0x18AC:
    case 0x18E0: case 0x1905: case 0x1938: case 0x193B: case 0x1985: case 0x1986: case 0x19A8:
    case 0x19A9: case 0x19CD: case 0x19CE: case 0x1A40: case 0x1A62: case 0x1B2E: case 0x1B2F:
    case 0x157D: case 0x157E: case 0x15FC: case 0x18C8: case 0x18C9: case 0x1943: case 0x1956:
    case 0x1958: case 0x1957: case 0x1981: case 0x1987: case 0x19EF: case 0x19F3: case 0x19F4:
    case 0x19FF: case 0x1A00: case 0x1A01: case 0x1A4E: case 0x1A58:
        return 0;
    }
    switch (CARD_GetSpecialSummonMonsterType(id)) {
    case 2: case 4:
        return 0;
    default:
        return 1;
    }
}

int CARD_IsAbleToSpecialSummonFromFusion(int id)
{
    switch (id) {
    case 0x15B1: case 0x15B4: case 0x15F9: case 0x15FA: case 0x1953: case 0x1954: case 0x1A6D:
    case 0x1A6E: case 0x1A6F:
        return 0;
    default:
        return 1;
    }
}

/* 1..3 from the card type (22/23 = fusion/ritual-like) and prop5_hi, else a hard-coded list. */
int CARD_GetSpellSpeed(int id)
{
    int type = CARD_GetType(id);
    int hi = CARD_GetIcon(id);

    switch (type) {
    case 23:
        if (hi == 1)
            return 3;
        return 2;
    case 22:
        if (hi == 5)
            return 2;
        return 1;
    default:
        switch (id) {
    case 0xFE0: case 0x1119: case 0x111A: case 0x111B: case 0x148C: case 0x13A7: case 0x14B6:
    case 0x14C7: case 0x158A: case 0x1594: case 0x15FC: case 0x168F: case 0x16B9: case 0x1771:
    case 0x1774: case 0x17C2: case 0x17C6: case 0x17D4: case 0x183A: case 0x1906: case 0x1936:
    case 0x1A24: case 0x1A25: case 0x1A60: case 0x1AAC: case 0x1B2C:
            return 2;
        default:
            return 1;
        }
    }
}

int CARD_IsThisTurnCountShowCard(int id)
{
    switch (id) {
    case 0xFF9: case 0x1009: case 0x1102: case 0x1400: case 0x1810: case 0x1AA3: case 0x149D:
    case 0x14AC: case 0x159C: case 0x17A1: case 0x187C: case 0x1A7E: case 0x1AA9: case 0x123B:
    case 0x12C8: case 0x169C: case 0x188C: case 0x130D: case 0x131A: case 0xFEE: case 0x1529:
    case 0x15A0: case 0x15EE: case 0x180F: case 0x1909:
        return 1;
    default:
        return 0;
    }
}

int CARD_GetMagicCounterCapacity(int id)
{
    switch (id) {
    case 0x128E: return 1;
    case 0x1610: return 3;
    case 0x1611: return 3;
    case 0x1615: return 255;
    case 0x1617: return 1;
    case 0x161A: return 3;
    case 0x1624: return 255;
    case 0x1695: return 255;
    case 0x16DE: return 255;
    case 0x186A: return 255;
    case 0x1817: return 5;
    case 0x1983: return 255;
    default: return 0;
    }
}

int CARD_IsThisMagicCounterGenerateCard(int id)
{
    switch (id) {
    case 0x1610: case 0x1611: case 0x1615: case 0x161A: case 0x1695: case 0x16DE: case 0x186A:
    case 0x1983:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsThisCounterUseCard(int id)
{
    switch (id) {
    case 0x16FE: case 0x1837: case 0x18F8: case 0x1913: case 0x1962: case 0x19B2: case 0x19BF: case 0x1A8D:
        return 1;
    case 0x1A0C:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsOnePlayerTargetCard(int id)
{
    switch (id) {
    case 0x10F8: case 0x10F9: case 0x10FA: case 0x10FB: case 0x10FC: case 0x12E8: case 0x10FD:
    case 0x10FE: case 0x10FF: case 0x1100: case 0x12E9: case 0x1307: case 0x1804: case 0x12CC:
    case 0x12EC: case 0x12FA: case 0x1324: case 0x1325: case 0x12CE: case 0x12F0: case 0x132B:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsEffectiveMonsterInHand(int id)
{
    switch (id) {
    case 0xFE0: case 0xFEE: case 0x114F: case 0x158A: case 0x1594: case 0x168F: case 0x1774:
    case 0x179C: case 0x1A24: case 0x1A25: case 0x1A60:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsAbleToUseEffectInRivalField(int id)
{
    switch (id) {
    case 0x1232: case 0x149C: case 0x1A67: case 0x1517:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsThisFusionSubstitute(int id)
{
    switch (id) {
    case 0x1013: case 0x10A8: case 0x10B3: case 0x1228: case 0x179C: case 0x1870: case 0x1871:
    case 0x1872:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsAbleToUseSubstitute(int id)
{
    switch (id) {
    case 0x14B6: case 0x14C7: case 0x14DA: case 0x157E: case 0x18FB: case 0x18FC: case 0x18FD:
    case 0x1936: case 0x1955: case 0x19D6: case 0x1A53:
        return 0;
    default:
        return 1;
    }
}

int CARD_IsThisCantChangeController(int id)
{
    switch (id) {
    case 0x1652: case 0x170A: case 0x17D2:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsThisCantDisableCard(int id)
{
    switch (id) {
    case 0x12D3: case 0x147E:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsThisMagicSetMonster(int id)
{
    switch (id) {
    case 0x1A9F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsThisCantSetMagic(int id)
{
    switch (id) {
    case 0x1497: case 0x1498: case 0x1499: case 0x149A: case 0x17AD: case 0x17AE:
        return 1;
    default:
        return 0;
    }
}

/* Alternate-art id of the 0x164A..0x164F series (0 when not one of them). */
int CARD_GetThisMonstersWeapon(int id)
{
    switch (id) {
    case 0x164A: return 0x165C;
    case 0x164B: return 0x165D;
    case 0x164C: return 0x165E;
    case 0x164D: return 0x165F;
    case 0x164E: return 0x1660;
    case 0x164F: return 0x1661;
    default: return 0;
    }
}
