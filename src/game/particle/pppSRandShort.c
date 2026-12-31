/* tu_297 0x270220-0x270bb8: low; unk_270220 (config/tu_map.tsv) */
/* Particle callbacks for random values and for wind. The first part ends the SRand family of pppSRand.c:
 * random changes of four bytes (down) and of four shorts (plain, up, down) with a separate factor for each component.
 * The second part is a wind cone: one callback keeps its direction, length and strength, the other pushes a particle
 * inside the cone away from the origin, weaker toward the end and the edge of the cone. */
#include "common.h"
#include "vu0.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_key.h"
#include "ffx/particle_prog_ext.h"
s8 pppSRandDownCV_Scale(s8 a, float s);
float pppSRandDownCV_Draw(u8 range);
void pppSRandDownCV(ScriptWork *base, ParticleKeyByte *k, T6_PrEnt *ctx);


s8 pppSRandHCV_ScaleMinusSelf(s16 a, float s) {
    return a * s - a;
}float pppSRandHCV_Draw(u8 range);
void pppSRandHCV(ScriptWork *base, ParticleKeyHalf *k, T6_PrEnt *ctx);
s8 pppSRandUpHCV_Scale(s16 a, float s);
float pppSRandUpHCV_Draw(u8 range);
void pppSRandUpHCV(ScriptWork *base, ParticleKeyHalf *k, T6_PrEnt *ctx);
s8 pppSRandDownHCV_Scale(s16 a, float s);
float pppSRandDownHCV_Draw(u8 range);
void pppSRandDownHCV(ScriptWork *base, ParticleKeyHalf *k, T6_PrEnt *ctx);


typedef struct ConeForceKey {
    s32 frameTime;
    u8 pad4[0xC];
    ConeDirection direction;
    float radius, spread;
    float strength, rate, acceleration;
} ConeForceKey;

typedef struct ConeForceWork {
    ConeForce force;
    float rate, acceleration;
} ConeForceWork;

INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272108);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272178);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272288);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_002722B0);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272330);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272440);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_00272468);
INCLUDE_ASM("build/ee_asm/game/particle/pppSRandShort", func_002724E8);

void pppEiWindFunCon(ScriptWork *base, T6_PrEnt *ctx)
{
    ConeForceWork *w = SLOT_WORK(ConeForceWork, base, ctx, 0);

    w->force.radius = 0.0f;
    w->force.spread = 0.0f;
    w->force.strength = w->rate = w->acceleration = w->force.radius;
}

void pppEiWindFun(ScriptWork *base, ConeForceKey *k, T6_PrEnt *ctx)
{
    ConeForceWork *w = SLOT_WORK(ConeForceWork, base, ctx, 0);

    if (g_pppUpdatePaused == 0) {
        w->rate += w->acceleration;
        w->force.strength += w->rate;
    }
    if (k->frameTime == base->frameTime) {
        float r2, r;

        w->force.direction = k->direction;
        w->force.radius = k->radius;
        w->force.spread = k->spread;
        r2 = w->force.radius * w->force.radius + w->force.spread * w->force.spread;
        r = vu0_sqrt_vf2(r2);
        w->force.minDot = w->force.radius / r;
        if (g_pppUpdatePaused == 0) {
            w->force.strength += k->strength;
            w->rate += k->rate;
            w->acceleration += k->acceleration;
        }
    }
}

extern float sceVu0InnerProduct(void *, void *);

typedef struct ConeForceEvent {
    s32 frameTime;
    ScriptWorkRef cone;
    ScriptWorkRef origin;
    float divisor;
} ConeForceEvent;

void pppEiWfacc(ScriptWork *base, ConeForceEvent *param, T6_PrEnt *ctx)
{
    float vec[4] __attribute__((aligned(16)));
    float *p0 = SLOT_WORK(float, base, ctx, 0);
    ConeForce *cone;
    float *origin;
    float dist;
    float dot;

    if (param->cone.classIndex != SCRIPT_CLASS_NONE) {
        cone = scriptWorkRef(&param->cone);
    } else {
        cone = &g_KeLensDummy.cone;
    }
    if (param->origin.classIndex != SCRIPT_CLASS_NONE) {
        origin = scriptWorkRef(&param->origin);
    } else {
        origin = g_KeLensDummy.vector;
    }
    vec[0] = p0[0] - origin[0];
    vec[1] = p0[1] - origin[1];
    vec[2] = p0[2] - origin[2];
    dist = vu0_normalize_xyz_vf8(vec);
    if (dist < cone->radius) {
        dot = sceVu0InnerProduct(&cone->direction.vector, vec);
        if (dot > cone->minDot) {
            float t1 = (dot - cone->minDot) / (1.0f - cone->minDot);
            float t2 = (cone->radius - dist) / cone->radius;
            float *dst = SLOT_WORK(float, base, ctx, 1);
            float f = ((cone->strength * t1) * t2) / param->divisor;
            dst[0] += vec[0] * f;
            dst[1] += vec[1] * f;
            dst[2] += vec[2] * f;
        }
    }
}
