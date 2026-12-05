// @range 0x0883D708-0x0883DA4C
// @data 0x088EE0C8-0x088EE0D8
// @pool-eu 0x0887307C
/* original file: common\efscrsys\efs_camera.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the first half of ehf_cam.c
   EHF scene commands that set the camera (0x18 perspective, 0x19 ortho, 0x1A look-at; phase 5
   on entering the node pushes the matrix, phase 6 on leaving pops it). */
#include "psp.h"
#include "libc.h"
#include "allegrex.h"

int EfsNode_GetGeneralParam(void *st, void *cmd, int first, void *out, const char *fmt);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Perspective(float fovy, float aspect, float near, float far);
void EhGum_Ortho(float l, float r, float b, float t, float n, float f);
void EhGum_LookAt(float *eye, float *target, float *up);

int Efs_CameraPerspectiveVar(void *a, void *b, void *cmd, int phase)
{
    switch (phase) {
    case 5: {
        float fovy, near, far;
        float *out[3] = { &fovy, &near, &far };
        char fmt[] = "fff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        EhGum_MatrixMode(0);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_Perspective(fovy, 480.0f / 272.0f, near, far);
        EhGum_MatrixMode(2);
        return 0x80000000;
    }
    case 6: {
        EhGum_MatrixMode(0);
        EhGum_PopMatrix();
        EhGum_MatrixMode(2);
        return 0;
    }
    }
    return 0;
}

int Efs_CameraOrthoVar(void *a, void *b, void *cmd, int phase)
{
    switch (phase) {
    case 5: {
        float l, r, bo, t, n, f;
        float *out[6] = { &l, &r, &bo, &t, &n, &f };
        char fmt[] = "ffffff";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        EhGum_MatrixMode(0);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_Ortho(l, r, bo, t, n, f);
        EhGum_MatrixMode(1);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_MatrixMode(2);
        return 0x80000000;
    }
    case 6: {
        EhGum_MatrixMode(1);
        EhGum_PopMatrix();
        EhGum_MatrixMode(0);
        EhGum_PopMatrix();
        EhGum_MatrixMode(2);
        return 0;
    }
    }
    return 0;
}

int Efs_CameraLookAtVar(void *a, void *b, void *cmd, int phase)
{
    switch (phase) {
    case 5: {
        float eye[3], target[3], up[3];
        float *out[3] = { eye, target, up };
        char fmt[] = "III";

        EfsNode_GetGeneralParam(0, cmd, 0, out, fmt);
        EhGum_MatrixMode(1);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_LookAt(eye, target, up);
        EhGum_MatrixMode(2);
        return 0x80000000;
    }
    case 6: {
        EhGum_MatrixMode(1);
        EhGum_PopMatrix();
        EhGum_MatrixMode(2);
        return 0;
    }
    }
    return 0;
}
