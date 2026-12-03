// @range 0x08806EF0-0x08807C98
// @data 0x0882E3D4-0x0882E3E8
// @rodata 0x0882AB28-0x0882ABEC
/* Per-frame update and draw of the title scene: dispatch by scene state, the boot states (read the
   system save and the card database), the logo sequence with its skip handling, the opening movie,
   and the frame's display list with the sub-screen modules drawn on top. */
#include "libtitle.h"

void title_boot_update(void);
void title_wait_update(void);
void title_logo_update(void);
void title_movie_play(void);
#if VERSION >= VERSION_EU
void title_state40_update(void); /* EU state 40, in t_lang's range */
void *title_state40_draw(void *list);
#endif

int title_update(void)
{
    Title *const t = &title;
    int r;

    title.pad = EhPad_Get();
    title.prev_state = title.state;
    title.prev_sub = title.sub;
    r = title_transition();
    switch (title.state) {
    case 0:
        title_boot_update();
        break;
    case 1:
    case 7:
    case 10:
    case 11:
    case 15:
    case 16:
    case 18:
    case 20:
    case 27:
    case 28:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 37:
    case 38:
        break;
    case 2:
        title_wait_update();
        break;
    case 3:
        title_logo_update();
        break;
    case 4:
        if (t->sub != 0)
            title_set_state(5, 0);
        break;
    case 5:
        t->skip = 0;
        title_screen_update();
        break;
    case 6:
        text_update();
        break;
    case 8:
        tname_update();
        break;
    case 9:
        title_menu_update();
        break;
    case 12:
        tdl_update();
        break;
    case 13:
        topt_update();
        break;
    case 14:
        tfd_update();
        break;
    case 17:
        tcfg_screen_update();
        break;
    case 19:
        tlang_update();
        break;
    case 21:
        title_recipe_update();
        break;
    case 22:
        title_chara_update();
        break;
    case 23:
        title_album_update();
        break;
    case 24:
        r = title_tlist_update(t->state);
        break;
    case 25:
        title_record_update();
        break;
    case 26:
        r = title_limit_update();
        break;
    case 29:
    case 30:
        r = title_chara_pick_update(t->state);
        break;
    case 39:
        title_dtut_update();
        break;
    case 36:
        r = title_load_update();
        break;
#if VERSION >= VERSION_EU
    case 40:
        title_state40_update();
        break;
#endif
    }
    t->prev_state = t->state;
    t->ticks++;
    if (t->ticks >= 0x10000)
        t->ticks = 0;
    return r;
}

int title_get_ticks(void)
{
    return title.ticks;
}

/* state 0: read the system save, then the card database */
void title_boot_update(void)
{
    Title *const t = &title;

    switch (title.sub) {
    case 0:
        YgSys_SetLoading(1);
        title_sound_reset(1);
        t->sub++;
        YgSys_SetLoading(0);
        break;
    case 1:
        if (YgSys_Ms_UtilityInit(1, t->heap))
            t->sub++;
        break;
    case 2:
        if (YgSys_Ms_UtilityAct() != 1) {
            DuelCard_Init();
            t->sub++;
        }
        break;
    case 3:
        if (DuelCard_IsReady())
            title_set_state(2, 0);
        break;
    }
    t->prev_sub = t->sub;
}

void title_state_init(int state, int sub)
{
    title.state = state;
    title.next_state = 3;
    title.sub = sub;
    title.next_sub = 0;
    title.step = 0;
    title.frame = 0;
}

/* state 2: wait for the fade, then the queued state */
void title_wait_update(void)
{
    Title *const t = &title;

    switch (title.sub) {
    case 0:
        YgSys_SetLoading(1);
        title_sound_reset(0);
        title_lang_load(0);
        t->sub++;
        break;
    case 1:
        break;
    case 2:
        YgSys_SetLoading(0);
        title_set_state(t->next_state, t->next_sub);
        break;
    }
    t->prev_sub = t->sub;
}

void title_logo_enter(int state, int sub)
{
    title_fade_ex(4, 1, 0xFF000000, 30);
    title.state = state;
    title.sub = sub;
    title.next_sub = 0xFFE;
    title.step = 0;
    title.frame = 0;
    title.no_movie = 1;
}

/* state 3: the logos and the title screen; START or the accept button skips */
void title_logo_update(void)
{
    Title *const t = &title;
    unsigned int trig = EhPad_Get()->b.trig;

    if (title.skip == 0 && t->sub >= 3 && ((trig & 8) || (trig & YgSys_GetAssignButton(0))))
        t->skip = 1;
    if (t->skippable && ((trig & 8) || (trig & YgSys_GetAssignButton(0))))
        t->skip = 1;
    switch (t->sub) {
    case 0:
        t->frame = 0;
        if (t->skip) {
            t->sub++;
            t->frame = 0;
        }
        break;
    case 1:
        if (t->skip) {
            YgFade_DoFadeFinish();
            t->yfl = 0;
            t->frame = 0;
            title_goto_fade_n(1, 7, 5, 0);
            t->frame = 0;
            t->sub = 2;
        } else if (t->frame > 60) {
            t->sub++;
            t->frame = 0;
        } else {
            t->frame++;
        }
        break;
    case 2:
        if (t->yfl == 0) {
            if (t->skip) {
                title_goto_fade_n(1, 30, 5, 0);
                t->frame = 0;
            } else {
#if VERSION == VERSION_JP
                title_goto_fade_n(3, 30, 0xFFF, 0xFFE);
#else
                if (YgSys_GetLang() == 0)
                    title_goto_fade_n(3, 30, 0xFFF, 0xFFE);
                else
                    title_goto_fade_n(1, 30, 4, 0);
#endif
                t->frame = 0;
            }
        }
        break;
    case 3:
        t->skippable = 1;
        if (t->yfl == 0) {
            title_goto_fade_n(2, 30, 0xFFF, 0xFFE);
            t->frame = 0;
        }
        if (t->skip) {
            t->frame = 0;
            t->sub++;
        }
        break;
    case 4:
        if (t->skip) {
            YgFade_DoFadeFinish();
            t->yfl = 0;
            t->frame = 0;
            title_goto_fade_n(1, 7, 5, 0);
            t->frame = 0;
            t->sub = 5;
        } else if (t->frame > 60) {
            title_goto_fade_n(1, 30, 4, 0);
            t->frame = 0;
            t->sub = 5;
        } else {
            t->frame++;
        }
        break;
    case 5:
        t->skip = 0;
        break;
    case 6:
        t->skip = 0;
        break;
    case 7:
        if (t->frame < 90)
            t->skip = 0;
        if (t->frame > 300 || t->skip) {
            title_goto_fade_n(1, 30, 3, 0);
            t->frame = 0;
            t->sub = 8;
        } else {
            t->frame++;
        }
        break;
    case 8:
        t->skip = 0;
        break;
    }
    t->prev_sub = t->sub;
}

/* state 4: load the movie codecs into a 5 MB block of the heap */
void title_movie_enter(int state, int sub)
{
    Title *const t = &title;

    title.state = state;
    title.sub = 0;
    title.next_sub = 0;
    title.step = 0;
    title.frame = 0;
    title.movie_mem = EhHeap_Alloc(title.heap, 0x500000);
    movie_load_prx(0, 1);
    while (!movie_is_loaded_prx())
        blkVSync();
    movie_set_workarea((unsigned int)t->movie_mem, 0x500000);
}

void title_movie_play(void)
{
    char path[256];
#if VERSION >= VERSION_EU
    Title *const t = &title;

    const char *name = "movie/opening_a.pmf";
    const char *french = "movie/opening_f.pmf"; /* EU: the French release has its own opening */

    if (YgSys_GetLang() == 3)
        EhFile_MakeFileName(path, 3, french);
    else
        EhFile_MakeFileName(path, 3, name);
#else
#if VERSION == VERSION_JP
    const char *name = "movie/opening.pmf";
#else
    const char *name = "movie/opening_a.pmf";
#endif

    EhFile_MakeFileName(path, 3, name);
#endif
#if VERSION >= VERSION_EU
    YgSys_Movie_PlayFile(path, 3, 64);
    memset(sceGeEdramGetAddr(), 0, 0x110000);
    movie_set_workarea(0, 0);
    EhHeap_Free(t->heap, t->movie_mem);
    movie_unload_prx();
    t->sub = 1;
    t->no_movie = 1;
#else
    YgSys_Movie_PlayFile(path, 3, 64);
    memset(sceGeEdramGetAddr(), 0, 0x110000);
    movie_set_workarea(0, 0);
    EhHeap_Free(title.heap, title.movie_mem);
    movie_unload_prx();
    title.sub = 1;
    title.no_movie = 1;
#endif
}

void title_draw(void)
{
    Title *const t = &title;
    void *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClear(list, 23);
    list = tmenu_gfx_setup(list, 0);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    YgFont_SetJpnTabooFlg(1);
    YgFont_SetShadowFlg(1);
    switch (title.prev_state) {
    case 0:
        break;
    case 2:
        break;
    case 3:
        list = title_logo_draw(list);
        break;
    case 4:
        title_movie_play();
        break;
    case 5:
        list = title_screen_draw(list);
        break;
    case 6:
        list = text_draw(list);
        break;
    case 7:
        break;
    case 8:
        list = tname_draw(list);
        break;
    case 9:
        list = title_menu_draw(list);
        break;
    case 10:
        break;
    case 11:
        break;
    case 12:
        list = tdl_draw(list);
        break;
    case 13:
        list = topt_draw(list);
        break;
    case 14:
        list = tfd_config_draw_rect(list);
        break;
    case 15:
        break;
    case 17:
        list = tcfg_screen_draw(list);
        break;
    case 19:
        list = tlang_draw(list);
        break;
    case 22:
        break;
    case 23:
        break;
    case 24:
        break;
    case 25:
        break;
    case 26:
        break;
    case 36:
        list = title_load_draw(list);
        break;
#if VERSION >= VERSION_EU
    case 40:
        list = title_state40_draw(list);
        break;
#endif
    }
    if (YgFade_Draw(&list) == 1 && t->yfl == 1)
        t->yfl = 2;
    EhPckt_Close(list);
    switch (t->prev_state) {
    case 0:
        if (t->sub < 3)
            YgSys_Ms_UtilityDraw();
        break;
    case 36:
        if (t->sub == 1 || t->sub == 4)
            YgSys_Ms_UtilityDraw();
    case 5:
        if (t->sub == 5 && t->step == 3)
            YgSys_Ms_UtilityDraw();
        break;
    case 9:
        if (t->sub == 9 && t->step == 3)
            YgSys_Ms_UtilityDraw();
        break;
    case 8:
        switch (t->sub) {
        case 2:
            tname_osk_draw();
            break;
        case 3:
            if (t->step == 3)
                YgSys_Ms_UtilityDraw();
            break;
        }
        break;
    case 21:
        if (t->sub_shown)
            recipe_viewer_draw();
        break;
    case 29:
    case 30:
    case 22:
    case 12:
        if (t->sub_shown)
            charalist_draw();
        break;
    case 23:
        title_album_draw();
        break;
    case 25:
        title_record_draw();
        break;
    case 26:
        title_limit_draw();
        break;
    case 14:
        tfd_net_lobby_machine();
        break;
    case 24:
        title_tlist_draw();
        break;
    case 39:
        title_dtut_draw();
        break;
#if VERSION >= VERSION_EU
    case 40:
        if (t->eu_u34c4 == 1 && t->sub < 3)
            YgSys_Ms_UtilityDraw();
        break;
#endif
    }
}
