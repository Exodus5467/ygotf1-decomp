/* "cheat:" notes below come from third-party CWCheat lists (ISO/cheats, not in the repo): their addresses
   agree with these offsets, but nothing was checked at runtime. */
/* BOOT's game-level globals: one 0x107A4-byte block at 0x08A66A80 zeroed by YgSys_InitApplication, holding
   runtime flags, the save state ("sysstate", 0x08A66B98) and the per-session game state. Field names
   are partial; offsets are the ground truth. */
#ifndef GAME_H
#define GAME_H

typedef struct DuelOppRec {            /* per-opponent counters, 8 bytes */
    unsigned short count[3];           /* kind 1..3 (999 cap) */
    unsigned short pad;
} DuelOppRec;

typedef struct DuelRecords {           /* SysSave +0xEA4 */
    int total[3];                      /* +0x00 kind 1..3 (999999 cap); cheat (EU): wins, losses, draws */
    int streak;                        /* +0x0C kind-1 streak */
    int best_streak;                   /* +0x10 */
    int streak2;                       /* +0x14 kind-2 streak */
    int best_streak2;                  /* +0x18 */
    DuelOppRec opp[160];               /* +0x1C */
} DuelRecords;                         /* 0x51C */

typedef struct SaveExtra {             /* SysSave +0x13C0 (DuelRecords + 0x51C) */
    unsigned char unk0[0x94];
    int unk94;                         /* newgame: 0x92784 */
    int unk98;                         /* newgame: 999 */
} SaveExtra;

typedef struct InvRec {                /* per-card inventory record, 4 bytes, SysSave +0x1558 */
    unsigned char flag0 : 1;
    unsigned char state : 2;           /* 0 none, 1 seen, 2 owned */
    unsigned char flag3 : 1;
    unsigned char hi : 3;
    unsigned char bit7 : 1;
    unsigned char count : 7;           /* 0..99 */
    unsigned char flag7b : 1;
    unsigned char limit : 2;           /* 0 forbidden .. 3 unlimited */
    unsigned char pad2 : 6;
    unsigned char pad3;
} InvRec;

typedef struct RecipeData {            /* YgSys_Recipe_Id2Deck output / current deck, 0x108 */
    unsigned int n_main, n_side, n_fusion;
    unsigned short main_ids[80];
    unsigned short side_ids[15];
    unsigned short fusion_ids[31];
} RecipeData;

typedef struct SysConfig {             /* SysSave +0x5C, options */
    unsigned char lang : 3;            /* YgSys_SetLang */
    unsigned char bit3 : 1;
    unsigned char bits4_5 : 2;
    unsigned char hi2 : 2;
    unsigned char b1_0_2 : 3;
    unsigned char b1_3_4 : 2;
    unsigned char flag0 : 1;           /* YgSys_SetDuelOption(0..3) */
    unsigned char flag1 : 1;
    unsigned char flag2 : 1;
    unsigned char flag3 : 1;
    unsigned char b2_pad : 7;
    unsigned char bytes3[5];           /* +3 YgSys_SetSndVolume(i): low nibble values (volumes) */
} SysConfig;

typedef struct FlagRec {               /* SysSave +0x8FF0, 48 records (sysflag2) */
    unsigned char byte0;
    unsigned char val : 2;             /* YgSys_SetBoxStatus/get2 */
    unsigned char pad : 6;
    unsigned short data[0x14];
} FlagRec;                             /* 0x2A */

#include "region.h"

/* JP (ULJM05151): deck names are 24 characters, the save blob 0x100 bytes */
#if VERSION == VERSION_JP
#define DECK_NAME_LEN 24
#define PLAYER_NAME_LEN 64
#define SAVE_BLOB_LEN 0x100
#define SAVE_GAP_SHRINK 0x20
#define SYSSAVE_USED 0xF874
#else
#define DECK_NAME_LEN 32
#define PLAYER_NAME_LEN 64
#define SAVE_BLOB_LEN 0x200
#define SAVE_GAP_SHRINK 0
#define SYSSAVE_USED 0xFCA4
#endif

#define SLOT_NAME_LEN EUV(24, 25)

typedef struct SaveRec {               /* SysSave +0x4BF8, saved decks (YgSys_GetUserRecipePtr) */
    int used;
    unsigned short name[DECK_NAME_LEN];
    unsigned char unk44[0x10];
    RecipeData recipe;
} SaveRec;                             /* 0x15C (JP 0x14C) */

typedef struct PlayerSlot {            /* GameState +0x120, 4 entries */
    unsigned short type;               /* 0 none, 1 player, <0x98 character id */
    unsigned short type2;              /* character variant (voice table) */
    unsigned short deck_id;            /* recipe id; 0x15F..0x162 special */
    unsigned short rec_index;          /* saved deck index when deck_id == 0x160 */
    unsigned short net_id;             /* +0x08 ad hoc player index */
    unsigned short pad0a;
    int voice_obj;                     /* +0x0C sound object of the character's voices */
    unsigned short name[SLOT_NAME_LEN];
    unsigned short deck_name[DECK_NAME_LEN];
    RecipeData recipe;
} PlayerSlot;                          /* 0x188 (JP 0x178, EU 0x18C) */
#define SLOT_RECIPE_OFF (((0x10 + SLOT_NAME_LEN * 2 + DECK_NAME_LEN * 2) + 3) & ~3) /* 0x80 (JP 0x70, EU 0x84) */

typedef struct GameState {             /* 0x08A76840, 0x740 */
    RecipeData deck;                   /* player's deck for the session */
    unsigned short extra[3];           /* +0x108 partner states or 4,4,4 */
    unsigned char pad10e[0x11A - 0x10E];
    unsigned char partner_mode;        /* +0x11A 2 = tag duel */
    unsigned char pad11b[0x120 - 0x11B];
    PlayerSlot slot[4];
} GameState;

typedef struct DeckSlot {              /* SysSave +0x64, 160 entries indexed by character id */
    unsigned short level;              /* 0..3 */
    unsigned short count;              /* cards[] used, <= 6 */
    unsigned short cards[6];
    unsigned short value;              /* 0..8000 */
} DeckSlot;                            /* 0x12 */

typedef struct DeckName {              /* SysSave +0xBA4, 384 entries */
    unsigned short set : 1;
    unsigned short val : 8;
    unsigned short pad : 7;
} DeckName;

typedef struct DeckCur {               /* SysSave +0x97EC */
    unsigned short bit0 : 1;
    unsigned short which : 3;
    unsigned short val : 8;
    unsigned short pad : 4;
} DeckCur;

typedef struct SysSave {               /* 0x08A66B98, 0xFCA4 bytes used (+4 pad in GameGlobals) */
    int version;                       /* +0x00 0x10002 */
    unsigned int flags;                /* +0x04 bit flags (YgSys_IsExtra/set) */
    unsigned int play_counter;         /* +0x08 frames played, saturating */
    unsigned char psid[16];            /* +0x0C sceOpenPSIDGetOpenPSID; checksum covers from here */
    unsigned short name[EUV(24, 25)];   /* +0x1C player name, UTF-16, '$' doubled (EU: later fields +4) */
    int day;                           /* +0x4C 0..99 */
    int day_progress;                  /* +0x50; cheat (EU): experience / level */
    int money;                         /* +0x54 0..999999999 */
    int money_total;                   /* +0x58 */
    SysConfig cfg;                     /* +0x5C */
    DeckSlot deck_slots[160];          /* +0x64 */
    DeckName deck_names[384];          /* +0xBA4 */
    DuelRecords records;               /* +0xEA4 */
    SaveExtra extra;                   /* +0x13C0 */
    unsigned char unk145c[0x1558 - 0x145C];
    InvRec inv[2600];                  /* +0x1558 indexed by card index; cheat (US, EU): confirms the InvRec bits */
    unsigned char event_seen[0x40];    /* +0x3DF8 YgSys_SetMovieFlag */
    unsigned char flag_3e38[0x4820 - 0x3E38];
    RecipeData deck;                   /* +0x4820 current deck */
    unsigned short partner_count;      /* +0x4928 < 4 */
    unsigned short partner_ids[3];     /* +0x492A */
    unsigned short partner_state[3];   /* +0x4930 1..3 */
    unsigned short deck_name[DECK_NAME_LEN]; /* +0x4936 */
    unsigned char blob[SAVE_BLOB_LEN]; /* +0x4976 */
    unsigned short player_name[PLAYER_NAME_LEN]; /* +0x4B76 */
    unsigned char pad4bf6[2];
    SaveRec recs[0x30];                /* +0x4BF8 .. 0x8D08 */
    unsigned char unk8d38[0x8FF0 - 0x8D38 - SAVE_GAP_SHRINK];
    FlagRec flagrec[48];               /* +0x8FF0 */
    unsigned char byte_97d0[0x18];     /* +0x97D0 */
    int unk97e8;                       /* +0x97E8 max stage reached (YgSys_InitChapter) */
    DeckCur deck_cur;                  /* +0x97EC */
    unsigned char pad97ee[2];
    /* cheat (US offsets, EU +4, JP unknown): +0xF394 GX medals, +0xF4B8 golden eggs */
    unsigned char unk97f0[0xFCA8 - 0x97F0];
} SysSave;

typedef struct SceneTrans {            /* how the current scene was entered (YgSys_ModeShift_GetLatestInfo) */
    unsigned short type;               /* 1 push, 2 pop, 3 reset */
    unsigned short from;               /* scene id to return to on pop */
    unsigned short scene;              /* module id, see lYgSys_ModeShift_GetPrxName */
    unsigned short arg;
} SceneTrans;

typedef struct SceneStack {            /* gYgSys.info, 0x8C */
    int count;
    SceneTrans cur;
    SceneTrans stack[16];
} SceneStack;

typedef struct GameGlobals {           /* 0x08A66A80 */
    unsigned int sysflags;             /* +0x000 */
    unsigned int rand_state;           /* +0x004 MSVC LCG */
    int unk08;
    int var_a8c;                       /* +0x00C set to 1 after config changes */
    int var_a90;                       /* +0x010 nonzero inhibits the soft reset */
    int var_a94;
    int var_a98;                       /* +0x018 gates net start */
    int overlay_enabled;               /* +0x01C loading overlay drawn each frame */
    unsigned int save_checksum;        /* +0x020 YgSys_IsUpdatedPersonalInfo */
    void *loading_ehf;                 /* +0x024 "loading.ehf" from pack_loading */
    unsigned char info[0x8C];          /* +0x028 lYgSys_GetModeShiftWorkPtr() */
    unsigned int frame_counter;        /* +0x0B4 */
    unsigned char req_flags[0x60];     /* +0x0B8 */
    SysSave save;                      /* +0x118 */
    GameState game_state;              /* +0xFDC0 */
    unsigned char game_state2[0x2A0];  /* +0x10500 */
    void *heap;                        /* +0x107A0 EhHeap_Create(gYgHeap, 0x4000) */
} GameGlobals;

extern GameGlobals gYgSys;
extern unsigned char gYgHeap[0x4000];   /* 0x08A62A80 */
extern unsigned char lEhMain_PacketArea[];               /* 0x08906A80, 0x15C000 bytes */

/* EHP archives embedded in BOOT's .data */
extern unsigned char _binary_cname_bin[];   /* chr_name_?.bin */
extern unsigned char _binary_interface_bin[];     /* icons, fonts */
extern unsigned char _binary_interface_bin_end[];    /* RCP*.ydc */
extern unsigned char pack_loading[];    /* loading.ehf + gims */
extern unsigned char _binary_sysmsg_bin[];     /* sysmsg_?.bin */

SysSave *YgSys_GetPersonalInfoPtr(void);
FlagRec *YgSys_GetBoxPtr(int id);
int YgSys_GetMark(unsigned short id);
DeckCur *YgSys_GetChapterPtr(void);
DeckSlot *YgSys_GetUnlockNpcPtr(void);
DeckName *YgSys_GetFixRecipePtr(void);
void lYgSys_ResetAllPackStock(void);
SysConfig *YgSys_GetOption(void);
int YgSys_GetSaleZone(void);
int YgSys_GetLang(void);
SaveRec *YgSys_GetUserRecipePtr(int i);
GameState *YgSys_GetDuelSettingPtr(void);
unsigned short *YgSys_GetUserName(void);
void YgSys_GetDeckName(void *dst);
void YgSys_CopyDeck(RecipeData *dst);
RecipeData *YgSys_GetDeckPtr(void);
int YgSys_GetDeckCount(int which);
unsigned short YgSys_GetCardInDeck(int which, int i);
int YgSys_GetRentalCount(void);
unsigned short YgSys_GetRentalCard(int i);
int YgSys_GetRentalTo(int i);
int YgSys_GetTrunk(unsigned short id);
void YgSys_SetLimitation(unsigned short id, unsigned short v);
void YgSys_SetLimitationTitle(const unsigned short *name);
extern const unsigned short s_stLimitation[0xA6];   /* 0x0887544C: (card id, limit) pairs */
DuelRecords *YgSys_GetScorePtr(void);
SaveExtra *YgSys_GetDuelRecordPtr(void);
int YgSys_IsUpdatedPersonalInfo(void);
unsigned int rand_next(void);
void srand(unsigned int seed);
unsigned int rand(void);               /* MSVC LCG on gYgSys.rand_state */
int lYgSys_Lv2Exp(int day);
int YgSys_AddExp(int delta);
void YgSys_UpdateDuelPoint(int delta);
void YgSys_AddVsRecord(int kind, int opp1, int opp2);

#endif
