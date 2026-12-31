/* tu_302 0x279f40-0x27bc40: medium; unk_279F40 (config/tu_map.tsv) */
/* Particle callbacks that draw with random mirroring, so that copies of the same model or shape look different. Each
 * object, or each particle of the emitter, is flipped at random on the axes that the key allows. There are three
 * kinds: a model, an animated 2D shape, and an emitter that starts bursts of shapes, moves them with acceleration and
 * draws them facing the camera. */
#include "common.h"
#include "ffx/model_draw.h"
#include "vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"

typedef struct ParticleModelFlip {
    u8 initialized;
    u8 x, y, z;
} ParticleModelFlip;

void ppp_mdl_rev_matrix(ScriptWork *base, ParticleModelKey *key, T6_PrEnt *ctx)
{
    float s[4];
    Vec4 *mat = base->matrix;
    ParticleModelFlip *fl = SLOT_WORK(ParticleModelFlip, base, ctx, 5);
    Vec4 *pos = SLOT_WORK(Vec4, base, ctx, 0);
    s32 *rot = SLOT_WORK(s32, base, ctx, 1);
    Vec4 *sc = SLOT_WORK(Vec4, base, ctx, 2);
    Vec4 *row1;
    Vec4 *row2;

    pppGetRotMatrixXYZ(mat, rot);
    {
        float t0;
        u32 f2;
        float t1;
        u32 f3;
        float t2;
        s32 flipOffset = fl->x;
        t0 = sc->x;
        if (flipOffset != 0) t0 = -t0;
        f2 = fl->y;
        s[0] = t0;
        t1 = sc->y;
        if (f2 != 0) t1 = -t1;
        f3 = fl->z;
        s[1] = t1;
        t2 = sc->z;
        if (f3 != 0) t2 = -t2;
        s[2] = t2;
    }

    VU0_SCALE_XYZ_BITS_INPLACE(mat, s[0]);

    row1 = &base->matrix[1];
    VU0_SCALE_XYZ_BITS_INPLACE(row1, s[1]);

    row2 = &base->matrix[2];
    VU0_SCALE_XYZ_BITS_INPLACE(row2, s[2]);

    {
        base->position.vector.x = pos->x;
    }
    base->position.vector.y = pos->y;
    base->position.vector.z = pos->z;
    sceVu0MulMatrix(base->screenMatrix, g_pppWorldScreenMatrix, mat);
}

void ppp_mdl_rev_random_flags(ParticleModelKey *k, ParticleModelFlip *w)
{
    w->initialized = 1;
    if (k->randomize[0] != 0 && op_random(1.0f) > 0.0f) {
        w->x = 1;
    }
    if (k->randomize[1] != 0 && op_random(1.0f) > 0.0f) {
        w->y = 1;
    }
    if (k->randomize[2] != 0 && op_random(1.0f) > 0.0f) {
        w->z = 1;
    }
}

void pppDrawMdlRevCon(ScriptWork *base, T6_PrEnt *ctx) {
    ParticleModelFlip *w = SLOT_WORK(ParticleModelFlip, base, ctx, 5);

    w->initialized = 0;
    w->z = 0;
    w->y = 0;
    w->x = 0;
}void pppDrawMdlRevDraw(ScriptWork *base, ParticleModelKey *k, T6_PrEnt *ctx);


typedef struct ParticleShapeWork {
    u8 initialized;
    u8 flip;
    u16 elapsed;
    u16 frame;
} ParticleShapeWork;

enum { SHAPE_FLIP_Y = 1, SHAPE_FLIP_X = 2 };

void pppShapeRevMatrix(ScriptWork *frame, ParticleShapeKey *key, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027BEF8);
INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027C170);



void pppShapeRandFlip(ParticleShapeKey *k, ParticleShapeWork *w)
{
    w->initialized = 1;
    w->flip = 0;
    if ((k->randomMask & SHAPE_FLIP_Y) && op_random(1.0f) > 0.0f) {
        w->flip |= SHAPE_FLIP_Y;
    }
    if ((k->randomMask & SHAPE_FLIP_X) && op_random(1.0f) > 0.0f) {
        w->flip |= SHAPE_FLIP_X;
    }
}

void pppDrawShapeRevCon(ScriptWork *base, T6_PrEnt *ctx) {
    ParticleShapeWork *w = SLOT_WORK(ParticleShapeWork, base, ctx, 0);

    w->initialized = 0;
    w->flip = 0;
    w->frame = 0;
    w->elapsed = 0;
}void pppDrawShapeRevDraw(ScriptWork *base, ParticleShapeKey *k, T6_PrEnt *ctx);
int pppDrawShapeFieldRevAlloc(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldRevCon(ScriptWork *o, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027C380);
INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027C570);
INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027C650);



void pppDrawShapeFieldRevDes(ScriptWork *o, T6_PrEnt *ctx)
{
    T6_PSysW *s = SLOT_WORK(T6_PSysW, o, ctx, 0);

    if (s->parts != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->parts);
        s->parts = 0;
    }
    pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->aux);
    if (s->colors != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->colors);
        s->colors = 0;
    }
}void pppDrawShapeFieldRevDraw(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);


extern void op_rot_m_z(void *, void *, float);

INCLUDE_ASM("build/ee_asm/game/particle/pppMirror", func_0027C750);

void pppShapeFieldRevInitParticle(Particle *p, PtEmitter *k, T6_PSysW *s)
{
    p->time = 0;
    p->frame = 0;
    p->age = 0;
    p->flags |= 1;
    VU0_STORE_UNIT_W(&p->position);
    p->vel.x = k->velocity.x;
    p->vel.y = k->velocity.y;
    p->vel.z = k->velocity.z;
    p->vel.w = 0.0f;
    KeVecAddRandom(&p->vel.x, k->velocityRange, 0);
    p->scale.x = k->scale.x;
    p->scale.y = k->scale.y;
    p->scale.z = k->scale.z;
    p->scale.w = 0.0f;
    KeVecScaleRandom(&p->scale.x, k->scaleRange, 0);
    p->scaleStep.x = k->scaleStep.x;
    p->scaleStep.y = k->scaleStep.y;
    p->scaleStep.z = k->scaleStep.z;
    p->scaleStep.w = 0.0f;
    VU0_STORE_UNIT_W(&p->rotation);
    KeVecAddRandom(&p->rotation.x, k->rotationRange, 0);
    sceVu0UnitMatrix(p->transform);
    op_rot_m_z(p->transform, p->transform, p->rotation.z * 4096.0f / 360.0f);
    if ((k->draw.local.flipMask & 2) && op_random(1.0f) > 0.0f) {
        p->scale.x = -p->scale.x;
        p->scaleStep.x = -p->scaleStep.x;
    }
    if ((k->draw.local.flipMask & 1) && op_random(1.0f) > 0.0f) {
        p->scale.y = -p->scale.y;
        p->scaleStep.y = -p->scaleStep.y;
    }
}void pppDrawShapeFieldRevEmit(ScriptWork *o, struct PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldRevRender(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx, T6_PSysW *s);
void pppShapeFieldRevStep(PtEmitter *e, PtOwner *o);

