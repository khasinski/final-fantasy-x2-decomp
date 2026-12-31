/* tu_298 0x270bb8-0x276e00: medium; pppYanagi (config/tu_map.tsv) */
/* Draw programs for ppp particle objects: emitters of animated shape sprites (around the object or the camera), a
 * model with a sine wave on its vertices, a model repeated over a grid, a model simulated with nails, wind and
 * gravity, rain lines that respawn around the camera, and a model placed at the camera. Their work lives in the data
 * slots of the object. The start of the file holds GS packet, clipping, random vector and debug print helpers. */
#include "ffx/model_draw.h"
#include "ffx/dma_channel.h"
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/particle_sim.h"
#include "vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/particle_sea.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"


extern u8 g_PrcAssertFailedFmt[];
extern u8 g_PrcAssertPacketSizeInRange[];
extern u8 g_PrcSrcFileName[];

void prcPacketDataClose(ParticleGifPacket *packet);
void prcPacketDataDraw(ParticleGifPacket *packet);


void prcPacketDataDrawPtr(const void *chain)
{
    DmaChannel *h = sceDmaGetChan(2);

    FlushCache(0);
    sceDmaSend(h, chain);
    sceDmaSync(h, 0, 0);
}

void ScreenProjection(Matrix4 *projection) {
    float distance;
    float twiceDistance;
    float farZ;
    float nearZ;
    float height;
    float width;
    float depthRange;

    distance = ms_screen->screenDepth;
    width = 512.0f / ms_screen->scaleX;
    height = 416.0f / ms_screen->scaleY;
    nearZ = ms_screen->nearPlane;
    farZ = ms_screen->farPlane;
    sceVu0UnitMatrix(projection);
    depthRange = farZ - nearZ;
    twiceDistance = 2.0f * distance;
    projection->m[3][3] = 0.0f;
    projection->m[2][3] = 1.0f;
    projection->m[0][0] = (float) (twiceDistance / width);
    projection->m[1][1] = (float) (twiceDistance / height);
    projection->m[2][2] = (float) ((farZ + nearZ) / depthRange);
    projection->m[3][2] = (float) ((farZ * -2.0f * nearZ) / depthRange);
}

/* Clips the vertices from v on against the matrix set by vu0_clip_begin. f keeps the planes that all vertices so far are
 * outside of; the rest of the list is skipped when none is left. */
static inline int prcClipRest(char *v, int n, int f) {
    VU0_CLIP_NEXT(v, f);
    if (f != 0) {
        MIPS_ADDI(n, -1);
        if (n > 0) {
            return prcClipRest(v, n, f);
        }
    }
    return f;
}int prcClipVertex(char *m, char *v, int n);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00272B38);



void KeVecAddRandom(float *v, float *d, int mode)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (mode == 0) {
            v[i] += op_random(d[i]);
        } else {
            v[i] += op_random(d[i]) * op_random_p(1.0f);
        }
    }
}

void KeVecScaleRandom(float *v, float *d, int mode)
{
    float r = op_random(1.0f);

    if (mode == 0) {
        r = 2.0f * r;
    } else {
        r = r + op_random(1.0f);
    }
    v[0] += d[0] * r - d[0];
    v[1] += d[1] * r - d[1];
    v[2] += d[2] * r - d[2];
}void prcPrintTex0(u64 tex0);


extern char g_PrcPrintMatrixHeaderMsg[];
extern char g_PrcPrintMatrixRowFmt[];

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00272D08);

void prcPrintMatrix(float (*m)[4])
{
    printf(g_PrcPrintMatrixHeaderMsg);
    printf(g_PrcPrintMatrixRowFmt, fptodp(m[0][0]), fptodp(m[0][1]), fptodp(m[0][2]), fptodp(m[0][3]));
    printf(g_PrcPrintMatrixRowFmt, fptodp(m[1][0]), fptodp(m[1][1]), fptodp(m[1][2]), fptodp(m[1][3]));
    printf(g_PrcPrintMatrixRowFmt, fptodp(m[2][0]), fptodp(m[2][1]), fptodp(m[2][2]), fptodp(m[2][3]));
    printf(g_PrcPrintMatrixRowFmt, fptodp(m[3][0]), fptodp(m[3][1]), fptodp(m[3][2]), fptodp(m[3][3]));
}

void prcPrintPacket(u64 *p, u64 *end)
{
    u64 tag;
    u64 regs;
    int nloop;
    int nreg;
    int i;
    int j;

    while (p < end) {
        tag = p[0];
        regs = p[1];
        nreg = tag >> 60;
        nloop = tag & 0x7FFF;
        printf(g_PrcPrintPacketGifTagFmt, nloop, nreg, regs, p, tag, regs);
        p += 2;
        for (i = 0; i < nloop; i++) {
            for (j = 0; j < nreg; j++) {
                switch (regs & 0xF) {
                case 3:
                    printf(g_PrcPrintPacketUvHeaderMsg);
                    printf(g_PrcPrintPacketUvFmt, fptodp(((float *)p)[0]), fptodp(((float *)p)[1]));
                    break;
                case 5:
                    printf(g_PrcPrintPacketXyz2HeaderMsg);
                    printf(g_PrcPrintPacketXyz2Fmt, ((u32 *)p)[0] >> 4, ((u32 *)p)[1] >> 4, ((u32 *)p)[2]);
                    break;
                case 14:
                    printf(g_PrcPrintPacketAdHeaderMsg);
                    printf(g_PrcPrintPacketAdDataFmt, p[0]);
                    printf(g_PrcPrintPacketAdAddrFmt, p[1]);
                    break;
                case 0:
                case 1:
                case 2:
                case 4:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 15:
                    break;
                }
                p += 2;
                regs >>= 4;
            }
        }
    }
}int pppDrawShapeFieldAlloc(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCon(ScriptWork *o, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00273120);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00273200);



void pppDrawShapeFieldDes(ScriptWork *o, T6_PrEnt *ctx)
{
    T6_PSysW *s = SLOT_WORK(T6_PSysW, o, ctx, 0);

    if (s->parts != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->parts);
        s->parts = 0;
    }
    if (s->aux != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->aux);
        s->aux = 0;
    }
    if (s->colors != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->colors);
        s->colors = 0;
    }
}void pppDrawShapeFieldDraw(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldPacketDraw(ParticleGifPacket *packet);


extern void op_rot_m_z(void *, void *, float);

void pppDrawShapeFieldInitParticle(Particle *p, PtEmitter *k, T6_PSysW *s);
void pppDrawShapeFieldEmit(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldRender(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx, T6_PSysW *s);
void pppDrawShapeFieldStep(PtEmitter *e, PtOwner *o);


typedef struct YanagiWave {
    Vec4 amplitude;
    Vec4 phaseStep;
    Vec4 frequency;
} YanagiWave;

typedef struct YanagiWaveKey {
    s32 frameTime;
    u32 model;
    YanagiScroll u, v;
    YanagiWave wave;
    u8 texture;
    u8 interval;
    u16 alphaBlend;
    u8 flag10, useLocalMatrix, flag200, flag8;
} YanagiWaveKey;

typedef struct YanagiWaveWork {
    Vec4 matrix[4];
    Vec4 phase;
    YanagiScroll u, v;
    T6_LtPt *vertices;
    u8 *enabled;
    YanagiWaveKey *key;
    ParticleTextureCursor animation;
    u8 deform;
} YanagiWaveWork;

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00273308);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002734E8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002734F0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00273600);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002736E8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00274320);

int pppDrawMdlSeaDrawSetup(YanagiWaveKey *key, YanagiWaveWork *work)
{
    u8 pad[0x20]; /* DEBT(PADDING): the original frame has 32 unused bytes (without them 18 off, all stack offsets) */
    OmdH *shape;
    RcbgTrxTex *anim;
    void *p;
    int i;
    T6_LtPt *src;
    float f0;

    u8 interval;

    (void)pad;
    shape = DISC_PTR(OmdH, g_PppCurrentHeapMgr->res[key->model].shape);
    f0 = 0.0f;
    work->phase.z = f0;
    work->phase.y = f0;
    work->phase.x = f0;
    work->v.acceleration = f0;
    work->v.velocity = f0;
    work->v.offset = f0;
    work->u.acceleration = f0;
    work->u.velocity = f0;
    work->u.offset = f0;
    work->vertices = 0;
    work->enabled = 0;
    work->key = key;
    interval = key->interval;
    work->animation.count = 0;
    work->animation.elapsed = interval;
    work->animation.frame = 0;
    anim = Yn_FpTrxTexGet(key->texture);
    if (anim != 0) {
        Yn_FpTrxTexSetAddr(anim, omdTextureGroup(shape)->texture.tex0.reg);
        work->animation.count = work->animation.frame = Yn_FpTrxTexGetCnt(anim);
    }
    if (key->wave.amplitude.x == f0 && key->wave.amplitude.y == f0 && key->wave.amplitude.z == f0) {
        work->deform = 0;
    } else {
        work->deform = 1;
    }
    if (work->deform != 0) {
        p = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, shape->vc * sizeof(T6_LtPt));
        work->vertices = p;
        if (p == 0) {
            return 0;
        }
        p = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, shape->vc);
        work->enabled = p;
        if (p == 0) {
            return 0;
        }
        memset(p, 1, shape->vc);
        src = omdVertices(shape);
        for (i = 0; i < shape->vc; i++) {
            work->vertices[i].x = src[i].x;
            work->vertices[i].y = src[i].y;
            work->vertices[i].z = src[i].z;
        }
    }
    sceVu0UnitMatrix(work->matrix);
    return 1;
}void pppDrawMdlSeaCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlSeaCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlSeaDes(ScriptWork *base, T6_PrEnt *ctx);


extern double fmod(double, double);
extern float eff_sin_t[];


void pppDrawMdlSeaDraw(ScriptWork *base, YanagiWaveKey *k, T6_PrEnt *ctx);


typedef struct YanagiGridKey {
    s32 frameTime;
    u32 model;
    YanagiScroll u, v;
    YanagiWave waveXZ;
    YanagiWave waveX;
    u8 texture, interval;
    u16 alphaBlend;
    u8 flag10, localMatrix, flag200, flag8;
    u8 disableFlag20, includeCenter;
    u8 pad8A[2];
    float radius;
    u8 followCamera;
} YanagiGridKey;

enum {
    YANAGI_WAVE_XZ = 1,
    YANAGI_WAVE_X = 2,
    YANAGI_RESTORE_VERTICES = 4
};

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002746E0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00274700);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00274728);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00274790);

int pppDrawMdlInfDrawSetup(YanagiGridKey *k, YanagiGridWork *w)
{
    s16 minv[8];
    s16 maxv[8];
    T6_LtPt *vtx = 0;
    OmdH *mdl;
    int i;
    RcbgTrxTex *anim;

    u32 id;

    g_pppDrawMdlInfActive = w;
    id = k->model;
    if (id == 0xFFFF) {
        NO_RESULT;
    }
    mdl = DISC_PTR(OmdH, g_PppCurrentHeapMgr->res[id].shape);
    if (mdl == 0) {
        NO_RESULT;
    }
    sceVu0UnitMatrix(w->matrix);
    VU0_STORE_UNIT_W(&w->translation);
    VU0_STORE_UNIT_W(&w->rotation);
    VU0_STORE_UNIT_W(&w->scrollStep);
    w->phaseX.x = w->phaseX.y = w->phaseX.z = w->phaseXZ.x = w->phaseXZ.y = w->phaseXZ.z = 0.0f;
    if (mdl->vc > 0) {
        vtx = omdVertices(mdl);
        minv[0] = maxv[0] = vtx[0].x;
        minv[1] = maxv[1] = vtx[0].y;
        minv[2] = maxv[2] = vtx[0].z;
        for (i = 1; i < mdl->vc; i++) {
            if (vtx[i].x < minv[0]) {
                minv[0] = vtx[i].x;
            } else if (vtx[i].z < minv[2]) {
                minv[2] = vtx[i].z;
            }
            if (vtx[i].x > maxv[0]) {
                maxv[0] = vtx[i].x;
            } else if (vtx[i].z > maxv[2]) {
                maxv[2] = vtx[i].z;
            }
        }
        w->minimum.x = (float)minv[0];
        w->minimum.y = (float)minv[1];
        w->minimum.z = (float)minv[2];
        w->maximum.x = (float)maxv[0];
        w->maximum.y = (float)maxv[1];
        w->maximum.z = (float)maxv[2];
        w->width = w->maximum.x - w->minimum.x;
        w->depth = w->maximum.z - w->minimum.z;
    }
    w->vertices = 0;
    w->u.offset = w->u.velocity = w->u.acceleration = w->v.offset = w->v.velocity = w->v.acceleration = 0.0f;
    w->key = k;
    w->animation.elapsed = k->interval;
    w->animation.count = 0;
    w->animation.frame = 0;
    anim = Yn_FpTrxTexGet(k->texture);
    if (anim != 0) {
        Yn_FpTrxTexSetAddr(anim, omdTextureGroup(mdl)->texture.tex0.reg);
        w->animation.count = w->animation.frame = Yn_FpTrxTexGetCnt(anim);
    }
    w->waves = 0;
    if (k->waveXZ.amplitude.x != 0.0f || k->waveXZ.amplitude.y != 0.0f || k->waveXZ.amplitude.z != 0.0f) {
        w->waves |= YANAGI_WAVE_XZ;
    }
    if (k->waveX.amplitude.x != 0.0f || k->waveX.amplitude.y != 0.0f || k->waveX.amplitude.z != 0.0f) {
        w->waves |= YANAGI_WAVE_X;
    }
    w->useMatrix = 0;
    w->overrideScroll = 0;
    if (w->waves != 0 && vtx != 0) {
        w->vertices = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, mdl->vc * sizeof(*w->vertices));
        if (w->vertices == 0) {
            return 0;
        }
        for (i = 0; i < mdl->vc; i++) {
            w->vertices[i].x = vtx[i].x;
            w->vertices[i].y = vtx[i].y;
            w->vertices[i].z = vtx[i].z;
        }
        w->xPhase = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, mdl->vc * sizeof(u16));
        if (w->xPhase == 0) {
            return 0;
        }
        w->zPhase = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, mdl->vc * sizeof(u16));
        if (w->zPhase == 0) {
            return 0;
        }
        for (i = 0; i < mdl->vc; i++) {
            w->xPhase[i] = (s16)(((float)vtx[i].x - w->minimum.x) * 65536.0f / w->width);
            w->zPhase[i] = (s16)(((float)vtx[i].z - w->minimum.z) * 65536.0f / w->depth);
        }
    }
    return 1;
}

void pppDrawMdlInfCon(ScriptWork *base, T6_PrEnt *ctx) {
    YanagiGridWork *w = SLOT_WORK(YanagiGridWork, base, ctx, 2);

    w->vertices = 0;
    w->zPhase = w->xPhase = 0;
    w->key = 0;
}void pppDrawMdlInfCon2(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00275218);



void pppDrawMdlInfDes(ScriptWork *base, T6_PrEnt *ctx)
{
    YanagiGridWork *w = SLOT_WORK(YanagiGridWork, base, ctx, 2);
    OmdH *shape;
    T6_LtPt *dst;
    T6_LtPt *src;
    int i;

    if (w->vertices != 0) {
        src = w->vertices;
        shape = DISC_PTR(OmdH, g_PppCurrentHeapMgr->res[w->key->model].shape);
        dst = omdVertices(shape);
        for (i = 0; i < shape->vc; i++) {
            dst[i].x = src[i].x;
            dst[i].y = src[i].y;
            dst[i].z = src[i].z;
        }
        if (w->vertices != 0) {
            pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, w->vertices);
            w->vertices = 0;
        }
    }
    if (w->xPhase != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, w->xPhase);
        w->xPhase = 0;
    }
    if (w->zPhase != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, w->zPhase);
        w->zPhase = 0;
    }
    g_pppDrawMdlInfActive = 0;
}


static inline float vecLength(const Vec4 *v)
{
    Vec4 t __attribute__((aligned(16)));

    VU0_LENGTH_XYZ_TO_V0(&t, v);
    return t.x;
}void pppDrawMdlInfDraw(ScriptWork *base, YanagiGridKey *k, T6_PrEnt *ctx);
struct YanagiGridWork *pppDrawMdlInfGetActive(void);


typedef struct SimulationEvent {
    s32 frameTime;
    u32 model;
    YanagiScroll u, v;
    u16 alphaBlend;
    u8 anchorCount;
    u8 useDamping;
    float damping;
    u8 useGravity;
    u8 pad29[7];
    Vec4 gravity;
    u8 useWind;
    u8 pad41[15];
    Vec4 direction;
    Vec4 variation;
    float windInterval;
    u8 cullBack;
    u8 useMatrix;
    u8 fog;
    u8 modelZbuf;
    u8 lit;
    u8 pad79;
    s16 group[4];
} SimulationEvent;

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00275360);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002760A8);

s32 pppDrawMdlPSimInit(ScriptWork *base, SimulationEvent *key, YanagiSimulationWork *w)
{
    float v0[4] __attribute__((aligned(16)));
    Vec4 v1 __attribute__((aligned(16)));
    Vec4 v2 __attribute__((aligned(16)));
    s32 id = key->model;
    OmdH *mdl;
    R2ObjA8 *sim;
    s32 n;
    s32 i;
    s32 *drawFlags;

    if (id == 0xFFFF) {
        NO_RESULT;
    }
    mdl = DISC_PTR(OmdH, g_PppCurrentHeapMgr->res[id].shape);
    if (mdl == 0) {
        NO_RESULT;
    }
    sim = rcbgPSimNew();
    w->simulation = sim;
    VU0_LENGTH_XYZ_TO_V0(v0, base->matrix);
    rcbgPSimCreateFromOMD(sim, (sptr)mdl, v0[0]);
    n = key->anchorCount;
    if (n >= 5) {
        n = 4;
    }
    rcbgPSimSetInitCnt(w->simulation, n);
    for (i = 0; i < n; i++) {
        T6_LtGrp *grp = 0;
        s32 *buf;
        s32 j;

        switch (i) {
        case 0:
            grp = &g_PppCurrentHeapMgr->grp[key->group[0]];
            break;
        case 1:
            grp = &g_PppCurrentHeapMgr->grp[key->group[1]];
            break;
        case 2:
            grp = &g_PppCurrentHeapMgr->grp[key->group[2]];
            break;
        case 3:
            grp = &g_PppCurrentHeapMgr->grp[key->group[3]];
            break;
        }
        buf = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, grp->n * sizeof(*buf));
        if (buf == 0) {
            return 0;
        }
        for (j = 0; j < grp->n; j++) {
            buf[j] = DISC_PTR(u16, grp->idx)[j];
        }
        rcbgPSimAddNail(w->simulation, i, buf, grp->n);
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, buf);
    }
    if (key->useDamping != 0) {
        rcbgPSimAddDamp(w->simulation, key->damping);
    }
    if (key->useGravity != 0) {
        v0[0] = key->gravity.x;
        v0[1] = key->gravity.y;
        v0[2] = key->gravity.z;
        *(u32 *)&v0[3] = 0;
        rcbgPSimAddGravity(w->simulation, v0);
    }
    if (key->useWind != 0) {
        v1.x = key->direction.x;
        v1.y = key->direction.y;
        v1.z = key->direction.z;
        *(u32 *)&v1.w = 0;
        v2.x = key->variation.x;
        v2.y = key->variation.y;
        v2.z = key->variation.z;
        *(u32 *)&v2.w = 0;
        rcbgPSimAddWind(w->simulation, &v1, &v2, key->windInterval);
    }
    drawFlags = &rcbgPSimGetDrawRequest(w->simulation)->flags;
    *drawFlags = MODEL_REQ_PATH3;
    if (key->cullBack != 0) {
        *drawFlags = MODEL_REQ_PATH3 | MODEL_REQ_CULL_BACK;
    }
    if (key->useMatrix != 0) {
        *drawFlags = (*drawFlags & ~MODEL_REQ_CULL_BACK) | MODEL_REQ_CLIP;
    }
    if (key->fog != 0) {
        *drawFlags |= MODEL_REQ_FOG_VALUE;
    }
    if (key->modelZbuf != 0) {
        *drawFlags |= MODEL_REQ_MODEL_ZBUF;
    }
    if (key->lit == 0) {
        *drawFlags |= MODEL_REQ_UNLIT;
    }
    w->event = key;
    w->u.offset = w->u.velocity = w->u.acceleration = w->v.offset = w->v.velocity = w->v.acceleration = 0.0f;
    return 1;
}void pppDrawMdlPSimCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlPSimCon2(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00276410);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00276430);



void pppDrawMdlPSimDes(ScriptWork *base, T6_PrEnt *ctx) {
    YanagiSimulationWork *w = SLOT_WORK(YanagiSimulationWork, base, ctx, 2);

    if (w->simulation != 0) {
        rcbgPSimClearOMD(w->simulation);
        rcbgPSimDelete(w->simulation);
        w->simulation = 0;
    }
}


/* DEBT(FAKE): alias the handle so EE GCC keeps its load after the draw stores. */
typedef union SimulationHandle {
    R2ObjA8 *simulation;
    u32 word;
} SimulationHandle;

void pppDrawMdlPSimDraw(ScriptWork *base, SimulationEvent *k, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002764A8);




void pppDrawRainRespawnDrop(YanagiStreak *m, YanagiFieldKey *key, float *pos, int a) {
    float *p1;
    float *p2;
    float f;
    s32 v;

    m->pos[0] = pos[0] + op_random(key->radius);
    m->pos[1] = pos[1] + op_random(key->radius);
    m->pos[2] = pos[2] + op_random(key->radius);
    m->pos[3] = 1.0f;
    switch (a) {
    case 1:
        m->pos[0] = pos[0] - key->radius;
        break;
    case 2:
        m->pos[0] = pos[0] + key->radius;
        break;
    case 3:
        m->pos[1] = pos[1] - key->radius;
        break;
    case 4:
        m->pos[1] = pos[1] + key->radius;
        break;
    case 5:
        m->pos[2] = pos[2] - key->radius;
        break;
    case 6:
        m->pos[2] = pos[2] + key->radius;
        break;
    }
    p1 = m->vel;
    p2 = m->ofs;
    m->vel[0] = key->velocity[0];
    m->vel[1] = key->velocity[1];
    m->vel[2] = key->velocity[2];
    m->vel[3] = 0.0f;
    KeVecAddRandom(p1, key->variation, 0);
    VU0_COPY_VEC_VF31(p2, p1);
    sceVu0Normalize(p2, p2);
    f = -(key->length + op_random(key->lengthVariation));
    vu0_scale_xyz_vf31(p2, f);
}

int pppDrawRainAlloc(YanagiFieldKey *key, YanagiFieldWork *w)
{
    float buf[4];
    YanagiStreak *m;
    u32 i;

    pppDrawRainGetCameraPos(buf);
    m = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, key->count * sizeof(*m));
    w->particles = m;
    if (m == 0) {
        return 0;
    }
    for (i = 0; i < key->count; i++) {
        pppDrawRainRespawnDrop(m, key, buf, 0);
        m++;
    }
    w->key = key;
    return 1;
}void pppDrawRainCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawRainDes(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002769E8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00276A08);



void pppDrawRainDraw(ScriptWork *base, YanagiFieldKey *k, T6_PrEnt *ctx)
{
    YanagiFieldWork *w = SLOT_WORK(YanagiFieldWork, base, ctx, 1);

    if (w->key == 0 && pppDrawRainAlloc(k, w) == 0) {
        return;
    }
    pppDrawRainStep(base, k, ctx);
    pppDrawRainLines(base, k, ctx);
}

void pppDrawRainStep(ScriptWork *base, YanagiFieldKey *k, T6_PrEnt *ctx)
{
    float center[4];
    float minv[4];
    float maxv[4];
    float tmp[4];
    YanagiStreak *p;
    u32 i;
    float r;

    p = SLOT_WORK(YanagiFieldWork, base, ctx, 1)->particles;
    pppDrawRainGetCameraPos(center);
    r = k->radius;
    minv[0] = center[0] - r;
    minv[1] = center[1] - r;
    minv[2] = center[2] - r;
    maxv[0] = center[0] + r;
    maxv[1] = center[1] + r;
    maxv[2] = center[2] + r;
    for (i = 0; i < k->count; i++, p++) {
        float *v1 = p->vel;
        VU0_KE_ADD_XYZW(p->pos, p->pos, v1);
        VU0_KE_ADD_XYZW(tmp, p->pos, p->ofs);
        if (p->pos[0] < minv[0] && tmp[0] < minv[0]) {
            pppDrawRainRespawnDrop(p, k, center, 2);
        }
        if (p->pos[1] < minv[1] && tmp[1] < minv[1]) {
            pppDrawRainRespawnDrop(p, k, center, 4);
        }
        if (p->pos[2] < minv[2] && tmp[2] < minv[2]) {
            pppDrawRainRespawnDrop(p, k, center, 6);
        }
        if (p->pos[0] > maxv[0] && tmp[0] > maxv[0]) {
            pppDrawRainRespawnDrop(p, k, center, 1);
        }
        if (p->pos[1] > maxv[1] && tmp[1] > maxv[1]) {
            pppDrawRainRespawnDrop(p, k, center, 3);
        }
        if (p->pos[2] > maxv[2] && tmp[2] > maxv[2]) {
            pppDrawRainRespawnDrop(p, k, center, 5);
        }
    }
}

void sceVu0DivVectorXYZ(void *dst, void *src, float s);
int sceVu0ClipScreen(void *v);

void pppDrawRainLines(ScriptWork *base, YanagiFieldKey *k, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00276D18);




void pppDrawRainGetCameraPos(void *buf) {
    struct {
        char pad[0x30];
        u_long128 v;
    } t;

    sceVu0InversMatrix(&t, g_pppCameraMatrix);
    VU0_COPY_VEC_VF31(buf, &t.v);
}s32 pppDrawSpriteInit(PropertyEvent *event, PropertyEvent **slot);
void pppDrawSpriteCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawSpriteDes(void);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002770C8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002770D0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_002770E8);



s32 pppDrawSprite(ScriptWork *base, PropertyEvent *ev, T6_PrEnt *ctx)
{
    PropertyEvent **w = SLOT_WORK(PropertyEvent *, base, ctx, 1);

    if (*w == 0) {
        return pppDrawSpriteInit(ev, w);
    }
    NO_RESULT;
}

typedef struct YanagiMotionKey {
    u32 frame;
    u32 model;
    ParticleUvMotion uv;
    u8 animId, frameDelay;
    u16 alphaBlend;
    u8 flag10, flag2000, flag200, flag8, disable20, mode;
} YanagiMotionKey;

typedef struct YanagiMotion {
    Vec4 matrix[4];
    Vec4 translation;
    Vec4 rotation;
    Vec4 step;
    ParticleUvMotion uv;
    YanagiMotionKey *key;
    ParticleTextureCursor animation;
    u8 useUvStep;
} YanagiMotion;

void pppDrawMdlCameraTex(YanagiMotionKey *k, YanagiMotion *w) {
    OmdH *shape;
    RcbgTrxTex *anim;
    float f0;
    u32 delay;

    if (k->model != 0xFFFF) {
        shape = DISC_PTR(OmdH, (k->model + g_PppCurrentHeapMgr->res)->shape);
        if (shape == 0) {
            return;
        }
        sceVu0UnitMatrix(w->matrix);
        VU0_STORE_UNIT_W(&w->translation);
        VU0_STORE_UNIT_W(&w->rotation);
        VU0_STORE_UNIT_W(&w->step);
        f0 = 0.0f;
        w->key = k;
        w->uv.av = f0;
        w->uv.vv = f0;
        w->uv.v = f0;
        w->uv.au = f0;
        w->uv.vu = f0;
        w->uv.u = f0;
        delay = k->frameDelay;
        w->animation.count = 0;
        w->animation.elapsed = delay;
        w->animation.frame = 0;
        anim = Yn_FpTrxTexGet(k->animId);
        if (anim != 0) {
            Yn_FpTrxTexSetAddr(anim, omdTextureGroup(shape)->texture.tex0.reg);
            w->animation.count = w->animation.frame = Yn_FpTrxTexGetCnt(anim);
        }
        w->useUvStep = 0;
    }
}void pppDrawMdlCameraCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlCameraCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlCameraDes(void);
void pppDrawMdlCameraDraw(ScriptWork *base, YanagiMotionKey *k, T6_PrEnt *ctx);
int pppDrawShapeFieldCameraAlloc(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraCon(ScriptWork *o, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraDes(ScriptWork *base, T6_PrEnt *ctx);


void pppDrawShapeFieldCameraEmit(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraStep(PtEmitterB *e, PtOwnerB *o);

void pppDrawShapeFieldCameraDraw(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraInitParticle(Particle *p, PtEmitterB *k, T6_PSysB *s);
void pppDrawShapeFieldCameraEmit(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraRender(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx, T6_PSysB *s);
void pppDrawShapeFieldCameraStep(PtEmitterB *e, PtOwnerB *o);


INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00277220);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00277238);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00277260);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppYanagi", func_00277268);
