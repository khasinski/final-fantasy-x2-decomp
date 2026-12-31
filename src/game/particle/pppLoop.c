/* tu_301 0x278c40-0x279f40: medium; unk_278C40 (config/tu_map.tsv) */
/* Particle callbacks for objects that repeat a part of their life. They draw a model with a scrolling texture, one of
 * them optionally with texture animation and centered on the camera, and add keyed steps and speeds to position,
 * angle and scale. When the object jumps back to its loop start, their loop handlers clear the speeds or take the
 * first step back. The last callback creates child objects at the vertices of a vertex group. */
#include "common.h"
#include "ffx/model_draw.h"
#include "vu0.h"
#include "ffx/particle_key.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_scroll.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"

void pppDrawMdlLoopInit(const ParticleScrollKey *s, ParticleScrollWork *d);
void pppDrawMdlLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopDes(void);
void pppDrawMdlLoopDraw(ScriptWork *base, const ParticleScrollKey *k, T6_PrEnt *ctx);
void pppPointLoopRestart(ParticleFloatVectorKey *key, ParticleFloatVectorWork *v);
void pppPointLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppPointLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppPointLoop(ScriptWork *base, ParticleFloatVectorKey *k, T6_PrEnt *ctx);
void pppAngleLoopRestart(ParticleIntVectorKey *key, ParticleIntVectorWork *w);
void pppAngleLoopCon(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AA28);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AD78);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AD90);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027ADA8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027ADF0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AE98);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AEB0);



void pppAngleLoopCon2(ScriptWork *base, T6_PrEnt *ctx) {
    ParticleIntVectorWork *w = SLOT_WORK(ParticleIntVectorWork, base, ctx, 0);

    w->x -= w->key->delta[0];
    w->y -= w->key->delta[1];
    w->z -= w->key->delta[2];
}

void pppAngleLoop(ScriptWork *base, ParticleIntVectorKey *k, T6_PrEnt *ctx)
{
    ParticleIntVectorWork *v = SLOT_WORK(ParticleIntVectorWork, base, ctx, 0);

    if (g_pppUpdatePaused == 0) {
        if (v->key == 0) {
            pppAngleLoopRestart(k, v);
        }
        if (k->frameTime == base->frameTime) {
            v->x += k->delta[0];
            v->y += k->delta[1];
            v->z += k->delta[2];
        }
    }
}void pppScaleLoopRestart(ParticleFloatVectorKey *key, ParticleFloatVectorWork *v);
void pppScaleLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppScaleLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppScaleLoop(ScriptWork *base, ParticleFloatVectorKey *k, T6_PrEnt *ctx);
void pppDrawMatrixLoop(ScriptWork *p);
void pppMoveLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppMoveLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppMoveLoop(ScriptWork *base, ParticleFloatVectorKey *k, T6_PrEnt *ctx);
void pppAngMoveLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppAngMoveLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AFB8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AFD0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027AFE8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B030);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B0D8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B0F0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B118);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B120);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B1C8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B1E8);



void pppAngMoveLoop(ScriptWork *base, ParticleIntVectorKey *k, T6_PrEnt *ctx)
{
    int *v = SLOT_WORK(int, base, ctx, 0);
    int *d = SLOT_WORK(int, base, ctx, 1);

    if (g_pppUpdatePaused == 0) {
        if (k->frameTime == base->frameTime) {
            d[0] += k->delta[0];
            d[1] += k->delta[1];
            d[2] += k->delta[2];
        }
        v[0] += d[0];
        v[1] += d[1];
        v[2] += d[2];
    }
}void pppSclMoveLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppSclMoveLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppSclMoveLoop(ScriptWork *base, ParticleFloatVectorKey *k, T6_PrEnt *ctx);


typedef struct TextureMotionKey {
    ParticleModelUv motion;
    u8 billboard, animate, animId, frameDelay;
    u16 alphaBlend;
    u8 mode, flag200, flag100, flag2000;
} TextureMotionKey;

typedef struct TextureMotionWork {
    const TextureMotionKey *src;
    ParticleUvMotion uv;
    u8 scrolling;
    ParticleTextureCursor animation;
} TextureMotionWork;

INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B298);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B2C0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B2C8);

void pppDrawMdlCameraLoopInit(const TextureMotionKey *s, TextureMotionWork *d)
{
    OmdH *shape;
    RcbgTrxTex *h;

    shape = DISC_PTR(OmdH, g_PppCurrentHeapMgr->res[s->motion.resIdx].shape);
    d->uv.u = s->motion.delta.u;
    d->uv.v = s->motion.delta.v;
    PARTICLE_STOP_SCROLL(d);
    d->scrolling = 0;
    d->src = s;
    if (s->motion.delta.vu != 0.0f || s->motion.delta.au != 0.0f || s->motion.delta.vv != 0.0f || s->motion.delta.av != 0.0f) {
        d->scrolling = 1;
    }
    d->animation.elapsed = s->frameDelay;
    d->animation.frame = d->animation.count = 0;
    if (s->animate != 0) {
        h = Yn_FpTrxTexGet(s->animId);
        if (h != 0) {
            Yn_FpTrxTexSetAddr(h, omdTextureGroup(shape)->texture.tex0.reg);
            d->animation.count = d->animation.frame = Yn_FpTrxTexGetCnt(h);
        }
    }
}void pppDrawMdlCameraLoopCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlCameraLoopCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlCameraLoopDes(void);
void pppDrawMdlCameraLoopDraw(ScriptWork *base, const TextureMotionKey *k, T6_PrEnt *ctx);
void pppVertexApDisPosCon(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B498);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B4B0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B4D8);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B4E0);
INCLUDE_ASM("build/ee_asm/game/particle/pppLoop", func_0027B960);



void pppBornVertexRel(ScriptWork *base, EvPointSpawn *ev, T6_LtPt *pt)
{
    T6_PrCls *e;
    ScriptWork *m;
    R6Vec3 *dst;
    Vec4 v;

    if (ev->destination.classIndex != SCRIPT_CLASS_NONE) {
        e = SCRIPT_WORK_CLASS(&ev->destination);
        if (e == 0) {
            m = 0;
        } else {
            m = pppCreatePObject(ppvMng, e);
            if (m == 0) {
                return;
            }
            m->user = base;
        }
        v.x = pt->x;
        v.y = pt->y;
        v.z = pt->z;
        v.w = 1.0f;
        sceVu0ApplyMatrix(&v, base->matrix, &v);
        dst = SCRIPT_WORK_FIELD(m, &ev->destination);
        dst->x = v.x - g_pppWorldMatrix->x;
        dst->y = v.y - g_pppWorldMatrix->y;
        dst->z = v.z - g_pppWorldMatrix->z;
    }
}void pppVertexApDisPos(ScriptWork *base, EvPointSpawn *ev, T6_PrEnt *ctx);

