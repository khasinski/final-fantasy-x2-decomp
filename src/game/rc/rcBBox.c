/* tu_145 0x18ef98-0x18fce0: medium; rcBBox (config/tu_map.tsv) */
/* Basic helpers of the rc module: vector and matrix math, a bounding box of points, and memory functions that call
 * the user heap with file name and line. The box gives the scale for storing a model's vertices as 16-bit numbers,
 * used by the minimap in rcbgGuide.c. The dump functions for textures, RSD and OMD models have no effect, because
 * their print function is empty. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"

int rcLog2(int n) {
    int i;

    for (i = 1; i < 16; i++) {
        if ((1 << i) >= n) {
            break;
        }
    }
    return i;
}

void rcVec3fMul(float *d, float *a, float *b) {
    d[0] = a[1] * b[2] - a[2] * b[1];
    d[1] = a[2] * b[0] - a[0] * b[2];
    d[2] = a[0] * b[1] - a[1] * b[0];
}

void rcVec3fApplyMatrix(float *out, float *in, float *m) {
    out[0] = in[0] * m[0] + in[1] * m[4] + in[2] * m[8] + m[12];
    out[1] = in[0] * m[1] + in[1] * m[5] + in[2] * m[9] + m[13];
    out[2] = in[0] * m[2] + in[1] * m[6] + in[2] * m[10] + m[14];
}

float rcVec3fDot(Vec4 *a, Vec4 *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}float rcVec3fLength(Vec4 *v);
void rcVec3fNormalize(Vec4 *v);
void rcVec3fLerp(Vec4 *dst, Vec4 *a, Vec4 *b, float t);
void rcMat4fSetTranslate(float *matrix, float x, float y, float z);
void rcMat4fSetTranslateVec3f(void *o, float *v);
void rcMat4fSetScale(float *m, float x, float y, float z);
void rcMat4fSetScaleVec3f(void *o, float *v);
void *rcBBoxNew(void);
void rcBBoxDelete(void *p);
INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E1D0);
INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E228);
INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E2F8);
INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E308);
INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E370);



void rcBBoxInit(RcBBox *o) {
    float a = g_RcBBoxMinInit;
    float b = g_RcBBoxMaxInit;

    o->min[0] = a;
    o->min[1] = a;
    o->min[2] = a;
    o->min[3] = 1.0f;
    o->max[0] = b;
    o->max[1] = b;
    o->max[2] = b;
    o->max[3] = 1.0f;
}

void rcBBoxSet(RcBBox *box, Vec4 *points, int n)
{
    float (*v)[4] = (float (*)[4])points;
    int i;
    int j;

    rcBBoxInit(box);
    for (i = 0; i < n; i++) {
        for (j = 0; j < 3; j++) {
            if (box->min[j] > v[i][j]) {
                box->min[j] = v[i][j];
            }
            if (box->max[j] < v[i][j]) {
                box->max[j] = v[i][j];
            }
        }
    }
}

void rcBBoxGetCenter(float *a, float *out) {
    float *b = a + 4;
    int i;

    for (i = 0; i < 3; i++) {
        out[i] = (a[i] + b[i]) * 0.5f;
    }
}float rcBBoxGetShortConvertScale(RcBBox *box);
void rcPrint(char *fmt, ...);
void rcDumpTex0(u64 tex0);
void rcdtRsdDump(Rsd *rsd);
void rcbgOmdDump(OmdH *h);
void func_0018FB10(void);
void func_0018FB18(void);
void rcBBoxDumpFileOpen(char *name);
void rcBBoxDumpFileClose(void);
void *_rcAlloc(int size, const char *file, int line);
void *_rcCalloc(int n, int size, const char *file, int line);
void _rcFree(void *p);
void *_rcRealloc(void *p, int size, const char *file, int line);


INCLUDE_ASM("build/ee_asm/game/rc/rcBBox", func_0019E510);
