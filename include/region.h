/* Version differences written as macros: the JP values (ULJM-05151, the original) first, then what the localized
   builds (US, EU) changed. VERSION comes from include/version.h, force-included by the build.
   The deck/card screens of libdeck, libdeck_swap, libdeck_tutorial and libselect_card are clones of one
   another: the same few constants differ in each. */
#ifndef REGION_H
#define REGION_H

#if VERSION == VERSION_JP
#define SORT_MENU_ITEM_W 0x60  /* sort menu item width */
#define HINT_X0 26             /* popup hint arrow x (overlay) */
#define HINT_X1 266
#define HINT_X2 232
#define WORD_LEN 24            /* search word / deck name characters */
#define OSK_MAX_WORD 9
/* "Japanese text?" tests (ruby line, item heights): JP asks the sale zone, the localized builds the language */
#define RUBY_LANG() YgSys_GetSaleZone()
/* duelist name of the charalist: JP prints it without fitting */
#define CL_NAME_PRINT YgFont_PrintLine64
/* a constant that the localized builds changed: VER(jp value, us value) */
#define VER(jp, us) (jp)
/* duel animation / card effect ids, in JP numbering: the localized builds dropped id 0x81 and the ids above it
   moved down by one (dd_mon_anim_ranges) */
#define FXID(n) (n)
#else
#define SORT_MENU_ITEM_W 0x88
#define HINT_X0 14
#define HINT_X1 254
#define HINT_X2 208
#define WORD_LEN 32
#define OSK_MAX_WORD 0x10
#define RUBY_LANG() YgSys_GetLang()
#define CL_NAME_PRINT YgFont_PrintLineFit64
#define VER(jp, us) (us)
#define FXID(n) ((n) > 0x81 ? (n) - 1 : (n))
#endif

#if VERSION >= VERSION_EU
#define EUV(us, eu) (eu)
#else
#define EUV(us, eu) (us)
#endif

/* the card action menu of the deck screens: EU is wider, and its button drawer takes the label width */
#define ACT_ITEM_W EUV(0xD4, 0xE8)    /* action menu item width */
#define LAYOUT_CELL_W EUV(36, 40)     /* layout picker cell */
#define LAYOUT_CELL_H EUV(20, 24)
#define LAYOUT_PAD EUV(0, 2)
#if VERSION >= VERSION_EU
#define ACT_ITEM_ARG ACT_ITEM_W,
#define ACT_W_PARAM , int w
#define ACT_W_ARG(w) , w
#define ACT_W_PASS w,
#else
#define ACT_ITEM_ARG
#define ACT_W_PARAM
#define ACT_W_ARG(w)
#define ACT_W_PASS
#endif

#endif
