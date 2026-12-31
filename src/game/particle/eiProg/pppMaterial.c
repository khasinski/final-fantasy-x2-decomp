/* tu_307 0x2856f0-0x288570: low; ~ppp (config/tu_map.tsv) */
/* Particle programs for spawning, palette fades and two special model draws. An object can spawn others at the points
 * of a model or evenly spaced along its own path, and a direction can become rotation angles. The fade programs draw
 * a model with a 256 color palette blended between two colors. The other two draw a model that refracts the picture
 * in the frame buffer, and a bump-mapped model lit from one point. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_values.h"
#include "vu0.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "../particle_angle.h"

void KeBornPtOriTimed_Step(ScriptWork *base, const ParticlePointEvent *event, T6_PrEnt *ctx);
void KeBornPtOriTimed_Con(ScriptWork *base, T6_PrEnt *ctx);


typedef struct {
    Vec4 *previous;
    u8 pad4[4];
    float step;
} ParticleInterpolationWork;

void KeBornPtCmlp(ScriptWork *base, const ParticleInterpolateKey *key, T6_PrEnt *ctx, ScriptWork **out) {
    T6_PrCls *cls = SCRIPT_WORK_CLASS(&key->position);
    ScriptWork *child;
    Vec4 *position;
    ParticleInterpolationWork *work;
    float remaining, step;
    Vec4 previous, delta, offset;

    if (cls == 0) {
        *out = 0;
    } else {
        child = pppCreatePObject(ppvMng, cls);
        *out = child;
        if (child == 0) {
            return;
        }
        child->user = base;
    }
    position = SCRIPT_WORK_FIELD(*out, &key->position);
    KeVu0CopyVecXYZ(position, SLOT_WORK(Vec4, base, ctx, 1));
    work = SLOT_WORK(ParticleInterpolationWork, base, ctx, 0);
    if (work->previous == 0) {
        work->step = 1.0f / (float)(key->count + 1);
    } else {
        sceVu0CopyVector(&previous, work->previous);
        sceVu0SubVector(&delta, position, &previous);
        remaining = key->count;
        step = work->step;
        while (remaining > 0.0f) {
            Vec4 *sample;
            float t;

            cls = SCRIPT_WORK_CLASS(&key->position);
            if (cls == 0) {
                *out = 0;
            } else {
                child = pppCreatePObject(ppvMng, cls);
                *out = child;
                if (child == 0) {
                    return;
                }
                child->user = base;
            }
            t = step * remaining;
            sample = SCRIPT_WORK_FIELD(*out, &key->position);
            remaining -= 1.0f;
            sceVu0ScaleVector(&offset, &delta, t);
            KeVu0AddVecXYZ(sample, &previous, &offset);
        }
    }
    work->previous = position;
}

void pppKeBornPtCmpl(ScriptWork *base, const ParticleInterpolateKey *key, T6_PrEnt *ctx) {
    ScriptWork *child;

    if (g_pppUpdatePaused == 0) {
        if (key->position.classIndex != SCRIPT_CLASS_NONE && key->w10 != 0xFFFFFFFF) {
            KeBornPtCmlp(base, key, ctx, &child);
        }
    }
}void pppKeBornPtCmplCon(ScriptWork *base, T6_PrEnt *ctx);
int KeDirAtan2(const Vec4 *v, float *out);


float KeVu0Sqrt(float x);

void KeDirAngle_Step(ScriptWork *base, PropertyEvent *unused, T6_PrEnt *ctx);
void pppTexFade_Step(ScriptWork *base, PppTexFadeParam *key, T6_PrEnt *ctx);
void pppTexFade_Con(ScriptWork *base, T6_PrEnt *ctx);


enum { FADE_UPLOAD_NOW = 2 }; /* load the palette at once, not with the draw list */

#define RESET_FADE_UV(w) \
((w)->fade.value = (w)->fade.velocity = (w)->fade.acceleration = \         (w)->uv.u = (w)->uv.vu = (w)->uv.au = (w)->uv.v = (w)->uv.vv = (w)->uv.av = 0.0f);
void pppTexFadeUv_Step(ScriptWork *base, PppTexFadeUvParam *key, T6_PrEnt *ctx);
void pppTexFadeUv_Con(ScriptWork *base, T6_PrEnt *ctx);
void pppTexFadeFlag_Step(ScriptWork *base, PppTexFadeParam *key, T6_PrEnt *ctx);
void pppTexFadeFlag_Con(ScriptWork *base, T6_PrEnt *ctx);
void pppTexFadeFlagUv_Step(ScriptWork *base, PppTexFadeUvParam *key, T6_PrEnt *ctx);
void pppTexFadeFlagUv_Con(ScriptWork *base, T6_PrEnt *ctx);


/* RefractEvent.flags. The cache keeps the texture coordinates that were written for another object. */
enum {
    REFRACT_OTHER_BUFFER = 1,
    REFRACT_CACHE = 4,          /* this or a higher value: RefractWork.u is the cache position */
    REFRACT_READ_CACHE = 8
};

typedef struct {
    u64 xyoffset;
    u64 tex0;                   /* the frame buffer as a texture */
    void *projection;
    void *view;
    u8 *packet;
    OmdH *model;
    float strength;
    int scaleByDepth;
    u64 scissor;
    float *color;
    float *color2;
    int cache;
    int readCache;
    int useCache;
    void *points;               /* replaces the vertices of the model */
    int pad48[2];
} RefractRequest;

typedef struct RefractEvent {
    int triggerTime;
    int shape;
    float strength;
    float velocity;
    float acceleration;
    u8 flags;
    u8 scaleByDepth;
} RefractEvent;

typedef struct {
    float strength;
    float velocity;
    union {
        float acceleration;
        int *cache;
    } u;
} RefractWork;

/* Scratch memory of pppRefract_BuildPackets; the VU0 code reads it by offset. */
typedef struct {
    u64 regs[12];
    s32 pos[3][4];
    float color[3][4];
    s32 origin[2];
    s32 sortZ;
    s32 padCC;
    u32 cache;
    s32 padD4[3];
} RefractScratch;

void pppRefract_BuildPackets(RefractRequest *req);

void pppRefract_Step(ScriptWork *base, RefractEvent *event, T6_PrEnt *ctx);
void pppRefract_Con(char *base, T6_PrEnt *ctx);
void pppRefract_Con2(char *base, T6_PrEnt *ctx);


#include "ppp_refract_vu0.h"

void *op_spr_alloc(int size);
void op_spr_free(int size);
void op_packet_add_ot_model(void *pkt, int qwc, int z, int mode);

void pppRefract_BuildPackets(RefractRequest *req);


#include "ppp_bmp_vu0.h"

typedef struct KeBumpEvent {
    int triggerTime;
    u8 pad4[0x20];
    int shape;
    int faceShape;              /* the same triangles with the texture that gives the bumps */
    ScriptWorkRef light;
    u8 pad34[8];
    int debugTriangle;          /* counted down from the last one; printed */
} KeBumpEvent;

/* Two texture edges and the three corners of a triangle; the VU0 code writes the face normal over the first corner. */
typedef struct KeBumpGradient {
    float edge[2][4];
    int points[3][4];
} KeBumpGradient;

extern char g_KeMdlBmpDbgTexAFmt[], g_KeMdlBmpDbgTexBFmt[], g_KeMdlBmpDbgTexCFmt[], g_KeMdlBmpDbgCaseBCAMsg[], g_KeMdlBmpDbgCaseCABMsg[], g_KeMdlBmpDbgCaseABCMsg[], g_KeMdlBmpDbgNormalFmt[];
void pppKeMdlBmpDraw(KeBmpReq *req);

#define SOFT_FABS(x) ({ double _d = (x); if (dpcmp(_d, 0.0) < 0) _d = dpsub(0.0, _d); _d; });
void pppKeMdlBmpBuild(ScriptWork *base, KeBumpEvent *event, T6_PrEnt *ctx);
void pppKeMdlBmpCon(void);
void pppKeMdlBmpCon2(void);


/* DEBT(ORDER): emits no instruction.  In retail the delay slots of the three clip branches hold a nop, not the loop
 * decrement from the end of the body.  Distances: without the outer barrier 17 (the decrement goes into the slots),
 * without the inner one 2 (the first argument of the call is set two places too early), without both 19; `continue` and
 * a while loop with n-- at its end give the same 19.  Assumption, not proven: the original clip branches were part of
 * the asm text, where the compiler does not see them; our trial of that form did not match retail either. */
#define KE_BMP_BARRIER() __asm__("") /* see above */

#define KE_BMP_PACKET_QWC 0x39

extern s32 g_KeMdlBmpLastDbg;
extern char g_KeMdlBmpDbgRuleMsg[], g_KeMdlBmpDbgPosAFmt[], g_KeMdlBmpDbgPosBFmt[], g_KeMdlBmpDbgPosCFmt[], g_KeMdlBmpDbgTexAFmt[], g_KeMdlBmpDbgTexBFmt[], g_KeMdlBmpDbgTexCFmt[];
void op_packet_add_ot_model(void *, s32, s32, s32);

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287A38);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287A50);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287BD0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287D28);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287EE0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00287F00);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288148);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288188);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288380);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_002883A0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288628);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288668);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288948);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288968);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00288988);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00289188);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00289A70);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMaterial", func_00289A78);

/* Draws the triangles of a bump-mapped model: for each triangle the vertices, colours, texture coordinates and
 * normals are unpacked into the work area, lit and projected on VU0 and written as one GS packet (0x390 bytes).  A
 * triangle with a vertex clutOffset screen is dropped (and, as in the original, the triangle and face pointers then stay). */
void pppKeMdlBmpDraw(KeBmpReq *req)
{
    OmdH *mdl = req->mdl;
    OmdH *mdl2 = req->mdl2;
    OmdTexturedGroup *ph = omdTextureGroup(mdl);
    OmdTexturedGroup *fh = omdTextureGroup(mdl2);
    T6_LtPt *vtx = omdVertices(mdl);
    T6_LtPt *nrm = (T6_LtPt *)((u8 *)mdl + mdl->na);
    u8 *out = req->out;
    KeBmpWork *wk = op_spr_alloc(sizeof(KeBmpWork));
    OmdGT3L *tri;
    OmdGT3 *fc;
    T6_LtPt *v;
    s16 n;
    s32 clip;
    u64 tex0;
    s32 *lastDebug;

    wk->tag[0] = 0xE02DC00000000001;
    wk->tag[1] = 0x412412412EEEEE;
    wk->tag[3] = GS_REG_TEX0_1;
    wk->tag[4] = 0x53001;
    wk->tag[5] = GS_REG_TEST_1;
    wk->tag[6] = 0x8000000064;
    wk->tag[7] = GS_REG_ALPHA_1;
    wk->tag[8] = 0x61;
    wk->tag[9] = GS_REG_TEX1_1;
    wk->tag[10] = 0;
    wk->tag[11] = GS_REG_CLAMP_1;
    wk->tag[12] = 0x8000000068;
    wk->tag[13] = GS_REG_ALPHA_1;
    wk->tag[15] = GS_REG_TEX0_1;
    wk->tag[16] = 0xB029C00000000001;
    wk->tag[17] = 0x412412412EE;
    wk->tag[18] = 0xB029C00000008001;
    wk->tag[19] = 0x412412412EE;
    wk->tag[20] = 0x8000000062;
    wk->tag[21] = GS_REG_ALPHA_1;
    wk->tail[0] = 0x4C00000008001;
    wk->tail[1] = 0x4141414141414141;
    keBmpSetup(wk, req);
    do {
        tri = (OmdGT3L *)(ph + 1);
        fc = (OmdGT3 *)(fh + 1);
        n = ph->header.pc;
        if (ph->header.ptype != OMD_GT3L || fh->header.ptype != OMD_GT3) {
            op_spr_free(sizeof(KeBmpWork));
            return;
        }
        tex0 = ph->texture.tex0.packed;
        wk->tag[14] = tex0;
        ph = (OmdTexturedGroup *)&tri[n];
        wk->tag[2] = fh->texture.tex0.packed;
        fh = (OmdTexturedGroup *)&fc[n];
        wk->tw[0] = 1 << (s32)((tex0 >> 26) & 0xF);
        wk->tw[1] = 1 << (s32)((tex0 >> 30) & 0xF);
        keBmpLoadTextureTags(wk);
        for (; n > 0; n--) {
            v = &vtx[tri->vi[0]];
            wk->pos[0][0] = v->x;
            wk->pos[0][1] = v->y;
            wk->pos[0][2] = v->z;
            v = &vtx[tri->vi[1]];
            wk->pos[1][0] = v->x;
            wk->pos[1][1] = v->y;
            wk->pos[1][2] = v->z;
            v = &vtx[tri->vi[2]];
            wk->pos[2][0] = v->x;
            wk->pos[2][1] = v->y;
            wk->pos[2][2] = v->z;
            /* DEBT(FAKE): pointer to the debug flag only for the registers; with a plain read here 6 instructions differ. */
            lastDebug = &g_KeMdlBmpLastDbg;
            if (n == req->dbg && *lastDebug != n) {
                printf(g_KeMdlBmpDbgRuleMsg);
                printf(g_KeMdlBmpDbgPosAFmt, wk->pos[0][0], wk->pos[0][1], wk->pos[0][2]);
                printf(g_KeMdlBmpDbgPosBFmt, wk->pos[1][0], wk->pos[1][1], wk->pos[1][2]);
                printf(g_KeMdlBmpDbgPosCFmt, wk->pos[2][0], wk->pos[2][1], wk->pos[2][2]);
            }
            v = &nrm[tri->ni[0]];
            wk->nrm[0][0] = v->x;
            wk->nrm[0][1] = v->y;
            wk->nrm[0][2] = v->z;
            v = &nrm[tri->ni[1]];
            wk->nrm[1][0] = v->x;
            wk->nrm[1][1] = v->y;
            wk->nrm[1][2] = v->z;
            v = &nrm[tri->ni[2]];
            wk->nrm[2][0] = v->x;
            wk->nrm[2][1] = v->y;
            wk->nrm[2][2] = v->z;
            wk->col[0][0] = tri->col[0];
            wk->col[0][1] = tri->col[1];
            wk->col[0][2] = tri->col[2];
            wk->col[0][3] = tri->col[3];
            wk->col[1][0] = tri->col[4];
            wk->col[1][1] = tri->col[5];
            wk->col[1][2] = tri->col[6];
            wk->col[1][3] = tri->col[7];
            wk->col[2][0] = tri->col[8];
            wk->col[2][1] = tri->col[9];
            wk->col[2][2] = tri->col[10];
            wk->col[2][3] = tri->col[11];
            wk->uv[0][0] = tri->uv[0];
            wk->uv[0][1] = tri->uv[1];
            wk->uv[1][0] = tri->uv[2];
            wk->uv[1][1] = tri->uv[3];
            wk->uv[2][0] = tri->uv[4];
            wk->uv[2][1] = tri->uv[5];
            wk->fn[0] = fc->normal[0];
            wk->fn[1] = fc->normal[1];
            wk->fn[2] = fc->normal[2];
            if (n == req->dbg && g_KeMdlBmpLastDbg != n) {
                printf(g_KeMdlBmpDbgTexAFmt, wk->uv[0][0], wk->uv[0][1]);
                printf(g_KeMdlBmpDbgTexBFmt, wk->uv[1][0], wk->uv[1][1]);
                printf(g_KeMdlBmpDbgTexCFmt, wk->uv[2][0], wk->uv[2][1]);
            }
            KE_BMP_TRI_BEGIN(clip, out + 0x10, wk, wk->tail);
            if (!(clip & 0xC0)) {
                KE_BMP_TRI_NEXT(clip, out + 0x10, wk, KE_BMP_EMIT0, KE_BMP_LIGHT1, 1);
                if (!(clip & 0xC0)) {
                    KE_BMP_TRI_NEXT(clip, out + 0x10, wk, KE_BMP_EMIT1, KE_BMP_LIGHT2, 2);
                    if (!(clip & 0xC0)) {
                        s32 scratch;
                        KE_BMP_TRI_FINISH(scratch, out + 0x10, wk);
                        op_packet_add_ot_model(out, KE_BMP_PACKET_QWC, wk->tw[2] / 0x3000, 0);
                        out += KE_BMP_PACKET_QWC * 16;
                        tri++;
                        fc++;
                        KE_BMP_BARRIER();
                    }
                }
            }
            KE_BMP_BARRIER();
        }
    } while (ph->header.ptype != -1);
    if (g_KeMdlBmpLastDbg != req->dbg) {
        g_KeMdlBmpLastDbg = req->dbg;
    }
    req->out = out;
    op_spr_free(sizeof(KeBmpWork));
}

