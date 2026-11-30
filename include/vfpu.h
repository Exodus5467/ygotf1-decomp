#ifndef VFPU_H
#define VFPU_H
/* Sony's libvfpu (sceVfpu*) and the FPU trig routines next to it, linked into BOOT and exported to the
   gmodules through libehsys; the SDK names come from the export NIDs. Matrices are column-major (x, y,
   z, w are the columns, as the VFPU loads them). Float parameters come last, as in the SDK; the EABI
   passes them in $f12/$f13 whatever their position. */

typedef struct ScePspFVector2 {
    float x, y;
} ScePspFVector2;

typedef struct ScePspFVector3 {
    float x, y, z;
} ScePspFVector3;

typedef struct ScePspFVector4 {
    float x, y, z, w;
} ScePspFVector4;

typedef struct ScePspIVector2 {
    int x, y;
} ScePspIVector2;

typedef struct ScePspIVector3 {
    int x, y, z;
} ScePspIVector3;

typedef struct ScePspIVector4 {
    int x, y, z, w;
} ScePspIVector4;

typedef struct ScePspFMatrix2 {
    ScePspFVector2 x, y;
} ScePspFMatrix2;

typedef struct ScePspFMatrix3 {
    ScePspFVector3 x, y, z;
} ScePspFMatrix3;

typedef struct ScePspFMatrix4 {
    ScePspFVector4 x, y, z, w;
} ScePspFMatrix4;

int sceFpuIsInfOrNaN(float x);
float sceFpuNormalizePhase(float x);
float sinf(float x);
float cosf(float x);
float atanf(float x);
float asinf(float x);
float acosf(float x);

ScePspFVector2 *sceVfpuVector2SignFloat(ScePspFVector2 *out, const ScePspFVector2 *v);
ScePspIVector2 *sceVfpuVector2SignInt(ScePspIVector2 *out, const ScePspFVector2 *v);
ScePspFVector2 *sceVfpuVector2Set(ScePspFVector2 *out, float x, float y);
ScePspFVector2 *sceVfpuVector2Copy(ScePspFVector2 *out, const ScePspFVector2 *v);
ScePspFVector2 *sceVfpuVector2PositiveZero(ScePspFVector2 *out);
ScePspFVector2 *sceVfpuVector2NegativeZero(ScePspFVector2 *out);
ScePspIVector2 *sceVfpuVector2Ceil(ScePspIVector2 *out, const ScePspFVector2 *v);
ScePspIVector2 *sceVfpuVector2Trunc(ScePspIVector2 *out, const ScePspFVector2 *v);
ScePspIVector2 *sceVfpuVector2Round(ScePspIVector2 *out, const ScePspFVector2 *v);
ScePspIVector2 *sceVfpuVector2Floor(ScePspIVector2 *out, const ScePspFVector2 *v);
ScePspFVector2 *sceVfpuVector2FromIVector(ScePspFVector2 *out, const ScePspIVector2 *v);
ScePspFVector2 *sceVfpuVector2Add(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2Sub(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2Mul(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2Div(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2Neg(ScePspFVector2 *out, const ScePspFVector2 *v);
ScePspFVector2 *sceVfpuVector2Abs(ScePspFVector2 *out, const ScePspFVector2 *v);
ScePspFVector2 *vec2_lerp(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b, float t);
ScePspFVector2 *sceVfpuVector2Scale(ScePspFVector2 *out, const ScePspFVector2 *v, float s);
ScePspFVector2 *sceVfpuVector2Hermite(ScePspFVector2 *out, const ScePspFVector2 *p0, const ScePspFVector2 *v0,
                             const ScePspFVector2 *p1, const ScePspFVector2 *v1, float t);
ScePspFVector2 *sceVfpuVector2Clamp(ScePspFVector2 *out, const ScePspFVector2 *v, float lo, float hi);
ScePspFVector2 *sceVfpuVector2Max(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2Min(ScePspFVector2 *out, const ScePspFVector2 *a, const ScePspFVector2 *b);
float sceVfpuVector2InnerProduct(const ScePspFVector2 *a, const ScePspFVector2 *b);
float sceVfpuVector2Funnel(const ScePspFVector2 *v);
float sceVfpuVector2Average(const ScePspFVector2 *v);
int sceVfpuVector2IsEqual(const ScePspFVector2 *a, const ScePspFVector2 *b);
int sceVfpuVector2IsZero(const ScePspFVector2 *v);
ScePspFVector2 *sceVfpuVector2Normalize(ScePspFVector2 *out, const ScePspFVector2 *v);
float sceVfpuVector2Length(const ScePspFVector2 *v);
float sceVfpuVector2Distance(const ScePspFVector2 *a, const ScePspFVector2 *b);
ScePspFVector2 *sceVfpuVector2FaceForward(ScePspFVector2 *out, const ScePspFVector2 *n, const ScePspFVector2 *i,
                                 const ScePspFVector2 *nref);
ScePspFVector2 *sceVfpuVector2Reflect(ScePspFVector2 *out, const ScePspFVector2 *v, const ScePspFVector2 *n);
ScePspFVector2 *sceVfpuVector2Refract(ScePspFVector2 *out, const ScePspFVector2 *v, const ScePspFVector2 *n, float eta);

ScePspFVector3 *sceVfpuVector3Set(ScePspFVector3 *out, float x, float y, float z);
ScePspFVector3 *sceVfpuVector3Copy(ScePspFVector3 *out, const ScePspFVector3 *v);
ScePspFVector3 *sceVfpuVector3PositiveZero(ScePspFVector3 *out);
ScePspFVector3 *sceVfpuVector3NegativeZero(ScePspFVector3 *out);
ScePspIVector3 *sceVfpuVector3Ceil(ScePspIVector3 *out, const ScePspFVector3 *v);
ScePspIVector3 *sceVfpuVector3Trunc(ScePspIVector3 *out, const ScePspFVector3 *v);
ScePspIVector3 *sceVfpuVector3Round(ScePspIVector3 *out, const ScePspFVector3 *v);
ScePspIVector3 *sceVfpuVector3Floor(ScePspIVector3 *out, const ScePspFVector3 *v);
ScePspFVector3 *sceVfpuVector3FromIVector(ScePspFVector3 *out, const ScePspIVector3 *v);
ScePspFVector3 *sceVfpuVector3Add(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3Sub(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3Mul(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3Div(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3Neg(ScePspFVector3 *out, const ScePspFVector3 *v);
ScePspFVector3 *sceVfpuVector3Abs(ScePspFVector3 *out, const ScePspFVector3 *v);
ScePspFVector3 *vec3_lerp(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b, float t);
ScePspFVector3 *sceVfpuVector3Hermite(ScePspFVector3 *out, const ScePspFVector3 *p0, const ScePspFVector3 *v0,
                             const ScePspFVector3 *p1, const ScePspFVector3 *v1, float t);
ScePspFVector3 *vec3_scale(ScePspFVector3 *out, const ScePspFVector3 *v, float s);
ScePspFVector3 *sceVfpuVector3Clamp(ScePspFVector3 *out, const ScePspFVector3 *v, float lo, float hi);
ScePspFVector3 *sceVfpuVector3Max(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3Min(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
float sceVfpuVector3InnerProduct(const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3OuterProduct(ScePspFVector3 *out, const ScePspFVector3 *a, const ScePspFVector3 *b);
float sceVfpuVector3Funnel(const ScePspFVector3 *v);
float sceVfpuVector3Average(const ScePspFVector3 *v);
int sceVfpuVector3IsEqual(const ScePspFVector3 *a, const ScePspFVector3 *b);
int sceVfpuVector3IsZero(const ScePspFVector3 *v);
ScePspFVector3 *sceVfpuVector3SignFloat(ScePspFVector3 *out, const ScePspFVector3 *v);
ScePspIVector3 *sceVfpuVector3SignInt(ScePspIVector3 *out, const ScePspFVector3 *v);
ScePspFVector3 *sceVfpuVector3Normalize(ScePspFVector3 *out, const ScePspFVector3 *v);
float sceVfpuVector3Length(const ScePspFVector3 *v);
float sceVfpuVector3Distance(const ScePspFVector3 *a, const ScePspFVector3 *b);
ScePspFVector3 *sceVfpuVector3FaceForward(ScePspFVector3 *out, const ScePspFVector3 *n, const ScePspFVector3 *i,
                                 const ScePspFVector3 *nref);
ScePspFVector3 *sceVfpuVector3Reflect(ScePspFVector3 *out, const ScePspFVector3 *v, const ScePspFVector3 *n);
ScePspFVector3 *sceVfpuVector3Refract(ScePspFVector3 *out, const ScePspFVector3 *v, const ScePspFVector3 *n, float eta);

ScePspFVector4 *sceVfpuVector4Set(ScePspFVector4 *out, float x, float y, float z, float w);
ScePspFVector4 *sceVfpuVector4SetXYZ(ScePspFVector4 *out, float x, float y, float z);
ScePspFVector4 *sceVfpuVector4Copy(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4PositiveZero(ScePspFVector4 *out);
ScePspFVector4 *sceVfpuVector4NegativeZero(ScePspFVector4 *out);
ScePspIVector4 *sceVfpuVector4Ceil(ScePspIVector4 *out, const ScePspFVector4 *v);
ScePspIVector4 *sceVfpuVector4Trunc(ScePspIVector4 *out, const ScePspFVector4 *v);
ScePspIVector4 *sceVfpuVector4Round(ScePspIVector4 *out, const ScePspFVector4 *v);
ScePspIVector4 *sceVfpuVector4Floor(ScePspIVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4FromIVector(ScePspFVector4 *out, const ScePspIVector4 *v);
ScePspFVector4 *sceVfpuVector4Add(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4AddXYZ(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4Sub(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4SubXYZ(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4Mul(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4MulXYZ(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4Div(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4DivXYZ(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4Neg(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4Abs(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *vec4_lerp(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b, float t);
ScePspFVector4 *vec3_lerp_w(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b, float t);
ScePspFVector4 *sceVfpuVector4Hermite(ScePspFVector4 *out, const ScePspFVector4 *p0, const ScePspFVector4 *v0,
                             const ScePspFVector4 *p1, const ScePspFVector4 *v1, float t);
ScePspFVector4 *sceVfpuVector4HermiteXYZ(ScePspFVector4 *out, const ScePspFVector4 *p0, const ScePspFVector4 *v0,
                                 const ScePspFVector4 *p1, const ScePspFVector4 *v1, float t);
ScePspFVector4 *sceVfpuVector4Scale(ScePspFVector4 *out, const ScePspFVector4 *v, float s);
ScePspFVector4 *sceVfpuVector4ScaleXYZ(ScePspFVector4 *out, const ScePspFVector4 *v, float s);
ScePspFVector4 *sceVfpuVector4Clamp(ScePspFVector4 *out, const ScePspFVector4 *v, float lo, float hi);
ScePspFVector4 *sceVfpuVector4ClampXYZ(ScePspFVector4 *out, const ScePspFVector4 *v, float lo, float hi);
ScePspFVector4 *sceVfpuVector4Max(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4Min(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
float sceVfpuVector4InnerProduct(const ScePspFVector4 *a, const ScePspFVector4 *b);
float sceVfpuVector4InnerProductXYZ(const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4OuterProductXYZ(ScePspFVector4 *out, const ScePspFVector4 *a, const ScePspFVector4 *b);
float sceVfpuVector4Funnel(const ScePspFVector4 *v);
float sceVfpuVector4Average(const ScePspFVector4 *v);
int sceVfpuVector4IsEqual(const ScePspFVector4 *a, const ScePspFVector4 *b);
int sceVfpuVector4IsZero(const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4SignFloat(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspIVector4 *sceVfpuVector4SignInt(ScePspIVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4Normalize(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4NormalizeXYZ(ScePspFVector4 *out, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuVector4NormalizePhase(ScePspFVector4 *out, const ScePspFVector4 *v);
float sceVfpuVector4LengthXYZ(const ScePspFVector4 *v);
float sceVfpuVector4DistanceXYZ(const ScePspFVector4 *a, const ScePspFVector4 *b);
ScePspFVector4 *sceVfpuVector4FaceForwardXYZ(ScePspFVector4 *out, const ScePspFVector4 *n, const ScePspFVector4 *i,
                                     const ScePspFVector4 *nref);
ScePspFVector4 *sceVfpuVector4ReflectXYZ(ScePspFVector4 *out, const ScePspFVector4 *v, const ScePspFVector4 *n);
ScePspFVector4 *sceVfpuVector4RefractXYZ(ScePspFVector4 *out, const ScePspFVector4 *v, const ScePspFVector4 *n, float eta);

ScePspFMatrix2 *sceVfpuMatrix2Unit(ScePspFMatrix2 *out);
ScePspFMatrix2 *sceVfpuMatrix2Zero(ScePspFMatrix2 *out);
ScePspFMatrix2 *sceVfpuMatrix2Copy(ScePspFMatrix2 *out, const ScePspFMatrix2 *m);
ScePspFVector2 *sceVfpuMatrix2Transform(ScePspFVector2 *out, const ScePspFMatrix2 *m, const ScePspFVector2 *v);
ScePspFMatrix2 *sceVfpuMatrix2Mul(ScePspFMatrix2 *out, const ScePspFMatrix2 *a, const ScePspFMatrix2 *b);
ScePspFMatrix2 *sceVfpuMatrix2Scale(ScePspFMatrix2 *out, const ScePspFMatrix2 *m, float s);
ScePspFMatrix2 *sceVfpuMatrix2Transpose(ScePspFMatrix2 *out, const ScePspFMatrix2 *m);
ScePspFMatrix2 *sceVfpuMatrix2RotZ(ScePspFMatrix2 *out, const ScePspFMatrix2 *m, float angle);
int sceVfpuMatrix2IsUnit(const ScePspFMatrix2 *m);
float sceVfpuMatrix2Trace(const ScePspFMatrix2 *m);
float sceVfpuMatrix2Determinant(const ScePspFMatrix2 *m);
ScePspFMatrix2 *sceVfpuMatrix2Adjoint(ScePspFMatrix2 *out, const ScePspFMatrix2 *m);

ScePspFMatrix3 *sceVfpuMatrix3Unit(ScePspFMatrix3 *out);
ScePspFMatrix3 *sceVfpuMatrix3Zero(ScePspFMatrix3 *out);
ScePspFMatrix3 *sceVfpuMatrix3Copy(ScePspFMatrix3 *out, const ScePspFMatrix3 *m);
ScePspFVector3 *sceVfpuMatrix3Transform(ScePspFVector3 *out, const ScePspFMatrix3 *m, const ScePspFVector3 *v);
ScePspFMatrix3 *sceVfpuMatrix3Mul(ScePspFMatrix3 *out, const ScePspFMatrix3 *a, const ScePspFMatrix3 *b);
ScePspFMatrix3 *sceVfpuMatrix3Scale(ScePspFMatrix3 *out, const ScePspFMatrix3 *m, float s);
ScePspFMatrix3 *sceVfpuMatrix3Transpose(ScePspFMatrix3 *out, const ScePspFMatrix3 *m);
ScePspFMatrix3 *sceVfpuMatrix3RotZ(ScePspFMatrix3 *out, const ScePspFMatrix3 *m, float angle);
ScePspFMatrix3 *sceVfpuMatrix3RotY(ScePspFMatrix3 *out, const ScePspFMatrix3 *m, float angle);
ScePspFMatrix3 *sceVfpuMatrix3RotX(ScePspFMatrix3 *out, const ScePspFMatrix3 *m, float angle);
ScePspFMatrix3 *sceVfpuMatrix3Rot(ScePspFMatrix3 *out, const ScePspFMatrix3 *m, const ScePspFVector3 *angles);
int sceVfpuMatrix3IsUnit(const ScePspFMatrix3 *m);
float sceVfpuMatrix3Trace(const ScePspFMatrix3 *m);
float sceVfpuMatrix3Determinant(const ScePspFMatrix3 *m);
ScePspFMatrix3 *sceVfpuMatrix3Adjoint(ScePspFMatrix3 *out, const ScePspFMatrix3 *m);
ScePspFMatrix3 *sceVfpuMatrix3Inverse(ScePspFMatrix3 *out, float *det, const ScePspFMatrix3 *m);
ScePspFMatrix3 *sceVfpuMatrix3Normalize(ScePspFMatrix3 *out, const ScePspFMatrix3 *m);

ScePspFMatrix4 *sceVfpuMatrix4Unit(ScePspFMatrix4 *out);
ScePspFMatrix4 *sceVfpuMatrix4Zero(ScePspFMatrix4 *out);
ScePspFMatrix4 *sceVfpuMatrix4Copy(ScePspFMatrix4 *out, const ScePspFMatrix4 *m);
ScePspFMatrix4 *sceVfpuMatrix4SetTransfer(ScePspFMatrix4 *m, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuMatrix4GetTransfer(ScePspFVector4 *out, const ScePspFMatrix4 *m);
ScePspFVector4 *sceVfpuMatrix4Transform(ScePspFVector4 *out, const ScePspFMatrix4 *m, const ScePspFVector4 *v);
ScePspFVector4 *sceVfpuMatrix4TransformXYZ(ScePspFVector4 *out, const ScePspFMatrix4 *m, const ScePspFVector4 *v);

#endif
