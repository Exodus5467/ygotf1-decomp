/* ehfile: BOOT's file subsystem (worker thread + request ring + UMD LBN table). State lives in .bss
   (symbols/BOOT.txt: lEhFile_efl 0x08903410, lg_EhFileUMD_Local 0x089033F8); see docs/architecture.md. */
#ifndef EHFILE_H
#define EHFILE_H

typedef int (*EhfileCallback)(void *arg, int result);

typedef struct EhfileReq {
    int active;
    int type;            /* 0 = read file, 1 = load module */
    int dir;             /* index into EhfileState.dirs */
    void *buf;
    int offset;
    int size;
    EhfileCallback cb;   /* called until it returns nonzero */
    void *arg;
    char name[32];
} EhfileReq; /* 0x40 */

typedef struct EhfileState {
    const char **dirs;
    int thread;
    EhfileReq queue[16];
    unsigned int head;
    int sema;
    int queue_sema;
    int unused[2];
} EhfileState; /* 0x41C */

typedef struct LbnEntry {
    const char *name;
    unsigned int lbn;
    unsigned int size;
    unsigned int pad;
} LbnEntry; /* 0x10 */

typedef struct EhfileLbn {
    LbnEntry *table;
    LbnEntry *table_end;
    char *names_end;     /* names grow downwards from the end of the pool */
    int fpl;
    char *buf;           /* fixed pool: LbnEntry table grows up from the start, names down from the end */
    int ready;
} EhfileLbn;

extern EhfileState lEhFile_efl;
extern EhfileLbn lg_EhFileUMD_Local;

int EhFile_Init(const char ***dirs);
int EhFile_ReadPartially(int dir, const char *name, void *buf, int offset, int size);
int lEhFile_MakeFileName(char *out, int dir, const char *name, int raw);
int lEhFileUMD_GetFileLBA(const char *name, unsigned int *size_out);
int lEhFile_IsUMDPath(const char *path);
int EhFile_IsNbReading(void);

#endif
