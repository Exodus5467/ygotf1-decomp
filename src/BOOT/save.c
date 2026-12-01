// @range 0x0883E670-0x0883F340
/* Save state ("sysstate"): new game defaults, checksum, player name, day counter, money and the
   duel record counters. Continues the game.c unit (main.c, main2.c). */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "allegrex.h"

int sceUtilityGetSystemParamString(int id, char *out, int size);
int sceOpenPSIDGetOpenPSID(void *psid);
int YgSys_GetLang(void);
void YgSys_SetDefaultLang(void);
void YgSys_SetLang(int);
void sceCccUTF8toUTF16(unsigned short *dst, int max, const char *src);
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);
void YgSys_SetDeckCount(int which, unsigned int v);
void YgSys_SetCardInDeck(int which, int i, int v);
void YgSys_UpdateTrunk(int id, int dir);
void YgSys_SetMarkNormal(int id);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
unsigned short *YgSys_wcscpy(unsigned short *, const unsigned short *);
int YgSys_GetBoxStatus(int id);
void YgSys_SetBoxStatus(int id, int value);
void lYgSys_InitGameSetting(void);
void YgSys_SetDefaultLimitationList(void);
int CARD_IsThisToken(int id);

void YgSys_InitPersonalInfo(void)
{
    SaveExtra *x;            /* declaration order sets $s-registers and stack slots (first = highest) */
    unsigned int i;
    SysSave *s;
#if VERSION == VERSION_JP
    int n;
    unsigned short *src;
    unsigned short *dst;
#else
    unsigned short *src;
    unsigned short *dst;
    int n;
    int lang;
#endif
    RecipeData rec;
    char nick[128];
    unsigned short nick16[32];

    s = YgSys_GetPersonalInfoPtr();
    x = YgSys_GetDuelRecordPtr();
#if VERSION == VERSION_JP
    memset(s, 0, SYSSAVE_USED);
    YgSys_SetDefaultLang();
#else
    lang = YgSys_GetLang();
    memset(s, 0, SYSSAVE_USED);
    YgSys_SetLang(lang);
#endif
    sceUtilityGetSystemParamString(1, nick, 0x80);
    sceCccUTF8toUTF16(nick16, 0x1F, nick);
    n = 0;
    src = nick16;
    dst = s->name;
    do {
        if (*src == 0)
            break;
        if (*src == '$') { /* '$' is the text engine's escape */
            *dst = '$';
            dst++;
        }
        *dst = *src;
        n++;
        src++;
        dst++;
    } while (n < 8);
    YgSys_Recipe_Id2Deck(0, &rec);
    YgSys_SetDeckCount(1, rec.n_main);
    for (i = 0; i < rec.n_main; i++) {
        YgSys_SetCardInDeck(1, i, rec.main_ids[i]);
        YgSys_UpdateTrunk(rec.main_ids[i], 1);
        YgSys_SetMarkNormal(rec.main_ids[i]);
    }
    YgSys_SetDeckCount(2, rec.n_extra);
    for (i = 0; i < rec.n_extra; i++) {
        YgSys_SetCardInDeck(2, i, rec.extra_ids[i]);
        YgSys_UpdateTrunk(rec.extra_ids[i], 1);
        YgSys_SetMarkNormal(rec.main_ids[i]); /* sic: original indexes the main list */
    }
    YgSys_SetDeckCount(3, rec.n_side);
    for (i = 0; i < rec.n_side; i++) {
        YgSys_SetCardInDeck(3, i, rec.side_ids[i]);
        YgSys_UpdateTrunk(rec.side_ids[i], 1);
        YgSys_SetMarkNormal(rec.main_ids[i]); /* sic */
    }
    YgSys_wcscpy(s->deck_name, YgSys_Recipe_GetNameFromID(0));
    YgSys_SetBoxStatus(0, 2);
    YgSys_SetBoxStatus(1, 2);
    YgSys_SetBoxStatus(3, 2);
    YgSys_SetBoxStatus(4, 2);
    sceOpenPSIDGetOpenPSID(s->psid);
    lYgSys_InitGameSetting();
    YgSys_SetDefaultLimitationList();
    x->unk94 = 0x92784;
    x->unk98 = 999;
#if VERSION == VERSION_JP
    s->version = 0x10001;
#else
    s->version = 0x10002;
#endif
}

void YgSys_SetRndSeed(unsigned int v)
{
    gYgSys.rand_state = v;
}

unsigned int rand(void)
{
    gYgSys.rand_state = gYgSys.rand_state * 0x343FD + 0x269EC3;
    return ALLEGREX_EXT(gYgSys.rand_state, 16, 15);
}

unsigned char *YgSys_GetResourceHandle(void)
{
    return _binary_interface_bin;
}

SysSave *YgSys_GetPersonalInfoPtr(void)
{
    return (SysSave *)&gYgSys.save;
}

/* Sum of (address low 16 bits XOR halfword) over the save body; returns nonzero when it changed. */
int YgSys_IsUpdatedPersonalInfo(void)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    unsigned short *p = (unsigned short *)s->psid;
    unsigned int sum = 0;
    unsigned int chk;
    int changed;
    int i;

    for (i = 0; i < ((SYSSAVE_USED - 0xC) / 2); i++) {
        sum += ((unsigned int)p & 0xFFFF) ^ *p;
        p++;
    }
    chk = ~sum - ((SYSSAVE_USED - 0xC) / 2);
    changed = gYgSys.save_checksum != chk;
    gYgSys.save_checksum = chk;
    return changed;
}

int YgSys_GetPersonalInfoSize(void)
{
    return SYSSAVE_USED;
}

void YgSys_SetUserName(const void *name)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(s->name, name, sizeof s->name);
}

unsigned short *YgSys_GetUserName(void)
{
    return YgSys_GetPersonalInfoPtr()->name;
}

/* Progress needed to finish `day`: 7 on day 1, then each day 1/7 longer than the previous.
   The original is this loop unrolled by 8. `i = 1` depois do primeiro teste: o li a3,1 vai para o atraso do bnezl. */
int lYgSys_Lv2Exp(int day)
{
    int i;
    int step, total;

    if (day > 99)
        return 0;
    i = 1;
    switch (day) {
    case 0:
        return 0;
    case 1:
        return 7;
    }
    total = step = 7;
    for (; i < day; i++) {
        step += step / 7;
        total += step;
    }
    return total;
}

int YgSys_GetLevel(void)
{
    return YgSys_GetPersonalInfoPtr()->day + 1;
}

/* Adds progress and returns how many days passed (0 when already at day 99). */
int YgSys_AddExp(int delta)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    int day = s->day;

    if (day == 99)
        return 0;
    s->day_progress += delta;
    while (lYgSys_Lv2Exp(s->day + 1) <= s->day_progress)
        s->day++;
    return s->day - day;
}

int YgSys_GetExp(int which)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    int t = lYgSys_Lv2Exp(s->day + 1);

    switch (which) {
    case 0:
        return s->day_progress;
    case 1:
        return t;
    case 2:
        if (t == 0)
            return 0;
        t -= s->day_progress; /* na própria variável: o subu vai para o atraso do b (rodada 35) */
        return t;
    }
    return 0;
}

int YgSys_GetDuelPoint(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    return (&s->money)[i];
}

void YgSys_UpdateDuelPoint(int delta)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    s->money += delta;
    if (s->money < 0)
        s->money = 0;
    if (s->money > 999999999)
        s->money = 999999999;
    if (delta > 0) {
        s->money_total += delta;
        if (s->money_total > 999999999)
            s->money_total = 999999999;
    }
}

DuelRecords *YgSys_GetScorePtr(void)
{
    return &YgSys_GetPersonalInfoPtr()->records;
}

void YgSys_GetVsRecord2(int which, unsigned int *out)
{
    DuelRecords *r = YgSys_GetScorePtr();

    switch (which) {
    case 0:
        out[0] = r->total[0];
        out[1] = r->total[1];
        out[2] = r->total[2];
        break;
    case 1: /* sic: entry 0, not 1 */
        out[0] = r->opp[0].count[0];
        out[1] = r->opp[0].count[1];
        out[2] = r->opp[0].count[2];
        break;
    default:
        out[0] = r->opp[which].count[0];
        out[1] = r->opp[which].count[1];
        out[2] = r->opp[which].count[2];
        break;
    }
}

SaveExtra *YgSys_GetDuelRecordPtr(void)
{
    return (SaveExtra *)((unsigned char *)YgSys_GetScorePtr() + 0x51C);
}

/* kind 1..3 = result kind; opp1/opp2 = opponent indexes (1 = none). */
void YgSys_AddVsRecord(int kind, int opp1, int opp2)
{
    DuelRecords *r = YgSys_GetScorePtr();

    if (opp1 < 0 || opp1 == 1)
        return;
    switch (kind) {
    case 1:
        if (r->total[0] < 999999)
            r->total[0]++;
        if (r->opp[opp1].count[0] < 999)
            r->opp[opp1].count[0]++;
        if (opp2 == 0 || opp2 > 1) {
            if (r->opp[opp2].count[0] < 999)
                r->opp[opp2].count[0]++;
        }
        if (r->streak < 999999)
            r->streak++;
        if (r->best_streak < r->streak)
            r->best_streak = r->streak;
        r->streak2 = 0;
        if (r->streak >= 10)
            YgSys_SetBoxStatus(0x1D, 2);
        break;
    case 2:
        if (r->total[1] < 999999)
            r->total[1]++;
        if (r->opp[opp1].count[1] < 999)
            r->opp[opp1].count[1]++;
        if (opp2 == 0 || opp2 > 1) {
            if (r->opp[opp2].count[1] < 999)
                r->opp[opp2].count[1]++;
        }
        if (r->streak2 < 999999)
            r->streak2++;
        if (r->best_streak2 < r->streak2)
            r->best_streak2 = r->streak2;
        r->streak = 0;
        if (YgSys_GetBoxStatus(0x1D) == 2)
            YgSys_SetBoxStatus(0x1D, 1);
        if (YgSys_GetBoxStatus(0x1E) == 0 && r->streak2 >= 10)
            YgSys_SetBoxStatus(0x1E, 2);
        break;
    case 3:
        if (r->total[2] < 999999)
            r->total[2]++;
        if (r->opp[opp1].count[2] < 999)
            r->opp[opp1].count[2]++;
        if (opp2 == 0 || opp2 > 1) {
            if (r->opp[opp2].count[2] < 999)
                r->opp[opp2].count[2]++;
        }
        r->streak2 = 0;
        r->streak = 0;
        if (YgSys_GetBoxStatus(0x1D) == 2)
            YgSys_SetBoxStatus(0x1D, 1);
        break;
    }
}

unsigned short YgSys_GetVsRecord(int which, int i)
{
    DuelRecords *r = YgSys_GetScorePtr();
    unsigned short v = 0;

    switch (which) {
    case 0:
        v = r->opp[i].count[0];
        break;
    case 1:
        v = r->opp[i].count[1];
        break;
    case 2:
        v = r->opp[i].count[2];
        break;
    }
    return v;
}

int YgSys_IsToken(int id)
{
    return CARD_IsThisToken(id);
}
