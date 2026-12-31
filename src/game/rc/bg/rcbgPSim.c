/* tu_154 0x197cf8-0x198860: low; rcbgPSim (config/tu_map.tsv) */
/* Mass-spring simulation of a model: every vertex is a particle and every edge a spring. Groups of vertices can be
 * nailed to up to two movable anchors; damping, gravity and wind are optional. Each step writes the particle
 * positions back into the model. The particle program pppDrawMdlPSim in pppYanagi.c creates and steps it, and
 * ms_turn.c moves the two anchors in a battle. The gravity passed in is replaced by a fixed vector. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_image.h"

void rcfxParticleDelete(void *particles);

R2ObjA8 *rcbgPSimNew(void) {
    R2ObjA8 *p = _rcAlloc(sizeof(R2ObjA8), g_RcbgPSimSrcFileName, 0x20);

    rcbgPSimInit(p);
    return p;
}void rcbgPSimDelete(R2ObjA8 *sim);
void rcbgPSimInit(void *p);
void rcbgPSimFini(void *p);


#include "ffx/rc_vu0.h"

typedef struct {
    u8 b[8];
} PSimStrideTbl;

extern const PSimStrideTbl g_RcbgPSimPrimSizes;

void rcbgModelDump(void *dst, void *src, int n, float scale);

void rcbgPSimCreate(R2ObjA8 *o, S2Vt *model);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgPSim", func_001A6DD0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgPSim", func_001A6DF8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgPSim", func_001A6E58);



void rcbgPSimCreateFromOMD(R2ObjA8 *o, sptr omd, float f) {
    S2Vt *t = rcbgModelNew();

    rcbgModelCreateFromOMD(t, (void *)omd);
    rcbgModelSetScale(t, f);
    rcbgPSimCreate(o, t);
}void rcbgPSimClearOMD(void *a);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgPSim", func_001A73B0);




void rcbgPSimAddNail(R2ObjA8 *object, int which, s32 *indices, int count)
{
    RcfxNail *nail;
    float center[4];
    Vec4 *pos;
    int i;
    float inv;
    int kinv;

    nail = rcfxNailNew();
    pos = object->particles->positions;
    center[0] = center[1] = center[2] = center[3] = 0.0f;
    for (i = 0; i < count; i++) {
        rc_vec3_add_to(center, &pos[indices[i]]);
    }
    inv = 1.0f / (float)count;
    RC_VEC3_SCALE(center, center, inv);

    rcfxNailSetCnt(nail, count);
    {
        Vec4 *dst = nail->local;
        for (i = 0; i < count; i++) {
            rc_vec3_sub_from(&pos[indices[i]], center);
            rc_vec4_copy(&dst[i], &pos[indices[i]]);
        }
    }
    memcpy(nail->indices, indices, count * 4);
    if (which != 0) {
        nail->anchor = object->anchors[1];
    } else {
        nail->anchor = object->anchors[0];
    }
    sceVu0UnitMatrix(nail->anchor);
    {
        float (*m)[4] = nail->anchor;
        m[3][0] = center[0];
        m[3][1] = center[1];
        m[3][2] = center[2];
    }
    rcfxParticleAddForce(object->particles, &nail->base);
}

void rcbgPSimAddDamp(R2ObjA8 *o, float f) {
    RcfxDamp *p = rcfxDampNew();

    p->damping = f;
    rcfxParticleAddForce(o->particles, &p->base);
}

extern char g_RcbgPSimAddGravityFmt[];
extern char g_RcbgPSimGravityChangeFmt[];

void rcbgPSimAddGravity(R2ObjA8 *o, float *g)
{
    RcfxGravity *p;
    Vec4 *dst;

    rcPrint(g_RcbgPSimAddGravityFmt, o, (double)g[0], (double)g[1], (double)g[2]);
    g[0] = 0.0f;
    g[1] = 1.0f;
    g[2] = -0.1f;
    g[3] = 0.0f;
    rcPrint(g_RcbgPSimGravityChangeFmt, (double)g[0], (double)g[1], (double)g[2]);
    p = rcfxGravityNew();
    dst = &p->acceleration;
    VU0_COPY_VEC_VF31(dst, g);
    rcfxParticleAddForce(o->particles, &p->base);
}

void rcbgPSimAddWind(R2ObjA8 *o, const Vec4 *direction, const Vec4 *variation, float windInterval) {
    RcfxWind *p = rcfxWindNew();

    rcfxWindSet(p, direction, variation, windInterval);
    rcfxParticleAddForce(o->particles, &p->base);
}void rcbgPSimProc(R2ObjA8 *o);
void rcbgPSimDraw(R2ObjA8 *o);
void rcbgPSimSetPos(void *p, int which, float *v);
void rcbgPSimGetPos(R2ObjA8 *o, int which, void *dst);
void rcbgPSimSetInitCnt(R2ObjA8 *o, int v);
void rcbgPSimSetReady(R2ObjA8 *o);

