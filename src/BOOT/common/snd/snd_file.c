// @range 0x0885E2C0-0x0885E3C8
/* original file: common\snd\snd_file.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of snd_bank.c: file read watch */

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
