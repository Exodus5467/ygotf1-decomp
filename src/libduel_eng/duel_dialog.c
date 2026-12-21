// @range 0x0884ACD0-0x0884B094
/* Dialog requests to the host (duel_host_call 0x31, sub-command, two arguments): messages,
   prompts with a card or a text, yes/no questions; each one only for the local player. */
#include "duel.h"

extern int duel_player_type[2];
int duel_host_call(int, int, unsigned int, int);
int duel_run_duel_routine_with_second_argument_zero(int a, int b);
int duel_req_flag(int a);
unsigned short *CARD_GetCardName(int id);
void duel_wfmt_s(char *dst, char *fmt, unsigned short *arg);
void duel_wcpy_nocolor(char *dst, char *src);

typedef struct DuelDlgCard {
    unsigned short id : 13;
    unsigned short b13 : 1;
    unsigned short mark : 1;           /* highlighted */
    unsigned short b15 : 1;
    unsigned short pad;
} DuelDlgCard;

typedef struct DuelDlgCards {          /* 0x08915254: cards shown by a dialog */
    int unk0;
    int n;                             /* +0x04 */
    DuelDlgCard c[4];                  /* +0x08 */
} DuelDlgCards;

extern DuelDlgCards duel_dlg_cards;

#if VERSION >= VERSION_EU
/* the EU loop takes its base from the pick list at 0x0891524C (duel_pick.c), whose cur/n/c[] are
   duel_dlg_cards's unk0/n/c[]: written through it, -O4,s addresses c[i] as pick + 0x10 + 4i */
typedef struct DuelDlgPick {
    int unk0;
    int kind;
    int cur;                           /* +0x08 = duel_dlg_cards.unk0 */
    int n;                             /* +0x0C = duel_dlg_cards.n */
    DuelDlgCard c[4];                  /* +0x10 = duel_dlg_cards.c */
} DuelDlgPick;

extern DuelDlgPick duel_w_0891524C;
#define DLG duel_w_0891524C
#else
#define DLG duel_dlg_cards
#endif

int duel_run_duel_routine_with_second_argument_zero_wrapper(int a)
{
    return duel_run_duel_routine_with_second_argument_zero(a, 0);
}

void duel_0884ACD8(unsigned int p, int msg)
{
    if (duel_player_type[p] == 0) {
        duel_host_call(0x31, 0, msg, 0);
    }
}

#if VERSION >= VERSION_EU
/* EU: shows a text with its color codes removed, through message 0x108. */
void duel_dialog_plain(unsigned int p, char *text)
{
    unsigned short buf[256];
    unsigned short name[256];

    if (duel_player_type[p] == 0) {
        duel_wcpy_nocolor((char *)name, text);
        duel_wfmt_s((char *)buf, (char *)0x108, name);
        duel_host_call(0x31, 0, (unsigned int)buf, 0);
    }
}
#endif

int duel_0884AD18(int msg)
{
    return duel_host_call(0x31, 1, msg, 0);
}

int duel_0884AD2C(int msg, int arg)
{
    return duel_host_call(0x31, 2, msg, arg);
}

void duel_0884AD40(char *fmt, int uid)
{
    char buf[512];

    duel_wfmt_s(buf, fmt, CARD_GetCardName(duel.list[uid].id));
    duel_host_call(0x31, 1, (int)buf, uid);
}

/* adds straight into duel_dlg_cards.n: with a local n mwcc put the n = 0 before the unrolled loop */
void duel_0884ADAC(int msg, int a, int b, int c, int d, unsigned int f)
{
    int id[4];
    int i;

    id[0] = a;
    id[1] = b;
    id[2] = c;
    id[3] = d;
    DLG.n = 0;

    for (i = 0; i < 4; i++) {
        DLG.c[i].id = id[i];
        DLG.c[i].mark = f >> i & 1;
        DLG.n += id[i] != 0;
    }
#if VERSION >= VERSION_EU
    DLG.cur = 0;
#else
    DLG.unk0 = 0;
#endif
    duel_host_call(0x31, 3, msg, 0);
}

int duel_0884AF20(int a)
{
    return duel_host_call(0x31, 4, 0xE7, a);
}

int duel_0884AF34(int a, int b)
{
    return duel_host_call(0x31, 5, a, b);
}

int duel_0884AF48(int a, unsigned short b, unsigned short c)
{
    return duel_host_call(0x31, 6, a, b | c << 16);
}

int duel_0884AF68(int a, unsigned short b, unsigned short c)
{
    return duel_host_call(0x31, 7, a, b | c << 16);
}

int duel_0884AF88(int msg)
{
    return duel_host_call(0x31, 8, msg, 0);
}

int duel_0884AF9C(int a, unsigned short b)
{
    return duel_host_call(0x31, 9, a, b | 0xFF0000);
}

int duel_0884AFB8(int a, unsigned short b, unsigned short c)
{
    return duel_host_call(0x31, 9, a, b | c << 16);
}

int duel_0884AFD8(int a, unsigned short b, unsigned int c, unsigned int d)
{
    return duel_host_call(0x31, 10, a, b | (unsigned short)((unsigned char)((c & 0xF) | 0x10) | (d & 0xFF) << 8) << 16);
}

int duel_0884B010(int a, unsigned short b, unsigned int c, unsigned int d, unsigned int e)
{
    return duel_host_call(0x31, 10, a, b | (unsigned short)((d & 0xFF) << 8 | (unsigned char)((c & 0xF) | (e & 0xF) << 4)) << 16);
}

int duel_0884B050(void)
{
    return duel_host_call(0x31, 0xB, 0, 0);
}

int duel_0884B064(int a)
{
    return duel_host_call(0x31, 0xC, a, 0);
}

int duel_0884B078(int a, int b)
{
    return duel_host_call(0x31, 0xD, a, b);
}

int duel_is_request_flag49_set(void)
{
    return duel_req_flag(0x31);
}
