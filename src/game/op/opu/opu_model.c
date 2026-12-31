/* tu_321 0x2a43d8-0x2a6fe8: low; ~opu (config/tu_map.tsv) */
/* Commands of the effect scripts, called through the command table by opu_main_host in opus.c. They set the
 * matrix of a unit, place a unit on a bone of a character, or give the character the matrix of the unit. Others run
 * particle effects, play character motions and prepare models for drawing: effect models, copies of character models,
 * and models that break into flying triangles. The bone and matrix helpers also serve the drawing files. */
#include "common.h"
#include "ffx/opus_operand.h"
#include "ffx/model_draw.h"
#include "opu_vu0.h"
#include "../opp_vu0.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "ffx/globals.h"

VU0_CHECK_OFFSET(ScriptSub, params[1], 0x40);
VU0_CHECK_OFFSET(ScriptSub, pos, 0x90);
VU0_CHECK_OFFSET(ScriptThread, drawMatrix, 0xC0);

void op_unit_m_scale2(void *m, void *n);
void op_rt_m_6(void *m, void *n, void *a, void *b, int c);
void op_mul_m33(void *a, void *b, void *c);
void op_apply_m_w1(void *a, void *b, void *c);

typedef struct {
    u16 opcode;
    s16 xyz[3];
} OpuWorldScale;

/* Matrix of the unit from params[0] (angles) and its position, scale 1 or three operands / 256 (0x400). It is multiplied by the
 * matrix of the thread; 0x200: only the position is. 0x800: neither, with 0x200 all but the position. */
u16 *opu_world(ScriptThread *th, u16 *pc)
{
    const OpuWorldScale *cmd = (const OpuWorldScale *)pc;
    ScriptSub *sub;
    int order;

    sub = th->sub;

    if (th->flags & 0x400) {
        th->result.values[0][0] = cmd->xyz[0];
        th->result.values[0][1] = cmd->xyz[1];
        th->result.values[0][2] = cmd->xyz[2];
        th->result.values[0][0] *= 1.0f / 256.0f;
        th->result.values[0][1] *= 1.0f / 256.0f;
        th->result.values[0][2] *= 1.0f / 256.0f;
        pc += 4;
        op_unit_m_scale2(th, th);
    } else {
        op_unit_m_scale(th, 1.0f);
        pc += 1;
    }
    order = (th->flags & 0x7000) >> 12;
    sub->matrixFlags = order;
    op_rt_m_6(th, th, sub->params[0].xyz, sub->pos, order);
    if (!(th->flags & 0x800)) {
        if (!(th->flags & 0x200)) {
            op_mul_m(sub->data.localMatrix, th->localMatrix, th);
        } else {
            op_apply_m_w1(th->translation, th->localMatrix, th->translation);
            op_m_copy(sub->data.localMatrix, th);
        }
    } else {
        if (th->flags & 0x200) {
            float (*matrix)[4] = sub->data.localMatrix;
            op_mul_m33(matrix, th->localMatrix, th);
            MMI_COPY_VEC_V0_MEM(matrix[3], th->translation);
        } else {
            op_m_copy(sub->data.localMatrix, th);
        }
    }
    return pc;
}

void sceVu0CameraMatrix(void *dst, float *position, void *direction, s32 *up);
extern float g_OpuLocalEtcUpVec[];

u16 *opu_local_etc(ScriptThread *th, u16 *pc);


void opus_get_bone_matrix(void *dst, Chr *chr, int bone);
void opus_chara_root_m_get(void *dst, Chr *chr);
void opus_chara_matrix_jack(Chr *chr, float *matrix);
void op_rot_m(void *a, void *b, void *c);
void op_trans_m(void *a, void *b, void *c);

u16 *opu_matrix_etc(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B7578);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B76C0);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_004927B0);



/* Search the three execution lists in priority order, falling back to slot zero. */
void *opus_local_get(ScriptThread *th, ScriptSub *sub)
{
    s16 id = sub->control.local.id;
    IdList *slots = &th->pool.slots;
    s16 *list;
    int slot;

    if (id == 0) {
        return th->localMatrix;
    }
    if (id >= 0) {
search:
        list = slots->lists[1];
        for (slot = *list; slot >= 0; slot = *++list) {
            sub = &slots->subs[slot];
            if (sub->serial == id) {
                return sub->data.localMatrix;
            }
        }
        list = slots->lists[0];
        for (slot = *list; slot >= 0; slot = *++list) {
            sub = &slots->subs[slot];
            if (sub->serial == id) {
                return sub->data.localMatrix;
            }
        }
        list = slots->lists[2];
        for (slot = *list; slot >= 0; slot = *++list) {
            sub = &slots->subs[slot];
            if (sub->serial == id) {
                return sub->data.localMatrix;
            }
        }
        return slots->subs[0].data.localMatrix;
    }
    if (id == -0x100) {
        return sub->data.localMatrix;
    }
    if (id == -1) {
        sub = &slots->subs[sub->parentIndex];
        return sub->data.localMatrix;
    }
    if ((id & 0xFF00) == 0xFE00) {
        OpEffectStatus *effect = &owu_eff_status[sub->effectIndex];
        sub = effect->sub;
        id = (sub->serial & 0x7FF0) | (id & 0xF);
        goto search; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    for (; id < 0; id++) {
        sub = &slots->subs[sub->parentIndex];
    }
    return sub->data.localMatrix;
}

/* Projection to the screen with its centre at 2048, 2048 */
void opus_view_screen_matrix(void *matrix)
{
    sceVu0ViewScreenMatrix(matrix, 512.0f, 0.8f, 0.87285f, 2048.0f, 2048.0f, 1.0f, 16777215.0f, 1.0f, 65536.0f);
}

/* Draws the unit as a model of its effect file */
u16 *ope_md(ScriptThread *th, u16 *pc)
{
    int *model;
    ScriptSub *sub;

    sub = th->sub;
    model = op_oef2_a_get(th->pool.resources[sub->resourceIndex].effect, 4, pc[1]);
    sub->drawSelector = 2;
    sub->data.draw.playback.resource = model;
    sub->data.draw.flags = 0x80;
    sub->data.draw.mode.alphaBlend = 0x48;

    sub->scratch.ub[0] = ((s16)th->flags & 0xE000) >> 13;
    sub->scratch.ub[1] = ((u32)th->flags & 0xE00) >> 9;

    opus_draw_on(&th->pool.slots, th->slotIndex);
    return pc + 2;
}

void opus_md_tex0_reset_multi(Oef2Hdr *a, int lo, int hi, u64 arg);
extern int g_OpuMdEtcVnIndexDone;
extern float g_OpScreenMatrix[];
extern float g_OpCameraMatrix[];

u16 *opu_md_etc(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B7BF0);



void opus_md_tex0_reset_multi(Oef2Hdr *resource, int first, int last, u64 tex0)
{
    int i;
    int *model;

    for (i = first; i <= last; i++) {
        model = op_oef2_a_get(resource, 4, i);
        if (model != 0) {
            op_md_tex0_reset(model, tex0);
        }
    }
}u16 *ope_draw(ScriptThread *th, u16 *pc);
u16 *opu_part_init(ScriptThread *th, u16 *pc);
u16 *opu_part_run(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B7EA0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8270);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B83F8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8778);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8800);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B88A8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8A08);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8D90);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B8E40);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9190);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_004927F0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9560);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B95E0);



u16 *opu_part_kill(ScriptThread *th, u16 *pc)
{
    th->pool.callbacks->pool.releaseSub(th->sub);
    return pc + 1;
}u32 op_part_init_check(const HeapCfg *config);


int opus_motion_set(int id, int seq, int flag);
int MsEffectCheckMotion2(int chrid);
void Ch_MotionSetNextHokan(Chr *chr, int v);
void Ch_ClothReset2(Chr *chr);

u16 *opu_motion(ScriptThread *th, u16 *pc);


extern int g_OpuMotionIdTable[];

u16 *opu_motion_etc(ScriptThread *th, u16 *pc);


void op_rot_m(void *a, void *b, void *c);
void op_rt_m(void *a, void *b, void *c, void *d);
void opus_chara_matrix_jack_free(Chr *chr);
void opus_get_bone_matrix(void *dst, Chr *chr, int bone);
void opus_chara_matrix_jack(Chr *chr, float *matrix);
void opus_rt_m_chara(void *dst, int id, float scale, void *angles, void *position, int inBattle);

u16 *opu_matrix_chara(ScriptThread *th, u16 *pc);


float Ch_GetDataScale(Chr *chr);
int op_irandom_p(int n);
extern float eff_sin_t[];
extern u8 g_OpuVEnBoneAxisOrderTable[];

u16 *opu_v_en_bone(ScriptThread *th, u16 *pc);


int op_mdc_size_get(Chr *chr, int b, int c);
void *op_malloc(void *, int);
int opus_get_chr_status_index(Chr *, int, int);

u16 *opu_mdc(ScriptThread *th, u16 *pc);
u16 *opu_situation(ScriptThread *th, u16 *pc);
u16 *opu_matrix_bone(ScriptThread *th, u16 *pc);


float MsGetChrGround(int a);
enum {
    MDC_BREAK_BASE = 0x1B00000,
    MDC_BREAK_STRIDE = 0x100000,
    MDC_BREAK_SLOTS = 3,
    MDC_BREAK_MODEL = MDC_BREAK_BASE + MDC_BREAK_SLOTS * MDC_BREAK_STRIDE
};
void MsEffectWaitFlag(int a);

INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9988);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B99A0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B99D0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9A30);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_00492820);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9C20);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_00492850);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002B9D70);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_00492870);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BA000);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BA458);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_model/rodata", jtbl_004928D0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BAC78);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BB1A0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BB2F8);

/* Breaks the models of the character into triangles. 0: prepare one of three work areas, wait if all are in use. 0x1000: move and
 * draw them. 0x2000: give the area back. */
u16 *opu_mdc_break(ScriptThread *th, u16 *pc)
{
    OpusPool *pool = &th->pool;
    ScriptSub *sub = th->sub;
    Chr *chr = owu_chr_hd[sub->characterId];
    MdcBreakWork *work;
    int i;
    s8 bit;

    switch ((s16)th->flags & 0xF000) {
    case 0:
        {
            MdcBreakParams *params;
            void *center;

            opu_code_name_print(th, pc);
            bit = 1;
            for (i = 0; i < MDC_BREAK_SLOTS; i++) {
                if ((bit & pool->breakSlots) == 0) {
                    goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
                }
                bit <<= 1;
            }
            th->yieldTicks = 1;
            return pc;
        found:
            work = (MdcBreakWork *)(uptr)(MDC_BREAK_BASE + i * MDC_BREAK_STRIDE);
            pool->breakSlots |= bit;
            Ch_TextureSetImageBase(chr, -1, 0x3C00);
            center = th->workMatrix.values;
            Ch_TextureSetClutBase(chr, -1, 0x2EE0);
            op_mdc_all_make_delhide((MdcHdr *)MDC_BREAK_MODEL, chr, 0, pool->slots.workBuffer);
            op_mdc_mem_transfer_cue_free(chr);
            params = (MdcBreakParams *)((u8 *)pc + (s16)pc[1]);
            sub->scratch.breakWork = work;
            opus_rt_m_chara(th, sub->characterId, sub->params[0].w, sub->params[0].xyz, sub->pos, th->inBattle);
            pc += 2;
            opus_get_bone_vertex(center, chr, 0x8010);
            opus_mdc_break_make_VitaSafe((MdcHdr *)MDC_BREAK_MODEL, work, params, th, center, MsGetChrGround(sub->characterId));
        }
        break;
    case 0x1000:
        work = sub->scratch.breakWork;
        Ch_TextureLoadImage(chr, -1);
        pc += 1;
        Ch_TextureLoadClut(chr, -1);
        opus_mdc_break_calc_draw(work, sub, th->localMatrix, th->screenMatrix, th->updatesPaused);
        MsEffectWaitFlag(1);
        sub->flags.mode |= OPUS_GLOBAL_PACKET;
        break;
    case 0x2000:
        opu_code_name_print(th, pc);
        Ch_TextureSetImageBase(chr, -1, -1);
        Ch_TextureSetClutBase(chr, -1, -1);
        i = sub->scratch.w;
        i = (i - MDC_BREAK_BASE) / MDC_BREAK_STRIDE;
        bit = 1;
        while (i > 0) {
            bit <<= 1;
            i--;
        }
        bit = ~(u8)bit;
        pool->breakSlots &= bit;
        sub->flags.mode &= ~OPUS_GLOBAL_PACKET;
        if (pool->breakSlots == 0) {
            MsEffectWaitFlag(0);
        }
        pc += 1;
        break;
    }
    return pc;
}void opus_get_bone_matrix(void *dst, Chr *chr, int bone);


struct Chr;

void opus_get_bone_vertex(Vec4 *out, Chr *chr, int bone);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BB818);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BB8B8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BB930);



void opus_chara_root_m_get(void *dst, Chr *chr)
{
    float *own = Ch_GetOrgMatrix(chr);

    if (own != 0) {
        op_m_copy(dst, own);
    } else {
        Ch_GetRootGlobalMatrix(chr, dst);
    }
}

void opus_chara_matrix_jack(Chr *chr, float *matrix) {
    if (chr != 0) {
        Ch_SetOrgMatrix(chr, matrix);
        Ch_EnClip(chr, 0);
    }
}void opus_chara_matrix_jack_free(Chr *chr);


void op_rot_m(void *a, void *b, void *c);
void op_trans_m(void *a, void *b, void *c);
void op_rt_m(void *a, void *b, void *c, void *d);

INCLUDE_ASM("build/ee_asm/game/op/opu/opu_model", func_002BBB10);

/* Matrix with the size of the character, scale 256 is its own; angles and position may be 0 */
void opus_rt_m_chara(void *dst, int id, float scale, void *angles, void *position, int inBattle)
{
    Vec4 factors;
    Chr *chr = owu_chr_hd[id];

    if (inBattle != 0 && id < OP_BATTLE_HANDLES) {
        MsGetChrScale(id, &factors);
    } else {
        factors.x = Ch_GetScaleX(chr);
        factors.y = Ch_GetScaleY(chr);
        factors.z = Ch_GetScaleZ(chr);
    }
    op_xyz_scale((float *)&factors, (float *)&factors, Ch_GetDataScale(chr) * scale * 0.001f * (1.0f / 256.0f));
    op_unit_m_scale2(dst, &factors);
    if (angles != 0) {
        if (position != 0) {
            op_rt_m(dst, dst, angles, position);
            return;
        }
        op_rot_m(dst, dst, angles);
    }
    if (position != 0) {
        op_trans_m(dst, dst, position);
    }
}

#ifndef FFX_PARTIAL_EE
/* The bone command indexes three byte offsets in a four-byte row. */
u8 g_OpuVEnBoneAxisOrderTable[6 * 4] PAL_DATA("op_bone_axes") = {
    0, 1, 2, 0,   1, 0, 2, 0,   1, 2, 0, 0,
    0, 2, 1, 0,   2, 1, 0, 0,   2, 0, 1, 0
};
/* Script operands select the motion passed to MsEffectEndMotion. */
int g_OpuMotionIdTable[6] PAL_DATA("op_motion_ids") = { 1, 2, 0, 5, 4, 3 };
float g_OpuLocalEtcUpVec[4] PAL_DATA("op_camera_up") = { 0, 1, 0, 1 };
#endif
