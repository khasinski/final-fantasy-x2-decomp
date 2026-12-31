/* tu_319 0x2a0820-0x2a2220: medium; ~opu (config/tu_map.tsv) */
/* Commands of the effect scripts, called by opu_main_host in opus.c. They create script units, one per target
 * if wanted, and extra tasks in a unit; choose the motion type of a unit or move it along a spline; and start a shape
 * animation, a trail of shapes along its past positions, an animation list or a full-screen flash. The last group
 * sets the color of a unit and of the map with its background color, which can be restored. */
#include "common.h"
#include "ffx/opus_operand.h"
#include "ffx/op_trail.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_packed_resource.h"
#include "opu_vu0.h"

VU0_CHECK_OFFSET(ScriptSub, params, 0x30);
VU0_CHECK_OFFSET(AnimWork, finishArgs, 0x40);

ScriptSub *opus_osu_set(OpusPool *pool, ScriptSub *parent, u16 *pc, int list);
void func_002A08D0(void);
u16 *opu_unit(ScriptThread *th, u16 *pc);
u16 *opu_unit_en(ScriptThread *th, u16 *pc);


/* Script parameters are signed halfwords expanded into two float vectors. */
typedef struct {
    s16 xyz[3];
    s16 w;
} OpuPackedParameter;

typedef struct {
    u16 opcode;
    s16 table;
    s16 entry;
} OpuEffectStart;

typedef struct {
    u16 opcode;
    s16 serial;
    union {
        s16 jump;
        s16 fieldOffset;
    } operand;
} OpuSlotCommand;

typedef struct {
    u16 opcode;
    s16 slotOffset;
    u16 task;
    s16 jump;
} OpuTaskRedirect;

typedef struct {
    u16 opcode;
    u8 selector;
    u8 pad;
    OpusMotionOperands operands;
} OpuMotionCommand;

/* opu_unit, then both parameter vectors from the packed table at the second jump target */
u16 *opu_unit_ex(ScriptThread *th, u16 *pc)
{
    OpuPackedParameter *packed;
    ScriptSub *unit;

    if ((th->flags & 0xF00) == 0) {
        opu_unit(th, pc);
        packed = (OpuPackedParameter *)opusJumpAt(pc, 2);
        unit = th->result.unit;
        pc += 3;
        unit->params[0].xyz[0] = packed[0].xyz[0];
        unit->params[0].xyz[1] = packed[0].xyz[1];
        unit->params[0].xyz[2] = packed[0].xyz[2];
        unit->params[0].w = packed[0].w;
        unit->params[1].xyz[0] = packed[1].xyz[0];
        unit->params[1].xyz[1] = packed[1].xyz[1];
        unit->params[1].xyz[2] = packed[1].xyz[2];
        unit->params[1].w = packed[1].w;
    }
    return pc;
}

/* Starts a task of this unit at the jump target, in the task slot of the flags. 0 takes the first free slot from 1 on. */
u16 *opu_task(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    u32 secondPass = (u32)((s16)th->flags & 0x8000) << 16;
    u8 task = (th->flags & 0x3000) >> 12;

    if (task == 0) {
        for (task = 1; task < OPUS_TASK_COUNT; task++) {
            if (sub->tasks[task] == 0) {
                goto found; /* DEBT(GOTO): free slot shares the store with the explicit-slot path */
            }
        }
    } else {
found:
        sub->tasks[task] = (u16 *)((sptr)opusJumpAt(pc, 1) | secondPass);
        sub->waitTicks[task] = 0;
    }
    return pc + 2;
}

/* Stops one task, or with 0 all tasks but the first */
u16 *opu_task_off(ScriptThread *th, u16 *pc) {
    u16 task = th->flags >> 12;
    ScriptSub *sub = th->sub;

    if (task == 0) {
        sub->tasks[3] = 0;
        sub->tasks[2] = 0;
        sub->tasks[1] = 0;
    } else {
        sub->tasks[task] = 0;
    }
    return pc + 1;
}u16 *opu_et_eff(ScriptThread *th, u16 *pc);
u16 *opu_unit_etc(ScriptThread *th, u16 *pc);
u16 *ope_fin(ScriptThread *th, u16 *pc);


void op_vector_m_to(float *a, void *b, void *c);

typedef struct {
    u16 opcode;
    s16 count;
    s16 serialsOffset;
    s16 mode;
} OpuSplineBuild;

typedef struct {
    u16 opcode;
    s16 source;
    s16 scale;
} OpuSplineSample;

u16 *opu_spl(ScriptThread *th, u16 *pc);
u16 *ope_anm(ScriptThread *th, u16 *pc);
u16 *opu_anm_etc(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B28F8);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_00492640);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B2AB0);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_00492660);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B2D80);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_00492690);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B2E88);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_004926C0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B32F8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B3668);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B3778);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_004926E0);



u16 *opu_otz(ScriptThread *th, u16 *pc) {
    ScriptSub *sub = th->sub;
    s16 value = pc[1];

    if (th->flags & 0x1000) {
        sub->data.draw.params.half[0] = value;
    } else {
        sub->data.draw.params.half[1] = value;
    }
    return pc + 2;
}u16 *opu_alpha(ScriptThread *th, u16 *pc);


void ope_flash_final(void *slot, void *command);

u16 *ope_flash(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B38D8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B38F0);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_00492700);



void ope_flash_final(void *slot, void *command)
{
    ScriptSub *sub = slot;
    u8 *params = command;
    u32 rgba;
    u32 fix;
    u32 color;
    OPU_PACK_COLOR(rgba, sub);
    fix = params[3];
    MIPS_COPY_REG(color, rgba);
    op_flash_path3(color, params[2], fix);
}

/* Draws a shape animation as a trail along the last positions (0: opp_anm_sippo, 0x1000: opp_anm_yodare with a second set
 * of points). Behind the points stands a table with the packet of the animation for each tick. */
u16 *ope_anm_sippo(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    ShapeAnimation *animation = op_oef2_a_get(th->pool.resources[sub->resourceIndex].effect, 4, pc[1]);
    int i;
    int count;
    int copySize;
    int fifoSize;
    u8 *cursor;

    opus_draw_on(&th->pool.slots, th->slotIndex);
    sub->data.draw.flags = OPP_SHAPE_DEFAULT_FLAGS;
    sub->data.draw.mode.alphaBlend = 0x48;
    sub->data.draw.params.word = 0;
    sub->data.draw.playback.yodare.count = 0;

    {
        ShapeFrame *frame = animation->frames;
        ShapeFrame *frames = frame;
        int ticks = 0;
        int tableSize;

        for (i = 0; i < animation->packetCount; i++) {
            ticks += frame->duration;
            frame++;
        }
        ticks /= 256;
        sub->data.draw.playback.yodare.count = ticks;
        tableSize = (ticks * (int)sizeof(OpShapePacket *) + 0xF) & 0x7FFFFFF0;
        count = (s16)pc[2];
        copySize = count * (int)sizeof(OpFifoPoint);
        fifoSize = copySize + sizeof(OpPointFifo);
        if ((th->flags & 0x1000) == 0) {
            copySize = 0;
        }
        sub->work.fifo = op_malloc(th->pool.heap, fifoSize + tableSize + copySize);
        op_mfifo_init(sub->work.fifo, 0, OP_FIFO_TRACK_DISTANCE | 1, count);
        {
            u8 *base = sub->work.bytes;
            frame = frames;
            i = 0;
            cursor = (base + fifoSize) + copySize;
            sub->data.draw.playback.yodare.packets = (OpShapePacket **)cursor;
            for (; i < animation->packetCount; i++) {
                OpShapePacket *packet = shapePacketAt(animation, frame->offset);
                int tick;
                for (tick = 0; tick < frame->duration; tick += 0x100) {
                    *(OpShapePacket **)cursor = packet;
                    cursor += sizeof(OpShapePacket *);
                }
                frame++;
            }
        }
    }

    switch (th->flags & 0xF000) {
    case 0x0000:
        sub->drawSelector = 10;
        pc += 3;
        break;
    case 0x1000: {
        u8 *base;
        sub->drawSelector = 17;
        op_mfifo_reset_data(sub->work.fifo, sub->pos, 0);
        base = sub->work.bytes;
        cursor = base + fifoSize;
        for (i = 0; i < count; i++) {
            *(u_long128 *)cursor = *(u_long128 *)sub->pos;
            cursor += sizeof(u_long128);
        }
        sub->scratch.operands[0] = pc[3];
        sub->scratch.operands[1] = pc[4];
#if !(defined(FFX_TARGET_JP) || defined(FFX_TARGET_OPM) || defined(FFX_TARGET_EUDEMO) || defined(FFX_TARGET_EUBETA))
        if (owu_chr_drawoff_back[sub->characterId] & sub->flags.drawOffMask) {
            sub->flags.events |= 1;
        }
#endif
        pc += 5;
        break;
    }
    }
    return pc;
}

/* 0: make a list of small animations for this unit. 0x1000 and 0x2000: start one in the list of this or another unit. */
u16 *ope_anmm(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    ScriptSub *origin = sub;
    OppAnimList *list;
    AnimWork *entry HOST_ONLY(= 0);
    s32 step;

    switch (th->flags & 0x7000) {
    case 0x0000: {
        u16 count;

        sub->drawSelector = OPUS_ANIM_LIST_DRAW;
        count = pc[1];
        {
            OppAnimList *created = op_malloc(th->pool.heap, count * sizeof(AnimWork) + sizeof(OppAnimList) + sizeof(AnimWork));
            sub->work.animations = created;
            list = created;
        }
        list->count = count;
        entry = list->entries;
        list->writeCursor = 0;
        list->drawParams.half[0] = sub->data.draw.params.half[0];
        list->drawParams.half[1] = sub->data.draw.params.half[1];
        list->color.word = sub->data.draw.color.word;
        sub->scratch.animations = list;
        while (count != 0) {
            entry->pc = 0;
            count--;
            entry++;
        }
        opus_draw_on(&th->pool.slots, th->slotIndex);
        pc += 2;
        break;
    }
    case 0x1000:
        step = 4;
    common:
        if (th->updatesPaused == 0) {
            if (sub->drawSelector == OPUS_ANIM_LIST_DRAW) {
                u16 cursor;
                u16 capacity;
                u32 nextCursor;
                u32 index;
                uptr value;
                u_long128 lanes;

                list = sub->scratch.animations;
                cursor = list->writeCursor;
                capacity = list->count;
                nextCursor = cursor + 1;
                index = cursor % capacity;

                list->writeCursor = nextCursor;
                entry = &list->entries[index];
                OPU_CLEAR_ANIM_HEAD(entry);
                value = (s16)pc[1];
                entry->control.state.commandDelay = 1;
                entry->animation = 0;
                entry->pc = (u8 *)pc + value;
                OPU_CLEAR_ANIM_TAIL(entry);
                /* slot number of the source unit: a ScriptSub has 0x100 bytes on the EE, and retail shifts */
                value = (uptr)th->pool.slots.subs;
                value = (uptr)origin - value;
                EE_ONLY(value >>= 8;)
                HOST_ONLY(value /= sizeof(ScriptSub);)
                entry->subIndex = value;
                /* the unions keep these copies behind the store of subIndex */
                lanes = ((OppAnimVelocity *)&origin->velocity[1])->quad;
                entry->velocity.quad = lanes;
                lanes = ((OppAnimAcceleration *)&origin->acceleration[1])->quad;
                entry->acceleration.quad = lanes;
                value = (s16)th->flags;
                value &= 0x8000;
                if (value) {
                    op_xyz_scale(entry->position.parts.xyz, origin->pos, 16.0f);
                } else {
                    entry->position.quad = OPUS_PARAM_QUAD(origin->params[1]);
                }
            }
            /* Bug of the original: the store is unconditional, so entry may be unset here
             * (when the target does not have draw selector 9). */
            HOST_ONLY(if (entry != 0))
            entry->acceleration.parts.angle.word = 0;
        }
        pc = (u16 *)((u8 *)pc + step);
        break;
    case 0x2000:
        sub = opus_no_get(&th->pool, sub, (s16)pc[2]);
        step = 6;
        goto common; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    return pc;
}u16 *opu_rgba(ScriptThread *th, u16 *pc);


void yiSetRenderParam(int v);
void yiSetPaletteHsv(float a, float b, float c, float d);
void yiSetPaletteMulAdd(float a, float b, float c, float d, float e, float f);
void YiRenderStatus_clearBit8(void);
void yiApplyPaletteMulAdd(const float *mul, const float *add);
void yiSetPaletteHsvInt(int h, int s, int v, int a);
void opus_map_rgba_free(void);
void opus_map_back_color_restore(void);
void opus_map_back_color_set(const float *rgba);

u16 *opu_rgba_map(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B3F10);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_unit/rodata", jtbl_00492720);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_unit", func_002B4160);



void opus_map_rgba_free(void)
{
    float white[8]; /* DEBT(PADDING): only the first 4 floats are used, 32 bytes needed for the frame */

    white[0] = white[1] = white[2] = white[3] = 1.0f;
    yiRenderDisable(4);
    yiSetColorScale(white);
    opus_map_back_color_restore();
}

void opus_map_back_color_restore(void) {
    if (g_OpSysFlags.hasSavedBackColor) {
        yiSetBackColor(g_OpSysFlags.savedBackColor);
        g_OpSysFlags.hasSavedBackColor = 0;
    }
}

void opus_map_back_color_set(const float *rgba) {
    s32 color[4];
    if (g_OpSysFlags.hasSavedBackColor == 0) {
        g_OpSysFlags.hasSavedBackColor = 1;
        yiGetBackColor(g_OpSysFlags.savedBackColor);
    }
    color[0] = (s32)rgba[0];
    color[1] = (s32)rgba[1];
    color[2] = (s32)rgba[2];
    color[3] = (s32)rgba[3];
    yiSetBackColor(color);
}
