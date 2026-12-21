// @range 0x0886E0A4-0x0886ED2C
/* original file: src\net_src\adhoc\ygadh_game_net.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was netsync.c */
/* Ad hoc state exchange over one PDP port (0x315): every player owns a 0x100-byte record;
   the local record is sent to the other PSP and the received one copied into s_gameDataBuf_Recv.
   In queued mode (netsync_mode) packets go through a ring of NETQ_LEN heap copies (16 in JP, 32 in US), one per 5 frames.
   YgAdh_Game_ActTrans128 moves a block of 0x80-byte chunks from the host to the guest. */
#include "psp.h"
#include "libc.h"
#include "game.h"
#include "net.h"

/* the localized builds doubled the send queue and quadrupled its heap */
#if VERSION >= VERSION_US
#define NETQ_LEN 32
#define NETQ_HEAP 0x800
#else
#define NETQ_LEN 16
#define NETQ_HEAP 0x200
#endif

extern unsigned char s_gameDataBuf_Recv[4][0x100];   /* 0x08E34BF0 */
extern unsigned char s_gameDataBuf_Send[0x100];      /* 0x08E34FF0 */
extern unsigned char netsync_heap_mem[NETQ_HEAP];  /* 0x08E350F0 */
extern unsigned char netsync_mac[6];           /* 0x08E358F0 own ether address */
extern unsigned char netsync_host_mac[6];      /* 0x08E358F6 */
extern int netsync_pdp;                        /* 0x08E358FC */
extern int netsync_is_host;                    /* 0x08E35900 */
extern int netsync_dirty;                      /* 0x08E35904 */
extern int netsync_mode;                       /* 0x08E35908 1: queued packets */
typedef struct NetXfer {
    int size;                          /* bytes per player */
    unsigned char *src;
    unsigned char *dst;                /* size bytes per player */
    int ready;                         /* every player answered the start packet */
} NetXfer;

typedef struct NetQueue {              /* head..heap cleared by YgAdh_Game_InitSendQueue (0x10C US, 0x8C JP), then delay and send_size */
    int head;
    int tail;
    int size[NETQ_LEN];
    void *buf[NETQ_LEN];
    void *heap;                        /* +0x108 (JP +0x88) */
    int delay;                         /* +0x10C (JP +0x8C) (was netsync_q_delay): frames since the last pop */
    int send_size;                     /* +0x110 (was netsync_send_size): bytes of s_gameDataBuf_Send to send */
} NetQueue;

extern NetXfer netsync_xfer;                   /* 0x08E35910 */
extern NetQueue netsync_q;                     /* 0x08E35920 */
extern unsigned int g_YGADH_frame_count;           /* 0x08E1FD90 */

void *EhHeap_Create(void *mem, int size);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
int YgSys_IsNetActive(void);
int memcmp2(const void *a, const void *b, int n);
int sceNetGetLocalEtherAddr(unsigned char *mac);
int sceNetAdhocPdpCreate(unsigned char *mac, unsigned short port, unsigned int bufsize, int unk);
int sceNetAdhocPdpDelete(int id, int unk);
int sceNetAdhocPdpSend(int id, unsigned char *mac, unsigned short port, void *data, int len, unsigned int timeout, int nonblock);
int sceNetAdhocPdpRecv(int id, unsigned char *mac, unsigned short *port, void *data, int *len, unsigned int timeout, int nonblock);

void YgAdh_Game_InitSendQueue(void);
int YgAdh_Duel_send_recv(void);
int YgAdh_Game_GetMemberTotal(void);
int YgAdh_Game_GetMyID(void);
unsigned char *YgAdh_Game_GetRcvPtr();
unsigned char *YgAdh_Game_GetSendPtr(void);
void YgAdh_Game_Send(unsigned char *rec);
void YgAdh_Game_SendState(unsigned char v);
int YgAdh_Game_IsSync(int a, int b, int c);
int YgAdh_Game_GetMyState(void);
int YgAdh_Game_GetMyStep(void);
int YgAdh_Game_GetParentStep(void);

int YgAdh_Game_net_init(void)
{
    netsync_pdp = -1;
    sceNetGetLocalEtherAddr(netsync_mac);
    if (net.hello.role == 1) {
        netsync_is_host = 1;
    } else {
        netsync_is_host = 0;
        memcpy(netsync_host_mac, minfo[net.peer_sel].mac, 6);
    }
    netsync_pdp = sceNetAdhocPdpCreate(netsync_mac, 0x315, 0x800, 0);
    memset(s_gameDataBuf_Send, 0, 0x100);
    memset(s_gameDataBuf_Recv, 0, 0x400);
    YgAdh_Game_InitSendQueue();
    return 0;
}

int YgAdh_Game_net_term(void)
{
    int r = 0;

    if (netsync_pdp >= 0) {
        r = sceNetAdhocPdpDelete(netsync_pdp, 0);
        netsync_pdp = -1;
    }
    return r;
}

/* Per frame: send our record when it changed, take every pending packet of the other PSP. */
int YgAdh_Game_send_recv(void)
{
    unsigned short port;
    unsigned char mac[6];
    unsigned char data[0x400];
    int len = 0;
    int self;
    int other;

    if (netsync_mode != 0) {
        return YgAdh_Duel_send_recv();
    }
    self = YgAdh_Game_GetMyID();
    other = self ^ 1;
    if (g_YGADH_frame_count & 1) {
        memcpy(s_gameDataBuf_Recv[self], s_gameDataBuf_Send, 0x100);
        memcpy(mac, net.macs[other], 6);
        sceNetAdhocPdpSend(netsync_pdp, mac, 0x315, s_gameDataBuf_Send, 0x100, 0, 1);
        netsync_dirty = 0;
    }
    for (;;) {
        len = 0x100;
        if (sceNetAdhocPdpRecv(netsync_pdp, mac, &port, data, &len, 0, 1) == 0x80410709) {
            break;
        }
        if (port == 0x315 && memcmp2(net.macs[other], mac, 6) == 0) {
            memcpy(s_gameDataBuf_Recv[other], data, 0x100);
        }
    }
    return 0;
}

/* Moves the oldest queued packet into the local record after 5 frames. */
void lAdh_Game_CheckSendQueue2(void)
{
    NetQueue *q = (NetQueue *)(char *)&netsync_q;
    unsigned char *rec;
    int i;
    int size;

    if (netsync_q.delay < 5) {
        netsync_q.delay++;
    }
    if (q->head != q->tail && netsync_q.delay >= 5) {
        rec = YgAdh_Game_GetSendPtr();
        memcpy(rec + 4, q->buf[q->head], q->size[q->head]);
        EhHeap_Free(q->heap, q->buf[q->head]);
        i = q->head;
        size = q->size[i];
        q->head = (i + 1) & (NETQ_LEN - 1);
        netsync_q.send_size = size + 4;
        netsync_q.delay = 0;
    }
}


int YgAdh_Duel_send_recv(void)
{
    unsigned short port;
    unsigned char mac[6];
    unsigned char data[0x400];
    int len = 0;
    int self;
    int other;

    self = YgAdh_Game_GetMyID();
    other = self ^ 1;
    lAdh_Game_CheckSendQueue2();
    memcpy(s_gameDataBuf_Recv[self], s_gameDataBuf_Send, netsync_q.send_size);
    memcpy(mac, net.macs[other], 6);
    sceNetAdhocPdpSend(netsync_pdp, mac, 0x315, s_gameDataBuf_Send, netsync_q.send_size, 0, 1);
    for (;;) {
        len = 0x100;
        if (sceNetAdhocPdpRecv(netsync_pdp, mac, &port, data, &len, 0, 1) == 0x80410709) {
            break;
        }
        if (port == 0x315 && memcmp2(net.macs[other], mac, 6) == 0) {
            memcpy(s_gameDataBuf_Recv[other], data, len);
        }
    }
    return 0;
}

void YgAdh_Game_SetRunningDuel(int mode)
{
    netsync_mode = mode;
}

void YgAdh_Game_InitSendQueue(void)
{
    NetQueue *q = (NetQueue *)(char *)&netsync_q;

    memset(q, 0, NETQ_LEN * 8 + 0xC);
    q->heap = EhHeap_Create(netsync_heap_mem, NETQ_HEAP);
}

/* Exported: queues a packet of `size` bytes (sent in queued mode). */
void YgAdh_Game_SendQueue(void *data, int size)
{
    NetQueue *q = (NetQueue *)(char *)&netsync_q;

    if (YgSys_IsNetActive() == 0) {
        return;
    }
    if (((q->tail + 1) & (NETQ_LEN - 1)) == q->head) {
#if VERSION == VERSION_JP
        goto fail;                      /* JP reports a full queue; the localized builds drop the packet */
#else
        return;
#endif
    }
    q->size[q->tail] = size;
    q->buf[q->tail] = EhHeap_Alloc(q->heap, size);
    if (q->buf[q->tail] != 0) {
        memcpy(q->buf[q->tail], data, size);
        q->tail = (q->tail + 1) & (NETQ_LEN - 1);
    } else {
#if VERSION == VERSION_JP
fail:
#endif
        YgAdh_StartErrorDialog();
    }
}

unsigned char *YgAdh_Game_GetSendPtr(void)
{
    return s_gameDataBuf_Send;
}

unsigned char *YgAdh_Game_GetRcvPtr(i)
int i;
{
    return s_gameDataBuf_Recv[i];
}

void YgAdh_Game_Send(unsigned char *rec)
{
    memcpy(YgAdh_Game_GetSendPtr(), rec, 0x100);
    netsync_dirty = 1;
}

void YgAdh_Game_SendPhase(unsigned char v)
{
    *YgAdh_Game_GetSendPtr() = v;
    netsync_dirty = 1;
}

void YgAdh_Game_SendState(unsigned char v)
{
    YgAdh_Game_GetSendPtr()[1] = v;
    netsync_dirty = 1;
}

void YgAdh_Game_SendStep(unsigned char v)
{
    YgAdh_Game_GetSendPtr()[2] = v;
    netsync_dirty = 1;
}

void YgAdh_Game_SendRemainderTime(int v)
{
    *(int *)YgAdh_Game_GetSendPtr() = v;
    netsync_dirty = 1;
}

int YgAdh_Game_GetMemberTotal(void)
{
    return net.peer_count;
}

int YgAdh_Game_GetMyID(void)
{
    return net.self;
}

/* 1 when every player's record has byte 0 == a, byte 1 == b (4: any), byte 2 == c (0xFF: any). */
int YgAdh_Game_IsSync(int a, int b, int c)
{
    signed char *r;
    int i;

    for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++) {
        r = (signed char *)YgAdh_Game_GetRcvPtr(i);
        if (r[0] != a) {
            return 0;
        }
        if (b != 4 && r[1] != b) {
            return 0;
        }
        if (c != 0xFF && r[2] != c) {
            return 0;
        }
    }
    return 1;
}

int YgAdh_Game_GetMyPhase(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(YgAdh_Game_GetMyID()))[0];
}

int YgAdh_Game_GetMyState(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(YgAdh_Game_GetMyID()))[1];
}

int YgAdh_Game_GetMyStep(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(YgAdh_Game_GetMyID()))[2];
}

int YgAdh_Game_GetParentPhase(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(0))[0];
}

int YgAdh_Game_GetParentState(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(0))[1];
}

int YgAdh_Game_GetParentStep(void)
{
    return ((signed char *)YgAdh_Game_GetRcvPtr(0))[2];
}

/* The original calls YgAdh_Game_GetRcvPtr without an argument (a0 is whatever the caller left), which
   compiles because YgAdh_Game_GetRcvPtr has an old-style definition. */
int YgAdh_Game_RecvRemainderTime(void)
{
    return *(int *)YgAdh_Game_GetRcvPtr();
}

void YgAdh_Game_ReqTrans128(unsigned char *dst, unsigned char *src, int size)
{
    NetXfer *x = (NetXfer *)(char *)&netsync_xfer;

    x->size = size;
    x->src = src;
    x->dst = dst;
    x->ready = 0;
}

/* Shape that matches (round 33): origin in `p` and the product size * i in a variable that already exists (`done`) before the
   sum; with the direct expression mwcc puts the invariant term as the first operand of the addu. */
/* Exported: one step of the chunked transfer; returns 1 when every player has every chunk. */
int YgAdh_Game_ActTrans128(void)
{
    int pkt[0x40];
    NetXfer *x = (NetXfer *)(char *)&netsync_xfer;
    unsigned char *p;
    int chunk;
    int done;
    int i;

    if (x->ready == 0 && (x->ready = YgAdh_Game_IsSync(7, 4, 0xFF)) == 0) {
        p = (unsigned char *)pkt;
        memset(p, 0, 0x100);
        p[0] = 7;
        p[1] = 2;
        p[2] = 0;
        YgAdh_Game_Send(p);
        return 0;
    }
    if (YgAdh_Game_GetMyStep() << 7 >= x->size && YgAdh_Game_GetMyState() == 2) {
        return 1;
    }
    if (YgAdh_Game_GetMyID() == 0) {
        done = YgAdh_Game_IsSync(7, 2, YgAdh_Game_GetMyStep());
    } else {
        chunk = YgAdh_Game_GetParentStep();
        if (YgAdh_Game_GetMyStep() < chunk) {
            done = 1;
        } else {
            done = 0;
        }
    }
    if (done) {
        p = (unsigned char *)pkt;
        chunk = YgAdh_Game_GetMyStep();
        p[0] = 7;
        p[1] = 1;
        p[2] = chunk + 1;
        memcpy(p + 4, x->src + (chunk << 7), 0x80);
        YgAdh_Game_Send(p);
        return 0;
    }
    if (YgAdh_Game_IsSync(7, 4, YgAdh_Game_GetMyStep()) != 0) {
        if (YgAdh_Game_GetMyState() == 1) {
            chunk = YgAdh_Game_GetMyStep();
            if (chunk != 0) {
                for (i = 0; i < YgAdh_Game_GetMemberTotal(); i++) {
                    p = YgAdh_Game_GetRcvPtr(i) + 4;
                    done = x->size * i;
                    memcpy(x->dst + (done + ((chunk - 1) << 7)), p, 0x80);
                }
            }
            YgAdh_Game_SendState(2);
        }
    }
    return 0;
}

/* Which side the local player is on: 1 for slots 1 and 3, 0 for 0 and 2, 2 when absent. */
int YgAdh_Game_GetMyTeam(void)
{
    int i;
    GameState *g = YgSys_GetDuelSettingPtr();
    int n;

    if (g->partner_mode == 2) {
        n = 4;
    } else {
        n = 2;
    }
    for (i = 0; i < n; i++) {
        if (g->slot[i].net_id == YgAdh_Game_GetMyID()) {
            switch (i) {
            case 0:
            case 2:
                return 0;
            case 1:
            case 3:
                return 1;
            }
        }
    }
    return 2;
}

/* net_id of the first human player of side `which`, 4 if none. */
int YgAdh_Game_GetSelectHandID(int which)
{
    GameState *g = YgSys_GetDuelSettingPtr();
    PlayerSlot *s;

    switch (which) {
    case 0:
        s = &g->slot[0];
        if (s->type < 2) {
            return s->net_id;
        }
        if (g->partner_mode == 2) {
            s = &g->slot[2];
            if (s->type < 2) {
                return s->net_id;
            }
        }
        break;
    case 1:
        s = &g->slot[1];
        if (s->type < 2) {
            return s->net_id;
        }
        if (g->partner_mode == 2) {
            s = &g->slot[3];
            if (s->type < 2) {
                return s->net_id;
            }
        }
        break;
    }
    return 4;
}
