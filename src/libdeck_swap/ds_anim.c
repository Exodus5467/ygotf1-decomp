// @range 0x08812510-0x08812880
/* Per frame: the time limit of the match (the time-out popup when it runs out), the cursor timer
   ("new" mark cleared after 16 frames), the info text when the card changes, and the card info
   screen (same source as libselect_card sc_state.c). */
#include "libdeck_swap.h"
#include "ocg_eu.h"

int YgSys_IsNetActive(void);
#if VERSION >= VERSION_EU
int YgSys_GetSaleZone(void);
#endif
void YgFade_DoFadeFinish(void);
void YgSys_PerfectDetail_Init(int id, void *gim, void *bg);
int YgSys_PerfectDetail_Main(void);
void YgSys_PerfectDetail_SetViewOCGPackList(void *gim, void *names, void *list);
int YgSys_PerfectDetail_SetPictChange(void);
DsEnt *ds_cur_entry(unsigned short side);
void ds_info_update(void);
void ds_popup_open(unsigned short id, unsigned short arg);
void ds_info_anim(void);

void ds_update_anim(void)
{
    DsEnt *e;

    if (YgSys_IsNetActive() && (--ds.time_limit, ds.state < 9) && ds.time_limit <= 0 && !dsv.busy && dsv.popup != 5) {
        YgFade_DoFadeFinish();
        dsv.info = 0;
        ds.info_open = 0;
        ds_popup_open(5, 0);
    }
    if (ds.info_open) {
        ds_info_anim();
    } else {
        if (++dsv.cursor.timer >= 0x10) {
            if (dsv.cursor.ent != 0)
                dsv.cursor.ent->marked = 1;
            if (dsv.cursor.timer > 0x8000)
                dsv.cursor.timer = 0x100;
        }
        if (!dsv.lock && (e = ds_cur_entry(dsv.side)) != 0 && e->id != dsv.cursor.id)
            ds_info_update();
    }
}

/* the card info screen: fade out, open, run until closed, fade back */
void ds_info_anim(void)
{
    DsEnt *e;

    switch (ds.info_step) {
    case 0:
        YgFade_FadeOut(1, 0xFF000000, 16);
        ds.info_step++;
    case 1:
        if (YgFade_IsFadeFinish() == 0)
            return;
        e = ds_cur_entry(dsv.side);
        YgSys_PerfectDetail_Init(e->id, res_get(0x800C), res_get(0x8012));
#if VERSION >= VERSION_EU
        if (YgSys_GetSaleZone() == 6)
            OCG_SET_ALL_ZONES(res_get, res_get(0x8015), 0x8038)
        else
#endif
        YgSys_PerfectDetail_SetViewOCGPackList(res_get(0x8015), res_get(0x8036), res_get(0x8037));
        YgSys_PerfectDetail_SetPictChange();
        dsv.info = 1;
        ds.info_step++;
        return;
    case 2:
        if (YgSys_PerfectDetail_Main() == 0)
            return;
        dsv.info = 0;
        YgFade_FadeIn(1, 0xFF000000, 16);
        ds.info_step++;
    case 3:
        if (YgFade_IsFadeFinish()) {
            ds.info_step = 0;
            ds.info_open = 0;
        }
        return;
    default:
        return;
    }
}
