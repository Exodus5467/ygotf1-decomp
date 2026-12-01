// @range 0x0883DF04-0x088433E8
// @data 0x088EE2E8-0x088EE8BC
// @rodata 0x08875598-0x08875600
// @asm 0x08840A78-0x08840D08
/* original file: src\main\ygsys.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was main.c (after main), save.c, inv.c, cfg.c, deck.c, wstr.c and wfmt.c (up to YgSys_GetStrFromResource):
   the game system: globals and accessors, personal info and save layout, card trunk/box, config, chapters, decks,
   character text, strings and formatting */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"
#include "game.h"
int YgSys_IsSoftResetDisable(void);
void EhFileUMD_CreatePathTable(int pool_size);
void movie_destroy_force(void);
void YgAdh_CreateFpl(void);
int EfScrSys_RegistToEhsys(void);
int YgFont_Init(int);
int YgFont_SetPckt(int);
void EhPad_SetPowerHold(int);
void EhGum_SetMatrixStack(void *, int, int, int, int);
int YgSys_SndInit(void);
void YgAdh_Update(void);
void YgSys_SndCvCue_Act(void);
void Snd_Main(void);
void YgSys_SndCvCue_Reset(void);
void YgSys_SetDefaultLang(void);
int YgSys_GetBoxStatus(int id);
void YgSys_SetBoxStatus(int id, int value);
void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_SetPtr(void *base);
void *EhPckt_GetPtr(void);
void EhPckt_Close(void *list);
void sceGuClearColor(int);
void sceGuClearDepth(int);
void sceGuClearStencil(int);
void sceGuClear(int);
void EhfDraw_SetCurrentFrame(void *ehf, int frame);
void EhfDraw_SetLoopRange(void *ehf, int a, int b);
unsigned int *EhGe_GetInfo(void);
void *EhfDraw_SetupViewPre(void *ctx);
void *EhfDraw_DrawParam(void *ctx, void *ehf, void *frame);
void *EhfDraw_SetupViewPost(void *ctx);
void YgSys_SetTutolial(int);
void YgSys_SetMessageSpeed(int);
void YgSys_SetDuelActionSpeed(int);
void YgSys_SetDuelOption(int which, int on);
void YgSys_SndSetVolume(int channel, int vol);
void EhFolder_CreateFromMemory(int slot, void *pack);
void *EhHeap_Create(void *mem, int size);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
extern unsigned char lView_MatrixStack[];   /* 0x08905780 */
static int exitFunction(int arg1, int arg2, void *common);
void lSoftReset(void);
void YgSys_InitApplication(void);
void YgSys_SetLoading(int on);
void YgSys_SubProc(void);
static void lYgSys_DrawLoading(void);
void lYgSys_InitGameSetting(void); /* also called from YgSys_InitPersonalInfo (asm) */
void YgSys_srandRTC(void);

unsigned char *lYgSys_GetModeShiftWorkPtr(void)
{
    return gYgSys.info;
}

unsigned int YgSys_IsDebugFlag(unsigned int mask)
{
    return gYgSys.sysflags & mask;
}

void YgSys_SetDebugFlag(int on, unsigned int mask)
{
    if (on)
        gYgSys.sysflags |= mask;
    else
        gYgSys.sysflags &= ~mask;
}

int YgSys_IsExtra(unsigned int bit)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    return (s->flags & (1 << bit)) != 0;
}

void YgSys_SetExtra(unsigned int bit)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    s->flags |= 1 << bit;
}

void YgSys_InitDuelFrame(void)
{
    gYgSys.frame_counter = 0;
}

unsigned int YgSys_GetDuelFrame(void)
{
    return gYgSys.frame_counter;
}

unsigned int YgSys_rand(void)
{
    return rand_next();
}

void YgSys_srandRTC(void)
{
    unsigned long long tick;

    sceRtcGetCurrentTick(&tick);
    srand((unsigned int)tick);
}

void YgSys_SubProc(void)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s->play_counter < 0xFFFFFFFFF) /* 9 F's in the original: promotes to 64-bit */
        s->play_counter++;
    if (!YgSys_GetBoxStatus(0x1B) && s->play_counter >= 0x20F580) /* 20 hours at 30 fps */
        YgSys_SetBoxStatus(0x1B, 2);
    gYgSys.frame_counter++;
    if (gYgSys.overlay_enabled)
        lYgSys_DrawLoading();
    YgSys_SndCvCue_Act();
    Snd_Main();
}

void YgSys_SetNetActiveState(int v) { gYgSys.var_a98 = v; }
int YgSys_IsNetActive(void) { return gYgSys.var_a98; }
void YgSys_SetGameData(int v) { gYgSys.var_a94 = v; }
int YgSys_IsGameData(void) { return gYgSys.var_a94; }
void YgSys_SoftResetDisable(int v) { gYgSys.var_a90 = v; }
int YgSys_IsSoftResetDisable(void) { return gYgSys.var_a90; }
void YgSys_SetAutoDuel(int v) { gYgSys.var_a8c = v; }
int YgSys_IsAutoDuel(void) { return gYgSys.var_a8c; }

/* Some cards map to fixed event slots, others to `kind`-relative ones. O original guarda os 22 blocos mortos dos
   case (modo sem limpeza): o gatilho sem código é a chamada, sem uso do resultado, de um static inline com
   `if (s == 0) return 0;` como único conteúdo do case 0x18c8 (rodada 35, ver docs/matching.md). */
static inline int stat_save_ok(SysSave *s)
{
    if (s == 0) {
        return 0;
    }
    return 1;
}

void YgSys_SetMovieFlag(int card_id, int kind)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    switch (card_id) {
    case 0x18c8: stat_save_ok(s); break;
    case 0x1956: kind += 2; break;
    case 0x1943: kind += 4; break;
    case 0x19ef: kind += 6; break;
    case 0x18fa: kind += 8; break;
    case 0x17ef: kind += 10; break;
    case 0x1955: kind += 12; break;
    case 0x17ee: kind += 14; break;
    case 0x198c: kind += 16; break;
    case 0x1951: kind += 18; break;
    case 0x18fc: kind += 20; break;
    case 0x18fd: kind += 22; break;
    case 0x18ab: kind += 24; break;
    case 0x1894: kind += 26; break;
    case 0x1895: kind += 28; break;
    case 0x1788: kind += 30; break;
    case 0x1441: kind += 32; break;
    case 0x19f8: kind += 34; break;
    case 0x19a5: kind += 36; break;
    case 0x19a4: kind += 38; break;
    case 0x19a3: kind += 40; break;
    case 0xFBB: kind = 42; break;
    case 0x1468: kind = 43; break;
    default: return;
    }
    s->event_seen[kind] = 1;
}

void YgSys_SetPackFlag(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    s->flag_3e38[i] = 1;
}

/* Static display list that draws the loading animation on layer 0 */
void YgSys_SetLoading(int on)
{
    void *base;
    unsigned int size;
    int n;

    if (on) {
        if (gYgSys.overlay_enabled)
            return;
        EhPckt_SetPtr(base = EhPckt_Open(0, &size)); /* written inside the call: matches */
        sceGuStart(2, base, size);
        sceGuClearColor(0);
        sceGuClearDepth(0);
        sceGuClearStencil(0);
        sceGuClear(0x17);
        base = EhPckt_GetPtr();
        n = sceGuFinish();
        EhPckt_Close((unsigned char *)base + n - 8);
        EhfDraw_SetCurrentFrame(gYgSys.loading_ehf, 0);
        EhfDraw_SetLoopRange(gYgSys.loading_ehf, 0, 0x35);
        gYgSys.overlay_enabled = 1;
    } else if (gYgSys.overlay_enabled) {
        gYgSys.overlay_enabled = 0;
    }
}

static void lYgSys_DrawLoading(void)
{
    unsigned int frame[24];
    void *ctx;

    memset(frame, 0, sizeof frame);
    frame[0] = *EhGe_GetInfo();
    ctx = EhPckt_Open(4, 0);
    ctx = EhfDraw_SetupViewPre(ctx);
    ctx = EhfDraw_DrawParam(ctx, gYgSys.loading_ehf, frame);
    ctx = EhfDraw_SetupViewPost(ctx);
    EhPckt_Close(ctx);
}

void lYgSys_InitGameSetting(void)
{
    YgSys_SetTutolial(1);
    YgSys_SetMessageSpeed(0);
    YgSys_SetDuelActionSpeed(1);
    YgSys_SetDuelOption(0, 1);
    YgSys_SetDuelOption(2, 1);
    YgSys_SetDuelOption(3, 0);
    YgSys_SndSetVolume(0, 12);
    YgSys_SndSetVolume(1, 12);
    YgSys_SndSetVolume(2, 12);
}

void YgSys_InitApplication(void)
{
    EhFolder_CreateFromMemory(0, _binary_cname_bin);
    EhFolder_CreateFromMemory(0, _binary_interface_bin);
    EhFolder_CreateFromMemory(0, _binary_interface_bin_end);
    EhFolder_CreateFromMemory(0, pack_loading);
    EhFolder_CreateFromMemory(0, _binary_sysmsg_bin);
    memset(&gYgSys, 0, sizeof gYgSys);
    YgSys_SndCvCue_Reset();
    gYgSys.heap = EhHeap_Create(gYgHeap, 0x4000);
    YgSys_srandRTC();
    gYgSys.rand_state = rand_next();
    gYgSys.loading_ehf = EhFolder_SearchFile(pack_loading, "loading.ehf", 0);
    YgSys_SetDefaultLang();
    lYgSys_InitGameSetting();
}

#include "allegrex.h"
int sceUtilityGetSystemParamString(int id, char *out, int size);
int sceOpenPSIDGetOpenPSID(void *psid);
int YgSys_GetLang(void);
void YgSys_SetLang(int);
void sceCccUTF8toUTF16(unsigned short *dst, int max, const char *src);
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);
void YgSys_SetDeckCount(int which, unsigned int v);
void YgSys_SetCardInDeck(int which, int i, int v);
void YgSys_UpdateTrunk(int id, int dir);
void YgSys_SetMarkNormal(int id);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
unsigned short *YgSys_wcscpy(unsigned short *, const unsigned short *);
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

int DuelCard_GetIndexFromMRK(int id);
int CARD_IsThisFusionMonster(int id);
unsigned short *YgSys_wcsncpy(unsigned short *, const unsigned short *, unsigned int);
unsigned short *YgSys_GetSysMessage(int i);

static InvRec *YgSys_GetTrunkFromMRK(int id)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    int idx = DuelCard_GetIndexFromMRK(id);

    if (idx == 0 || CARD_IsThisToken(id))
        return 0;
    return &s->inv[idx];
}

int YgSys_GetTrunk(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->count;
    return 0;
}

void YgSys_SetTrunk(unsigned short id, int n)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (n > 99) {
        if (n < 0) /* sic: unreachable */
            return;
    }
    if (r->count == 0) {
        if (n)
            r->state = 1;
        else
            r->state = 0;
    } else {
        r->state = 2;
    }
    r->count = n;
}

/* dir 0: one less (not below 0); otherwise one more (up to 99) and mark as seen */
/* Old-style (K&R) definition: the callers above pass an int (their prototype), the body takes it as unsigned short. */
void YgSys_UpdateTrunk(id, dir)
    unsigned short id;
    int dir;
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (dir != 0) {
        if (r->state == 0)
            r->state = 1;
        if (r->count < 99)
            r->count = r->count + 1;
    } else {
        if (r->count != 0)
            r->count--;
    }
}

/* Old-style (K&R) definition: the callers above pass an int (their prototype), the body takes it as unsigned short. */
void YgSys_SetMarkNormal(id)
    unsigned short id;
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->state = 2;
}

int YgSys_IsMarkNew(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->state == 1;
    return 0;
}

int YgSys_GetMark(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->state;
    return 0;
}

void YgSys_SetDelivery(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->bit7 = 1;
}

int YgSys_IsDelivery(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->bit7;
    return 1;
}

void YgSys_SetVisible(unsigned short id, int on)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (on)
        r->flag7b = 1;
    else
        r->flag7b = 0;
}

int YgSys_IsVisible(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag7b;
    return 0;
}

void YgSys_SetRental(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->flag0 = 1;
}

int YgSys_IsRental(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag0;
    return 0;
}

void YgSys_SetReplace(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->flag3 = 1;
}

int YgSys_IsReplace(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag3;
    return 0;
}

void YgSys_SetCardOffset(unsigned short id, int v)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0 && v >= 0 && v < 8)
        r->hi = v;
}

int YgSys_GetCardOffset(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->hi;
    return 0;
}

void YgSys_SetLimitationTitle(const unsigned short *name)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s == 0)
        return;
    memset(s->player_name, 0, sizeof s->player_name);
    YgSys_wcsncpy(s->player_name, name, PLAYER_NAME_LEN - 1);
}

unsigned short *YgSys_GetLimitationTitle(void)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s)
        return s->player_name;
    return 0;
}

void YgSys_SetLimitation(unsigned short id, unsigned short v)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (v >= 0 && v < 4)
        r->limit = v;
}

int YgSys_GetLimitation(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->limit;
    return 3;
}

void YgSys_SetDefaultLimitationList(void)
{
    int i;

    for (i = 4007; i < 0x1B2E; i++)
        YgSys_SetLimitation(i, 3);
    for (i = 0; i < sizeof(s_stLimitation) / sizeof(s_stLimitation[0]); i += 2)
        YgSys_SetLimitation(s_stLimitation[i], s_stLimitation[i + 1]);
    YgSys_SetLimitationTitle(YgSys_GetSysMessage(0x17));
}

unsigned short YgSys_GetLimitation_Default(unsigned short id)
{
    unsigned int i;

    for (i = 0; i < 0xA6; i += 2) {
        if (id == s_stLimitation[i])
            return s_stLimitation[i + 1];
    }
    return 3;
}

RecipeData *YgSys_GetDeckPtr(void)
{
    return &YgSys_GetPersonalInfoPtr()->deck;
}

void YgSys_CopyDeck(RecipeData *dst)
{
    memcpy(dst, YgSys_GetDeckPtr(), sizeof(RecipeData));
}

void YgSys_GetDeckName(void *dst)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(dst, s->deck_name, sizeof s->deck_name);
}

void YgSys_SetDeckName(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(s->deck_name, src, sizeof s->deck_name);
}

void YgSys_CleanDeck(void)
{
    memset(YgSys_GetDeckPtr(), 0, sizeof(RecipeData));
}

int YgSys_GetDeckCount(int which)
{
    RecipeData *d = YgSys_GetDeckPtr();

    switch (which) {
    case 1:
        return d->n_main;
    case 2:
        return d->n_extra;
    case 3:
        return d->n_side;
    }
    return 0;
}

void YgSys_SetDeckCount(int which, unsigned int n)
{
    RecipeData *d = YgSys_GetDeckPtr();

    switch (which) {
    case 1:
        d->n_main = n;
        break;
    case 2:
        d->n_extra = n;
        break;
    case 3:
        d->n_side = n;
        break;
    }
}

unsigned short YgSys_GetCardInDeck(int which, int i)
{
    RecipeData *d = YgSys_GetDeckPtr();

    if (i < 0)
        return 0;
    switch (which) {
    case 1:
        if (i < 80)
            return d->main_ids[i];
        break;
    case 2:
        if (i < 15)
            return d->extra_ids[i];
        break;
    case 3:
        if (i < 30)
            return d->side_ids[i];
        break;
    }
    return 0;
}

/* Old-style (K&R) definition: the callers above pass an int (their prototype), the body takes it as unsigned short. */
void YgSys_SetCardInDeck(which, i, id)
    int which;
    int i;
    unsigned short id;
{
    RecipeData *d = YgSys_GetDeckPtr();

    if (i < 0)
        return;
    switch (which) {
    case 1:
        if (i < 80)
            d->main_ids[i] = id;
        break;
    case 2:
        if (i < 15)
            d->extra_ids[i] = id;
        break;
    case 3:
        if (i < 30)
            d->side_ids[i] = id;
        break;
    }
}

void YgSys_AddCardInDeck(int which, unsigned short id)
{
    RecipeData *d = YgSys_GetDeckPtr();
    unsigned int n;

    switch (which) {
    case 1:
        n = d->n_main;
        if (n < 0x4F) {
            d->n_main = n + 1;
            d->main_ids[n] = id;
        }
        break;
    case 2:
        n = d->n_extra;
        if (n < 0xE) {
            d->n_extra = n + 1;
            d->extra_ids[n] = id;
        }
        break;
    case 3:
        n = d->n_side;
        if (n < 0x1D) {
            d->n_side = n + 1;
            d->side_ids[n] = id;
        }
        break;
    }
}

int YgSys_GetRentalCount(void)
{
    return YgSys_GetPersonalInfoPtr()->partner_count;
}

void YgSys_SetRentalCount(unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (v >= 0 && v < 4)
        s->partner_count = v;
}

unsigned short YgSys_GetRentalCard(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0 || i >= 3)
        return 0;
    return s->partner_ids[i];
}

void YgSys_SetRentalCard(int i, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0 || i >= 3)
        return;
    s->partner_ids[i] = v;
}

int YgSys_GetRentalTo(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i >= 0) {
        if (i < 3)
            return s->partner_state[i];
    }
    return 0;
}

void YgSys_SetRentalTo(int i, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i >= 0 && i < 3)
        s->partner_state[i] = v;
}

/* Partners in state 1 or 3, plus state 2 when `include2` */
int YgSys_GetRentalInDeck(int include2)
{
    int i;
    int n = 0;

    for (i = 0; i < YgSys_GetRentalCount(); i++) {
        switch (YgSys_GetRentalTo(i)) {
        case 1:
        case 3:
            n++;
            break;
        case 2:
            if (include2)
                n++;
            break;
        }
    }
    return n;
}

#define DECK_FREE_COUNT(NAME)                                                   \
int NAME(unsigned short id)                                                     \
{                                                                               \
    int in_deck = 0;                                                            \
    int in_partner = 0;                                                         \
    int have = YgSys_GetTrunk(id);                                               \
    int i;                                                                      \
    int st;                                                                     \
                                                                                \
    YgSys_GetDeckPtr();                                                                 \
    if (CARD_IsThisFusionMonster(id)) {                                          \
        for (i = 0; i < YgSys_GetDeckCount(3); i++)                                     \
            if (id == YgSys_GetCardInDeck(3, i))                                      \
                in_deck++;                                                      \
    } else {                                                                    \
        for (i = 0; i < YgSys_GetDeckCount(1); i++)                                     \
            if (id == YgSys_GetCardInDeck(1, i))                                      \
                in_deck++;                                                      \
        for (i = 0; i < YgSys_GetDeckCount(2); i++)                                     \
            if (id == YgSys_GetCardInDeck(2, i))                                      \
                in_deck++;                                                      \
    }                                                                           \
    for (i = 0; i < YgSys_GetRentalCount(); i++) {                                 \
        if (id == YgSys_GetRentalCard(i)) {                                          \
            st = YgSys_GetRentalTo(i);                                          \
            switch (st) {                                                       \
            case 1:                                                             \
            case 2:                                                             \
            case 3:                                                             \
                in_partner++;                                                   \
                break;                                                          \
            }                                                                   \
        }                                                                       \
    }                                                                           \
    return have - (in_deck - in_partner);                                       \
}

/* Copies owned minus copies already in the deck (partner cards count as available). Two identical
   exported copies exist in the original. */
DECK_FREE_COUNT(YgSys_HowManyUseTrade)
DECK_FREE_COUNT(YgSys_HowManyTheCardInTrunk)

void YgSys_GetWordList(void *dst)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(dst, s->blob, sizeof s->blob);
}

void YgSys_SetWordList(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(s->blob, src, sizeof s->blob);
}

FlagRec *YgSys_GetBoxPtr(int id)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (id >= 0x30)
        return 0;
    return &s->flagrec[id];
}

unsigned short *YgSys_GetChrNameFromID(int i, int j);
void YgFont_DelRubyFromText(unsigned short *dst, const unsigned short *src);

void YgSys_SetBoxStock(int id, unsigned char v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        r->byte0 = v;
}

unsigned char YgSys_GetBoxStock(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->byte0;
    return 0;
}

void YgSys_SetBoxStatus(int id, int v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        r->val = v & 3;
}

int YgSys_GetBoxStatus(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->val;
    return 0;
}

unsigned short *YgSys_GetBoxLogPtr(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->data;
    return 0;
}

void YgSys_SetBoxLog(int id, int i, unsigned short v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r && i < 0x14)
        r->data[i] = v;
}

unsigned short YgSys_GetBoxLog(int id, int i)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r == 0)
        return 0;
    if (i >= 0x14)
        return 0;
    return r->data[i];
}

void lYgSys_ResetAllPackStock(void)
{
    int i;

    for (i = 0; i < 0x30; i++) {
        YgSys_SetBoxStock(i, 0xAA);
        memset(YgSys_GetBoxLogPtr(i), 0, 0x28);
    }
}

SysConfig *YgSys_GetOption(void) /* also called from asm (YgSys_GetLang, ...) */
{
    return &YgSys_GetPersonalInfoPtr()->cfg;
}

unsigned char YgSys_GetDeckViewMode(void)
{
    return YgSys_GetOption()->hi2;
}

void YgSys_SetDeckViewMode(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->hi2 = v & 3;
}

unsigned char YgSys_GetDeckMenuType(void)
{
    return YgSys_GetOption()->b1_0_2;
}

void YgSys_SetDeckMenuType(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->b1_0_2 = v & 7;
}

unsigned int YgSys_GetMessageSpeed(void)
{
    return YgSys_GetOption()->bits4_5;
}

void YgSys_SetMessageSpeed(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->bits4_5 = v & 3;
}

void YgSys_SetSndVolume(int i, int v)
{
    unsigned char *c = (unsigned char *)YgSys_GetOption();
    c[i + 3] = v & 0xF;
}

unsigned char YgSys_GetSndVolume(int i)
{
    unsigned char *c = (unsigned char *)YgSys_GetOption();
    return c[i + 3];
}

void YgSys_SetTutolial(int on)
{
    SysConfig *c = YgSys_GetOption();

    if (on)
        c->bit3 = 1;
    else
        c->bit3 = 0;
}

int YgSys_IsTutolial(void)
{
    return YgSys_GetOption()->bit3 == 1;
}

void YgSys_SetDuelOption(int which, int on)
{
    SysConfig *c = YgSys_GetOption();
    int b = on != 0;

    switch (which) {
    case 0:
        c->flag0 = b;
        break;
    case 1:
        c->flag1 = b;
        break;
    case 2:
        c->flag2 = b;
        break;
    case 3:
        c->flag3 = b;
        break;
    }
}

unsigned int YgSys_IsDuelOption(int which)
{
    SysConfig *c = YgSys_GetOption();

    switch (which) {
    case 0:
        return c->flag0;
    case 1:
        return c->flag1;
    case 2:
        return c->flag2;
    case 3:
        return c->flag3;
    }
    return 0;
}

void YgSys_SetDuelActionSpeed(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->b1_3_4 = v & 3;
}

unsigned int YgSys_GetDuelActionSpeed(void)
{
    return YgSys_GetOption()->b1_3_4;
}

GameState *YgSys_GetDuelSettingPtr(void)
{
    return &gYgSys.game_state;
}

#ifdef NON_MATCHING
/* Loads a 0x740 game-state image and resolves each player slot's name and deck. Equivalent to
   0x08840A78 except one temporary register (type in $a1); kept in asm via @asm. */
void YgSys_DuelOrder(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    GameState *gs = YgSys_GetDuelSettingPtr();
    PlayerSlot *slot;
    SaveRec *rec;
    unsigned short *name;
    int type, deck;
    int i;

    memcpy(gs, src, sizeof *gs);
    for (i = 0; i < 4; i++) {
        slot = &gs->slot[i];
        type = slot->type;
        switch (type) {
        case 0:
            break;
        case 1:
            memcpy(slot->name, YgSys_GetUserName(), sizeof slot->name);
            break;
        default:
            if (type < 0x98)
                YgFont_DelRubyFromText(slot->name, YgSys_GetChrNameFromID(0, type));
            break;
        }
        deck = slot->deck_id;
        if (deck < 0x163) {
            switch (deck) {
            case 0x15F:
                break;
            case 0x160:
                rec = YgSys_GetUserRecipePtr(slot->rec_index);
                if (rec->used != 0) {
                    memcpy(slot->deck_name, rec->name, sizeof slot->deck_name);
                    memcpy(&slot->recipe, &rec->recipe, sizeof slot->recipe);
                } else {
                    memset(slot->deck_name, 0, sizeof slot->deck_name);
                    memset(&slot->recipe, 0, sizeof slot->recipe);
                }
                break;
            case 0x161:
                memset(slot->deck_name, 0, sizeof slot->deck_name);
                memset(&slot->recipe, 0, sizeof slot->recipe);
                break;
            case 0x162:
                YgSys_GetDeckName(slot->deck_name);
                YgSys_CopyDeck(&slot->recipe);
                break;
            default:
                name = YgSys_Recipe_GetNameFromID(deck);
                if (name != 0) {
                    memcpy(slot->deck_name, name, sizeof slot->deck_name);
                    YgSys_Recipe_Id2Deck(slot->deck_id, &slot->recipe);
                } else {
                    memset(slot->deck_name, 0, sizeof slot->deck_name);
                    memset(&slot->recipe, 0, sizeof slot->recipe);
                }
                break;
            }
            if (slot->type == 1) {
                if (slot->deck_id == 0x162) {
                    YgSys_CopyDeck(&gs->deck);
                    memcpy(gs->extra, s->partner_state, sizeof gs->extra);
                } else {
                    memcpy(&gs->deck, &slot->recipe, sizeof gs->deck);
                    gs->extra[0] = 4;
                    gs->extra[1] = 4;
                    gs->extra[2] = 4;
                }
            }
        } else {
            memset(slot->deck_name, 0, sizeof slot->deck_name);
            memset(&slot->recipe, 0, sizeof slot->recipe);
        }
    }
}
#endif

DeckCur *YgSys_GetChapterPtr(void)
{
    return &YgSys_GetPersonalInfoPtr()->deck_cur;
}

DeckSlot *YgSys_GetUnlockNpcPtr(void)
{
    return YgSys_GetPersonalInfoPtr()->deck_slots;
}

DeckName *YgSys_GetFixRecipePtr(void)
{
    return YgSys_GetPersonalInfoPtr()->deck_names;
}

unsigned char *YgSys_GetDuelResultLatestPtr(void)
{
    return gYgSys.game_state2;
}

unsigned char *YgSys_GetStoryMemoryPtr(void)
{
    return YgSys_GetPersonalInfoPtr()->unk97f0;
}

int YgSys_GetChapterNum(void)
{
    return YgSys_GetPersonalInfoPtr()->unk97e8;
}

struct TableHdr;
unsigned short *YgSys_GetStrFromResource(struct TableHdr *table, unsigned int i);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
int YgSys_GetNpcPairStatus(int i);
static void lYgSys_wbSort(unsigned short *a, int n);
static int lYgSys_LoadingProc(void);
static int lYgSys_LoadingTerm(void);

/* Enters a stage: records (which, v) in deck_cur, resets the flag records and tracks the max stage. */
void YgSys_InitChapter(unsigned int which, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    DeckCur *cur = YgSys_GetChapterPtr();

    cur->bit0 = 0;
    cur->which = which;
    cur->val = v;
    lYgSys_ResetAllPackStock();
    if (which == 1) {
        if (YgSys_GetBoxStatus(2) == 2)
            YgSys_SetBoxStatus(2, 1);
        if (YgSys_GetBoxStatus(5) == 2)
            YgSys_SetBoxStatus(5, 1);
    }
    if (s->unk97e8 < (int)which)
        s->unk97e8 = which;
}

void YgSys_GetChapter(short *out)
{
    *out = *(short *)YgSys_GetChapterPtr();
}

void YgSys_SetContinueChapter(void)
{
    DeckCur *c = YgSys_GetChapterPtr();
    c->bit0 = 1;
}

unsigned short *YgSys_GetChrNameFromID(int i, int j)
{
    char name[32];

    switch (YgSys_GetLang()) {
    case 0:
        strcpy(name, "chr_name_j.bin");
        break;
    case 1:
        strcpy(name, "chr_name_e.bin");
        break;
    case 2:
        strcpy(name, "chr_name_g.bin");
        break;
    case 3:
        strcpy(name, "chr_name_f.bin");
        break;
    case 4:
        strcpy(name, "chr_name_i.bin");
        break;
    case 5:
        strcpy(name, "chr_name_s.bin");
        break;
    default:
        return 0;
    }
    return YgSys_GetStrFromResource(EhFolder_SearchFile(_binary_cname_bin, name, 0), i + j * 2);
}

int YgSys_GetNpcType(int v)
{
    if (v >= 2) {
        if (v < 9)
            return 1;
        if (v < 0x29)
            return 2;
        if (v >= 0x29 && v < 0x98)
            return 3;
    }
    return 0;
}

/* Raises character `i`'s deck level to `n` and awards the related flags. */
void YgSys_SetNpcPairStatus(int i, int n)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];
    int c;
    int k;

    if (n < 4) {
        if (d->level < n)
            d->level = n;
        if (YgSys_GetBoxStatus(0x19) == 0) {
            n = 0;
            for (i = 2; i < 0x98; i++) {
                if (YgSys_GetNpcPairStatus(i) == 3)
                    n++;
            }
            if (n >= 5)
                YgSys_SetBoxStatus(0x19, 2);
        }
        c = 0;
        for (k = 2; k < 9; k++) {
            if (YgSys_GetNpcPairStatus(k) == 3)
                c++;
        }
        if (YgSys_IsExtra(7) == 0 && c >= 1)
            YgSys_SetExtra(7);
        if (YgSys_IsExtra(8) == 0 && c >= 2)
            YgSys_SetExtra(8);
        if (YgSys_IsExtra(0) == 0 && c >= 7)
            YgSys_SetExtra(0);
    }
}

int YgSys_GetNpcPairStatus(int i)
{
    return YgSys_GetUnlockNpcPtr()[i].level;
}

void YgSys_AddNpcRecipe(int i, unsigned int id)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];
    int n = d->count;
    int k;

    if (n < 6) {
        for (k = 0; k < n; k++) {
            if (d->cards[k] == id)
                return;
        }
        d->cards[n] = id;
        d->count++;
    }
}

DeckSlot *YgSys_GetUnlockNpcInfo(int i)
{
    return &YgSys_GetUnlockNpcPtr()[i];
}

unsigned short YgSys_GetTrust(int i)
{
    return YgSys_GetUnlockNpcPtr()[i].value;
}

void YgSys_SetTrust(int i, int v)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];

    if (v < 0)
        d->value = 0;
    else if (v > 8000)
        d->value = 8000;
    else
        d->value = v;
}

void YgSys_UpdateTrust(int i, int delta)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];

    int v = d->value + delta;

    if (v < 0) {
        d->value = 0;
    } else {
        d->value = v;
        if (d->value > 8000)
            d->value = 8000;
    }
}

int YgSys_GetTrustMaxNPC(void)
{
    DeckSlot *d = YgSys_GetUnlockNpcPtr();
    int i, best = 2, bestv = 0;

    for (i = 2; i < 0x98; i++) {
        if (bestv < d[i].value) {
            bestv = d[i].value;
            best = i;
        }
    }
    return best;
}

void YgSys_ReciveRecipeFromNpc(int i, unsigned short c)
{
    DeckName *r = &YgSys_GetFixRecipePtr()[i];

    if (r->set == 0) {
        r->set = 1;
        r->val = c & 0xFF;
    }
}

DeckName *YgSys_GetFixRecipeInfo(int i)
{
    return &YgSys_GetFixRecipePtr()[i];
}

static void lYgSys_wbSort(unsigned short *a, int n)
{
    int i, j;
    unsigned short t;

    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (a[i] < a[j]) {
                t = a[i];
                a[i] = a[j];
                a[j] = t;
            }
        }
    }
}

/* Nonzero when the current deck has the same main and side cards as recipe `n`. */
int YgSys_IsFollowsRecipe(int n)
{
    int equal = 0;
    RecipeData *a;
    RecipeData *b = 0;
    unsigned int i;

    a = EhHeap_Alloc(gYgSys.heap, sizeof(RecipeData));
    if (a != 0) {
        memset(a, 0, sizeof(RecipeData));
        b = EhHeap_Alloc(gYgSys.heap, sizeof(RecipeData));
        if (b != 0) {
            memset(b, 0, sizeof(RecipeData));
            YgSys_Recipe_Id2Deck(n, a);
            if (a->n_main == YgSys_GetDeckCount(1) && a->n_side == YgSys_GetDeckCount(3)) {
                for (i = 0; i < a->n_main; i++)
                    b->main_ids[i] = YgSys_GetCardInDeck(1, i);
                for (i = 0; i < a->n_side; i++)
                    b->side_ids[i] = YgSys_GetCardInDeck(3, i);
                lYgSys_wbSort(a->main_ids, a->n_main);
                lYgSys_wbSort(b->main_ids, a->n_main);
                for (i = 0; i < a->n_main; i++) {
                    if (a->main_ids[i] != b->main_ids[i])
                        goto done;
                }
                lYgSys_wbSort(a->side_ids, a->n_side);
                lYgSys_wbSort(b->side_ids, a->n_side);
                for (i = 0; i < a->n_side; i++) {
                    if (a->side_ids[i] != b->side_ids[i])
                        goto done;
                }
                equal = 1;
            }
        }
    }
done:
    if (a != 0)
        EhHeap_Free(gYgSys.heap, a);
    if (b != 0)
        EhHeap_Free(gYgSys.heap, b);
    return equal;
}

SaveRec *YgSys_GetUserRecipePtr(int i)
{
    return &YgSys_GetPersonalInfoPtr()->recs[i];
}

void YgSys_xDuel_ResetBusyALL(void)
{
    memset(gYgSys.req_flags, 0, sizeof gYgSys.req_flags);
}

void YgSys_xDuel_SetBusy(int i)
{
    gYgSys.req_flags[i] = 1;
}

int YgSys_xDuel_IsBusy(int i)
{
    return gYgSys.req_flags[i];
}

int YgSys_xDuel_IsBusyALL(void)
{
    int i = 0;

    do {
        if (YgSys_xDuel_IsBusy(i++))
            return 1;
    } while (i <= 0x4A);
    return 0;
}

unsigned char YgSys_GetTutorialStatus(int i)
{
    unsigned char *p = (unsigned char *)YgSys_GetPersonalInfoPtr();
    return p[i + (int)&((SysSave *)0)->byte_97d0];
}

void YgSys_SetTutorialStatus(int i, unsigned char v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0x18) {
        if (s->byte_97d0[i] < v)
            s->byte_97d0[i] = v;
    }
}

void YgSys_LoadingStart(void)
{
    EhSys_ChangeMode(0, lYgSys_LoadingProc, lYgSys_LoadingTerm);
}

static int lYgSys_LoadingProc(void)
{
}

static int lYgSys_LoadingTerm(void)
{
}

int YgSys_GetSaleZone(void)
{
#if VERSION == VERSION_JP
    return 0; /* JP build */
#else
    return 1; /* US build */
#endif
}

unsigned short YgSys_GetAssignButton(int flag)
{
    unsigned short v[2] = { 0x2000, 0x4000 };
    unsigned int idx = 0;

    if (YgSys_GetSaleZone())
        idx ^= 1;
    if (flag == 1)
        idx ^= 1;
    return v[idx];
}

int YgSys_GetLang(void)
{
    return YgSys_GetOption()->lang;
}

void YgSys_SetDefaultLang(void)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        YgSys_SetLang(0);
        break;
    case 1:
    case 6:
        YgSys_SetLang(1);
        break;
    case 2:
        YgSys_SetLang(2);
        break;
    case 3:
        YgSys_SetLang(3);
        break;
    case 4:
        YgSys_SetLang(4);
        break;
    case 5:
        YgSys_SetLang(5);
        break;
    }
}

void YgSys_SetLang(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->lang = v & 7;
}

int YgSys_GetParentalLevel(void)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        return 1;
    case 1:
        return 3;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return 2;
    default:
        return 0;
    }
}

unsigned short *YgSys_GetSysMessage(int i)
{
    char name[32];

    switch (YgSys_GetLang()) {
    case 0:
        strcpy(name, "sysmsg_j.bin");
        break;
    case 1:
        strcpy(name, "sysmsg_e.bin");
        break;
    case 2:
        strcpy(name, "sysmsg_g.bin");
        break;
    case 3:
        strcpy(name, "sysmsg_f.bin");
        break;
    case 4:
        strcpy(name, "sysmsg_i.bin");
        break;
    case 5:
        strcpy(name, "sysmsg_s.bin");
        break;
    default:
        return 0;
    }
    return YgSys_GetStrFromResource(EhFolder_SearchFile(_binary_sysmsg_bin, name, 0), i);
}

int CARD_GetCardExistFlag(int id);
int lYgSys_IsThisCardDLOnly(unsigned short id);
typedef struct CharmapEntry {
    unsigned char ch;              /* text code 0x29..0x97, sorted */
    unsigned char kind;            /* low nibble */
    unsigned short code;           /* glyph/table code */
    unsigned char x;               /* low nibble */
    unsigned char pad;
} CharmapEntry;
typedef struct CharmapRevEntry {
    unsigned short code;           /* sorted */
    unsigned char a;
    unsigned char b;
    unsigned char c : 4;
    unsigned char hi : 4;
    unsigned char pad;
} CharmapRevEntry;
typedef struct CharmapPos {
    unsigned char a;
    unsigned char b;
    unsigned char c : 4;
    unsigned char hi : 4;
} CharmapPos;
static CharmapEntry charmap_table[111] = {     { 0x29, 4, 0x3E8, 0, 0 }, { 0x2A, 4, 0x3E8, 0, 0 }, { 0x2B, 4, 0x3E8, 1, 0 }, { 0x2C, 4, 0x3E8, 0, 0 }, { 0x2D, 4, 0x3E8, 2, 0 }, { 0x2E, 4, 0x3E8, 1, 0 },
    { 0x2F, 0, 0x074, 0, 0 }, { 0x30, 0, 0x07E, 0, 0 }, { 0x31, 0, 0x089, 0, 0 }, { 0x32, 1, 0x094, 2, 0 }, { 0x33, 1, 0x064, 1, 0 }, { 0x34, 1, 0x06E, 3, 0 },
    { 0x35, 1, 0x078, 2, 0 }, { 0x36, 1, 0x082, 3, 0 }, { 0x37, 1, 0x08C, 1, 0 }, { 0x38, 1, 0x079, 6, 0 }, { 0x39, 1, 0x083, 10, 0 }, { 0x3A, 1, 0x06F, 7, 0 },
    { 0x3B, 1, 0x07A, 4, 0 }, { 0x3C, 1, 0x085, 2, 0 }, { 0x3D, 1, 0x08D, 12, 0 }, { 0x3E, 1, 0x065, 14, 0 }, { 0x3F, 1, 0x070, 10, 0 }, { 0x40, 1, 0x07B, 14, 0 },
    { 0x41, 1, 0x084, 1, 0 }, { 0x42, 1, 0x08E, 4, 0 }, { 0x43, 1, 0x066, 3, 0 }, { 0x44, 1, 0x071, 12, 0 }, { 0x45, 1, 0x07C, 1, 0 }, { 0x46, 1, 0x086, 13, 0 },
    { 0x47, 1, 0x08F, 11, 0 }, { 0x48, 1, 0x06D, 14, 0 }, { 0x49, 1, 0x076, 9, 0 }, { 0x4A, 1, 0x07F, 12, 0 }, { 0x4B, 1, 0x088, 0, 0 }, { 0x4C, 1, 0x091, 10, 0 },
    { 0x4D, 2, 0x0C8, 11, 0 }, { 0x4E, 2, 0x0D2, 5, 0 }, { 0x4F, 2, 0x0DC, 7, 0 }, { 0x50, 2, 0x0E6, 10, 0 }, { 0x51, 2, 0x0F0, 8, 0 }, { 0x52, 2, 0x0D7, 7, 0 },
    { 0x53, 2, 0x0E1, 10, 0 }, { 0x54, 2, 0x0EB, 4, 0 }, { 0x55, 2, 0x0F5, 13, 0 }, { 0x56, 2, 0x0CD, 2, 0 }, { 0x57, 2, 0x0D8, 2, 0 }, { 0x58, 2, 0x0E2, 13, 0 },
    { 0x59, 0, 0x0EC, 0, 0 }, { 0x5A, 0, 0x0F6, 0, 0 }, { 0x5B, 0, 0x0DD, 0, 0 }, { 0x5C, 0, 0x0E7, 0, 0 }, { 0x5D, 0, 0x0F1, 0, 0 }, { 0x5E, 0, 0x0C9, 0, 0 },
    { 0x5F, 0, 0x0CB, 0, 0 }, { 0x60, 0, 0x067, 0, 0 }, { 0x61, 0, 0x073, 0, 0 }, { 0x62, 0, 0x07D, 0, 0 }, { 0x63, 0, 0x087, 0, 0 }, { 0x64, 0, 0x091, 0, 0 },
    { 0x65, 0, 0x068, 0, 0 }, { 0x66, 3, 0x133, 11, 0 }, { 0x67, 3, 0x13D, 10, 0 }, { 0x68, 3, 0x147, 3, 0 }, { 0x69, 3, 0x151, 9, 0 }, { 0x6A, 3, 0x15B, 3, 0 },
    { 0x6B, 3, 0x12F, 3, 0 }, { 0x6C, 0, 0x139, 0, 0 }, { 0x6D, 3, 0x143, 12, 0 }, { 0x6E, 3, 0x14D, 10, 0 }, { 0x6F, 3, 0x157, 3, 0 }, { 0x70, 3, 0x130, 5, 0 },
    { 0x71, 3, 0x13B, 8, 0 }, { 0x72, 3, 0x132, 11, 0 }, { 0x73, 3, 0x13C, 8, 0 }, { 0x74, 0, 0x146, 0, 0 }, { 0x75, 3, 0x150, 7, 0 }, { 0x76, 3, 0x15A, 6, 0 },
    { 0x77, 3, 0x194, 0, 0 }, { 0x78, 3, 0x19F, 1, 0 }, { 0x79, 3, 0x1AA, 4, 0 }, { 0x7A, 0, 0x1B5, 0, 0 }, { 0x7B, 3, 0x1C0, 8, 0 }, { 0x7C, 0, 0x199, 0, 0 },
    { 0x7D, 3, 0x1A3, 3, 0 }, { 0x7E, 3, 0x1AD, 12, 0 }, { 0x7F, 3, 0x1B7, 2, 0 }, { 0x80, 0, 0x1C0, 0, 0 }, { 0x81, 3, 0x192, 10, 0 }, { 0x82, 0, 0x1A2, 0, 0 },
    { 0x83, 3, 0x1AB, 2, 0 }, { 0x84, 0, 0x1B4, 0, 0 }, { 0x85, 0, 0x1BD, 0, 0 }, { 0x86, 0, 0x198, 0, 0 }, { 0x87, 0, 0x1AC, 0, 0 }, { 0x88, 3, 0x1C1, 4, 0 },
    { 0x89, 6, 0x3EF, 0, 0 }, { 0x8A, 6, 0x3F0, 0, 0 }, { 0x8B, 6, 0x3F1, 0, 0 }, { 0x8C, 6, 0x3F2, 0, 0 }, { 0x8D, 6, 0x3F3, 0, 0 }, { 0x8E, 6, 0x3F4, 0, 0 },
    { 0x8F, 0, 0x3E9, 0, 0 }, { 0x90, 0, 0x3EA, 0, 0 }, { 0x91, 0, 0x3EB, 0, 0 }, { 0x92, 0, 0x3EC, 0, 0 }, { 0x93, 0, 0x3ED, 0, 0 }, { 0x94, 0, 0x3EE, 0, 0 },
    { 0x95, 0, 0x3EE, 0, 0 }, { 0x96, 0, 0x3EE, 0, 0 }, { 0x97, 0, 0x3EE, 0, 0 }, 
};
static CharmapRevEntry charmap_rev_table[101] = {     { 0x064, 0, 0, 0, 0 }, { 0x065, 0, 0, 1, 0 }, { 0x066, 0, 0, 2, 0 }, { 0x067, 0, 0, 3, 0 }, { 0x068, 0, 0, 4, 0 }, { 0x06D, 0, 0, 9, 0 },
    { 0x06E, 1, 0, 0, 0 }, { 0x06F, 1, 0, 1, 0 }, { 0x070, 1, 0, 2, 0 }, { 0x071, 1, 0, 3, 0 }, { 0x073, 1, 0, 5, 0 }, { 0x074, 1, 0, 6, 0 },
    { 0x076, 1, 0, 8, 0 }, { 0x078, 2, 0, 0, 0 }, { 0x079, 2, 0, 1, 0 }, { 0x07A, 2, 0, 2, 0 }, { 0x07B, 2, 0, 3, 0 }, { 0x07C, 2, 0, 4, 0 },
    { 0x07D, 2, 0, 5, 0 }, { 0x07E, 2, 0, 6, 0 }, { 0x07F, 2, 0, 7, 0 }, { 0x082, 3, 0, 0, 0 }, { 0x083, 3, 0, 1, 0 }, { 0x084, 3, 0, 2, 0 },
    { 0x085, 3, 0, 3, 0 }, { 0x086, 3, 0, 4, 0 }, { 0x087, 3, 0, 5, 0 }, { 0x088, 3, 0, 6, 0 }, { 0x089, 3, 0, 7, 0 }, { 0x08C, 4, 0, 0, 0 },
    { 0x08D, 4, 0, 1, 0 }, { 0x08E, 4, 0, 2, 0 }, { 0x08F, 4, 0, 3, 0 }, { 0x091, 4, 0, 5, 0 }, { 0x094, 4, 0, 8, 0 }, { 0x0C8, 0, 1, 0, 0 },
    { 0x0C9, 0, 1, 1, 0 }, { 0x0CB, 0, 1, 3, 0 }, { 0x0CD, 0, 1, 5, 0 }, { 0x0D2, 1, 1, 0, 0 }, { 0x0D7, 1, 1, 5, 0 }, { 0x0D8, 1, 1, 6, 0 },
    { 0x0DC, 2, 1, 0, 0 }, { 0x0DD, 2, 1, 1, 0 }, { 0x0E1, 2, 1, 5, 0 }, { 0x0E2, 2, 1, 6, 0 }, { 0x0E6, 3, 1, 0, 0 }, { 0x0E7, 3, 1, 1, 0 },
    { 0x0EB, 3, 1, 5, 0 }, { 0x0EC, 3, 1, 6, 0 }, { 0x0F0, 4, 1, 0, 0 }, { 0x0F1, 4, 1, 1, 0 }, { 0x0F5, 4, 1, 5, 0 }, { 0x0F6, 4, 1, 6, 0 },
    { 0x12F, 0, 2, 3, 0 }, { 0x130, 0, 2, 4, 0 }, { 0x132, 0, 2, 6, 0 }, { 0x133, 0, 2, 7, 0 }, { 0x139, 1, 2, 3, 0 }, { 0x13B, 1, 2, 5, 0 },
    { 0x13C, 1, 2, 6, 0 }, { 0x13D, 1, 2, 7, 0 }, { 0x143, 2, 2, 3, 0 }, { 0x146, 2, 2, 6, 0 }, { 0x147, 2, 2, 7, 0 }, { 0x14D, 3, 2, 3, 0 },
    { 0x150, 3, 2, 6, 0 }, { 0x151, 3, 2, 7, 0 }, { 0x157, 4, 2, 3, 0 }, { 0x15A, 4, 2, 6, 0 }, { 0x15B, 4, 2, 7, 0 }, { 0x192, 5, 3, 2, 0 },
    { 0x194, 5, 3, 4, 0 }, { 0x198, 5, 3, 8, 0 }, { 0x199, 5, 3, 9, 0 }, { 0x19F, 6, 3, 5, 0 }, { 0x1A2, 6, 3, 8, 0 }, { 0x1A3, 6, 3, 9, 0 },
    { 0x1AA, 7, 3, 6, 0 }, { 0x1AB, 7, 3, 7, 0 }, { 0x1AC, 7, 3, 8, 0 }, { 0x1AD, 7, 3, 9, 0 }, { 0x1B4, 8, 3, 6, 0 }, { 0x1B5, 8, 3, 7, 0 },
    { 0x1B7, 8, 3, 9, 0 }, { 0x1BD, 9, 3, 5, 0 }, { 0x1C0, 9, 3, 8, 0 }, { 0x1C1, 9, 3, 9, 0 }, { 0x3E8, 0, 0, 0, 0 }, { 0x3E9, 0, 0, 0, 0 },
    { 0x3EA, 0, 0, 0, 0 }, { 0x3EB, 0, 0, 0, 0 }, { 0x3EC, 0, 0, 0, 0 }, { 0x3ED, 0, 0, 0, 0 }, { 0x3EE, 0, 0, 0, 0 }, { 0x3EF, 0, 0, 0, 0 },
    { 0x3F0, 0, 0, 0, 0 }, { 0x3F1, 0, 0, 0, 0 }, { 0x3F2, 0, 0, 0, 0 }, { 0x3F3, 0, 0, 0, 0 }, { 0x3F4, 0, 0, 0, 0 }, 
};
static unsigned short excluded_card_ids[3] = { 0x143D, 0x1445, 0x1446 };

/* Binary search of `ch`; returns the glyph code (and the kind nibble) or -1. */
int YgSys_GetChrPatternID(int ch, int *kind_out)
{
    int lo = 0;
    int hi = 110;
    int mid;
    CharmapEntry *e;

    do {
        mid = (lo + hi) / 2;
        e = &charmap_table[mid];
        if (e->ch == ch) {
            if (kind_out != 0)
                *kind_out = e->kind & 0xF;
            return e->code;
        }
        if (e->ch < ch)
            lo = mid + 1;
        else
            hi = mid - 1;
    } while (lo <= hi);
    return -1;
}

int YgSys_GetChrVoiceKind(int ch)
{
    int lo = 0;
    int hi = 110;
    int mid;
    CharmapEntry *e;

    do {
        mid = (lo + hi) / 2;
        e = &charmap_table[mid];
        if (e->ch == ch)
            return e->x & 0xF;
        if (e->ch < ch)
            lo = mid + 1;
        else
            hi = mid - 1;
    } while (lo <= hi);
    return -1;
}

int YgSys_GetChrComponent(int code, CharmapPos *out)
{
    int lo = 0;
    int hi = 100;
    int mid;
    CharmapRevEntry *e;

    do {
        mid = (lo + hi) / 2;
        e = &charmap_rev_table[mid];
        if (e->code == code) {
            out->a = e->a;
            out->b = e->b;
            out->c = e->c;
            return 1;
        }
        if (e->code < code)
            lo = mid + 1;
        else
            hi = mid - 1;
    } while (lo <= hi);
    return 0;
}

unsigned short YgSys_GetDuelChrWordsID(int flag, unsigned short mode, unsigned short idx, unsigned short *table)
{
    unsigned short off;

    if (table == 0)
        return 0;
    if (mode >= 3)
        return 0;
    if (flag) {
        if (idx >= 0x90)
            return 0;
        off = idx + mode * 0x90;
    } else {
        if (idx >= 0x35)
            return 0;
        off = idx + mode * 0x35;
    }
    return table[off];
}

int lYgSys_IsThisCardDLOnly(unsigned short id)
{
    int lo = 0;
    int hi = 2;
    int mid;

    do {
        mid = (lo + hi) / 2;
        if (id == excluded_card_ids[mid])
            return 1;
        if (excluded_card_ids[mid] < id)
            lo = mid + 1;
        else
            hi = mid - 1;
    } while (lo <= hi);
    return 0;
}

/* Per-mille of the collectable cards owned (excluding attribute-9 cards and three fixed ids). */
unsigned short YgSys_GetAlbumCardCollect(void)
{
    unsigned short owned = 0;
    unsigned short total = 0;
    int id;

    for (id = 0xFA7; id < 0x1B2E; id++) {
        if (CARD_GetCardExistFlag(id) == 0)
            continue;
        if (CARD_IsThisToken(id))
            continue;
        if (lYgSys_IsThisCardDLOnly(id))
            continue;
        if (YgSys_GetMark(id))
            owned++;
        total++;
    }
    return owned * 1000 / total;
}

int YgSys_wcscmp(const unsigned short *a, const unsigned short *b)
{
    while (*a == *b) {
        if (*a == 0)
            return 0;
        a++;
        b++;
    }
    return *a - *b;
}

int YgSys_wcslen(const unsigned short *s)
{
    int n = 0;

    while (*s != 0) {
        s++;
        n++;
    }
    return n;
}

int YgSys_wcsfind(const unsigned short *s, unsigned short c)
{
    int i = 0;
    const unsigned short *p = s;

    while (*p) {
        if (c == *p)
            return i;
        p++;
        i++;
    }
    return -1;
}

unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s)
{
    unsigned short *p = d;

    while ((*p++ = *s++) != 0)
        ;
    return d;
}

unsigned short *YgSys_wcsncpy(unsigned short *d, const unsigned short *s, unsigned int n)
{
    unsigned short *p = d;
    unsigned int i;

    for (i = 0; i < n; i++) {
        if (*s == 0) {
            *p = 0;
            p++;
        } else {
            *p = *s;
            s++;
            p++;
        }
    }
    return d;
}

unsigned short *YgSys_wcscat(unsigned short *d, const unsigned short *s)
{
    YgSys_wcscpy(d + YgSys_wcslen(d), s);
    return d;
}

unsigned short *YgSys_wcsncat(unsigned short *d, const unsigned short *s, unsigned int n)
{
    YgSys_wcsncpy(d + YgSys_wcslen(d), s, n);
    return d;
}

#include "stdarg.h"
typedef struct TableHdr {              /* "CARD_Indx_"-style string tables */
    unsigned int count;
    unsigned int idx_off;              /* offset of unsigned int[count] entry offsets */
    unsigned int data_off;             /* base added to each entry offset */
} TableHdr;
void lYgSys_reverse(unsigned short *s);
int lYgSys_atoi(const unsigned short *s, int *out);
int lYgSys_itoa(unsigned short *buf, int v, int width);
int lYgSys_xtoa(unsigned short *buf, int v, int width, unsigned short alpha);
int lYgSys_ftoa(float f, unsigned short *buf, int prec);

void lYgSys_reverse(unsigned short *s)
{
    int n = YgSys_wcslen(s);
    int i;
    unsigned short t;

    for (i = 0; i < n / 2; i++) {
        t = s[i];
        s[i] = s[n - i - 1];
        s[n - i - 1] = t;
    }
}

/* Parses an optional '-' and decimal digits into *out; returns the number of characters used. */
int lYgSys_atoi(const unsigned short *s, int *out)
{
    int neg = 0;
    int n = 0;
    const unsigned short *p;

    *out = 0;
    if (*s == '-') {
        neg = 1;
        n = neg;
    }
    p = s + n;
    while (*p >= '0' && *p <= '9') {
        n++;
        *out = *out * 10;
        *out = *out + (*p - '0');
        p++;
    }
    if (neg)
        *out = -*out;
    return n;
}

int lYgSys_itoa(unsigned short *buf, int v, int width)
{
    int i = 0;

    if (v < 0)
        v = -v;
    do {
        buf[i] = v % 10 + '0';
        i++;
        v /= 10;
    } while (v > 0);
    while (i < width)
        buf[i++] = '0';
    buf[i] = 0;
    lYgSys_reverse(buf);
    return i;
}

/* Hexadecimal digits of v (sic: the original divides by 15 and 10). */
int lYgSys_xtoa(unsigned short *buf, int v, int width, unsigned short alpha)
{
    int i = 0;
    int d;

    do {
        d = v % 15;
        if (d < 10) {
            buf[i] = d + '0';
            i++;
        } else {
            buf[i] = d + alpha;
            i++;
        }
        v /= 10;
    } while (v > 0);
    while (i < width)
        buf[i++] = '0';
    buf[i] = 0;
    lYgSys_reverse(buf);
    return i;
}

int lYgSys_ftoa(float f, unsigned short *buf, int prec)
{
    int i = 0;
    int n = (int)f;
    int k;

    if (n < 0)
        n = -n;
    do {
        buf[i] = n % 10 + '0';
        i++;
        n /= 10;
    } while (n > 0);
    buf[i] = 0;
    lYgSys_reverse(buf);
    buf[i] = '.';
    i++;
    for (k = 0; k < prec; k++) {
        f = f * 10.0f;
        buf[i] = (int)f % 10 + '0';
        i++;
    }
    buf[i] = 0;
    return i;
}

#ifdef __MWERKS__
/* Estado da unidade de tradução (docs/matching.md, rodadas 31 e 33): o original compilou YgSys_swprintf depois de
   alguma função com aritmética de double (ou multiplicação de 64 bits) na mesma unidade; sem isso o mwcc dá
   a2/a3 aos temporários de YgSys_swprintf em vez de t0/t1/t2 (276 palavras). Nenhuma função vizinha do binário tem essa
   aritmética: era uma função que o linker original descartou (sem referência). Aqui ela vai para `.init`, seção
   que o linker script não coloca para este objeto (cai no /DISCARD/), e por isso não ocupa espaço no módulo. */
static double wfmt_tu_state(double x, double y) __attribute__((section(".init")));
static double wfmt_tu_state(double x, double y) { return x * y; }
#endif

int YgSys_swprintf(unsigned short *out, const unsigned short *format, ...)
{
    unsigned short buf[64];
    int width;
    int prec;
    va_list ap;
    int v;
    const unsigned short *fmt;
    int kind;
    unsigned short *s;
    int pad;
    unsigned short sign;
    unsigned short c;
    int n;
    int zero_pad;
    int len;
    unsigned short flag;
    int j;
    int k;

    width = 0;
    prec = 0;
    n = 0;
    len = 0;
    flag = 0;
    zero_pad = 0;
    va_start(ap, format);
    fmt = format;
    while ((c = *fmt) != 0) {
        if (c != '%') {
            out[n++] = c;
        } else {
            kind = 0;
            fmt++;
            switch (*fmt) {
            case '-':
            case '+':
            case ' ':
            case '#':
                flag = *fmt;
                fmt++;
                break;
            }
            if (*fmt == '0') {
                fmt++;
                zero_pad = 1;
            }
            if (*fmt == '*') {
                width = va_arg(ap, int);
                fmt++;
            } else {
                fmt += lYgSys_atoi(fmt, &width);
            }
            if (*fmt == '.')
                fmt++;
            if (*fmt == '*') {
                prec = va_arg(ap, int);
                fmt++;
            } else {
                fmt += lYgSys_atoi(fmt, &prec);
            }
            switch (*fmt) {
            case 'd':
                v = va_arg(ap, int);
                kind = 1;
                if (v < 0)
                    kind |= 2;
                len = lYgSys_itoa(buf, v, prec);
                break;
            case 'x':
            case 'X':
                kind = 1;
                len = lYgSys_xtoa(buf, va_arg(ap, int), prec, *fmt - 0x17);
                if (flag == '#') {
                    out[n] = '0';
                    out[n + 1] = *fmt;
                    n += 2;
                }
                break;
            case 'f':
                {
                    float f;
                    ap += (((unsigned int)ap & 7) ? 4 : 0) + 8;
                    f = (float)*(double *)(ap - 8);
                    kind = 1;
                    if (f < 0.0f)
                        kind |= 2;
                    len = lYgSys_ftoa(f, buf, prec == 0 ? 6 : prec);
                }
                break;
            case 'c':
                out[n++] = *(unsigned short *)((ap += 4) - 4);
                break;
            case 's':
                s = va_arg(ap, unsigned short *);
                len = YgSys_wcslen(s);
                if (prec > 0 && prec < len)
                    len = prec;
                if (flag != '-') {
                    for (j = 0; j < width - len; j++)
                        out[n++] = ' ';
                }
                for (k = 0; k < len; k++)
                    out[n++] = *s++;
                if (flag == '-') {
                    while (k < width) {
                        out[n++] = ' ';
                        k++;
                    }
                }
                break;
            case '%':
                out[n++] = *fmt;
                break;
            }
            if (kind != 0) {
                sign = 0;
                pad = width - len;
                if ((kind >> 1) & 1)
                    sign = '-';
                else if (flag == '+')
                    sign = '+';
                else if (flag == ' ')
                    sign = ' ';
                if (sign)
                    pad--;
                if (flag != '-' && !zero_pad) {
                    for (j = 0; j < pad; j++)
                        out[n++] = ' ';
                }
                if (sign != 0)
                    out[n++] = sign;
                if (flag != '-' && zero_pad) {
                    for (j = 0; j < pad; j++)
                        out[n++] = '0';
                }
                for (k = 0; k < len; k++)
                    out[n++] = buf[k];
                if (flag == '-') {
                    for (j = 0; j < pad; j++)
                        out[n++] = ' ';
                }
            }
        }
        fmt++;
    }
    out[n] = 0;
    return n;
}

unsigned short *YgSys_itow10(int v, unsigned short *out)
{
    int i = 0;
    int neg = 0;

    if (v < 0) {
        v = -v;
        neg = 1;
    }
    do {
        out[i] = v % 10 + '0';
        i++;
        v /= 10;
    } while (v > 0);
    if (neg) {
        out[i] = '-';
        i++;
    }
    out[i] = 0;
    lYgSys_reverse(out);
    return out;
}

int YgSys_isupper(unsigned short c)
{
    if ((c >= 0x41 && c <= 0x5A) || (c >= 0xC0 && c <= 0xDE))
        return 1;
    if (c >= 0x100 && c < 0x180 && !(c & 1))
        return 1;
    return 0;
}

unsigned short YgSys_toupper(unsigned short c)
{
    if ((c >= 0x61 && c <= 0x7A) || (c >= 0xE0 && c <= 0xFE))
        return c - 0x20;
    if (c >= 0x100 && c < 0x180 && (c & 1))
        return c & 0xFFFE;
    return c;
}

int YgSys_islower(unsigned short c)
{
    if ((c >= 0x61 && c <= 0x7A) || (c >= 0xE0 && c <= 0xFE))
        return 1;
    if (c >= 0x100 && c < 0x180 && (c & 1))
        return 1;
    return 0;
}

unsigned short YgSys_tolower(unsigned short c)
{
    if ((c >= 0x41 && c <= 0x5A) || (c >= 0xC0 && c <= 0xDE))
        return c + 0x20;
    if (c >= 0x100 && c < 0x180 && !(c & 1))
        return c + 1;
    return c;
}

unsigned short *YgSys_GetStrFromResource(TableHdr *t, unsigned int i)
{
    unsigned int *idx;
    char *base;

    if (t != 0) {
        idx = (unsigned int *)((char *)t + t->idx_off);
        base = (char *)t + t->data_off;
        if (i < t->count)
            return (unsigned short *)(base + idx[i]);
    }
    return 0;
}
