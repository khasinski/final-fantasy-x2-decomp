/* tu_152 0x195378-0x197cd8: medium; rcbgGuide (config/tu_map.tsv) */
/* The guide map drawn over the field. Its model comes from the map data or is built from the triangles of the map's
 * ID data; each frame it draws grid, model, actor markers and the player's arrow, and fades in and out. On some maps
 * it shows only the cells of a 64 x 64 grid, kept in the save data, that the player has been near. The first part
 * holds functions of the background models: build, scale, alpha and draw. */
#include "ffx/model_draw.h"
#include "ffx/guide_actor.h"
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/disc_ptr.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/battle_fx_ext.h"
#include "ffx/rc_vu0.h"

/* Bits of g_GuideFlags. Bit 3 has a setter but nothing in this file reads it. */
enum { GUIDE_VISIBLE = 1, GUIDE_DRAW_MODEL = 0x100 };

void rcbgModelSetTestReg(int a);

void rcbgModelCreateOnePrimH(S2Vt *model, int type, int count, int vertices, int normals);
void rcbgModelCreateMesh(S2Vt *o, s32 cells, float size);
void rcbgModelCreateFromOMD(S2Vt *model, void *omd);


void rcbgModelSetScale(void *p, float scale) {
    S2Vt *o = p;

    scale = scale * 10.0f;
    rcMat4fSetScale(o->localMatrix, scale, scale, scale);
}float rcbgModelGetScale(void *p);
void rcbgModelResetTex0(void *p, u64 tex0);
void rcbgModelSetAlpha(S2Vt *model, s32 alpha);
void rcbgModelProcStub(S2Vt *model);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4720);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4748);



void rcbgModelDraw(S2Vt *o)
{
    float m[16];
    float v[4][4];
    float inv;
    int ki;

    if ((o->flags & 4) == 0) {
        sceVu0MulMatrix(m, o->worldMatrix, o->localMatrix);
        rcbgSetWorldMatrix(m);
        rcbgUpdateMatrix();
    }
    if (o->flags & 1) {
        float *p90 = o->bounds.min;
        int ki;
        float *v0p;
        float *v1p;
        float *pA0;
        float sc = rcbgModelGetScale(o);
        v0p = v[0];
        inv = 1.0f / sc;
        RC_VEC3_SCALE_F(v0p, p90, inv, ki);
        v1p = v[1];
        pA0 = o->bounds.max;
        VU0_SCALE_XYZ_VF31(v1p, pA0, ki);
        v[2][0] = v[0][0];
        v[2][1] = v[0][1];
        v[2][2] = v[1][2];
        v[3][0] = v[1][0];
        v[3][1] = v[1][1];
        v[3][2] = v[0][2];
        v[3][3] = v[2][3] = v[0][3] = v[1][3] = 1.0f;
        if (rcbgClipVertex(g_RcbgClipWorldMatrix, v0p, 4) != 0) {
            return;
        }
    }
    rcbgModelSetTestReg((o->flags & 2) ? 1 : 2);
    op1_md_draw((OmdH *)o->data, &o->drawState.request);
    rcbgRestoreReg();
}

RcModelPartHdr *rcbgModelGetPrimHeader(S2Vt *o, int part) {
    RcModelHdr *hdr = o->data;
    RcModelPartHdr *p = (RcModelPartHdr *)((u8 *)hdr + hdr->partsOffset);
    int i;

    for (i = 0; i < part; i++) {
        p = (RcModelPartHdr *)((u8 *)p + (g_rcbgPrimSizeTable[p->type] * p->count + sizeof(*p)));
    }
    return p;
}u8 *rcbgModelGetPrim(S2Vt *o, int part);
u8 *rcbgModelGetNormalsEnd(S2Vt *o);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4988);



void rcbgModelSetTestReg(int a) {
    u64 regs[4];

    regs[1] = g_RcbgModelTestRegInit[1];
    regs[2] = g_RcbgModelTestRegInit[2];
    regs[3] = g_RcbgModelTestRegInit[3];
    regs[0] = (u64)a << 17 | 0x1000F;
    rcbgSetReg(regs);
}

void rcbgModelFToS0(void *dst, Vec4 *src, int count, float scale)
{
    float fv[4];
    int iv[4];
    float inv;
    int i;

    inv = 1.0f / scale;
    for (i = 0; i < count; i++) {
        VU0_SCALE_XYZ_VF31(fv, src, inv);
        vu0_ftoi0_vf31(iv, fv);
        ((s16 *)dst)[0] = iv[0];
        ((s16 *)dst)[1] = iv[1];
        ((s16 *)dst)[2] = iv[2];
        src++;
        dst = (s16 *)dst + 3;
    }
}void rcbgModelDump(float *dst, s16 *src, int count, float scale);


extern char g_RcbgGuideVertexXZFmt[];
void rcbgModelPrintVertexXZ(S2Vt *m);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4AB8);



void *rcbgGuideNew(void) {
    void *p = _rcAlloc(sizeof(struct RcbgGuide), g_RcbgGuideSrcFileName, 0x6F);

    rcbgGuideInit(p);
    return p;
}void rcbgGuideDelete(void *p);
void rcbgGuideInit(void *p);
void rcbgGuideFini(void *p);
void func_00195BE8(void);
void rcbgGuideSetModelFromIdMap(struct RcbgGuide *g, void *item);
void rcbgGuideMakeModelFromId(struct RcbgGuide *g);


void rcBBoxGetCenter(float *a, float *out);
void rcbgGuideSetWalkFog(struct RcbgGuide *g);
void rcbgGuideSetModelSub(struct RcbgGuide *g);


typedef struct {
    s16 a[5];
} GuideTbl5;

extern GuideTbl5 g_RcbgGuideWalkFogMapIds;

void rcbgGuideSetWalkFog(struct RcbgGuide *g);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4BD8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4C00);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4C48);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4C88);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A4FF8);



int yiSegIntersect2(float *p0, float *p1, float *q0, float *q1, float *out)
{
    int ret = 0;
    float dx1 = p1[0] - p0[0];
    float dy1 = p1[1] - p0[1];
    float dx2 = q1[0] - q0[0];
    float dy2 = q1[1] - q0[1];
    float det = dx2 * dy1 - dy2 * dx1;
    float t;
    float s;

    if (det > 1e-5f || det < -1e-5f) {
        t = (dx1 * (q0[1] - p0[1]) - dy1 * (q0[0] - p0[0])) / det;
        if (t >= 0.0f && t <= 1.0f) {
            float dx3 = p0[0] - q0[0];
            float dy3 = p0[1] - q0[1];
            det = dy2 * dx1 - dx2 * dy1;
            s = (dx2 * dy3 - dy2 * dx3) / det;
            if (s >= 0.0f && s <= 1.0f) {
                float u = 1.0f - s;
                ret = 1;
                out[0] = p0[0] * u + p1[0] * s;
                out[1] = p0[1] * u + p1[1] * s;
            }
        }
    }
    return ret;
}

extern float g_RcbgGuideColorTable[];
extern float acosf(float a);
extern void rcPrimTri(float *col, float cx, float cy, float r, float rot);
void rcPrimCircleLine(float *col, float cx, float cy, float r);

void rcbgGuideDrawPlayer(struct RcbgGuide *obj, float *p0, float *p1, float *rect, float f12_unused, float alpha);


extern s32 g_RcbgGuideFadeState;
extern s32 g_RcbgGuideHoldLimit;
extern s32 g_RcbgGuideHoldCounter;
extern s32 g_RcbgGuideFadeFrames;
extern s32 g_RcbgGuideFadeCounter;
extern s32 g_RcbgGuideFadeAlpha;

void Guide_FadeStep(int hold);
void Guide_FadeOff(void);
void rcbgGuideUpdate(struct RcbgGuide *sub);


extern float g_RcbgGuideMarkerColors[];
void MsRotMatrixY(float *dst, float *src, float angle);
void sceVu0DivVectorXYZ(void *dst, const void *src, float divisor);
void rcPrimBatu(float *col, float cx, float cy, float radius);
void rcbgSetViewMatrix(void *out, float *eye, float *target, void *up, float angle);
void rcbgGuideGetScreen(void *, float *, float *);
float rcbgSetProjectionMatrixSub(void *out, int unused, float fov, float *out_f, float ox, float oy);
void rcPrimBox(float cx, float cy, float w, float h, float *col);
void rcPrimLine(float x0, float y0, float x1, float y1, float *col);
void rcbgGuideUpdateWalk(struct RcbgGuide *, void *, float *);
void Guide_RevealFog(struct RcbgGuide *, float, float);
/* GS SCISSOR_1 register value (the libgraph SCE_GS_SET_SCISSOR form). */
#define G640_SCISSOR(a, b, c, d) ((u64)(a) | ((u64)(b) << 16) | ((u64)(c) << 32) | ((u64)(d) << 48))

void rcbgGuideUpdateEx(struct RcbgGuide *sub, int hold);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A5290);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A5530);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgGuide", func_001A56A8);




void rcbgGuideUpdateWalk(struct RcbgGuide *guide, void *mtx, float *pos)
{
    R2Pkt pkt;
    float va[4];
    float vb[4];
    float vc[4];
    float vd[4];
    int vi[4];
    S2Vt *m;
    R2Qw *q;
    R2Qw *next;
    float hi;
    float lo;
    int i;
    int j;
    int in;
    u8 *bits;
    int mask;
    int byte;
    u32 col;
    float neg = -40.0f;
    float step = 40.0f;

    m = Guide_MeshObject(guide);
    va[0] = (m->bounds.min[0] - 2.0f) * 10.0f;
    va[1] = 0.0f;
    va[2] = (m->bounds.max[2] + 2.0f) * 10.0f;
    va[3] = 1.0f;
    rcPacketDataInit(&pkt);
    rcPacketDataOpenAdr(&pkt, g_SgPacketPtr);
    q = pkt.cur;
    q->d.lo = 3 | ((u64)1 << 60);
    q->d.hi = 0xE;
    q++;
    q->d.lo = 0x30000;
    q->d.hi = GS_REG_TEST_1;
    q++;
    q->d.hi = 1;
    q->d.lo = 0;
    q++;
    q->d.lo = 0x31000108;
    q->d.hi = GS_REG_ZBUF_1;
    q++;
    next = q + 1;
    lo = pos[1] + neg;
    hi = pos[3] - neg;
    for (i = 0; i < 0x40; i++) {
        RC_VEC4_COPY(vb, va);
        RC_VEC4_COPY(vc, va);
        vb[2] = vb[2] + neg * (float)i;
        vc[2] = vb[2] + neg;
        sceVu0ApplyMatrix(vd, mtx, vc);
        sceVu0DivVectorXYZ(vd, vd, vd[3]);
        if (hi < vd[1]) {
            continue;
        }
        sceVu0ApplyMatrix(vd, mtx, vb);
        sceVu0DivVectorXYZ(vd, vd, vd[3]);
        if (vd[1] < lo) {
            continue;
        }
        bits = guide->walkBits + i * 8;
        mask = 1;
        byte = *bits++;
        q->d.lo = 0x40 | ((u64)0x40224000 << 32);
        q->d.hi = 0x5555;
        q = next;
        for (j = 0; j < 0x40; j++) {
            col = (byte & mask) ? 0 : 0xFFFFFFFF;
            sceVu0ApplyMatrix(vd, mtx, vb);
            sceVu0DivVectorXYZ(vd, vd, vd[3]);
            RC_VEC4_FTOI4(vi, vd);
            q->w[0] = vi[0];
            q->w[1] = vi[1];
            q->w[2] = col;
            q->w[3] = 0;
            q++;
            sceVu0ApplyMatrix(vd, mtx, vc);
            sceVu0DivVectorXYZ(vd, vd, vd[3]);
            RC_VEC4_FTOI4(vi, vd);
            q->w[0] = vi[0];
            q->w[1] = vi[1];
            q->w[2] = col;
            q->w[3] = 0;
            q++;
            vb[0] += step;
            vc[0] += step;
            sceVu0ApplyMatrix(vd, mtx, vb);
            sceVu0DivVectorXYZ(vd, vd, vd[3]);
            RC_VEC4_FTOI4(vi, vd);
            q->w[0] = vi[0];
            q->w[1] = vi[1];
            q->w[2] = col;
            q->w[3] = 0;
            q++;
            sceVu0ApplyMatrix(vd, mtx, vc);
            sceVu0DivVectorXYZ(vd, vd, vd[3]);
            RC_VEC4_FTOI4(vi, vd);
            q->w[0] = vi[0];
            q->w[1] = vi[1];
            q->w[2] = col;
            q->w[3] = 0;
            q++;
            mask <<= 1;
            if (mask == 0x100) {
                byte = *bits++;
                mask = 1;
            }
        }
        next = q + 1;
    }
    q->d.lo = 2 | ((u64)1 << 60);
    q->d.hi = 0xE;
    q = next;
    q->d.lo = 0x50000;
    q->d.hi = GS_REG_TEST_1;
    q++;
    q->d.lo = 0x31000108 | ((u64)1 << 32);
    q->d.hi = GS_REG_ZBUF_1;
    q++;
    pkt.cur = q;
    rcPacketDataCloseAdr(&pkt);
    rcPacketDataDraw(&pkt);
}

typedef struct GuideOff13 {
    s8 b[13];
} GuideOff13;

extern GuideOff13 g_RcbgGuideRevealFogOfsX;
extern GuideOff13 g_GuideRevealCellOffsetsZ;

void Guide_RevealFog(struct RcbgGuide *guide, float fx, float fz) {
    GuideOff13 ox = g_RcbgGuideRevealFogOfsX;
    GuideOff13 oz = g_GuideRevealCellOffsetsZ;
    float v[4];
    S2Vt *m = Guide_MeshObject(guide);
    int gx, gz, i;

    v[0] = m->bounds.min[0] * 10.0f;
    v[1] = 0.0f;
    v[2] = m->bounds.max[2] * 10.0f;
    v[3] = 1.0f;
    gx = (int)((fx - v[0]) / 40.0f);
    gz = (int)((v[2] - fz) / 40.0f);
    for (i = 0; i < 13; i++) {
        int x = gx + ox.b[i];
        int z;
        int idx;
        x = (x < 0) ? 0 : (x > 63 ? 63 : x);
        z = gz + oz.b[i];
        z = (z < 0) ? 0 : (z > 63 ? 63 : z);
        idx = x + (z << 6);
        guide->walkBits[idx >> 3] |= 1 << (idx & 7);
    }
}void rcbgGuideGetScreen(void *unused, float *scale, float *pos);
void rcbgGuideSetTarget(struct RcbgGuide *sub, int place);
void rcbgGuideSetSize(struct RcbgGuide *sub, int size);
void rcbgGuideSetPos(struct RcbgGuide *sub, int x, int y);
void rcbgGuideSetFlag3(struct RcbgGuide *sub, int on);
void rcbgGuideSetDispProg(struct RcbgGuide *sub, int on);
void rcbgGuideSetFlag8(struct RcbgGuide *sub, int on);
void rcbgGuideSetFlags(struct RcbgGuide *sub, int flags);
void rcbgGuideClearFlags(struct RcbgGuide *sub, int flags);
int Guide_HasMeshObject(struct RcbgGuide *sub);
S2Vt *Guide_MeshObject(struct RcbgGuide *sub);
void rcbgGuideSetLimit(struct RcbgGuide *sub, float height);
float rcbgGuideGetLimit(struct RcbgGuide *sub);
int rcbgGuideGetFlags(void);
int rcbgGuideGetTarget(void);


#ifndef FFX_PARTIAL_EE
/* rcbgGuideSetTarget preset 3 places the half-size guide at bottom right. */
int g_GuideFlags PAL_DATA("rcbg_guide_flags") = 0x10d;
int g_GuideTarget PAL_DATA("rcbg_guide_target") = 3;
int g_GuideSize PAL_DATA("rcbg_guide_size") = 0x80;
int g_GuidePosX PAL_DATA("rcbg_guide_x") = 0x1b0;
int g_GuidePosY PAL_DATA("rcbg_guide_y") = 0x160;

/* Guide_FadeStep counts the hold and fade intervals independently. */
s32 g_RcbgGuideHoldLimit PAL_DATA("rcbg_guide_hold") = 2;
s32 g_RcbgGuideFadeFrames PAL_DATA("rcbg_guide_fade") = 6;

/* The low two nibbles of the actor flags select RGBA vectors for the
 * symbol and its ring. g_RcbgGuideMarkerColors starts at vector 3. */
float g_RcbgGuideColorTable[16 * 4] PAL_DATA("rcbg_guide_colors") = {
     64,  64,  64, 128,
    192,  80,  80, 128,
     64, 192,  64, 128,
    192, 192,  64, 128,
     64,  64, 192, 128,
    192,  64, 192, 128,
     64, 192, 192, 128,
    192, 192, 192, 128,
    128, 128, 128, 128,
    255, 128, 128, 128,
    128, 255, 128, 128,
    255, 255, 128, 128,
    128, 128, 255, 128,
    255, 128, 255, 128,
    128, 255, 255, 128,
    192, 192, 192, 128,
};
#endif
