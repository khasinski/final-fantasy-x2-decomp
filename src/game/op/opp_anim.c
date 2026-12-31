/* tu_323 0x2ac750-0x2ae320: low; ~opp (config/tu_map.tsv) */
/* Draw pass of the effect scripts. It goes through the draw list of a script pool and calls the draw function of each
 * slot. Here are the functions for a shape animation, two kinds of trail (one along the path of a slot, one like a
 * hanging rope that stops at the ground), a color flash, a haze that distorts the picture, and a list of shapes that
 * each run a small script. Called from op_effect_run.c for the resident pool, by overlays for theirs. */
#include "common.h"
#include "ffx/haze.h"
#include "ffx/gs_env.h"
#include "ffx/gs_psm.h"
#include "ffx/gs_values.h"
#include "opp_vu0.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_vector.h"
#include "ffx/op_sif_ext.h"
#include "opp_anim.h"

VU0_CHECK_OFFSET(ScriptSub, params[0].w, 0x3C);
VU0_CHECK_OFFSET(ScriptSub, params[1], 0x40);
VU0_CHECK_OFFSET(ScriptSub, pos, 0x90);
VU0_CHECK_OFFSET(ScriptThread, result.shape.color, 4);
VU0_CHECK_OFFSET(ScriptThread, workMatrix, 0x40);
VU0_CHECK_OFFSET(ScriptThread, modelMatrix, 0x80);
VU0_CHECK_OFFSET(ScriptThread, drawMatrix, 0xC0);
VU0_CHECK_OFFSET(ScriptThread, screenMatrix, 0x2C0);
VU0_CHECK_OFFSET(AnimWork, scale, 0xC);
VU0_CHECK_OFFSET(AnimWork, position, 0x10);
VU0_CHECK_OFFSET(AnimWork, velocity, 0x20);
VU0_CHECK_OFFSET(AnimWork, acceleration.parts.angle, 0x3C);

extern float g_OpCameraMatrix[];
extern float g_OpScreenMatrix[];

enum {
    OPP_ANIM_REPEAT = 0x80,
    OPP_SIXTEENTH_BITS = 0x3D800000, /* float 1/16 transferred directly to vf31 or vf27 */
    OPP_TRAIL_NO_GROUND = 10000
};

void opp_main(u16 id);


void op_rot_m(void *dst, void *src, void *angles);
void op_rot_m_z(Vec4 *dst, const Vec4 *src, float angle);
float MsGetChrGround(int id);
void op_apply_m_w1(Vec4 *dst, const Vec4 *matrix, const Vec4 *src);
void op_mul_m(void *product, void *left, void *right);
void op_xyz_scale(float *dst, const Vec4 *src, float scale);

void opp_anm(ScriptThread *th, OpusPool *pool);


/* Keep byte offsets separate where the index calculation is interleaved with VU setup. */
#define TRAIL_POINT_AT(base, offset) ((OpFifoPoint *)((u8 *)(base) + (offset)))

typedef struct {
    float scale;
    float scaleStep;
    u32 phase;
    u32 pad0C;
    union {
        u32 packed;
        float channels[4];
    } color;
    float colorStep[4];
} OppTrailDrawState;



/* DEBT(ORDER): empty asm statement that keeps the memory accesses around it in order */
#define TRAIL_MEM() __asm__("" : : : "memory")
void opp_anm_sippo(ScriptThread *th, OpusPool *pool);


/* A cell of the thread matrix whose second row counts the points that were clamped to the height limit. */
typedef union {
    float value;
    u32 count;
} TrailCell;

void opp_anm_yodare(ScriptThread *th, OpusPool *pool);


void *op_flash_ot(u8 *buffer, u32 color, u8 blend, u8 fix);

INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C3B48);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C4018);

void opp_flash(ScriptThread *th, OpusPool *pool)
{
    ScriptSub *sub = th->sub;
    int rgba;

    OPP_PACK_COLOR(rgba, sub);
    pool->packetCursor = op_flash_ot(pool->packetCursor, rgba, sub->scratch.ub[0], sub->scratch.ub[1]);
}

void op_packet_add_ot_model(OpChain10 *pkt, int qwc, int prio, int unused);

typedef struct OppHazeArgs {
    u16 otherBuffer, width, height;
} OppHazeArgs;

void opp_dtt(ScriptThread *th, OpusPool *pool);


extern OppAnimHandler g_OppAnimHandlerTable[];
extern float eff_sin_t[];
void opus_chara_root_m_get(void *dst, Chr *chr);
void opus_get_bone_matrix(void *dst, Chr *chr, int id);

/* Convert radius, height and angle into vf16. Leave 1/16 in vf31.x for
 * the caller to apply after adding the optional finish position. */
static inline void oppPolarPosition(ScriptThread *th, AnimWork *work)
{
    union { float value; u32 bits; } input;
    u32 angle; /* 4096 steps for one turn */
    float *table;
    float ratio;

    input.value = work->position.parts.xyz[2];
    angle = input.bits;
    VU0_FTOI0_INPLACE(angle);
    table = eff_sin_t;
    /* DEBT(FAKE): hides the table address so that only its `lui` half is shared with the reload below */
    __asm__("" : "+r"(table));
    angle &= 0xFFF;
    ratio = table[angle];
    th->drawMatrix[0][0] = ratio * work->position.parts.xyz[0];
    angle = (angle + 0x400) & 0xFFF;
    ratio = table[angle];
    th->drawMatrix[0][2] = ratio * work->position.parts.xyz[0];
    th->drawMatrix[0][1] = work->position.parts.xyz[1];
    OPP_ANM_LOAD_POLAR(th);
}

/* Run the commands from pc on until one of them yields; returns where to go on, 0 at the end. */
static inline u8 *oppAnmmRunCommand(ScriptThread *th, OpusPool *pool, u8 *pc, AnimWork *work)
{
    th->flags = *(u16 *)pc;
    pc = g_OppAnimHandlerTable[th->flags & 0xFF](th, pool, pc, work);
    if (th->yieldTicks == 0) {
        return oppAnmmRunCommand(th, pool, pc, work);
    }
    return pc;
}void opp_anmm(ScriptThread *th, OpusPool *pool);



typedef struct OppAnmBlk {
    u8 pad00[0x10];
    s32 tableOffset; /* from the start of this block to its table of ShapeAnimation addresses */
} OppAnmBlk;

u8 *opp_anmm_end(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work);
u8 *opp_anmm_wait(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work);
u8 *opp_anmm_jump(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C4720);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C49B0);
INCLUDE_RODATA("build/ee_asm/game/op/opp_anim/rodata", jtbl_00492DD0);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C5030);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C5040);
INCLUDE_ASM("build/ee_asm/game/op/opp_anim", func_002C5058);



u8 *opp_anmm_wait_random(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work)
{
    s32 random;

    OPP_RANDOM_BELOW_COUNT(random, th->flags >> 8);
    th->yieldTicks = random;
    return command + sizeof(u16);
}

u8 *opp_anmm_anm(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work)
{
    OppCmd16 *select = (OppCmd16 *)command;
    ScriptSub *sub = &pool->slots.subs[work->subIndex];
    OppAnmBlk *resource = pool->resources[sub->resourceIndex].animation;

    work->animation = DISC_PTR(ShapeAnimation, ((DISC_WORD(ShapeAnimation) *)(resource->tableOffset + (sptr)resource))[select->arg]);
    /* Start at frame -1 with one tick left. The first update draws frame zero. */
    work->control.word = 0xFF010000;
    work->control.state.flags = sub->flags.drawOffMask;
    work->scale.word = 0x100;
    work->position.parts.color.word = 0x80808080;
    work->velocity.parts.colorStep.word = 0;
    work->acceleration.parts.angle.word = 0;
    return command + sizeof(*select);
}

u8 *opp_anmm_f(ScriptThread *th, OpusPool *pool, u8 *command, AnimWork *work)
{
    if (!((s16)th->flags & OPUS_MODE_MASK)) {
        work->control.state.flags |= OPP_ANIM_REPEAT;
    }
    return command + sizeof(u16);
}

#ifndef FFX_PARTIAL_EE
#include "ffx/opus_commands.h"

OpusDrawHandler g_OppDrawHandlerTable[19] PAL_DATA("opp_draw") = {
    0, opp_anm, opp_md, 0,
    opp_flash, opp_weapon_shadow, opp_gline, opp_blur,
    opp_dbg, opp_anmm, opp_anm_sippo, opp_et_ovl,
    opp_dtt, opp_mdc, opp_mdc_parallel4, opp_mdc_point4,
    opp_md_point4, opp_anm_yodare, opp_mimic
};

OppAnimHandler g_OppAnimHandlerTable[26] PAL_DATA("opp_anim") = {
    opp_anmm_end, opp_anmm_wait, opp_anmm_jump, opp_anmm_wait_random,
    opp_anmm_v, opp_anmm_vran, opp_anmm_vr, opp_anmm_anm,
    opp_anmm_f, opp_anmm_scale, opp_anmm_scale_random, opp_anmm_rgba,
    opp_anmm_fin, opp_anmm_rgba2, opp_anmm_sloop, opp_anmm_jloop,
    opp_anmm_branch_random, opp_anmm_rgba3, opp_anmm_gw_lf, opp_anmm_seq,
    opp_anmm_fin_en_bone5, opp_anmm_fin_en_bone3x, opp_anmm_scale_cscale, opp_anmm_gw_bscale,
    opp_anmm_sword_attribute, opp_anmm_gw_wscale
};
#endif
