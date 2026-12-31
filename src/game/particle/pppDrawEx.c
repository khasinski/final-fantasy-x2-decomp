/* tu_311 0x28d740-0x28fdd8: low; unk_28D740 (config/tu_map.tsv) */
/* Extended versions of the particle draw callbacks in pppDraw.c. One group builds the matrices, some with an
 * extra matrix that moves only the depth. The next draws models with more flags, a scrolling texture, or a palette
 * that fades between two colors. The last draws animated 2D shapes, one per object or as a trail of copies along the
 * recorded path. Called by the particle runner through the program tables of the effects. */
#include "common.h"
#include "ffx/model_draw.h"
#include "vu0.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
void pppKeTkFadeCon(ScriptWork *base, T6_PrEnt *ctx);


void pppKeDMatDraw(ScriptWork *base, PropertyEvent *msg, T6_PrEnt *ctx)
{
    ParticleModelMatrix *dst = SLOT_WORK(ParticleModelMatrix, base, ctx, 1);

    sceVu0MulMatrix(base->screenMatrix, g_pppWorldViewMatrix, base->matrix);
    sceVu0CopyMatrix(dst, base->screenMatrix);
    sceVu0MulMatrix(base->screenMatrix, g_pppScreenMatrix, base->screenMatrix);
}void pppKeDMatFrDraw(ScriptWork *base, PropertyEvent *msg, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_0028F8F8);



void pppKeMatPht(ScriptWork *base, PropertyEvent *msg, T6_PrEnt *ctx)
{
    Vec4 *pos = SLOT_WORK(Vec4, base, ctx, 0);
    s32 *rot = SLOT_WORK(s32, base, ctx, 1);
    Vec4 *scl = SLOT_WORK(Vec4, base, ctx, 2);
    ParticleModelMatrix *m = SLOT_WORK(ParticleModelMatrix, base, ctx, 3);
    Vec4 *r1;
    Vec4 *r2;

    pppGetRotMatrixZYX(m, rot);
    VU0_SCALE_XYZ_BITS_INPLACE(m, scl->x);
    r1 = &m->basis[1];
    VU0_SCALE_XYZ_BITS_INPLACE(r1, scl->y);
    r2 = &m->basis[2];
    VU0_SCALE_XYZ_BITS_INPLACE(r2, scl->z);
    m->x = pos->x;
    m->y = pos->y;
    m->z = pos->z;
    sceVu0UnitMatrix(base->matrix);
    base->matrix[0].x = scl->x;
    base->matrix[1].y = scl->y;
    base->matrix[2].z = scl->z;
    sceVu0CopyVector(&base->position.vector, &m->x);
}void pppKeDMatPhtDraw(ScriptWork *base, PropertyEvent *msg, T6_PrEnt *ctx);
void pppKeDMatPhtFrDraw(ScriptWork *base, PropertyEvent *msg, T6_PrEnt *ctx);
void pppDrawMdl2Draw(ScriptWork *base, ParticleModelKey *param, T6_PrEnt *ctx);
void pppDrawMdlSemi2Draw(ScriptWork *base, ParticleAlphaBlendKey *param, T6_PrEnt *ctx);
void pppDrawMdlTs2Con(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlTs2Draw(ScriptWork *base, const ParticleUvKey *param, T6_PrEnt *ctx);


/* Moves a sprite toward the viewer or away from it: the offset is added in the view, after the view matrix, or in the
 * world. */
enum { OFFSET_LOCAL, OFFSET_VIEW, OFFSET_WORLD };

typedef struct ParticleOffsetKey {
    u8 pad0[0x10];
    Vec4 offset;
    Vec4 scale;
    u8 space;                   /* OFFSET_* */
} ParticleOffsetKey;

INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_0028FAB8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_0028FB80);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_0028FCA0);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_0028FE50);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00290000);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00290030);

void pppKeZCrctDraw(ScriptWork *base, ParticleOffsetKey *key, T6_PrEnt *ctx)
{
    Vec4 mat[4];
    s32 matrixSlot = PROPERTY_SLOTS(ctx)[0];
    Vec4 *scale = &key->scale;
    T6_ColMgr *mng = ppvMng;
    Vec4 *basis;
    u8 *dst = base->data + matrixSlot;

    basis = base->matrix;
    vu0_scale_basis_vf9(mat, basis, scale);
    *(u_long128 *)&mat[3] = *(u_long128 *)&base->position.vector;

    switch (key->space) {
    case OFFSET_LOCAL:
        {
            Vec4 *m3 = &mat[3];
            VU0_ADD_XYZW_VF10_INPLACE(m3, &key->offset);
            VU0_ABM_MUL_MATRIX_SRC_FIRST(mat, g_pppWorldViewMatrix, mat);
        }
        break;
    case OFFSET_VIEW:
        {
            Vec4 *offset;
            Vec4 *m3;
            VU0_ABM_MUL_MATRIX_SRC_FIRST(mat, g_pppWorldViewMatrix, mat);
            offset = &key->offset;
            m3 = &mat[3];
            VU0_ADD_XYZW_VF10_INPLACE(m3, offset);
        }
        break;
    case OFFSET_WORLD:
        {
            Vec4 *offset;
            Vec4 *m3;
            VU0_ABM_MUL_MATRIX_SRC_FIRST(mat, g_pppWorldMatrix, mat);
            offset = &key->offset;
            m3 = &mat[3];
            VU0_MUL_ADD_XYZ_VF10(m3, offset, mng->pose.scale);
            VU0_ABM_MUL_MATRIX_SRC_FIRST(mat, g_pppCameraMatrix, mat);
        }
        break;
    }

    VU0_ABM_MUL_MATRIX_SRC_FIRST(dst, g_pppScreenMatrix, mat);
}

void pppKeZCrctShpDraw(ScriptWork *base, ParticleOffsetKey *key, T6_PrEnt *ctx)
{
    Vec4 mat[4];
    Vec4 v;
    s32 matrixSlot = PROPERTY_SLOTS(ctx)[0];
    Vec4 *basis = base->matrix;
    float *managerScale = ppvMng->pose.scale;
    u8 *dst = base->data + matrixSlot;
    Vec4 *moved;
    Vec4 *position;
    Vec4 *scale;

    vu0_scale_basis_vf9(mat, basis, managerScale);

    moved = &v;
    scale = &key->scale;
    position = &base->position.vector;
    vu0_mul_xyz_vf10(moved, position, scale);

    switch (key->space) {
    case OFFSET_LOCAL:
        VU0_ADD_XYZW_VF10(moved, moved, &key->offset);
        VU0_ABM_APPLY_POINT_SRC_FIRST(&mat[3], g_pppWorldViewMatrix, moved);
        break;
    case OFFSET_VIEW:
        VU0_ABM_APPLY_POINT_SRC_FIRST(&mat[3], g_pppWorldViewMatrix, moved);
        VU0_ADD_XYZW_VF10(&mat[3], &mat[3], &key->offset);
        break;
    case OFFSET_WORLD:
        VU0_ABM_APPLY_POINT_SRC_FIRST(&mat[3], g_pppWorldMatrix, moved);
        VU0_MUL_ADD_XYZ_VF10(&mat[3], &key->offset, managerScale);
        break;
    }

    VU0_ABM_MUL_MATRIX_SRC_FIRST(dst, g_pppScreenMatrix, mat);
}void pppDrawMdl3Draw(ScriptWork *base, ParticleModelKey *param, T6_PrEnt *ctx);
void pppDrawMdlSemi3Draw(ScriptWork *base, ParticleAlphaBlendKey *param, T6_PrEnt *ctx);
void pppDrawMdlTs3Con(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawMdlTs3Draw(ScriptWork *base, const ParticleUvKey *param, T6_PrEnt *ctx);


#undef PARTICLE_MODEL_FLAGS

void pppKeMdlTfd3Draw(ScriptWork *base, PppTexFadeParam *key, T6_PrEnt *ctx);
void pppKeMdlTfd3Con(ScriptWork *base, T6_PrEnt *ctx);
void pppKeMdlTfdUv3Draw(ScriptWork *base, PppTexFadeUvParam *key, T6_PrEnt *ctx);
void pppKeMdlTfdUv3Con(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawShapeXCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawShapeX(T6_PrCls *cls, T6_PrDef *def, T6_PrEnt *ctx, s32 index);
void pppKeShpTailX(ScriptWork *base, PropertyEvent *ev, T6_PrEnt *ctx);
void pppKeShpTailXDraw(ScriptWork *base, ParticleTrailKey *ev, T6_PrEnt *ctx);
void pppKeShpTailXCon(ScriptWork *base, T6_PrEnt *ctx);


INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_002907F8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00290A80);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00290CC8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00290CF8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291010);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291220);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291240);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_002914F0);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291530);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291550);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291798);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_002917B8);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291A00);
INCLUDE_ASM("build/ee_asm/game/particle/pppDrawEx", func_00291AE0);
