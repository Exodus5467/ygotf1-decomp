// @range 0x08853A2C-0x08853D1C
// @data 0x088EF28C-0x088EF348
// @rodata 0x088B4960-0x088B499C
/* original file: src\main\ygsys_modeshift.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of cip.c
   Scene stack: push/pop/reset of gmodule scenes by id, with the transition record the scene reads. */

#include "psp.h"
#include "libc.h"
#include "game.h"
#include "ehfile.h"
#include "ehsys.h"
#include "cip.h"
unsigned char *lYgSys_GetModeShiftWorkPtr(void);

const char *lYgSys_ModeShift_GetPrxName(int id)
{
    switch (id) {
    case 1: return "libdebug_menu";
    case 2: return "libstory";
    case 3: return "libduel_draw";
    case 4: return "libdeck";
    case 5: return "libfield";
    case 6: return "libduel_mgr";
    case 7: return "libshop";
    case 8: return "libsdchr_viewer";
    case 9: return "liblabo";
    case 10: return "libmovie_viewer";
    case 11: return "libcutin_viewer";
    case 12: return "libsand_box";
    case 13: return "libtitle";
    case 14: return "libhtml_view";
    default: return "unknown";
    }
}

void YgSys_ModeShift_Call(unsigned short from, unsigned short scene, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e = &s->stack[s->count++];

    e->type = 1;
    e->from = from;
    e->scene = scene;
    e->arg = arg;
    memcpy(&s->cur, e, sizeof(SceneTrans));
    EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(scene));
}

/* Returns to the scene recorded by the last YgSys_ModeShift_Call (its `from`). */
void YgSys_ModeShift_Return(unsigned short from, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e = &s->stack[s->count - 1];

    s->cur.type = 2;
    s->cur.from = from;
    s->cur.scene = e->from;
    s->cur.arg = arg;
    s->count--;
    EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(s->cur.scene));
}

/* The `from` of the top entry when it was pushed for `scene`, else 0xF. */
unsigned short YgSys_ModeShift_GetFromID(unsigned short scene)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    SceneTrans *e;

    if (s->count == 0)
        return 0xF;
    e = &s->stack[s->count - 1];
    if (e->scene != scene)
        return 0xF;
    return e->from;
}

void YgSys_ModeShift_GetLatestInfo(SceneTrans *out)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();
    memcpy(out, &s->cur, sizeof(SceneTrans));
}

/* Sem propagação de cópias: o original mantém (int)scene num 5º $s através do memset (rodada 28). */
#ifdef __MWERKS__
#pragma opt_propagation off
#endif
void YgSys_ModeShift_ForceJump(unsigned short from, unsigned short scene, unsigned short arg)
{
    SceneStack *s = (SceneStack *)lYgSys_GetModeShiftWorkPtr();

    {
        int id = scene;
        memset(s, 0, sizeof(SceneStack));
        s->cur.type = 3;
        s->cur.from = from;
        s->cur.scene = scene;
        s->cur.arg = arg;
        EhScript_SetNextScript(lYgSys_ModeShift_GetPrxName(id));
    }
}
#ifdef __MWERKS__
#pragma opt_propagation reset
#endif
