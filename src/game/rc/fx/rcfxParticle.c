/* tu_171 0x1a43b0-0x1a4a38: medium; rcfxParticle (config/tu_map.tsv) */
/* Particle system for simulated models: position, velocity and force of every particle, and a list of forces sorted
 * by priority (spring, nail, wind, gravity, damping in the other rcfx files). Each call advances to a target time
 * in small steps: collect the forces, then update velocity and position. rcbgPSim.c makes one particle for each
 * vertex of a model and runs it every frame. */
#include "common.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/battle_party_stats.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_fx_ext.h"

void func_001A43B0(void);


R2Obj1A44 *rcfxParticleNew(void) {
    R2Obj1A44 *p = _rcAlloc(sizeof(*p), g_RcfxParticleSrcName, 0x14);

    rcfxParticleInit(p);
    return p;
}void rcfxParticleDelete(void *p);
INCLUDE_ASM("build/ee_asm/game/rc/fx/rcfxParticle", func_001B3518);



void rcfxParticleInit(R2Obj1A44 *o) {
    o->step = 0.03f;
    o->fC = 0.001f;
    o->mass = 0.1f;
    o->time = 0;
    o->endTime = 0;
    o->count = 0;
    o->positions = 0;
    o->normals = 0;
    o->velocity = 0;
    o->force = 0;
    o->forceCount = 0;
    o->forces = 0;
    o->w30 = 0;
}

void rcfxParticleFini(void *p) {
    R2Obj1A44 *o = p;

    if (o->positions) {
        _rcFree(o->positions);
        o->positions = 0;
    }
    if (o->normals) {
        _rcFree(o->normals);
        o->normals = 0;
    }
    if (o->velocity) {
        _rcFree(o->velocity);
        o->velocity = 0;
    }
    if (o->force) {
        _rcFree(o->force);
        o->force = 0;
    }
    rcfxParticleFiniForces(o);
}

void rcfxParticleSetCnt(R2Obj1A44 *o, int n) {
    o->count = n;
    o->positions = _rcRealloc(o->positions, n * 16, g_RcfxParticleSrcName, 0x46);
    o->normals = _rcRealloc(o->normals, n * 16, g_RcfxParticleSrcName, 0x47);
    o->velocity = _rcRealloc(o->velocity, n * 16, g_RcfxParticleSrcName, 0x48);
    o->force = _rcRealloc(o->force, n * 16, g_RcfxParticleSrcName, 0x49);
}void rcfxParticleAddForce(R2Obj1A44 *o, RcfxForce *f);
void rcfxParticleFiniForces(void *p);
void rcfxParticleResetForce(R2Obj1A44 *o);
void rcfxParticleClearForces(R2Obj1A44 *o);


#include "vu0.h"

INCLUDE_ASM("build/ee_asm/game/rc/fx/rcfxParticle", func_001B36C8);
INCLUDE_ASM("build/ee_asm/game/rc/fx/rcfxParticle", func_001B3898);

void rcfxParticleCalcForce(R2Obj1A44 *o)
{
    int i;
    int n = o->count;
    Vec4 *force = o->force;
    Vec4 *pos = o->positions;
    Vec4 *vel = o->velocity;
    float mass = o->mass;
    float dt_mass;
    float dt = o->step;
    float tmp[4];

    for (i = 0; i < n; i++) {
        force[i].x = force[i].y = force[i].z = force[i].w = 0.0f;
    }
    for (i = 0; i < o->forceCount; i++) {
        RcfxForce *f = o->forces[i];
        if (f->apply != 0) {
            f->apply(f, o);
        }
    }
    dt_mass = dt / mass;
    for (i = 0; i < n; i++) {
        float *t = tmp;

        VU0_SCALE_XYZ_VF31(t, &force[i], dt_mass);
        VU0_ADD_XYZ_VF31_INPLACE(&vel[i], t);
        VU0_SCALE_XYZ_VF31(t, &vel[i], dt);
        RC_VEC3_ADD(&pos[i], &pos[i], t);
    }
    o->step = dt;
}void rcfxParticleSetTime(struct R2Obj1A44 *o, float f);

