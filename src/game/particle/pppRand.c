/* tu_294 0x26dad8-0x26f218: low; unk_26DAD8 (config/tu_map.tsv) */
/* Particle callbacks that copy a vector from another object, create child objects or add random values. A child is
 * created at a set interval, at the position of the object or at a random point of a sphere around it, moving
 * outward. The random callbacks add a part of the key value to a field: Rand between minus and plus the value, RandUp
 * from zero up, RandDown from zero down. They exist for one float, byte, short or int and for three floats or ints. */
#include "common.h"
#include "vu0.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_light.h"
#include "ffx/particle_key.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_entry.h"

extern float eff_sin_t[];

typedef struct VectorSourceEvent {
    s32 frameTime;
    ScriptWorkRef source;
} VectorSourceEvent;

void pppCopyVecFromRef(ScriptWork *base, VectorSourceEvent *k, T6_PrEnt *ctx)
{
    U4VecSrc *w;

    if (g_pppUpdatePaused == 0) {
        w = SLOT_WORK(U4VecSrc, base, ctx, 0);
        if (k->frameTime == base->frameTime) {
            if (k->source.classIndex != SCRIPT_CLASS_NONE) {
                w->src = scriptWorkRef(&k->source);
            } else {
                w->src = g_KeLensDummy.vector;
            }
        }
        w->v[0] = w->src[0];
        w->v[1] = w->src[1];
        w->v[2] = w->src[2];
    }
}

typedef struct ParticleSpawnTimer {
    u8 pad0;
    u8 remaining;
} ParticleSpawnTimer;

void pppSpawnChildAtOriginCon(ScriptWork *base, T6_PrEnt *ctx);


typedef struct ParticleCopyPositionKey {
    s32 frameTime;
    ScriptWorkRef destination;
    u8 interval;
} ParticleCopyPositionKey;

INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026F598);

void pppSpawnChildAtOrigin(ScriptWork *base, ParticleCopyPositionKey *k, T6_PrEnt *ctx)
{
    R6Vec3 *origin = SLOT_WORK(R6Vec3, base, ctx, 0);
    ParticleSpawnTimer *timer = SLOT_WORK(ParticleSpawnTimer, base, ctx, 1);
    T6_PrCls *spawnClass;
    ScriptWork *child;
    R6Vec3 *dst;

    if (g_pppUpdatePaused != 0) {
        return;
    }
    if (timer->remaining == 0) {
        if (k->destination.classIndex == SCRIPT_CLASS_NONE) {
            return;
        }
        spawnClass = SCRIPT_WORK_CLASS(&k->destination);
        if (spawnClass == 0) {
            child = 0;
        } else {
            child = pppCreatePObject(ppvMng, spawnClass);
            if (child == 0) {
                return;
            }
            child->user = base;
        }
        dst = SCRIPT_WORK_FIELD(child, &k->destination);
        dst->x = origin->x;
        dst->y = origin->y;
        dst->z = origin->z;
        timer->remaining = k->interval;
    }
    timer->remaining--;
}void pppSpawnChildRadialCon(ScriptWork *base, T6_PrEnt *ctx);


typedef struct ParticleRadialSpawnKey {
    s32 frameTime;
    float radius;
    float speed;
    ScriptWorkRef destination;
    ScriptWorkRef velocity; /* Written on the position child using just the offset. */
    u8 interval;
} ParticleRadialSpawnKey;

#define DC88_SIN(a) (*(float *)((u8 *)eff_sin_t + (((u32)(a) >> 2) & 0x3FFC)))
#define DC88_COS(a) (*(float *)((u8 *)eff_sin_t + (((u32)((a) + 0x4000) >> 2) & 0x3FFC)))

void pppSpawnChildRadial(ScriptWork *base, ParticleRadialSpawnKey *k, T6_PrEnt *ctx);



typedef struct FxKey1F { s32 frameTime; s32 dst; float delta; u8 range; } FxKey1F;
typedef struct FxKey1B { s32 frameTime; s32 dst; u8 delta; u8 range; } FxKey1B;
typedef struct FxKey1H { s32 frameTime; s32 dst; u16 delta; u8 range; } FxKey1H;
typedef struct FxKey1W { s32 frameTime; s32 dst; u32 delta; u8 range; } FxKey1W;
typedef struct FxKey3I { s32 frameTime; s32 dst; u8 pad8[8]; int delta[3]; u8 pad1C[4]; u8 range; } FxKey3I;

void pppRandFloat(ScriptWork *base, FxKey1F *k, T6_PrEnt *ctx);
void pppRandUpFloat(ScriptWork *base, FxKey1F *k, T6_PrEnt *ctx);
void pppRandDownFloat(ScriptWork *base, FxKey1F *k, T6_PrEnt *ctx);
void pppRandChar(ScriptWork *base, FxKey1B *k, T6_PrEnt *ctx);
void pppRandUpChar(ScriptWork *base, FxKey1B *k, T6_PrEnt *ctx);
void pppRandDownChar(ScriptWork *base, FxKey1B *k, T6_PrEnt *ctx);
void pppRandShort(ScriptWork *base, FxKey1H *k, T6_PrEnt *ctx);
void pppRandUpShort(ScriptWork *base, FxKey1H *k, T6_PrEnt *ctx);
void pppRandDownShort(ScriptWork *base, FxKey1H *k, T6_PrEnt *ctx);
void pppRandInt(ScriptWork *base, FxKey1W *k, T6_PrEnt *ctx);
void pppRandUpInt(ScriptWork *base, FxKey1W *k, T6_PrEnt *ctx);
void pppRandDownInt(ScriptWork *base, FxKey1W *k, T6_PrEnt *ctx);
float pppRandFV_ScaleDelta(float a, float b);
void pppRandFV(ScriptWork *base, ParticleKeyFloat *k, T6_PrEnt *ctx);
float pppRandUpFV_ScaleDelta(float a, float b);
void pppRandUpFV(ScriptWork *base, ParticleKeyFloat *k, T6_PrEnt *ctx);
float pppRandDownFV_ScaleDelta(float a, float b);
void pppRandDownFV(ScriptWork *base, ParticleKeyFloat *k, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026F698);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026F6B0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026F8C0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026F9B8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FAB8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FBB8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FCC0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FDD0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FEE0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_0026FFE8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_002700F8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_00270208);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_00270368);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_002704A0);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_002705D8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_002705E8);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_00270738);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_00270740);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_00270898);
INCLUDE_ASM("build/ee_asm/game/particle/pppRand", func_002708A0);



int pppRandIV_ScaleDelta(int a, float s) {
    return a * s - a;
}void pppRandIV(ScriptWork *base, FxKey3I *k, T6_PrEnt *ctx);
int pppRandUpIV_ScaleDelta(int a, float s);
void pppRandUpIV(ScriptWork *base, FxKey3I *k, T6_PrEnt *ctx);
int pppRandDownIV_ScaleDelta(int a, float s);
void pppRandDownIV(ScriptWork *base, FxKey3I *k, T6_PrEnt *ctx);

