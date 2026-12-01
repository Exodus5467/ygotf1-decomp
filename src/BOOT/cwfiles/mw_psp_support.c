// @range 0x08818E64-0x08818E74
/* original file: cwfiles\mw_psp_support.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the first two
   functions of ccc.c. CodeWarrior's PSP runtime support: the static constructor/destructor hooks crt0 calls before and
   after main, empty in this game. Only the PSP build defines them (the PC host's C runtime has its own _init/_fini). */

#ifdef __MWERKS__
void _init(void)
{
}

void _fini(void)
{
}
#endif
