// @range 0x088433E8-0x088433F0
/* original file: common\efscrsys\efs_dbg.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the last function of wfmt.c: an empty EHF debug command */

#include "psp.h"
#include "stdarg.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
typedef struct TableHdr {              /* "CARD_Indx_"-style string tables */
    unsigned int count;
    unsigned int idx_off;              /* offset of unsigned int[count] entry offsets */
    unsigned int data_off;             /* base added to each entry offset */
} TableHdr;
int YgSys_wcslen(const unsigned short *s);
void lYgSys_reverse(unsigned short *s);
int lYgSys_atoi(const unsigned short *s, int *out);
int lYgSys_itoa(unsigned short *buf, int v, int width);
int lYgSys_xtoa(unsigned short *buf, int v, int width, unsigned short alpha);
int lYgSys_ftoa(float f, unsigned short *buf, int prec);

int Efs_TestCase(void)
{
    return 0;
}
