/* tu_328 0x2b33f8-0x2b4630: low; ~op (config/tu_map.tsv) */
/* Low-level helpers of the effect scripts in op/. Main groups: a stack allocator for the scratchpad, also used by the
 * Sphere Grid and the movie player; random numbers from VU0; and the ring buffers of points from which opp_anim.c
 * draws trails. Most of the rest is for debugging: pad state, reading test files, memory dumps, text output and
 * drawing a spline on the screen. */
#include "common.h"
#include "ffx/op_debug.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_env.h"
#include "ffx/menu_to_ext.h" /* SCE_GIF_SET_TAG */
#include "ffx/assert_funcs.h"
#include "ffx/dma_channel.h"
#include "vu0.h"
#include "ffx/op_pad.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/op_sif_ext.h"
#include "ffx/platform_cd.h"
#include "op_vu0.h"

extern u32 g_OpFrameCounter;
extern char g_OpSprAllocErrMsg[];
extern char g_OpSprRevAllocErrMsg[];
extern char g_OpSprFreeErrMsg[];
extern char g_OpSprRevFreeErrMsg[];

/* A sprite of the spline drawing: a colored rectangle around a point */
typedef struct SplineMark {
    s32 rgba[4];
    Qword corner0;
    Qword corner1;
} SplineMark;

typedef struct SplinePacket {
    OpDmaTag dma;
    GifPacketTag gif;
    SplineMark marks[0];
} SplinePacket;

void op_spline_draw_path3(float *points, float *table, int pointCount, void *matrix, u8 *packet);
void op_view_screen_set(void);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CC5B0);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CC8C0);



int op_gif_dma_wait(void)
{
    if (GIF_CHCR & DMA_CHCR_STR) {
        op_gif_dma_wait();
    }
    NO_RESULT;
}void func_002B37A0(void);
void func_002B37A8(void);
void func_002B37B0(void);
void func_002B37B8(void);
void ops_init_spr(void);
void func_002B37F0(void);


extern OpPadState g_OpPadState[];

void op_pad_set(int pad, int unused_arg, u16 buttons);


/* libgcc exit, a reserved builtin in the name map. */
void func_002EA328(int status) __attribute__((noreturn));

void *op_spr_alloc(s32 size);
sptr op_spr_rev_alloc(s32 size);
void op_spr_free(s32 size);
void op_spr_rev_free(s32 size);
s32 op_spr_rev_check(s32 size);
s32 op_spr_check(s32 size);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CC958);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CC978);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CC9F8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA18);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA20);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA28);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA30);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA38);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA40);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA70);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCA78);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCB08);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCD00);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CCFA8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD058);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD0E0);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD168);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD1E8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD228);



void op_file_read_forced(const char *path, void *buffer)
{
    s8 saved;
    saved = g_OpRuntimeState.mode15;
    g_OpRuntimeState.mode15 = 1;
    op_file_read(path, buffer);
    g_OpRuntimeState.mode15 = saved;
}

extern char g_OpFileOpenErrFmt[];
extern char g_OpFileReadFmt[];

int op_file_read(const char *path, void *buffer);
int op_debug_file_size_get(const char *path);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD2A8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD3A8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD438);



int op_irandom(int range)
{
    int value;

    OP_RAND_INT(value, range);
    return value;
}

int op_irandom_p(int range)
{
    int value;

    OP_RAND_INT_POSITIVE(value, range);
    return value;
}

static inline float scaledOpRandom(float range, int signedRange)
{
    u32 bits;
    float result;

    if (signedRange) {
        OP_RAND_FLOAT(result, bits, range);
    } else {
        OP_RAND_FLOAT_POSITIVE(result, bits, range);
    }
    return result;
}

float op_random(float range)
{
    return scaledOpRandom(range, 1);
}

float op_random_p(float range)
{
    return scaledOpRandom(range, 0);
}

float op_random_min_ratio(float range, float minimum);
#if VU0_ASM

#else
float op_random_min_ratio(float range, float minimum);

#endif



INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD5D8);

void op_mfifo_init(OpPointFifo *fifo, u16 type, u16 flags, s32 capacity)
{
    MMI_SQ_ZERO(0, fifo);
    fifo->type = type;
    fifo->flags = flags;
    fifo->capacity = capacity;
    fifo->head = 0xFFFF;
}

int op_mfifo_reset_data(OpPointFifo *fifo, const float *point, u16 parameter)
{
    int i;

    for (i = 0; i < fifo->capacity; i++) {
        op_mfifo_set(fifo, point, 0, parameter);
    }
    NO_RESULT;
}

void op_mfifo_set(OpPointFifo *fifo, const float *position, int prepend, u16 parameter)
{
    u8 *points = (u8 *)fifo->points;
    u16 value; /* first the byte offset of the point, then the new count */
    u32 count;

    if (!prepend) {
        value = ++fifo->head;
        value = value % fifo->capacity * sizeof(OpFifoPoint);
        *(u_long128 *)(points + value) = *(const u_long128 *)position;
        value = fifo->count + 1;
        if (value <= fifo->capacity) {
            fifo->count = value;
        }
        if (parameter) {
            fifo->parameter = parameter;
        }
    } else {
        count = fifo->count;
        if ((u16)count < fifo->capacity) {
            if ((u16)count == 0) {
                value = 0;
                fifo->head++;
            } else {
                value = fifo->head - count;
                value = value % fifo->capacity * sizeof(OpFifoPoint);
            }
            *(u_long128 *)(points + value) = *(const u_long128 *)position;
            fifo->count = count + 1;
        }
    }
    if (fifo->flags & OP_FIFO_TRACK_DISTANCE) {
        /* Store in every point its distance along the trail, from the newest to the oldest. */
        u32 capacity;
        u32 index;
        u32 slot;
        int length;
        int i;
        int hasOlder;
        /* DEBT(REG): without t1 and t3 the point base moves out of t2.
         * Keep v0 for the store of the initial distance in the delay slot. */
        register u32 offset __asm__("$9");
        register OpFifoPoint *newest __asm__("$2");

        OP_FIFO_LENGTH_BEGIN();
        capacity = fifo->capacity;
        index = fifo->head;
        slot = index % capacity;
        length = fifo->count;
        i = 1;
        hasOlder = i < length;
        offset = slot * sizeof(OpFifoPoint);
        newest = (OpFifoPoint *)(points + offset);
        __asm__("" : : "r"(slot), "r"(newest)); /* DEBT(ORDER): Keep slot live here before the update of offset. */
        newest->point.distance.bits = 0;
        if (hasOlder) {
            for (; i < length; i++) {
                u32 currentSlot = index % capacity;
                u32 previousIndex = (u16)(index - 1);
                /* DEBT(REG): freeing a1 swaps the head and capacity registers. */
                register u32 previousSlot __asm__("$5") = previousIndex % capacity;
                register u32 previousOffset __asm__("$11");

                offset = currentSlot * sizeof(OpFifoPoint);
                __asm__("" : : "r"(currentSlot)); /* DEBT(ORDER): Keep currentSlot live here before the update of currentOffset. */
                previousOffset = previousSlot * sizeof(OpFifoPoint);
                OP_FIFO_LENGTH_ADD(points, offset, previousOffset);
                index = previousIndex;
            }
        }
    }
}

extern char g_OpDumpWordsHeaderFmt[];
extern char g_OpDumpWordsRowFmt[];
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD888);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CD8F0);

/* Prints size bytes as words, eight in a line. */
void op_dump_words(const int *p, const char *label, int size)
{
    int n = size / 32;

    OpDebugPrintf(g_OpDumpWordsHeaderFmt, size, label, p);
    for (; n > 0; n--, p += 8) {
        OpDebugPrintf(g_OpDumpWordsRowFmt, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    }
}void op_dump_words_256(const void *data, const char *label);
void op_dump_words_128(const void *data, const char *label);
void op_dump_words_64(const void *data, const char *label);
void op_dump_words_32(const void *data, const char *label);


/* DEBT(FAKE): This C reconstruction reproduces handwritten assembly for assembler delay-slot control, hand-managed return address, hand-managed stack pointer. */
#if defined(FFX_MSG_EARLY) && !defined(FFX_TARGET_SEP28)
#define OP_PRIMARY_ENABLED 0
#if VU0_ASM
extern u8 g_OpNumEnabled __asm__("g_OpRuntimeState+16");
#endif
#else
#define OP_PRIMARY_ENABLED g_OpRuntimeState.primary
#endif
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDB08);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDB10);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDB18);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDB20);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDB28);

void op_num(const char *fmt, ...)
{
#if defined(FFX_MSG_EARLY) && !defined(FFX_TARGET_SEP28)
#if VU0_ASM
    u8 enabled;
    __asm__ volatile("" : : "m"(g_OpNumEnabled) : "memory"); /* DEBT(ORDER): save variadic arguments before testing the flag. */
    enabled = *(volatile u8 *)&g_OpNumEnabled;
#else
    u8 enabled = g_OpRuntimeState.mirror;
#endif
    if (enabled) {
        OP_NUM_FORWARD_SINGLE(fmt);
    }
#else
    OP_NUM_FORWARD(&g_OpRuntimeState, fmt);
#endif
}void func_002B4220(s32 address);
void func_002B4280(s32 address);
void func_002B42E0(s32 a);
void func_002B4340(void);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDBA8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDC18);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDC78);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDCD8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDD38);



void op_num_xy_set(s32 x, s32 y) {
    if (OP_PRIMARY_ENABLED) {
        func_20675D8(x, y);
    }
    if (g_OpRuntimeState.mirror) {
        func_20675D8(x, y);
    }
}void func_002B4400(s32 a);
void func_002B4460(s32 a);
void func_002B44C0(s32 a);
void func_002B4520(s32 a);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDDF8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDE58);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDEB8);
INCLUDE_ASM("build/ee_asm/game/op/op_scratch", func_002CDF18);



void func_002B4580(s8 a) {
    if (OP_PRIMARY_ENABLED) {
        func_20675F0(a);
    }
    if (g_OpRuntimeState.mirror) {
        func_20675F0(a);
    }
}void func_002B45E0(void);


#ifndef FFX_PARTIAL_EE
/* Scratchpad allocation advances the two stack indices independently. */
s8 g_OpScratchStackIdx PAL_DATA("op_stack_index") = 0;
s8 g_OpSprTailTop PAL_DATA("op_tail_index") = 0;
u8 g_OpViewScreenMatrix[4 * sizeof(Vec4)] PAL_DATA("op_view_screen") __attribute__((aligned(16))) = { 0 };

/* The frame loop calls op_pad_set for pads 0 and 1. The debug commands
 * also read the second pad directly through g_OpPad1State. */
OpPadState g_OpPadState[2] PAL_DATA("op_pads") = { 0 };
#endif
