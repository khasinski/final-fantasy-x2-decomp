/* tu_169 0x19fc00-0x1a21e0: low; ~rcef (config/tu_map.tsv) */
/* Core of RCEF, the framework that a group of effect overlays is built on. The overlay starts it with its OEF2
 * archive and particle tables and runs it every frame; when no task is left, the effect is ended. It has a task list
 * with waiting steps, and objects that move, follow a character or map object and draw a particle, a sprite animation
 * or a model. Also here: screen color fade, screen shake and blur. */
#include "ffx/model_draw.h"
#include "ffx/effect_overlay.h"
#include "ffx/particle_step.h"
#include "ffx/dma_channel.h"
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_values.h"
#include "ffx/oef2_range.h"
#include "ffx/gs_env.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_image.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/battle_party_stats.h"
#include "ffx/rc_vu0.h"
#include "ffx/shape_animation.h"


int MsGetEff2Chr(int);


void rcefMainInit(RcefMainCtx *o, int effectId, u8 *archive, sptr heapBase, int heapSize,                   u8 *drawBuffer, int tableCount, T6_PrOps **programs, HeapMgr *env);
void rcefMainFini(void *p);
void rcefMainSetEnv(RcefMainCtx *o);
void rcefMainSetEnv2(RcefMainCtx *o);



extern float g_pppCameraMatrix[16];
extern float g_pppScreenMatrix[16];
extern float g_RcefInvCameraRotMatrix[16];
void MsEffectTerminate(int key);

void rcefScreenShake(RcefMainCtx *o);
void rcefBlurUpdate(void *o);

void rcefMainProcRunAfter(RcefMainCtx *o);
RcefObj *rcefMainCreateObj(RcefMainCtx *o);
RcefObj *rcefMainCreateTask(RcefMainCtx *o, W3TaskFn fn);


void rcefParSetup(RcefPar *o, FpPdtTbl *tbl, int index, void *matrix, void *scale, void *rgba);
void rcefAnimeStart(RcefAnimation *r, void *mdl, void *mtx, void *col);
void rcefSetupDraw(RcefDrawObj *o, int *mdl, float *mtx, float *col);

void rcefMainKickPar(RcefMainCtx *ctx, RcefObj *obj, s32 tableIndex, s32 particleIndex);
void rcefObjAnimeStart(RcefMainCtx *ctx, RcefObj *obj, s32 animationIndex);
void rcefObjSetupDraw(RcefMainCtx *ctx, RcefObj *obj, s32 modelIndex);


void rcefObjAttachChr(RcefObj *, s32, s32);

void rcefMainSetPar(RcefMainCtx *ctx, s32 tableIndex, s32 particleIndex, s32 character, s32 element,                     void *position, void *rotation, void *scale, u32 mode, s32 forceRestart);


void rcefWorkSetFromVf00(RcefMainCtx *ctx, const Vec4 *target, s32 duration)
{
    ctx->color.mode = RCEF_COLOR_BUFFERED;
    VU0_STORE_UNIT_W(&ctx->color.start);
    VU0_COPY_VEC_VF31(&ctx->color.end, target);
    ctx->color.duration = duration;
    ctx->color.active = 1;
    ctx->color.elapsed = 0;
    ctx->color.manual = 0;
}void rcefWorkSet(RcefMainCtx *ctx, const Vec4 *from, const Vec4 *to, s32 duration);
void rcefWorkSwap(RcefMainCtx *ctx);
int rcbgChrHandleIndex(Chr *chr);
void rcefMainColorUpdate(void);
void rcefColorSetManual(int enabled);


void *rcefColorDrawBuffered(void *, void *, u32, u8, u8);
void *op_flash_ot(void *, u32, u8, u8);
void rcefColorDrawImmediate(void *, u32, u8, u8);

INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AF298);

void rcefColorUpdate(RcefMainCtx *ctx)
{
    float col[4];
    s32 cur = ctx->color.elapsed;
    u32 a;

    if (cur == 0) {
        Vec4 *src = &ctx->color.start;
        VU0_COPY_VEC_VF31(col, src);
    } else if (cur == ctx->color.duration) {
        Vec4 *src = &ctx->color.end;
        VU0_COPY_VEC_VF31(col, src);
    } else {
        Vec4 *end = &ctx->color.end;
        Vec4 *start = &ctx->color.start;
        float t = (float)cur / (float)ctx->color.duration;

        RC_VEC4_SUB(col, end, start);
        RC_VEC4_SCALE_INPLACE(col, t);
        RC_VEC4_ADD_INPLACE(col, start);
    }
    a = (u32)(s32)col[3] & 0xFF;
    if (a != 0) {
        u32 g = (u32)(s32)col[1] & 0xFF;
        u32 b = (u32)(s32)col[2] & 0xFF;
        u32 r = (u32)(s32)col[0] & 0xFF;
        u32 ra = r | (a << 24);
        u32 bg = (b << 16) | (g << 8);
        u32 rgba = ra | bg;

        switch (ctx->color.mode) {
        case RCEF_COLOR_BUFFERED:
            g_pppPacketPtr = rcefColorDrawBuffered(ctx, g_pppPacketPtr, rgba, ctx->color.blend, ctx->color.fixedAlpha);
            break;
        case RCEF_COLOR_FLASH_OT:
            g_pppPacketPtr = op_flash_ot(g_pppPacketPtr, rgba, ctx->color.blend, ctx->color.fixedAlpha);
            break;
        case RCEF_COLOR_IMMEDIATE:
            rcefColorDrawImmediate(ctx, rgba, ctx->color.blend, ctx->color.fixedAlpha);
            break;
        }
    }
    if (ctx->color.active != 0) {
        s32 next = ctx->color.elapsed + 1;
        s32 max = ctx->color.duration;
        ctx->color.elapsed = next;
        if (next > max) {
            ctx->color.elapsed = max;
            ctx->color.active = 0;
        }
    }
}

/* The fade covers a 512 by 416 sprite centred on the GS origin. Its two
 * vertices are PACKED XYZ2, in sixteenths of a pixel. */
typedef union RcefFadeWord {
    GifPacketTag gif;
    GsAdPacket ad;
    struct { u32 blend, fixedAlpha; u64 reg; } alpha;
    struct { u32 x, y, z, pad; } xyz2;
    u_long128 quad;
} RcefFadeWord;

/* Keep the rectangle in the caller's stack frame. EE GCC emits a separate
 * address register for the coordinates when this is an inline function. */
#define RCEF_FADE_PACKET(ctx, color, selectors, fix) { \
    u32 xy[4] __attribute__((aligned(16))); \
    RcefFadeWord *p = (RcefFadeWord *)(ctx).cur; \
    p->gif.tag = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1); \
    p->gif.registers = GIF_REG_AD; \
    p++; \
    p->ad.data = 0; \
    p->ad.reg = GS_REG_TEST_1; \
    p++; \
    p->ad.data = SCE_GS_SET_ZBUF(0x108, SCE_GS_PSMZ24, 1); \
    p->ad.reg = GS_REG_ZBUF_1; \
    p++; \
    p->alpha.blend = (selectors); \
    p->alpha.fixedAlpha = (fix); \
    p->alpha.reg = GS_REG_ALPHA_1; \
    p++; \
    p->ad.data = (color); \
    p->ad.reg = GS_REG_RGBAQ; \
    p++; \
    xy[0] = (2048 - 256) << 4; \
    xy[1] = (2048 - 208) << 4; \
    xy[2] = (2048 + 256) << 4; \
    xy[3] = (2048 + 208) << 4; \
    p->gif.tag = SCE_GIF_SET_TAG(1, 0, 1, GS_PRIM_SPRITE | GS_PRIM_BLEND, 0, 2); \
    p->gif.registers = GIF_REGS2(GIF_REG_XYZ2, GIF_REG_XYZ2); \
    p++; \
    p->xyz2.x = xy[0]; \
    p->xyz2.y = xy[1]; \
    p->xyz2.z = 0; \
    p->xyz2.pad = 0; \
    p++; \
    p->xyz2.x = xy[2]; \
    p->xyz2.y = xy[3]; \
    p->xyz2.z = 0; \
    p->xyz2.pad = 0; \
    p++; \
    p->gif.tag = SCE_GIF_SET_TAG(2, 0, 0, 0, 0, 1); \
    p->gif.registers = GIF_REG_AD; \
    p++; \
    p->ad.data = g_GsEnvInitPacket.zbuf.ad.data; \
    p->ad.reg = g_GsEnvInitPacket.zbuf.ad.reg; \
    p++; \
    p->ad.data = g_GsEnvInitPacket.test.ad.data; \
    p->ad.reg = g_GsEnvInitPacket.test.ad.reg; \
    p++; \
    (ctx).cur = (R2Qw *)p; \
}

void rcefColorSendDma(void *, void *);

void *rcefColorDrawBuffered(void *prio, void *buf, u32 rgba, u8 blend, u8 fixedAlpha);
void rcefColorSendDma(void *priority, void *packet);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AF5A0);



void rcefColorDrawImmediate(void *unused, u32 rgba, u8 blend, u8 fixedAlpha)
{
    R2Pkt ctx;

    rcPacketDataInit(&ctx);
    rcPacketDataOpenAdr(&ctx, g_SgPacketPtr);
    RCEF_FADE_PACKET(ctx, rgba, blend, fixedAlpha);
    rcPacketDataCloseAdr(&ctx);
    rcPacketDataDraw(&ctx);
}


void MsScreenOffset(float a, float b);

void rcefScreenShake(RcefMainCtx *o)
{
    int mode;
    int odd;
    int idx;
    float amp;
    float s;
    float x;
    float y;

    if (o->shake.active == 0) {
        return;
    }
    mode = o->shake.mode;
    if (mode == 0) {
        return;
    }
    /* Odd modes shake horizontally. Modes 3 and up also decay over time. */
    odd = mode & 1;
    idx = (int)(o->shake.phase * 65536.0f / 6.2831854820251465f);
    s = eff_sin_t[((u32)(idx + 0x4000) >> 4) & 0xFFF];
    if (mode >= 3 && o->shake.duration > 0) {
        s *= (float)(o->shake.duration - o->shake.elapsed) / (float)o->shake.duration;
    }
    amp = (float)(o->shake.amplitude + rand() % o->shake.randomRange);
    if (odd != 0) {
        x = s * amp;
        y = 0.0f;
    } else {
        x = 0.0f;
        y = s * amp;
    }
    o->shake.phase += o->shake.phaseStep;
    o->shake.elapsed++;
    if (o->shake.elapsed <= o->shake.duration) {
        MsScreenOffset(x, y);
        return;
    }
    MsScreenOffset(0.0f, 0.0f);
    o->shake.active = 0;
}void rcefBlurUpdate(void *p);


/* overlay-resident (0x2000000+) helpers */
void func_201E1B0(int a, int b, int c, int d);
void func_201E210(int a, int b);
void rcefDummyLinkRefs(void);
void *rcefObjNew(void);
void rcefObjDelete(void *p);
void rcefObjInit(void *p);
void rcefObjFini(RcefObj *o);
void rcefObjResetFlags(RcefObj *o);
void rcefObjProc(RcefObj *o);


void rcVec3fMul(float *, float *, float *);

void rcefObjCalcLocalMatrix(RcefObj *o);


extern void rcefObjCalcParentMatrix(RcefObj *o, Matrix4 *parent);

INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AFAD8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AFBC0);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AFC38);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AFCE8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001AFD78);

void rcefObjCalcWorldMatrix(RcefObj *o)
{
    if (!(o->flagsBC & RCEF_OBJ_PARENT_READ) || (o->flagsBC & RCEF_OBJ_FOLLOW)) {
        rcefObjCalcParentMatrix(o, &o->parentMatrix);
        o->flagsBC |= RCEF_OBJ_PARENT_READ;
    }
    sceVu0MulMatrix(&o->worldMatrix, &o->parentMatrix, &o->localMatrix);
}

extern void rcefGetChrMatrix(int, int, float *);
extern int yiGetMatrixDObj(int, float *);

void rcefObjCalcParentMatrix(RcefObj *o, Matrix4 *parent);


void rcefObjLinkLast(RcefObj *first, RcefObj *sibling);

void rcefObjAddChild(RcefObj *parent, RcefObj *child);
void rcefObjLinkLast(RcefObj *first, RcefObj *sibling);
void rcefObjUnlink(RcefObj *o);
void rcefObjAttachChr(RcefObj *o, int character, int element);
void rcefObjAttachChrOpt(RcefObj *o, int character, int optPos);
int rcefObjIsParEnd(void *node);
int rcefObjIsAnimeEnd(void *p);
void rcefObjSetMode(RcefObj *o, u32 flags);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0090);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0300);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0440);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B04C8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B04D8);



void rcefObjClearMode(RcefObj *o) {
    o->flagsBC &= ~RCEF_OBJ_MODE_MASK;
}void rcefParInit(RcefPar *o);
void rcefParFini(void *b);
void rcefParSetup(RcefPar *o, FpPdtTbl *tbl, int index, void *matrix, void *scale, void *rgba);
void rcefParProc(void *b);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0540);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0590);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0628);




void rcefAnimeInit(RcefAnimation *o) {
    memset(o, 0, sizeof(*o));
    o->step = 0x200;
}void rcefAnimeFini(void *b);
void rcefAnimeStart(RcefAnimation *r, void *mdl, void *mtx, void *col);
void rcefAnimeProc(void *b);
void rcefAnimeDraw(RcefAnimation *o);
void rcefAnimeStep(RcefAnimation *o);
void rcefModelInit(RcefDrawObj *b);
void rcefModelFini(void *b);
void rcefSetupDraw(RcefDrawObj *o, int *mdl, float *mtx, float *col);


void rcefObjDrawModel(RcefDrawObj *effect);
void rcefObjDrawStub(RcefDrawObj *unused);
void rcefObjDraw(RcefDrawObj *draw);


static inline void storeEffectChannel(u8 *dst, s32 value)
{
    if (value >= 0) {
        *dst = value < 0x100 ? value : 0xFF;
    } else {
        *dst = 0;
    }
}void rcefObjDrawModel(RcefDrawObj *effect);
void rcefObjDrawStub(RcefDrawObj *unused);
void rcefTaskInit(W3Task *t);
void rcefTaskFini(W3Task *t);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0890);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B08B8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0900);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0B20);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0BD0);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0D10);



void rcefTaskProc(W3Task *t)
{
    do {
        t->flags &= ~RCEF_TASK_CONTINUE;
        if (t->fn[t->sp] != 0) {
            t->fn[t->sp](t);
        }
    } while (t->flags & RCEF_TASK_CONTINUE);
    if (t->fnExit != 0 && !(t->flags & RCEF_TASK_END)) {
        t->fnExit(t);
    }
}

void rcefTaskDestruct(W3Task *t)
{
    if (t->fnCleanup != 0) {
        t->fnCleanup(t);
    }
}void rcefTaskSetSeq(W3Task *t, W3TaskFn fn);
void rcefTaskSetSeqCont(W3Task *t, W3TaskFn fn);
void rcefTaskCallSeq(W3Task *t, W3TaskFn fn);
void rcefTaskCallSeqCont(W3Task *t, W3TaskFn fn);
void rcefTaskRetSeqCont_Inner(W3Task *t);
void rcefTaskRetSeqCont(W3Task *t);
void rcefTaskWait(W3Task *t, int frames);
void rcefTaskWaitSeq(W3Task *t);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0E28);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0E70);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0EC8);



void rcefTaskKill(W3Task *t)
{
    t->prev->next = t->next;
    t->next->prev = t->prev;
    rcefTaskDestruct(t);
    pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, t);
}void rcefTaskCtrlInit(RcefTaskCtrl *s);
void rcefTaskCtrlFini(RcefTaskCtrl *s);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B0FF8);



void rcefTaskCtrlProc(W3Task *t)
{
    W3Task *first;
    W3Task *cur;

    first = t;
    for (; t != 0; t = t->next) {
        rcefTaskProc(t);
    }
    t = first;
    while (t != 0) {
        if (t->flags & RCEF_TASK_END) {
            cur = t;
            t = t->next;
            rcefTaskKill(cur);
        } else {
            t = t->next;
        }
    }
}

void rcefTaskCtrlAdd(W3Task *t, W3Task *n) {
    for (; t != 0; t = t->next) {
        if (t->prio > n->prio) {
            t->prev->next = n;
            n->prev = t->prev;
            t->prev = n;
            n->next = t;
            break;
        }
    }
}int rcefTaskCtrlIsEnd(RcefTaskCtrl *s);
void rcefTaskWaitCueIdleSeq(W3Task *t);
void rcefTaskWaitMotionLevelSeq(W3Task *t);
void rcefTaskWaitParEndSeq(W3Task *t);
void rcefTaskWaitAnimeEndSeq(W3Task *t);
void rcefTaskWaitMotionSeq(W3Task *t);
void rcefTaskWaitMoveSeq(W3Task *t);


#ifndef FFX_PARTIAL_EE
/* rcefMainInit fills the resident effect context. Overlays also address
 * individual members of its scheduler, target list and screen effects. */
RcefMainCtx g_RcefMainCtx PAL_DATA("rcef_main_ctx") = { 0 };

/* rcefMainProcRunAfter removes translation before inverting this matrix. */
float g_RcefInvCameraRotMatrix[16] PAL_DATA("rcef_inv_camera_rot") = { 0 };
#endif

INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B1160);
INCLUDE_ASM("build/ee_asm/game/rc/rcefMain", func_001B1178);
