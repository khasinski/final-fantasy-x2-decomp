/* tu_309 0x289808-0x28b480: low; ~ppp (config/tu_map.tsv) */
/* Particle programs for tails and heat haze. A tail remembers the last 28 positions of its object and draws copies of
 * one animated shape along them, with fading color and size and an optional random roll. The second tail (27
 * positions) also draws a haze sprite with each copy, and the last program draws one such sprite alone. A haze sprite
 * uses the picture in the frame buffer, moved by an offset, as its texture. */
#include "common.h"
#include "ffx/haze.h"
#include "vu0.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "ffx/particle_entry.h"
#include "../particle_tail.h"

void KeShpRibbon_Step(ScriptWork *base, TailKey *arg, T6_PrEnt *ctx)
{
    TailWork *w;

    if (g_pppUpdatePaused != 0) {
        return;
    }
    w = SLOT_WORK(TailWork, base, ctx, 0);
    tailRecordPoint(base, w);
    tailStepColors(&w->colors, TAIL_COLOR_FIRST);
    if (base->frameTime == arg->frame) {
        tailApplyDelta(w, arg);
    }
}void KeShpRibbon_Draw(ScriptWork *base, TailKey *ev, T6_PrEnt *ctx);
void KeShpRibbon_Con(ScriptWork *base, T6_PrEnt *ctx);
void KeShpRibbon_Con2(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028BC90);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028C418);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028C470);



void pppKeShpTailPht(ScriptWork *base, TailHazeKey *arg, T6_PrEnt *ctx)
{
    TailHazeWork *w;
    Vec4 tmp;
    s32 i;

    if (g_pppUpdatePaused != 0) {
        return;
    }
    w = SLOT_WORK(TailHazeWork, base, ctx, 0);
    if (base->frameTime == 0) {
        Vec4 *p = w->points;
        sceVu0CopyVector(&tmp, &base->position.vector);
        tmp.w = 1.0f;
        for (i = TAIL_HAZE_POINTS; i > 0; i--, p++) {
            sceVu0CopyVector(p, &tmp);
        }
    }
    if (w->index == 0) {
        w->index = TAIL_HAZE_POINTS;
    }
    w->index--;
    KeVu0CopyVecXYZ(&w->points[w->index], &base->position.vector);
    tailStepColors(&w->colors, TAIL_ACCELERATION_FIRST);
    w->offset.velocity += w->offset.acceleration;
    w->offset.value += w->offset.velocity;

    if (base->frameTime == arg->frame) {
        w->colors.start[0] += arg->delta.start[0];
        w->colors.start[1] += arg->delta.start[1];
        w->colors.start[2] += arg->delta.start[2];
        w->colors.start[3] += arg->delta.start[3];
        w->colors.startVelocity[0] += arg->delta.startVelocity[0];
        w->colors.startVelocity[1] += arg->delta.startVelocity[1];
        w->colors.startVelocity[2] += arg->delta.startVelocity[2];
        w->colors.startVelocity[3] += arg->delta.startVelocity[3];
        w->colors.startAcceleration[0] += arg->delta.startAcceleration[0];
        w->colors.startAcceleration[1] += arg->delta.startAcceleration[1];
        w->colors.startAcceleration[2] += arg->delta.startAcceleration[2];
        w->colors.startAcceleration[3] += arg->delta.startAcceleration[3];
        w->colors.end[0] += arg->delta.end[0];
        w->colors.end[1] += arg->delta.end[1];
        w->colors.end[2] += arg->delta.end[2];
        w->colors.end[3] += arg->delta.end[3];
        w->colors.endVelocity[0] += arg->delta.endVelocity[0];
        w->offset.value += arg->offset.value;
        w->colors.endVelocity[1] += arg->delta.endVelocity[1];
        w->offset.velocity += arg->offset.velocity;
        w->colors.endVelocity[2] += arg->delta.endVelocity[2];
        w->colors.endVelocity[3] += arg->delta.endVelocity[3];
        w->offset.acceleration += arg->offset.acceleration;
        w->colors.endAcceleration[0] += arg->delta.endAcceleration[0];
        w->colors.endAcceleration[1] += arg->delta.endAcceleration[1];
        w->colors.endAcceleration[2] += arg->delta.endAcceleration[2];
        w->colors.endAcceleration[3] += arg->delta.endAcceleration[3];
    }
}


void op_packet_add_ot_model(void *, u32, int, int);

static inline void hazeSelectFrame(KeHazeArg *haze, SgDBuffDc *dbuf, s32 index)
{
    SgDrawPackets *draw = (SgDrawPackets *)((u8 *)dbuf + SG_DRAW_OFFSET(index & 1));
    u64 frame = draw->frame.data;
    u64 base = ((frame & 0xFF) << 5) | (10ULL << 30);
    u64 format = (((frame >> 24) & 0x3F) << 20) | (((frame >> 16) & 0x3F) << 14);

    haze->tex0 = (base | format) | (10ULL << 26);
    haze->scissor = draw->scissor.data;
    haze->xyoffset = draw->xyoffset.data;
}

static inline void hazeSetFlags(KeHazeArg *a, s32 flags)
{
    __builtin_memcpy(&a->offset[3], &flags, sizeof(flags));
}

/* The z and w parts of the roll matrix are constant. The 2x2 rotation is filled in for every copy. */
static inline void hazeInitRoll(Vec4 *roll)
{
    roll[0].z = 0.0f;
    roll[0].w = 0.0f;
    roll[1].z = 0.0f;
    roll[1].w = 0.0f;
    roll[2].x = 0.0f;
    roll[2].y = 0.0f;
    roll[2].z = 1.0f;
    roll[2].w = 0.0f;
    roll[3].x = 0.0f;
    roll[3].y = 0.0f;
    roll[3].z = 0.0f;
    roll[3].w = 1.0f;
}void pppKeShpTailPhtDraw(ScriptWork *base, TailHazeKey *ev, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028C840);



void pppKeShpTailPhtCon(ScriptWork *base, T6_PrEnt *ctx)
{
    TailStorage *w = SLOT_WORK(TailStorage, base, ctx, 0);

    w->haze.index = 0;
    w->haze.unk1F0 = 0;
    w->haze.time = 0;
    w->haze.seed = rand();
    tailClearColors(w);
    w->haze.offset.value = w->haze.offset.velocity = w->haze.offset.acceleration = 0.0f;
}

void pppKeShpTailPhtCon2(ScriptWork *base, T6_PrEnt *ctx)
{
    TailStorage *w = SLOT_WORK(TailStorage, base, ctx, 0);

    w->haze.index = 0;
    w->haze.unk1F0 = 0;
    w->haze.time = 0;
    tailClearColors(w);
    w->haze.offset.value = w->haze.offset.velocity = w->haze.offset.acceleration = 0.0f;
}void KeStubProg_Step(void);
void KeStubProg_Draw(void);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028D228);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppRibbon", func_0028D230);



void KeStubProg_Con(char *base, T6_PrEnt *ctx) {
    Wkb0b1h2h4b6 *w = SLOT_WORK(Wkb0b1h2h4b6, base, ctx, 0);

    w->h2 = 0;
    w->h4 = 0;
    w->b1 = 0;
    w->b0 = 0x1F;
    w->b6 = 0;
}void KeHaze_Step(void);


typedef union HazeOffsetWork {
    ParticleFadeWork motion;
    struct {
        u64 valueAndVelocity;
        u32 acceleration;
    } reset;
} HazeOffsetWork;

typedef struct HazeKey {
    s32 frame;
    ParticleFadeWork offset;
    float width, height;
    u8 bufferOffset, flags;
} HazeKey;

void KeHaze_Draw(ScriptWork *base, HazeKey *arg, T6_PrEnt *ctx);
void KeHaze_Con(ScriptWork *base, T6_PrEnt *ctx);

