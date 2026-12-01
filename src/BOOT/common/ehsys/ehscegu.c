// @range 0x0883CEB0-0x0883CFA8
/* original file: common\ehsys\ehscegu.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of sys.c
   Display defaults of the sceGu work area. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"

void Eh_sceGuWorkInit(void)
{
    memset(&EhSceGuWork, 0, sizeof EhSceGuWork);
    EhSceGuWork.width = 480;
    EhSceGuWork.height = 272;
    EhSceGuWork.scissor_x = 0;
    EhSceGuWork.scissor_y = 0;
    EhSceGuWork.scissor_w = 480;
    EhSceGuWork.scissor_h = 272;
    EhSceGuWork.scissor_on = 0;
    EhSceGuWork.tfunc = 0;
    EhSceGuWork.tfunc_comp = 1;
    EhSceGuWork.tfunc_double = 0;
    EhSceGuWork.tex_map = 0;
    EhSceGuWork.tex_proj = 0;
    EhSceGuWork.clear_depth = 0;
    EhSceGuWork.clear_color = 0;
    EhSceGuWork.clear_stencil = 0;
    EhSceGuWork.tex_psm = 0;
    EhSceGuWork.near_z = 50000;
    EhSceGuWork.far_z = 10000;
    EhSceGuWork.prim = 0;
    EhSceGuWork.sprite_size[0] = 16;
    EhSceGuWork.sprite_size[1] = 16;
    EhSceGuWork.sprite_size[2] = 16;
    EhSceGuWork.sprite_size[3] = 16;
}
