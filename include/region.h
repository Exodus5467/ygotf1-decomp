/* Region differences of the JP build (ULJM05151, built with -DREGION_JP); the US values stay the default.
   The deck/card screens of libdeck, libdeck_swap, libdeck_tutorial and libselect_card are clones of one
   another: the same few constants differ in each. */
#ifndef REGION_H
#define REGION_H

#ifdef REGION_JP
#define SORT_MENU_ITEM_W 0x60  /* sort menu item width */
#define HINT_X0 26             /* popup hint arrow x (overlay) */
#define HINT_X1 266
#define HINT_X2 232
#define WORD_LEN 24            /* search word / deck name characters */
#define OSK_MAX_WORD 9
/* "Japanese text?" tests (ruby line, item heights): JP asks the sale zone, US the language */
#define RUBY_LANG() YgSys_GetSaleZone()
/* duelist name of the charalist: JP prints it without fitting */
#define CL_NAME_PRINT YgFont_PrintLine64
/* duel animation / card effect ids: JP has one more at 0x81, the ids >= 0x81 move up by one (dd_mon_anim_ranges) */
#define JPV(us, jp) (jp)  /* a constant that differs in JP */
#define FXID(n) ((n) >= 0x81 ? (n) + 1 : (n))
#else
#define SORT_MENU_ITEM_W 0x88
#define HINT_X0 14
#define HINT_X1 254
#define HINT_X2 208
#define WORD_LEN 32
#define OSK_MAX_WORD 0x10
#define RUBY_LANG() YgSys_GetLang()
#define CL_NAME_PRINT YgFont_PrintLineFit64
#define JPV(us, jp) (us)
#define FXID(n) (n)
#endif

#endif
