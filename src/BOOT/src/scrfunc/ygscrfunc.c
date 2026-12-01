// @range 0x08859044-0x088592E4
/* original file: src\scrfunc\ygscrfunc.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of modmgr.c
   Script helpers: frame wait, a debug text menu, synchronous file/module loads. */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"
#include "allegrex.h"
int EhFile_NbRead(int dir, const char *name, void *buf, int size, EhfileCallback cb, void *arg);
int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg);
static int lScrFunc_DrawSelect(const char *text, int sel);
static int lScrFunc_ReadFile_End_CB(void *arg, int result);
int lScrFunc_LoadModule_End_CB(void *arg, int result);

void blkVSync(void)
{
    EhScript_BlockScript();
}

/* Debug text menu: `text` has one entry per line; up/down move, circle selects, cross cancels.
   Returns the index, -1 on cancel, -2 when `cancel_cb` says so. */
int blkSelect(const char *text, int idx, int (*cancel_cb)(void))
{
    PadState *pad;
    int n;
    int no_cb;

    idx = ALLEGREX_MAX(idx, 0);
    no_cb = !cancel_cb; /* hoisted by the programmer, not the compiler */
    for (;;) {
        n = lScrFunc_DrawSelect(text, idx);
        idx = ALLEGREX_MIN(idx, n - 1);
        pad = EhPad_Get();
        if (!no_cb) {
            if (cancel_cb()) {
                blkVSync();
                return -2;
            }
        }
        if (pad->b.dir_rep & 0x10) {
            idx = (idx + n - 1) % n;
        } else if (pad->b.dir_rep & 0x40) {
            idx = (idx + 1) % n;
        } else if (pad->b.trig & 0x2000) {
            blkVSync();
            return idx;
        } else if (pad->b.trig & 0x4000) {
            blkVSync();
            return -1;
        }
        blkVSync();
    }
}

int blkReadFile(int dir, const char *name, void *buf, int size)
{
    int done = 0;

    EhFile_NbRead(dir, name, buf, size, lScrFunc_ReadFile_End_CB, &done);
    while (done == 0)
        blkVSync();
    return done;
}

int blkLoadModule(int dir, const char *name)
{
    int id = 0;

    EhFile_NbReadModule(dir, name, lScrFunc_LoadModule_End_CB, &id);
    while (id == 0)
        blkVSync();
    return id;
}

int blkLoadAndStartModule(int dir, const char *name)
{
    int status;
    int id;

    id = blkLoadModule(dir, name);
    if (id <= 0)
        return id;
    sceKernelStartModule(id, 0, 0, &status, 0);
    return id;
}

/* Copies each line into a scratch buffer (the print was compiled out) and counts them. */
static int lScrFunc_DrawSelect(const char *text, int sel)
{
    char line[128];
    char *p;
    int n = 0;

    for (;;) {
        p = line;
        while (*text != '\n' && *text != 0) {
            *p = *text;
            p++;
            text++;
        }
        if (p == line)
            break;
        *p = 0;
        n++;
        if (*text == 0)
            break;
        text++;
    }
    return n;
}

static int lScrFunc_ReadFile_End_CB(void *arg, int result)
{
    if (result < 0)
        return -1;
    *(int *)arg = result;
    return 1;
}

int lScrFunc_LoadModule_End_CB(void *arg, int result)
{
    if (result <= 0)
        return -1;
    *(int *)arg = result;
    return 1;
}
