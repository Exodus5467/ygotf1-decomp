// @range 0x088264DC-0x08826A64
/* GE render state of the duel effect layers: the default state of a layer and the helpers that
   switch texturing, depth writes and blending on or off in a display list. */
#include "dd_d3.h"

unsigned int *dd_rstate_reset(int layer)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    list = EhPckt_GuEnable(list, 0);
    list = EhPckt_GuDisable(list, 2);
    list = EhPckt_GuDisable(list, 3);
    list = EhPckt_GuDisable(list, 5);
    list = EhPckt_GuDisable(list, 6);
    list = EhPckt_GuDisable(list, 7);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuEnable(list, 10);
    list = EhPckt_GuDisable(list, 11);
    list = EhPckt_GuDisable(list, 12);
    list = EhPckt_GuDisable(list, 13);
    list = EhPckt_GuDisable(list, 14);
    list = EhPckt_GuDisable(list, 15);
    list = EhPckt_GuEnable(list, 16);
    list = EhPckt_GuDisable(list, 17);
    list = EhPckt_GuDisable(list, 18);
    list = EhPckt_GuDisable(list, 19);
    list = EhPckt_GuDisable(list, 20);
    list = EhPckt_GuDisable(list, 21);
    list = EhPckt_GuColor(list, 0);
    list = EhPckt_GuLightMode(list, 0);
    list = EhPckt_GuAmbient(list, 0);
    list = EhPckt_GuModelColor(list, 0, 0, 0, 0);
    list = EhPckt_GuColorMaterial(list, 7);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuTexMapMode(list, 0, 0, 0);
    list = dl_tex_offset(list, 0.0f, 0.0f);
    list = dl_tex_scale(list, 1.0f, 1.0f);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDepthFunc(list, 7);
    return (unsigned int *)EhPckt_Close(list);
}

void dd_rstate_reset_all(void)
{
    dd_rstate_reset(1);
    dd_rstate_reset(2);
    dd_rstate_reset(4);
    dd_rstate_reset(6);
    dd_rstate_reset(7);
}

unsigned int *dd_tex_enable(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFilter(list, min, mag);
        list = EhPckt_GuTexFunc(list, func, comp);
        list = EhPckt_GuTexWrap(list, wrap_u, wrap_v);
        list = dl_tex_offset(list, 0.0f, 0.0f);
        list = dl_tex_scale(list, 1.0f, 1.0f);
    } else {
        list = EhPckt_GuDisable(list, 9);
    }
    return list;
}

unsigned int *dd_tex_enable_ofs(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v, float u, float v)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFilter(list, min, mag);
        list = EhPckt_GuTexFunc(list, func, comp);
        list = EhPckt_GuTexWrap(list, wrap_u, wrap_v);
        list = dl_tex_offset(list, u, v);
        list = dl_tex_scale(list, 1.0f, 1.0f);
    } else {
        list = EhPckt_GuDisable(list, 9);
    }
    return list;
}

unsigned int *dd_tex_enable_uv(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v, float u, float v, float su, float sv)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexFilter(list, min, mag);
        list = EhPckt_GuTexFunc(list, func, comp);
        list = EhPckt_GuTexWrap(list, wrap_u, wrap_v);
        list = dl_tex_offset(list, u, v);
        list = dl_tex_scale(list, su, sv);
    } else {
        list = EhPckt_GuDisable(list, 9);
    }
    return list;
}

unsigned int *dd_depth_enable(unsigned int *list, int on, int mask)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 1);
        list = EhPckt_GuDepthMask(list, mask);
    } else {
        list = EhPckt_GuDisable(list, 1);
    }
    return list;
}

unsigned int *dd_blend_enable(unsigned int *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb)
{
    if (on == 1) {
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuBlendFunc(list, op, src, dst, fixa, fixb);
    } else {
        list = EhPckt_GuDisable(list, 4);
    }
    return list;
}
