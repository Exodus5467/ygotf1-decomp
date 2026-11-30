// @range 0x0885DE90-0x0885E634
/* Sound library, bank side: the "SHDS" header of psp_snddat.bin (sound entries, groups, offsets and
   base ids), per-voice filter state, the 16-slot handle cache and the intrusive doubly linked lists
   used for active sound objects. */
#include "psp.h"
#include "libc.h"

typedef struct SndEntry {              /* 8 bytes per sound id */
    unsigned char kind;                /* low nibble: kind */
    unsigned char prio;                /* low 5 bits */
    unsigned char b2, b3;
    unsigned char flags4, flags5;
    unsigned char pad[2];
} SndEntry;

typedef struct SndGroup {              /* 0x10 per group */
    int data;                          /* loaded data or 0 */
    int unk4;
    int unk8;
    unsigned char state;
    unsigned char pad[3];
} SndGroup;

typedef struct SndBank {               /* "SHDS" */
    unsigned int magic;
    int unk4;
    unsigned short version;
    unsigned short pad0a;
    unsigned short n_groups_a;
    unsigned short n_entries_extra;
    unsigned short n_groups_b;
    unsigned short pad12;
    SndEntry *entries;                 /* +0x14 filled by Sndi_AssignHeadData */
    SndGroup *groups;                  /* +0x18 */
    unsigned int *offsets;             /* +0x1C */
    unsigned short *base_ids;          /* +0x20 first sound id of each group */
    int pad24[4];
    unsigned char data[1];             /* +0x34 */
} SndBank;

typedef struct SndList {               /* intrusive list: links at node + link_off */
    void *head;
    void *tail;
    unsigned short count;
    unsigned short link_off;
} SndList;

typedef struct SndLink {
    void *prev;
    void *next;
} SndLink;

typedef struct SndHandle {             /* 16 cached handles */
    int data;
    int key;
    unsigned short id;
    signed char flags;                 /* bit 7: used */
    unsigned char pad;
    unsigned short refs;
    unsigned short pad2;
} SndHandle;

typedef struct SndCallbacks {
    int (*read)(void *name, void *buf, int size, int off);
    void *(*alloc)(int size);
    void (*free)(void *p);
    void *unk0C;
    void *unk10;
} SndCallbacks;

extern short AtracFilterBuf[][16][2];     /* 0x08BF64E8 per voice */
extern unsigned char AtracOutBuf[][0x6000]; /* 0x08BF6EC0 per voice */
extern SndBank *snd_bank;                  /* 0x08C1D88C */
extern int snd_EntryNumAll;                  /* 0x08C1D8A8 */
extern int snd_PackNoLim;                   /* 0x08C1D8AC */
extern SndHandle snd_FileEnv[16];          /* 0x08C1AEC0 */

SndGroup *Snd_DataGetPacInfo(unsigned int g);
void *Snd_FndGetNextListObject(SndList *l, void *node);

/* Clears the filter history and the PCM ring of the object's voice. */
void Sndi_InitAtracWork(unsigned char *obj)
{
    int v = (signed char)obj[0x30] - 0x1C;
    short (*h)[2] = AtracFilterBuf[v];
    int i = 0;

    do {                                   /* `while (++i < n)` keeps -O4,p from unrolling the loop x8 */
        (*h)[1] = 0;
        (*h)[0] = 0;
        h++;
    } while (++i < 16);
    memset(AtracOutBuf[v], 0, 0x4000);
}

int Snd_DataGetDatTypFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].kind & 0xF;
}

int Snd_DataGetChannelFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].prio & 0x1F;
}

int Snd_DataGetPlayNumFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].b2;
}

int Snd_DataGetPriFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].b3;
}

/* Group containing sound id `id` (base_ids is sorted), -1 when none. */
int Snd_DataGetPacNoFromID(unsigned int id)
{
    int n = snd_PackNoLim;
    SndBank *b = snd_bank;
    unsigned int key;
    int i;

    if (b != 0 && n != 0) {
        i = -1;
        key = id & 0xFFFF;
        while (++i < n) {
            if (b->base_ids[i] > key)
                break;
        }
        return i - 1;
    }
    return -1;
}

int Snd_DataGetLoadPacAddressFromID(unsigned int id)
{
    int g = Snd_DataGetPacNoFromID(id);
    if (g < 0)
        return 0;
    return snd_bank->groups[g].data;
}

int Snd_DataGetLoadPacAddress(unsigned int g)
{
    return snd_bank->groups[g & 0xFFFF].data;
}

SndGroup *Snd_DataGetPacInfo(unsigned int g)
{
    if (snd_bank == 0)
        return 0;
    if ((g & 0xFFFF) >= snd_PackNoLim)
        return 0;
    return &snd_bank->groups[g & 0xFFFF];
}

unsigned int Snd_DataAllInFileOffsetFromPackNo(unsigned int g)
{
    if (snd_bank == 0)
        return 0;
    if ((g & 0xFFFF) >= snd_PackNoLim)
        return 0;
    return snd_bank->offsets[g & 0xFFFF];
}

int Snd_DataGetPacSize(unsigned int g)
{
    return ((SndGroup *)((g & 0xFFFF) * 0x10 + (unsigned char *)snd_bank->groups))->unk8;
}

int Snd_DataGetTopIDFromID(unsigned int id)
{
    int g = Snd_DataGetPacNoFromID(id);
    if (g < 0)
        return -1;
    return snd_bank->base_ids[g];
}

/* 0x20-byte descriptor of sound `id` inside its loaded group data. */
unsigned char *Snd_DataGetHedDatAddressFromID(unsigned int id)
{
    int base = Snd_DataGetTopIDFromID(id);
    int data = Snd_DataGetLoadPacAddressFromID(id);

    if (base < 0 || data == 0)
        return 0;
    return (unsigned char *)data + *(int *)(data + 8) + ((id & 0xFFFF) - base) * 0x20;
}

unsigned char *Snd_DataGetWaveBankDatAddress(unsigned char *data, unsigned char *desc, int i)
{
    return data + *(int *)(data + 0xC) + *(int *)(desc + 8) + i * 8;
}

unsigned char *Snd_DataGetToneDatAddressFromWaveBank(unsigned char *data, unsigned char *desc)
{
    return data + *(int *)(data + 0x18) + *(int *)(desc + 4);
}

unsigned char *Snd_DataGetVagDatAddressFromWaveBank(unsigned char *data, int *desc)
{
    return data + *(int *)(data + 0x10) + *desc;
}

int Snd_DataChkDataFlag(unsigned int id, int mask)
{
    return mask & snd_bank->entries[id & 0xFFFF].flags4;
}

int Snd_DataGetVolumeBase(unsigned int id)
{
    signed char *d = (signed char *)Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return 0;
    return *d;
}

int Snd_DataGetAtt(unsigned int id)
{
    unsigned char *d = Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return -1;
    return d[2];
}

int Snd_DataChkSysBit(unsigned int id, int mask)
{
    return mask & snd_bank->entries[id & 0xFFFF].flags5;
}

int Snd_DataGetSysBit(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].flags5;
}

int Snd_DataGetGrp3D(unsigned int id)
{
    unsigned char *d = Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return -1;
    return d[7];
}

void Snd_FileInit(void)
{
    SndHandle *h = snd_FileEnv;
    int i = 0;

    do {
        h->key = 0;
        h->id = 0;
        h++->flags = 0;
    } while (++i < 16);
}

SndHandle *Snd_FileGetReadWatch(int data)
{
    SndHandle *h = snd_FileEnv;
    int i = 0;

    do {
        if ((h->flags & 0x80) && h->data == data)
            return h;
        h++;
    } while (++i < 16);
    return 0;
}

/* Finds the handle for (id, key) or takes the lowest free one. */
SndHandle *Snd_FileReadWatchEntry(int id, int key, int data)
{
    SndHandle *free = 0;
    SndHandle *h = &snd_FileEnv[15];
    int i = 15;

    do {
        if (!(h->flags & 0x80))
            free = h;
        else if (h->id == id && h->key == key)
            return h;
        h--;
    } while (--i >= 0);
    if (free == 0)
        return 0;
    free->data = data;
    free->key = key;
    free->id = id;
    free->refs = 1;
    free->flags = 0x80;
    return free;
}

void Snd_FileReadWatchFreeDirect(SndHandle *h)
{
    h->flags = 0;
}

void Snd_FndInitList(SndList *l, unsigned short link_off)
{
    l->head = 0;
    l->tail = 0;
    l->count = 0;
    l->link_off = link_off;
}

int Snd_FndIsEntryListObject(SndList *l, void *node)
{
    void *p = 0;

    do {
        p = Snd_FndGetNextListObject(l, p);
        if (p == 0)
            return 0;
    } while (p != node);
    return 1;
}

void Snd_FndAppendListObject(SndList *l, void *node)
{
    SndLink *k = (SndLink *)((unsigned char *)node + l->link_off);

    if (l->head == 0) {
        k->next = 0;
        k->prev = 0;
        l->head = node;
        l->tail = node;
    } else {
        k->prev = l->tail;
        k->next = 0;
        ((SndLink *)((unsigned int)l->tail + l->link_off))->next = node;
        l->tail = node;
    }
    l->count++;
}

void Snd_FndRemoveListObject(SndList *l, void *node)
{
    SndLink *k = (SndLink *)((unsigned char *)node + l->link_off);
    SndLink *o;

    if (k->prev == 0) {
        l->head = k->next;
    } else {
        o = (SndLink *)((unsigned int)k->prev + l->link_off);
        o->next = k->next;
    }
    if (k->next == 0) {
        l->tail = k->prev;
    } else {
        o = (SndLink *)((unsigned int)k->next + l->link_off);
        o->prev = k->prev;
    }
    k->next = 0;
    k->prev = 0;
    l->count--;
}

void *Snd_FndGetNextListObject(SndList *l, void *node)
{
    if (node == 0)
        return l->head;
    return ((SndLink *)((unsigned char *)node + l->link_off))->next;
}

void Snd_InitHookParam(SndCallbacks *cb)
{
    cb->read = 0;
    cb->alloc = 0;
    cb->free = 0;
    cb->unk0C = 0;
    cb->unk10 = 0;
}

/* Validates the "SHDS" header (version 0x2x), resolves its tables and clears the groups. */
int Sndi_AssignHeadData(SndBank *b)
{
    SndGroup *g;
    unsigned char *p;
    int i;

    if (b->magic != 0x53444853)
        return 0;
    if ((b->version & ~0xF) != 0x20)
        return 0;
    snd_PackNoLim = b->n_groups_a + b->n_groups_b;
    snd_EntryNumAll = snd_PackNoLim + b->n_entries_extra;
    b->entries = (SndEntry *)(p = b->data);
    b->groups = (SndGroup *)(p = p + snd_EntryNumAll * 8);
    b->offsets = (unsigned int *)(p = p + snd_PackNoLim * 0x10);
    b->base_ids = (unsigned short *)(p + snd_PackNoLim * 4);
    snd_bank = b;
    i = -1;
    while (++i < snd_PackNoLim) {
        g = Snd_DataGetPacInfo(i);
        if (g != 0) {
            g->unk4 = 0;
            g->data = 0;
            g->state = 0;
        }
    }
    return 1;
}

