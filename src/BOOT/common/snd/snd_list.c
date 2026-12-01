// @range 0x0885E3C8-0x0885E50C
/* original file: common\snd\snd_list.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of snd_bank.c: intrusive lists */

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
