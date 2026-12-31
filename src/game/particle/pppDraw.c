/* tu_293 0x26cce0-0x26dad8: low; unk_26CCE0 (config/tu_map.tsv) */
/* Matrix and draw callbacks of particle objects, called by the particle runner in pppMain.c through the program
 * tables of the effects. The matrix part builds the object matrix from position and scale, can multiply it by the
 * scale that the RCEF code sets, and turns it into a screen matrix. The draw part draws a model, a model with a
 * scrolling texture, or an animated 2D shape in the color of the object. */
#include "common.h"
#include "ffx/model_draw.h"
#include "vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"

void func_0026CCE0(void);


void pppMatrixScl(ScriptWork *base, int a, T6_PrEnt *ctx)
{
    R6Vec3 *trans = SLOT_WORK(R6Vec3, base, ctx, 0);
    R6Vec3 *scale = SLOT_WORK(R6Vec3, base, ctx, 1);

    sceVu0UnitMatrix(base->matrix);
    base->matrix[0].x = scale->x;
    base->matrix[1].y = scale->y;
    base->matrix[2].z = scale->z;
    base->position.vector.x = trans->x;
    base->position.vector.y = trans->y;
    base->position.vector.z = trans->z;
}

typedef struct ParentTransformKey {
    s32 frameTime;
    u32 classIndex;
} ParentTransformKey;

void pppMatrixParentLoc(ScriptWork *base, ParentTransformKey *key) {
    Vec4 *v;
    Vec4 *m;

    if (key->classIndex != SCRIPT_CLASS_NONE) {
        v = &base->position.vector;
        m = base->user->matrix;
        VU0_ABM_APPLY_POINT(v, m, v);
    }
}

void pppMatrixLoc(ScriptWork *o, PropertyEvent *unused, T6_PrEnt *ctx) {
    R6Vec3 *w = SLOT_WORK(R6Vec3, o, ctx, 0);

    sceVu0UnitMatrix(o->matrix);
    o->position.vector.x = w->x;
    o->position.vector.y = w->y;
    o->position.vector.z = w->z;
}

typedef struct ParticleScaleKey {
    s32 frameTime;
    float factor, limit;
} ParticleScaleKey;

void pppChrSclXYZMatrix(ScriptWork *o, ParticleScaleKey *k)
{
    float m[4][4];

    sceVu0UnitMatrix(m);
    m[0][0] = g_pppChrScale.x + g_pppChrScale.x * k->factor;
    if (k->limit < m[0][0]) {
        m[0][0] = k->limit;
    }
    m[2][2] = m[0][0];
    m[1][1] = g_pppChrScale.y + g_pppChrScale.y * k->factor;
    if (k->limit < m[1][1]) {
        m[1][1] = k->limit;
    }
    sceVu0MulMatrix(o->matrix, m, o->matrix);
}

void pppChrSclXZMatrix(ScriptWork *o, ParticleScaleKey *k)
{
    float m[4][4];

    sceVu0UnitMatrix(m);
    m[0][0] = g_pppChrScale.x + g_pppChrScale.x * k->factor;
    if (k->limit < m[0][0]) {
        m[0][0] = k->limit;
    }
    m[2][2] = m[0][0];
    sceVu0MulMatrix(o->matrix, m, o->matrix);
}

extern float g_pppChrScaleY;

void pppChrSclYMatrix(ScriptWork *o, ParticleScaleKey *k)
{
    float m[4][4];

    sceVu0UnitMatrix(m);
    m[1][1] = g_pppChrScaleY + g_pppChrScaleY * k->factor;
    if (k->limit < m[1][1]) {
        m[1][1] = k->limit;
    }
    sceVu0MulMatrix(o->matrix, m, o->matrix);
}

void pppChrYSclXYZMatrix(ScriptWork *o, ParticleScaleKey *k)
{
    float m[4][4];

    sceVu0UnitMatrix(m);
    m[1][1] = g_pppChrScaleY + g_pppChrScaleY * k->factor;
    if (k->limit < m[1][1]) {
        m[1][1] = k->limit;
    }
    m[0][0] = m[1][1] = m[2][2];
    sceVu0MulMatrix(o->matrix, m, o->matrix);
}

void pppChrXSclXYZMatrix(ScriptWork *o, ParticleScaleKey *k)
{
    float m[4][4];

    sceVu0UnitMatrix(m);
    m[0][0] = g_pppChrScale.x + g_pppChrScale.x * k->factor;
    if (k->limit < m[0][0]) {
        m[0][0] = k->limit;
    }
    m[1][1] = m[2][2] = m[0][0];
    sceVu0MulMatrix(o->matrix, m, o->matrix);
}void pppDrawMatrix(ScriptWork *p);
void pppDrawMatrixFront(ScriptWork *o);


extern void sceVu0MulVector(void *dst, void *a, void *b);

void pppDrawMatrixNoRot(ScriptWork *o);


extern char g_pppWoodViewMatrixRow1[];
extern void sceVu0OuterProduct(void *d, void *a, void *b);

INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026E7C0);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026E8A0);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026E938);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026E9D0);

void pppDrawMatrixWoodSta(void) {
    float b[4];
    float a[4];
    float c[4];
    Vec4 *base = g_pppWorldViewMatrix;
    u_long128 *o;
    u_long128 *q;

    a[3] = 0;
    a[0] = base[1].x;
    a[1] = base[1].y;
    a[2] = base[1].z;
    sceVu0Normalize(a, a);
    o = (u_long128 *)g_pppWoodViewMatrixRow1;
    *o = *(u_long128 *)a;
    b[0] = a[1];
    b[1] = -a[0];
    b[2] = 0;
    b[3] = 0;
    sceVu0Normalize(b, b);
    q = o - 1;
    q[0] = *(u_long128 *)b;
    sceVu0OuterProduct(c, b, a);
    sceVu0Normalize(c, c);
    q[3] = *(u_long128 *)&g_pppWorldViewMatrix[3];
    q[2] = *(u_long128 *)c;
    sceVu0MulMatrix(g_pppWoodScreenMatrix, g_pppScreenMatrix, q);
}

typedef union ScriptWorkRows {
    ScriptWork script;
    u_long128 rows[sizeof(ScriptWork) / sizeof(u_long128)];
} ScriptWorkRows;

INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026EB98);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026EC38);

void pppDrawMatrixWood(ScriptWorkRows *storage)
{
    ScriptWork *work = &storage->script;
    T6_ColMgr *manager = ppvMng;
    float (*output)[4] = work->screenMatrix;

    sceVu0ScaleVector(output, &work->matrix[0], manager->pose.scale[0]);
    sceVu0ScaleVector(work->screenMatrix[1], &work->matrix[1], manager->pose.scale[1]);
    sceVu0ScaleVector(work->screenMatrix[2], &work->matrix[2], manager->pose.scale[2]);
    storage->rows[offsetof(ScriptWork, screenMatrix[3]) / sizeof(u_long128)] =
        storage->rows[offsetof(ScriptWork, position) / sizeof(u_long128)];
    sceVu0MulMatrix(output, g_pppWoodScreenMatrix, output);
    sceVu0ApplyMatrix(work->screenMatrix[3], g_pppWorldScreenMatrix, &work->position.vector);
}void pppDrawMdlDraw(ScriptWork *base, ParticleModelKey *param, T6_PrEnt *ctx);
void pppDrawMdlSemiDraw(ScriptWork *base, ParticleAlphaBlendKey *param, T6_PrEnt *ctx);
void pppDrawMdlTsCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlTsDraw(ScriptWork *base, const ParticleModelUv *param, T6_PrEnt *ctx);
void pppDrawShapeCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawShape0(ScriptWork *base, ParticleShapeKey *key, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026EDD0);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026EF28);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026F068);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026F098);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026F2B8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDraw", func_0026F2D8);




void pppDrawShape(T6_PrCls *cls, T6_PrDef *def, T6_PrEnt *ctx, int index)
{
    ScriptWork *object;
    int count;
    ParticleShapeKey **slot;
    ParticleShapeKey *key;
    ParticleShapeKey *next;

    object = cls->first;
    switch (def->skipAfterFrame) {
    case 0:
        count = cls->count;
        do {
            slot = PARTICLE_SHAPE_EVENT_SLOT(object, def, index);
            key = *slot;
            next = (ParticleShapeKey *)((u8 *)key + ctx->eventSize);
            if (next->triggerTime == object->frameTime) {
                key = next;
                *slot = key;
            }
            pppDrawShape0(object, key, ctx);
            count--;
            object = object->next;
        } while (count != 0);
        break;
    }
}
