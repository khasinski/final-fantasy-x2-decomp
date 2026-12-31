/* tu_317 0x29a8a8-0x29dc40: low; ~opu (config/tu_map.tsv) */
/* Commands of the effect scripts that opu_main_host in opus.c runs: jumps on many battle and field conditions,
 * calls and loops, choice of the target character, visibility, camera, damage, and signals to battle and event code.
 * Before them comes the debug mode for effects: it loads test files and lets the pad restart, pause and move effects
 * and steer a camera. Between the two are a few helpers called by the battle code and the effect overlays. */
#include "common.h"
#include "ffx/op_debug.h"
#include "ffx/gs_regs.h"
#include "ffx/opus_operand.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "opu_vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/op_trail.h"
#include "ffx/op_pad.h"

int op_file_read(const char *path, void *buffer);

void opu_test_data_read(int unusedMode);


void func_206A6B0(void);
void func_2069D88(void);
void op_oef2_tex_clut_ovl_clear(u32 mask);
void op_vram_clear(s32, s32);
int opus_chr_handle_count(void);
void opd_camera_change(int on);
double sqrt(double a);
double fptodp(float a);
extern u32 g_OpPad1State;
extern float g_OpuDebugCamDist;
extern float g_OpuDebugCamHeight;
extern s32 g_OpuDebugCamAngle;
extern Vec4 g_OpuDebugCamPos;
extern Vec4 g_OpuDebugCamDir;

/* g_OpRuntimeState as opu_debug_check uses it (OpRuntimeState names only a part, some members with another type).
   The names are guessed from the use in this function. */
typedef struct {
    u8 paused;           /* OpRuntimeState.pauseMasks: switched by a button, */
    s8 pauseHeld;        /* 0 while the button for single frames is pressed; the pause needs both */
    u8 pad2[4];
    s16 slotRow;         /* slot chosen in the list below */
    u16 slotList;        /* 0 or 1, index of slots.lists */
    u16 runFrames16;     /* frames without pause since the restart */
    u8 bC;               /* switched by a button, not read here */
    u8 padD;
    s8 debugCamera;
    u8 padF;
    s8 mirror;
    u8 pad11[4];
    s8 mode15;
    u8 pad16[2];
    s32 cameraHandle;
    u8 pad1C[0x18];
    s32 startArg;        /* passed to effect.start */
    u8 pad38[6];
    s8 targetIndex;      /* character the debug camera looks at */
    s8 debugControls;    /* the pad controls the effects, the debug menu is off */
    s32 runFrames;
    u8 pad44;
    s8 targetDrawIndex;
} OpDbg;
#define DBG (*(OpDbg *)&g_OpRuntimeState)

static inline u32 opuPadRepeated(u32 *pad, u32 mask)
{
    return pad[OP_PAD_REPEATED] & mask;
}void opu_debug_check(void);

#undef DBG

/* Number of characters that exist, in the field without the handles of the battle */
int opus_chr_handle_count(void) {
    int first = MsBattleGetStatus() ? 0 : OP_BATTLE_HANDLES;
    Chr **handles = owu_chr_hd + first;
    int count = 0;
    int i;

    for (i = 0; i < OP_EXTRA_HANDLES; i++) {
        if (handles[i] != 0) {
            count++;
        }
    }
    return count;
}

/* The character with that number among those that exist, else the first one */
Chr *opd_target_handle_by_index(int index)
{
    int first;
    int i;
    int seen;

    if (MsBattleGetStatus() != 0) {
        first = 0;
    } else {
        first = OP_BATTLE_HANDLES;
    }
    seen = 0;

    for (i = 0; i < OP_EXTRA_HANDLES; i++) {
        if (owu_chr_hd[first + i] != 0) {
            if (seen == index) {
                goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            seen++;
        }
    }
    for (i = 0; i < OP_EXTRA_HANDLES; i++) {
        if (owu_chr_hd[first + i] != 0) {
            goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
    }
    return 0;
found:
    return owu_chr_hd[first + i];
}

u16 opus_chr_draw_index_nth(int index) {
    Chr *chr = opd_target_handle_by_index(index);
    int status;

    if (chr == 0) {
        return 0;
    }
    status = opus_get_chr_status_index(chr, 0, 0);
    if (status < 0) {
        return 0;
    }
    return owu_chr_status[status].characterIndex;
}void func_0029B6D8(void);


extern int g_OpRuntimeCameraHandle;
s32 MsCameraGet(s32 a, s32 b, s32 c);
int MsCameraFree(int h);

void opd_camera_change(int on);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB368);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB370);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB468);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB4F0);



void opu_et_release_particles(void) {
    g_OpusPools[0]->callbacks->pool.releaseParticles(0);
}void opus_ffxfocus_free_thunk(OpusPool *unusedPool);
void func_0029B810(int unused0, int unused1, int unused2);
void func_0029B818(void);
int op_et_battle_genko_counter_get(void);
int op_et_cue_busy_check(int cue);
void op_et_prayeff_send_read_through(int key);


/* The original calls opu_et_unit here as a void function: with its real result type the calls become jumps. */
#define OPU_ET_UNIT_VOID EE_PROTO(void (*)(struct Oef2Hdr *, int, int, int), opu_et_unit)

void op_et_encount_effect_on(int index, int effectKey);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB558);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB560);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB568);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB570);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB580);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB898);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB8D0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB910);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB948);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AB9B0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABA58);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABA90);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABAC0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABAF0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABB78);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABBC0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABBF8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABC10);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABC18);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABC88);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABD08);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABD10);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABD18);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABDF0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABE70);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABE88);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABED0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABF20);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABF40);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ABF48);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AC000);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AC080);



/* Sets the number of units. New ones have no tasks. */
u16 *opu_unit_max(ScriptThread *th, u16 *pc) {
    s16 count = pc[1];
    s16 added = count - th->pool.slots.count;
    ScriptSub *unit = th->pool.slots.subs + th->pool.slots.count;

    for (; added > 0; added--, unit++) {
        opusClearTasks(unit);
    }
    pc += 2;
    th->pool.slots.count = count;
    return pc;
}u16 *opu_jump(ScriptThread *th, u16 *pc);


extern u8 g_OpOvlEffect;
int MsEffectGetLastMagicNum(void);
int MsCheckChrDisableMove(int id);
int yiGetLoadedMapIndex(void);
int MsBattleGetNum(void);
float Sg_GetSuimen(void);

u16 *opu_jump_etc(ScriptThread *th, u16 *pc);


s32 Sg_MemGetMaxFree(s32 mode);

u16 *opu_jump_etc2(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AC140);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AC150);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AC768);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004922A0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ACC90);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004922E0);



/* Each task has one return address, so calls do not nest */
u16 *opu_call(ScriptThread *th, u16 *pc) {
    th->sub->returnPc[th->taskIndex] = pc + 2;
    return opusJumpAt(pc, 1);
}

u16 *opu_ret(ScriptThread *th, u16 *pc) {
    return th->sub->returnPc[th->taskIndex];
}u16 *opu_no(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ACE98);



/* Serial relative to that of the first unit of the effect */
u16 *opu_et_no(ScriptThread *th, u16 *pc) {
    ScriptSub *sub = th->sub;
    OpEffectStatus *effect = &owu_eff_status[sub->effectIndex];

    sub->serial = pc[1] + (effect->sub->serial & 0x7FF0);
    return pc + 2;
}u16 *opu_nop(ScriptThread *th, u16 *pc);


int MsGetDamageInfo(int a, int b, int *outA, int *outB, int *outC);

u16 *opu_sloop(ScriptThread *th, u16 *pc);
u16 *opu_jloop(ScriptThread *th, u16 *pc);


Chr *AtelGetCharHandleFromBindPC2(int id);

u16 *opu_en_lock(ScriptThread *th, u16 *pc);


void Ch_DrawEnEffect(Chr *chr, s32 v);
s32 Ch_SetHideEvent(Chr *a, s32 b);

u16 *opu_en_on(ScriptThread *th, u16 *pc);
u16 *opu_camera(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ACEE8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ACEF0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AD0C0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AD168);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004923B0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AD4D8);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004923F0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AD828);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_00492430);



/* The displacement is relative to the scratch word and may reach other slot fields. */
u16 *opu_etc(ScriptThread *th, u16 *pc) {
    ScriptSub *sub = th->sub;
    s16 offset = pc[1];
    s16 value = pc[2];

    switch (((s16)th->flags & 0xF000) >> 12) {
    case 0:
        OPUS_BYTES_AT(sub, offset)[offsetof(ScriptSub, scratch)] = value;
        pc += 3;
        break;
    case 1:
        OPUS_HALFWORDS_AT(OPUS_SCRATCH(sub), offset)[0] = value;
        pc += 3;
        break;
    case 2:
        OPUS_HALFWORDS_AT(OPUS_SCRATCH(sub), offset)[0] = value;
        OPUS_HALFWORDS_AT(OPUS_SCRATCH(sub), offset)[1] = pc[3];
        pc += 4;
        break;
    }
    return pc;
}

u8 *op_heap_init(u8 *buf, int size);

/* 0: free the work memory of the unit. 0x1000: divide the memory of the pool into heap, buffer and packets, sizes in 256 bytes. */
u16 *opu_mem(ScriptThread *th, u16 *pc) {
    OpusPool *pool = &th->pool;
    ScriptSub *sub = th->sub;
    int heapSize, bufferSize, packetSize;
    u8 *buffer, *packets;

    switch ((s16)th->flags & 0xF000) {
    case 0x0000:
        if (sub->work.ptr != 0) {
            op_free(th->pool.heap, sub->work.ptr);
            sub->work.ptr = 0;
        }
        pc += 1;
        break;
    case 0x1000:
        heapSize = pc[1] << 8;
        bufferSize = pc[2] << 8;
        packetSize = pc[3] << 8;
        pool->heap = op_heap_init(pool->slots.memory, heapSize);
        pc += 4;
        pool->heapSize = heapSize;
        pool->bufferSize = bufferSize;
        pool->packetSize = packetSize;
        buffer = pool->slots.memory + heapSize;
        pool->buffer = buffer;
        packets = buffer + bufferSize;
        pool->packetCursor = packets;
        pool->packetBase = packets;
        pool->slots.workBuffer = g_SgPacketPtr;
        pool->slots.buffer2C = g_SgPacketPtr;
        pool->callbacks->pool.initMemory(pool);
        break;
    }
    return pc;
}

/* Adds the position of this unit to the point list of the other unit (trail, 10) or to its own (17). Not while paused. */
u16 *opu_mfifo(ScriptThread *th, u16 *pc)
{
    OpusPool *pool = &th->pool;
    ScriptSub *sub = th->sub;
    ScriptSub *target = opus_no_get(&th->pool, sub, (s16)pc[1]);
    int self;
    u32 slot;

    switch (target->drawSelector) {
    case 10:
        if (sub == target) {
            self = 1;
            slot = 0;
        } else {
            self = 0;
            slot = (u32)((u8 *)sub - (u8 *)pool->slots.subs) / sizeof(*sub);
        }
        if (th->updatesPaused == 0) {
            op_mfifo_set(target->work.fifo, sub->pos, self, (u16)slot);
        }
        break;
    case 17:
        if (th->updatesPaused == 0) {
            op_mfifo_set(sub->work.fifo, sub->pos, 0, 0);
        }
        break;
    }
    return pc + 2;
}u16 *opu_damage(ScriptThread *th, u16 *pc);
u16 *opu_damage_motion(ScriptThread *th, u16 *pc);
u16 *opu_dbg(ScriptThread *th, u16 *pc);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ADE98);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002ADFF8);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE098);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004924C0);



u16 *ope_dbg_draw(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    s16 extra = pc[1];

    sub->scratch.p = pc + 2;
    sub->drawSelector = 8;
    opus_draw_on(&th->pool.slots, th->slotIndex);
    return pc + 3 + extra;
}

/* 0: params[1] becomes distance (x) and angle (z) to another unit. 0x1000: stop, params[1] is the position. */
u16 *opu_fin_type(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    ScriptSub *other;

    switch ((s16)th->flags & 0xF000) {
    case 0x0000:
        other = opus_no_get(&th->pool, sub, (s16)pc[1]);
        pc += 2;
        sub->params[1].xyz[2] = op_deg_get(sub->params[1].xyz, sub->params[1].xyz[0], sub->params[1].xyz[2],
                                           other->params[1].xyz[0], other->params[1].xyz[2]);
        break;
    case 0x1000:
        sub->updateSelector = 0;
        op_xyz_scale(sub->params[1].xyz, sub->pos, 16.0f);
        pc += 2;
        break;
    }
    sub->flags.mode &= ~OPUS_SKIP_POSITION_UPDATE;
    return pc;
}u16 *opu_death(ScriptThread *th, u16 *pc);
u16 *opu_sys(ScriptThread *th, u16 *pc);
u16 *opu_ffx(ScriptThread *th, u16 *pc);
u16 *opu_signal(ScriptThread *th, u16 *pc);


void Ch_WindSet(Chr *chr, float speed, float horizontal, float vertical);

INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE2E0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE368);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_004924E0);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE440);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_00492500);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE718);
INCLUDE_ASM("build/ee_asm/game/op/opu/opu_control", func_002AE828);
INCLUDE_RODATA("build/ee_asm/game/op/opu/opu_control/rodata", jtbl_00492530);

/* 0: wind on the character: params[0] is speed, direction (4096 to the circle) and vertical angle. 1: wind off. */
u16 *opu_en_etc(ScriptThread *th, u16 *pc) {
    ScriptSub *sub = th->sub;
    s16 command = pc[1];
    Chr *chr = owu_chr_hd[sub->characterId];
    float vertical, horizontal;
    int angle;

    switch (command) {
    case 0:
        angle = (int)sub->params[0].xyz[1];
        pc += 2;
        horizontal = (angle + 0x400) & 0xFFF;
        vertical = sub->params[0].xyz[2];
        horizontal = horizontal * (1.0f / 4096.0f) * 360.0f - 90.0f;
        vertical += op_random(10.0f);
        Ch_WindSet(chr, sub->params[0].xyz[0] * (1.0f / 256.0f), horizontal, vertical);
        break;
    case 1:
        Ch_WindSetEnable(chr, 0);
        pc += 2;
        break;
    }
    return pc;
}

/* The sprite command borrows the start of the thread for its DMA chain. */
typedef struct {
    u64 dma[2];
    u64 gif[2];
    u16 tex0[4];
    u64 tex0Reg;
    GsAdPacket tex1;
    u_long128 st0; /* floats s, t, q; written as one quadword, like the next four */
    u_long128 rgbaq;
    u_long128 xyz0; /* x and y in sixteenths of a pixel, z, fog */
    u_long128 st1;
    u_long128 xyz1;
    u_long128 restoreTex1;
} OpSpritePacket;

void opu_dbg_draw_sprite(ScriptThread *th, ScriptSub *sub, u16 *target)
{
    OpSpritePacket *pkt = (OpSpritePacket *)th;

    {
        u64 tag = 0x70000009ULL;
        pkt->dma[0] = tag;
    }
    pkt->gif[0] = 0x800B400000008001ULL;
    pkt->gif[1] = 0x00000000E42412EEULL;
    pkt->tex0[0] = target[0];
    pkt->tex0[1] = target[1];
    pkt->tex0[2] = target[2];
    pkt->tex0[3] = target[3];
    pkt->tex0Reg = GS_REG_TEX0_1;
    pkt->tex1.data = 1ULL;
    pkt->tex1.reg = GS_REG_TEX1_1;
    pkt->st0 = U128(000000003F800000, 0000000000000000);
    pkt->rgbaq = U128(0000008000000080, 0000008000000080);
    pkt->xyz0 = U128(00000000FFFFFFFE, 0000780000007200);
    pkt->st1 = U128(000000003F800000, 3F8000003F800000);
    pkt->xyz1 = U128(00000000FFFFFFFE, 0000880000008000);
    {
        GsEnvPacket *env = &g_GsEnvInitPacket;
        pkt->restoreTex1 = gsEnvQuad(&env->tex1);
    }
    sceGsSyncPath(0, 0);
    {
        DmaChannel *channel = g_OpDmaGif;
        u32 mask = 0x80000000U;
        sceDmaSend(channel, (void *)((uptr)pkt - mask));
    }
    sceGsSyncPath(0, 0);
}

void MsGetMapCenter(float *dst);
int op_point_get_line_circle(float *out1, float *out2, float cx, float cz, float r, float x0, float z0, float x1, float z1);
/* Defined with int color, but the original loads the constant below as an unsigned one */
void op_flash_path3_forced(u32 color, u8 blend, u8 fix);

/* Keeps the camera in a circle of 120 around the centre of the map: if the line of sight meets the circle, the eye goes to that
 * point and the screen depth shrinks with the distance. The original passes y of the point looked at where z belongs. */
void opus_camera_limit(OpusPool *pool) {
    float eye[4];
    float lookAt[4];
    float center[4];
    float hit[4];
    float otherHit[4];
    float depth;

    if ((s16)g_OpSysFlags.hC != 0) {
        MsGetMapCenter(center);
        MsCameraGetPosNow(1, eye);
        MsCameraGetPosNow(0, lookAt);
        depth = MsCameraGetScrDpt();
        if (op_point_get_line_circle(hit, otherHit, center[0], center[2], 120.0f, eye[0], eye[2], lookAt[0], lookAt[1]) != 0) {
            int camera = pool->camera;
            float distance;

            hit[1] = eye[1];
            distance = op_length_get(eye, hit) * (float)((s16)g_OpSysFlags.hC - 0x1000) * (1.0f / 256.0f);
            MsCameraSetRect(camera, 1, hit);
            MsCameraSetScrDpt(camera, depth - distance);
            if (g_OpDebugMode != 0 && g_OpDebugControls.b0B != 0) {
                op_flash_path3_forced(0x80800000, 0x48, 0);
            }
        }
    }
}

#ifndef FFX_PARTIAL_EE
/* opu_debug_check orbits the target. It updates XYZ and leaves each
 * fourth lane intact when submitting the view to MsCameraSetRect. */
Vec4 g_OpuDebugCamPos PAL_DATA("op_debug_pos") = { 0, 0, 0, 1 };
Vec4 g_OpuDebugCamDir PAL_DATA("op_debug_dir") = { 0, 0, 0, 1 };
Vec4 g_OpuDebugCamTarget PAL_DATA("op_debug_target") = { 0, -10, 0, 1 };
float g_OpuDebugCamDist PAL_DATA("op_debug_dist") = 48;
float g_OpuDebugCamHeight PAL_DATA("op_debug_height") = -20;
s32 g_OpuDebugCamAngle PAL_DATA("op_debug_angle") = 224;
#endif
