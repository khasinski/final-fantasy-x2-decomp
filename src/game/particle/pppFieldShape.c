/* tu_303 0x27bc40-0x27ed88: low; unk_27BC40 (config/tu_map.tsv) */
/* Three groups of particle callbacks. Two draw a model with a scrolling texture; when the object loops, the texture
 * keeps its position and only its speed is cleared. One builds a scaled and shifted screen matrix. Two are emitters
 * of animated 2D shapes: FieldSpd moves all particles of the same age with the speed recorded from the key, while
 * FieldGlobal gives its particles a world position and direction at birth: they no longer follow the effect. */
#include "common.h"
#include "vu0.h"
#include "ffx/model_draw.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_scroll.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"

void pppDrawMdlLoopZInit(const ParticleScrollKey *s, ParticleScrollWork *d);
void pppDrawMdlLoopZCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopZCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopZDes(void);
void pppDrawMdlLoopZDraw(ScriptWork *base, const ParticleScrollKey *k, T6_PrEnt *ctx);
void pppDrawMdlLoopDisPosInit(const ParticleScrollKey *s, ParticleScrollWork *d);
void pppDrawMdlLoopDisPosCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopDisPosCon2(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlLoopDisPosDes(void);


extern u8 g_pppWorldTranslation[];

void pppDrawMdlLoopDisPosDraw(ScriptWork *base, const ParticleScrollKey *k, T6_PrEnt *ctx);


/* One emitter samples velocity by age. The extended form integrates
 * acceleration in each particle and shifts the draw parameters by 0x10. */
typedef struct ParticleTrackKey {
    u32 frame, id;
    int count;
    ParticleSpeed speed;
    float spread[4];
    u8 spreadMode;
    u8 pad21[0x1F];
    Vec4 velocity;
    float velocityRange[4];
    Vec4 scale;
    float scaleRange[4];
    Vec4 scaleStep, scaleAccel;
    float rotationRange[4];
    ParticleDrawKey draw;
} ParticleTrackKey;

typedef struct ParticleAccelKey {
    u32 frame, id;
    int count;
    ParticleSpeed speed;
    float spread[4];
    u8 spreadMode;
    u8 pad21[0x1F];
    Vec4 velocity;
    float velocityRange[4];
    Vec4 acceleration;
    Vec4 scale;
    float scaleRange[4];
    Vec4 scaleStep, scaleAccel;
    float rotationRange[4];
    ParticleDrawKey draw;
} ParticleAccelKey;

typedef struct ParticleTrackWork {
    float matrix[4][4];
    Particle *parts;
    void *aux;
    int delay;
    u32 next;
    ParticleColor16 *colors;
    Vec4 *velocities;
    u32 nrec;
    int done;
} ParticleTrackWork;

typedef struct ParticleAccelWork {
    float matrix[4][4];
    ParticleExt *parts;
    int delay;
    u32 next;
    ParticleColor16 *colors;
    u32 nrec;
    int done;
} ParticleAccelWork;

INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DA40);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DDB0);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DDE0);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DDF8);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DE20);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027DE28);

int pppDrawShapeFieldSpdAlloc(ScriptWork *o, ParticleTrackKey *k, T6_PrEnt *ctx)
{
    ParticleTrackWork *s = SLOT_WORK(ParticleTrackWork, o, ctx, 0);

    s->parts = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, k->count * sizeof(*s->parts));
    if (s->parts == 0) {
        return 0;
    }
    memset(s->parts, 0, k->count * sizeof(*s->parts));
    s->aux = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, 0xC);
    if (s->aux == 0) {
        return 0;
    }
    s->colors = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->nrec * sizeof(*s->colors));
    if (s->colors == 0) {
        return 0;
    }
    memset(s->colors, 0, s->nrec * sizeof(*s->colors));
    s->velocities = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->nrec * sizeof(*s->velocities));
    if (s->velocities == 0) {
        return 0;
    }
    memset(s->velocities, 0, s->nrec * sizeof(*s->velocities));
    return 1;
}

void pppDrawShapeFieldSpdCon(ScriptWork *o, T6_PrEnt *ctx)
{
    T6_PrDef *def = o->cls->def;
    ParticleTrackWork *s = SLOT_WORK(ParticleTrackWork, o, ctx, 0);

    sceVu0UnitMatrix(s->matrix);
    s->delay = 0;
    s->parts = 0;
    s->next = 0;
    s->nrec = (def->endTime - def->startTime) / 4096 + 1;
    s->aux = 0;
    s->colors = 0;
    s->velocities = 0;
    s->done = 0;
}

void pppDrawShapeFieldSpdDes(ScriptWork *o, T6_PrEnt *ctx)
{
    ParticleTrackWork *s = SLOT_WORK(ParticleTrackWork, o, ctx, 0);

    if (s->parts != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->parts);
        s->parts = 0;
    }
    pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->aux);
    if (s->colors != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->colors);
        s->colors = 0;
    }
    if (s->velocities != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->velocities);
        s->velocities = 0;
    }
}

void pppDrawShapeFieldSpdEmit(ScriptWork *, ParticleTrackKey *, T6_PrEnt *);
void pppDrawShapeFieldSpdRender(ScriptWork *, ParticleTrackKey *, T6_PrEnt *, ParticleTrackWork *);
void pppDrawShapeFieldSpdStep(ParticleTrackKey *, ParticleTrackWork *);

void pppDrawShapeFieldSpdDraw(ScriptWork *o, ParticleTrackKey *k, T6_PrEnt *ctx)
{
    ParticleTrackWork *s = SLOT_WORK(ParticleTrackWork, o, ctx, 0);
    T6_PrDef *def = o->cls->def;
    ParticleColor16 *src;
    Particle *p;
    int t;
    int i;
    int n;

    if (k->id == 0xFFFF) {
        return;
    }
    if (g_PppCurrentHeapMgr->tbl[k->id] == 0) {
        return;
    }
    if (s->parts == 0 && !pppDrawShapeFieldSpdAlloc(o, k, ctx)) {
        return;
    }
    t = o->frameTime;
    n = t / 4096;
    if (s->done == 0 && (u32)n < s->nrec) {
        src = SLOT_WORK(ParticleColor16, o, ctx, 1);
        s->velocities[n].x = k->velocity.x;
        s->colors[n].channel[0] = src->channel[0];
        s->velocities[n].y = k->velocity.y;
        s->colors[n].channel[1] = src->channel[1];
        s->velocities[n].z = k->velocity.z;
        s->colors[n].channel[2] = src->channel[2];
        s->velocities[n].w = 0.0f;
        s->colors[n].channel[3] = src->channel[3];
    }
    if (t >= def->endTime - 0x1000) {
        p = s->parts;
        n = k->count;
        for (i = 0; i < n; i++, p++) {
            if (p->flags & 1) {
                break;
            }
        }
        if (i < n) {
            o->frameTime = t - 0x1000;
        }
        s->done = 1;
    }
    if (g_pppUpdatePaused == 0 && ppvMng->stopMode == PPP_STOP_NONE) {
        pppDrawShapeFieldSpdEmit(o, k, ctx);
    }
    pppDrawShapeFieldSpdRender(o, k, ctx, s);
    if (g_pppUpdatePaused == 0) {
        pppDrawShapeFieldSpdStep(k, s);
    }
}void pppDrawShapeFieldSpdPacketDraw(ParticleGifPacket *packet);


extern void op_rot_m_z(void *, void *, float);

void pppShapeFieldSpdInitParticle(Particle *p, ParticleTrackKey *k, ParticleTrackWork *s);
void pppDrawShapeFieldSpdEmit(ScriptWork *o, ParticleTrackKey *k, T6_PrEnt *ctx);
void pppDrawShapeFieldSpdRender(ScriptWork *o, ParticleTrackKey *k, T6_PrEnt *ctx, ParticleTrackWork *s);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027E638);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027E640);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027E750);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027E838);




void pppDrawShapeFieldSpdStep(ParticleTrackKey *e, ParticleTrackWork *o)
{
    ShapeAnimation *anim = DISC_PTR(ShapeAnimation, g_PppCurrentHeapMgr->tbl[e->id]);
    Particle *p = o->parts;
    ShapeFrame *k;
    int i;
    u16 f;
    int n = e->count;

    for (i = 0; i < n; i++, p++) {
        if (p->flags & 1) {
            k = &anim->frames[p->frame];
            sceVu0AddVector(&p->position, &p->position, &o->velocities[p->age]);
            p->scaleStep.x += e->scaleAccel.x;
            p->scaleStep.y += e->scaleAccel.y;
            p->scaleStep.z += e->scaleAccel.z;
            p->scale.x += p->scaleStep.x;
            p->scale.y += p->scaleStep.y;
            p->scale.z += p->scaleStep.z;
            p->time += e->speed.h;
            if (p->time >= k->duration) {
                p->time -= k->duration;
                f = p->frame;
                if (++p->frame >= anim->packetCount) {
                    if (k->flags & 0x80) {
                        p->frame = 0;
                    } else {
                        p->frame = f;
                    }
                    p->time = 0;
                }
            }
            p->age++;
            if (p->age >= o->nrec) {
                p->flags &= ~1;
            }
        }
    }
}

typedef struct ParticleTransformKey {
    u8 pad0[0x10];
    ParticleTransform local;
} ParticleTransformKey;

void pppDrawMatrixSclLoc(ScriptWork *o, ParticleTransformKey *k, T6_PrEnt *ctx)
{
    float m[4][4];
    T6_ColMgr *mng = ppvMng;
    void *dst = SLOT_WORK(void, o, ctx, 0);
    float *cam;

    sceVu0ScaleVector(m[0], &o->matrix[0], k->local.scale.x);
    sceVu0ScaleVector(m[1], &o->matrix[1], k->local.scale.y);
    sceVu0ScaleVector(m[2], &o->matrix[2], k->local.scale.z);
    cam = (float *)g_pppWorldMatrix;
    m[3][0] = o->position.vector.x - cam[12];
    m[3][1] = o->position.vector.y - cam[13];
    m[3][2] = o->position.vector.z - cam[14];
    m[3][3] = 1.0f;
    switch (k->local.mode) {
    case 0:
        m[3][0] += k->local.translation.x;
        m[3][1] += k->local.translation.y;
        m[3][2] += k->local.translation.z;
        sceVu0MulMatrix(m, g_pppWorldViewMatrix, m);
        break;
    case 1:
        sceVu0MulMatrix(m, g_pppWorldViewMatrix, m);
        m[3][0] += k->local.translation.x;
        m[3][1] += k->local.translation.y;
        m[3][2] += k->local.translation.z;
        break;
    case 2:
        sceVu0MulMatrix(m, cam, m);
        m[3][0] += k->local.translation.x * mng->pose.scale[0];
        m[3][1] += k->local.translation.y * mng->pose.scale[1];
        m[3][2] += k->local.translation.z * mng->pose.scale[2];
        sceVu0MulMatrix(m, g_pppCameraMatrix, m);
        break;
    }
    sceVu0MulMatrix(dst, g_pppScreenMatrix, m);
}

int pppDrawShapeFieldGlobalAlloc(ScriptWork *o, ParticleAccelKey *k, T6_PrEnt *ctx)
{
    ParticleAccelWork *s = SLOT_WORK(ParticleAccelWork, o, ctx, 0);

    s->parts = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, k->count * sizeof(*s->parts));
    if (s->parts == 0) {
        return 0;
    }
    memset(s->parts, 0, k->count * sizeof(*s->parts));
    s->colors = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->nrec * sizeof(*s->colors));
    if (s->colors == 0) {
        return 0;
    }
    memset(s->colors, 0, s->nrec * sizeof(*s->colors));
    return 1;
}void pppDrawShapeFieldGlobalCon(ScriptWork *o, T6_PrEnt *ctx);
void pppDrawShapeFieldGlobalDes(ScriptWork *base, T6_PrEnt *ctx);


void pppDrawShapeFieldGlobalEmit(ScriptWork *, ParticleAccelKey *, T6_PrEnt *);
void pppDrawShapeFieldGlobalRender(ScriptWork *, ParticleAccelKey *, T6_PrEnt *, ParticleAccelWork *);
void pppDrawShapeFieldGlobalStep(ParticleAccelKey *, ParticleAccelWork *);

void pppDrawShapeFieldGlobalDraw(ScriptWork *o, ParticleAccelKey *k, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027F8E0);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027F968);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027F9D0);



void pppDrawShapeFieldSpdInit(ParticleExt *p, ParticleAccelKey *k, ParticleAccelWork *s)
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
    p->acceleration.x = k->acceleration.x;
    p->acceleration.y = k->acceleration.y;
    p->acceleration.z = k->acceleration.z;
    p->acceleration.w = 0.0f;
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
}


void pppDrawShapeFieldGlobalEmit(ScriptWork *o, ParticleAccelKey *k, T6_PrEnt *ctx)
{
    ParticleAccelWork *s = SLOT_WORK(ParticleAccelWork, o, ctx, 0);
    float mat[4][4];
    int i;

    if (s->delay != 0) {
        s->delay--;
        return;
    }
    sceVu0CopyMatrix(mat, &g_pppWorldMatrix);
    mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
    for (i = 0; i < k->draw.burst; i++) {
        ParticleExt *p = &s->parts[s->next];
        Vec4 *q;
        pppDrawShapeFieldSpdInit(p, k, s);
        q = &p->position;
        VU0_COPY_VEC_VF31(q, g_pppWorldTranslation);
        KeVecAddRandom(&q->x, k->spread, k->spreadMode);
        sceVu0ApplyMatrix(&p->vel, mat, &p->vel);
        sceVu0ApplyMatrix(&p->acceleration, mat, &p->acceleration);
        if (++s->next >= (u32)k->count) {
            s->next = 0;
        }
    }
    s->delay = k->draw.interval - 1;
}void pppDrawShapeFieldGlobalRender(ScriptWork *o, ParticleAccelKey *k, T6_PrEnt *ctx, ParticleAccelWork *s);
INCLUDE_ASM("build/ee_asm/game/particle/pppFieldShape", func_0027FE10);




void pppDrawShapeFieldGlobalStep(ParticleAccelKey *e, ParticleAccelWork *o)
{
    ShapeAnimation *anim = DISC_PTR(ShapeAnimation, g_PppCurrentHeapMgr->tbl[e->id]);
    ParticleExt *p = o->parts;
    ShapeFrame *k;
    int i;
    u16 f;
    int n = e->count;

    for (i = 0; i < n; i++, p++) {
        if (p->flags & 1) {
            p->age++;
            k = &anim->frames[p->frame];
            if (p->age >= o->nrec) {
                p->flags &= ~1;
            }
            sceVu0AddVector(&p->vel, &p->vel, &p->acceleration);
            sceVu0AddVector(&p->position, &p->position, &p->vel);
            p->scaleStep.x += e->scaleAccel.x;
            p->scaleStep.y += e->scaleAccel.y;
            p->scaleStep.z += e->scaleAccel.z;
            p->scale.x += p->scaleStep.x;
            p->scale.y += p->scaleStep.y;
            p->scale.z += p->scaleStep.z;
            p->time += e->speed.h;
            if (p->time >= k->duration) {
                p->time -= k->duration;
                f = p->frame;
                if (++p->frame >= anim->packetCount) {
                    if (k->flags & 0x80) {
                        p->frame = 0;
                    } else {
                        p->frame = f;
                    }
                    p->time = 0;
                }
            }
        }
    }
}
