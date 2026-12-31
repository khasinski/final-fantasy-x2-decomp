/* tu_160 0x19a708-0x19bad8: low; rcbgFP (config/tu_map.tsv) */
/* Runs the field particles of four maps. For maps 97, 565 and 566 it starts a table of particles and keeps them on
 * the moving sea: on 97 also at bones of characters, with two spray effects switched by the roll of the sea. For map
 * 173 it plays four timed particle sequences on an event character, started by a script command. rcbgMain.c adds the
 * object of the map to the scene. Also here: the world, clip and screen matrices for the background models. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/battle_fx_ext.h"
#include "ffx/rc_vu0.h"
#include "ffx/particle_sea.h"

enum FieldParticleAttachment {
    FP_TARGET_CHARACTER = 1,
    FP_TARGET_MAP,
    FP_TARGET_SEA,
    FP_TARGET_SEA_ELEMENT,
    FP_TARGET_MATRIX
};

enum { SPRAY_WAIT, SPRAY_GROW, SPRAY_HOLD, SPRAY_SHRINK };
enum { FP097_COUNT = 9, FP097_SPRAY_NEGATIVE = 1, FP097_SPRAY_POSITIVE = 4 };
enum { FP565_COUNT = 3, FP565_SEA = 90, FP565_PROPERTY = 6, FP565_BLOCK = 2 };

/* Map 173's script selects a sequence. The particle numbers below are
 * local to this map and the frame numbers run from the start of the cue. */
enum { FP173_JECT, FP173_KONJYO, FP173_OPT_POS, FP173_KIERU };
enum {
    FP173_OPT_POS_BURST = 78,
    FP173_JECT_FIRST = 83, FP173_JECT_LOOP, FP173_JECT_LAST,
    FP173_KONJYO_FIRST = 88, FP173_KONJYO_LAST,
    FP173_KIERU_FOLLOW = 97
};

void rcbgSetWorldMatrix(void *source);
void rcbgSetClipMatrix(float width, float height, float distance, float nearZ, float farZ);
void rcbgSetClipMatrixFromScreen(void);
void rcbgUpdateMatrix(void);


/* The clip flags that the next n vertices have in common with `flags`; 0 as soon as there are none left. */
static inline int rcbgClipRest(char *v, int n, int flags) {
    VU0_CLIP_NEXT(v, flags);
    if (flags != 0) {
        MIPS_ADDI(n, -1);
        if (n > 0) {
            return rcbgClipRest(v, n, flags);
        }
    }
    return flags;
}int rcbgClipVertex(char *matrix, char *vertices, int count);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001A98D8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001A9940);



void rcbgFPmGetMatrix(FieldParticleEntry *entry, void *matrix)
{
    Vec4 angles;
    float k = RC_ANGLE_PER_DEGREE;
    Vec4 *p = &entry->rotation;
    int ki;

    RC_VEC3_SCALE_F(&angles, p, k, ki);
    sceVu0UnitMatrix(matrix);
    rcMat4fSetScaleVec3f(matrix, &entry->scale.x);
    op_rt_m_yxz(matrix, matrix, &angles, &entry->position);
}

void rcbgFPmGetElemMatrix(float *matrix, Chr *chr, int element)
{
    int k;

    Ch_ElemGetMatrix(chr, element, matrix);
    k = 0x41200000; /* 10.0f */
    RC_VEC3_SCALE_INPLACE(matrix, k);
    RC_VEC3_SCALE_INPLACE(matrix + 4, k);
    RC_VEC3_SCALE_INPLACE(matrix + 8, k);
}

/* Stop at the first missing attachment. A partially started list still returns success. */
int rcbgFPmStartList(FieldParticleEntry *e, int count) {
    ParticleAttachment *obj;
    int i;
    int ok = 0;

    for (i = 0; i < count; i++, e++) {
        pppFpGetMngPtr(e->id, 0, &obj);
        if (obj == 0) {
            return ok;
        }
        pppFpResetStick(e->id);
        switch (e->type) {
        case FP_TARGET_CHARACTER:
            pppFpSetStickChr(e->id, rcefGetChrHandle(e->targetId), e->element);
            break;
        case FP_TARGET_MAP:
            pppFpSetStickMap(e->id, e->targetId);
            break;
        case FP_TARGET_SEA:
        case FP_TARGET_SEA_ELEMENT:
            obj->flags |= FP_ATTACH_LOCAL;
            break;
        case FP_TARGET_MATRIX:
            obj->flags |= FP_USE_MATRIX;
            break;
        }
        obj->flags |= FP_NORMALIZE_BASIS | FP_EXTRACT_SCALE;
        rcbgFPmGetMatrix(e, obj->mtx);
        if (e->active) {
            pppFpIDon((u16)e->id);
        } else {
            pppFpIDoff(e->id);
        }
        ok = 1;
    }
    return ok;
}

void *rcbgFpGetWork(int id, int entry, int block)
{
    Slot80 *s;
    ScriptWork *m;
    T6_PrDef *h;
    T6_PrEnt *e;
    u8 *r = 0;

    pppFpGetMngPtr(id, &s, 0);
    if (s != 0) {
        m = s->list;
        if (m != 0 && m->cls != 0) {
            h = m->cls->def;
            if (h != 0) {
                e = &h->ent[entry];
                if (e != 0) {
                    r = (u8 *)m->data + DISC_PTR(s32, e->slot)[block];
                }
            }
        }
    }
    return r;
}

/* Each instance in the same slot can use a different property layout. */
void *rcbgFpGetWork2(int id, int instance, int entry, int block)
{
    Slot80 *s;
    ScriptWork *m;
    T6_PrDef *h;
    T6_PrEnt *e;
    int k;
    u8 *r = 0;

    pppFpGetMngPtr(id, &s, 0);
    if (s != 0) {
        m = s->list;
        for (k = 0; k < instance; k++) {
            if (m != 0) {
                m = m->next;
            }
        }
        if (m != 0 && m->cls != 0) {
            h = m->cls->def;
            if (h != 0) {
                e = &h->ent[entry];
                if (e != 0) {
                    r = (u8 *)m->data + DISC_PTR(s32, e->slot)[block];
                }
            }
        }
    }
    return r;
}

typedef struct FPm097 {
    RcbgObject item;
    int sprayReady;
    float elementY;
    RcbgSprayFade negativeRoll;
    RcbgSprayFade positiveRoll;
} FPm097;

void *rcbgFPm097New(void);
void rcbgFPm097Delete(void *p);


void rcbgFPm097Proc000(RcbgObject *object);
void rcbgFPm097Init(RcbgObject *o);
void rcbgFPm097Fini(void *p);


extern FieldParticleEntry g_RcbgFPm097List[FP097_COUNT];
void rcbgFPm097Proc001(FPm097 *o);
void rcbgFPm097Proc000(RcbgObject *object);


Chr *rcuiMotionProc(int characterId);
void rcbgFpFadeInit(RcbgSprayFade *o, int particleId, int duration, float rollThreshold);
void rcbgFPm097shibukiProc(RcbgSprayFade *o);

void rcbgFPm097Proc001(FPm097 *o);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001A9D50);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001A9DB8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001A9E10);



void rcbgFpFadeInit(RcbgSprayFade *o, int particleId, int duration, float rollThreshold) {
    pppFpIDdispOff(particleId & 0xFFFF);
    o->particleId = particleId;
    o->rollThreshold = rollThreshold;
    o->duration = duration;
    o->state = SPRAY_WAIT;
    o->elapsed = 0;
}void rcbgFPm097shibukiProc(RcbgSprayFade *o);
void *rcbgFPm173New(void);
void rcbgFPm173Delete(void *p);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA260);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA450);



void rcbgFPmRestart(int id, Chr *chr, int bone)
{
    ParticleAttachment *obj;

    pppFpGetMngPtr(id, 0, &obj);
    if (obj != 0) {
        obj->flags |= FP_USE_MATRIX;
        pppFpIDon((u16)id);
        Ch_ElemGetMatrix(chr, bone, obj->mtx);
    }
}void rcbgFPm173Init(RcbgObject *o);
void rcbgFPm173Fini(void *p);
void rcbgFPm173Proc(RcbgFPm173 *o);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA530);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA588);



void rcbgFPm173ProcJect(RcbgFPm173 *o)
{
    switch (o->time) {
    case 37:
        rcbgFPmRestart(FP173_JECT_FIRST, o->chr, 47);
        break;
    case 130:
        pppFpSetStickChr(FP173_JECT_LOOP, o->chr, 2);
        pppFpIDon(FP173_JECT_LOOP);
        break;
    case 200:
        pppFpIDoff(FP173_JECT_LOOP);
        break;
    case 256:
        rcbgFPmRestart(FP173_JECT_LAST, o->chr, 93);
        o->active = 0;
        break;
    }
}

void rcbgFPm173ProcKonjyo(RcbgFPm173 *o)
{
    switch (o->time) {
    case 0:
        pppFpSetStickChr(FP173_KONJYO_FIRST, o->chr, 2);
        pppFpIDon(FP173_KONJYO_FIRST);
        break;
    case 50:
        pppFpSetStickChr(FP173_KONJYO_LAST, o->chr, 53);
        pppFpIDon(FP173_KONJYO_LAST);
        o->active = 0;
        break;
    }
}

void rcbgFPm173ProcState2(RcbgFPm173 *o) {
    if (o->time == 124) {
        rcbgFPmRestart(FP173_OPT_POS_BURST, o->chr, Ch_OptposGetElement(o->chr, 8, 0));
        o->active = 0;
    }
}void rcbgFPm173ProcKieru(RcbgFPm173 *o);


Chr *AtelGetEventCharHandleFromID(int id);
void rcbgFPm173Start(void *p, s32 actorId, s32 secondActorId, s32 sequence);
void rcbgFPm173End(void *p);
void *rcbgFPm565New(void);
void rcbgFPm565Delete(void *p);


void rcbgFPm565Proc000(RcbgObject *object);
void rcbgFPm565Init(RcbgObject *o);
void rcbgFPm565Fini(void *p);


extern FieldParticleEntry g_RcbgFPm565List[FP565_COUNT];
void rcbgFPm565Proc001(void);
void rcbgFPm565Proc000(RcbgObject *object);
void rcbgFPm565Proc001(void);


#ifndef FFX_PARTIAL_EE
/* The two calls to rcbgFPmStartList supply the entry counts. */
FieldParticleEntry g_RcbgFPm097List[FP097_COUNT] PAL_DATA("map097") = {
    { FP097_SPRAY_NEGATIVE, 1, -1, FP_TARGET_MAP, 0, {0}, {80, 0, 280}, {0, 180, 50}, {0.5f, 0.7f, 0.8f} },
    { 2, 0, 0, FP_TARGET_SEA, 1, {0}, {0, -4, 340}, {0, 180, 0}, {1.1f, 1.1f, 1.1f} },
    { 3, 1, -1, FP_TARGET_MAP, 1, {0}, {0, 10, 310}, {0, 180, 0}, {1.2f, 1.2f, 1.2f} },
    { FP097_SPRAY_POSITIVE, 1, -1, FP_TARGET_MAP, 0, {0}, {-80, 0, 280}, {0, 180, -50}, {0.5f, 0.7f, 0.8f} },
    { 5, 4209, 0, FP_TARGET_SEA_ELEMENT, 0, {0}, {-54, 0, -153}, {0, 18, 0}, {0.9f, 0.9f, 0.9f} },
    { 6, 4209, 0, FP_TARGET_SEA_ELEMENT, 0, {0}, {-81, 22.5f, -234}, {0, 18, 0}, {0.6f, 0.6f, 0.6f} },
    { 7, 0, 0, FP_TARGET_SEA, 1, {0}, {50, -4, -135}, {0, 180, 0}, {0.2f, 0.2f, 0.2f} },
    { 8, 0, 0, FP_TARGET_SEA, 1, {0}, {-50, -4, -135}, {0, 180, 0}, {0.2f, 0.2f, 0.2f} },
    { 9, 4209, 0, FP_TARGET_SEA_ELEMENT, 0, {0}, {-63, 0, 324}, {0, 18, 0}, {0.5f, 0.5f, 0.5f} }
};

FieldParticleEntry g_RcbgFPm565List[FP565_COUNT] PAL_DATA("map565") = {
    { .id = FP565_SEA, .type = FP_TARGET_MATRIX, .active = 1, .scale = {1, 1, 1} },
    { .id = 91, .type = FP_TARGET_MATRIX, .active = 1, .scale = {1, 1, 1} },
    { .id = 92, .type = FP_TARGET_MATRIX, .active = 1, .scale = {1, 1, 1} }
};
#endif

#ifndef FFX_PARTIAL_EE
/* rcbgSetWorldMatrix and rcbgSetClipMatrix supply the two inputs used
 * alongside the camera and screen matrices in rcbgUpdateMatrix. */
float g_RcbgWorldMatrix[16] PAL_DATA("rcbg_world") = { 0 };
float g_RcbgViewWorldMatrix[16] PAL_DATA("rcbg_view_world") = { 0 };
float g_RcbgScreenWorldMatrix[16] PAL_DATA("rcbg_screen_world") = { 0 };
float g_RcbgClipMatrix[16] PAL_DATA("rcbg_clip") = { 0 };
float g_RcbgClipWorldMatrix[16] PAL_DATA("rcbg_clip_world") = { 0 };
#endif

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA7E0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA920);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgFP", func_001AA988);
