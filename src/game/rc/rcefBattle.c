/* tu_170 0x1a21e0-0x1a43b0: low; ~rcef (config/tu_map.tsv) */
/* Helper functions for the battle effects built on the rcef module; many effect overlays call them. They find
 * characters and read their position, direction and element matrices, list the targets of an effect, change palettes,
 * and start screen color, shake and blur. They also play the sounds and vibration of the effect's resource file. The
 * first functions are waiting steps for rcef tasks. */
#include "common.h"
#include "ffx/oef2.h"
#include "ffx/oef2_sound.h"
#include "ffx/model_draw.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/battle_party_stats.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/rc_vu0.h"

Chr *Ch_HandleGetNext(void);

/* character, battle and oef2 entry points used by the effect script commands below */
void MsEffectReady(int id, int flag);
void MsSetMove(int id, int mode, int targetId, float initialSpeed, int frames, int accelRatio, int brakeRatio,
               float targetOffset, float offset14C, float heightScale, float verticalAccel);
int MsSetChrPos(int id, float *pos);
extern s32 g_RcefMainCaster;

enum {
    RCEF_CUE_MASK = 0x800, /* matches resources selected by rcefMainInit */
    RCEF_VIBRATE_SLOT = 7,
    RCEF_CHR_IMAGE_BASE = 0x3C00,
    RCEF_CHR_CLUT_BASE = 0x2EE0,
    RCEF_LIGHT_UNITY = 0x80
};

void rcefTaskWaitOnlyTaskSeq(W3Task *t);
void rcefTaskWaitColorSeq(W3Task *t);
void rcefTaskWaitShakeSeq(W3Task *t);
void rcefTaskWaitBlurSeq(W3Task *t);
void rcefTaskWaitMotionFrameStopSeq(W3Task *t);
void rcefTaskWaitEffectFlagSeq(W3Task *t);
void rcefTaskWaitSoundCueSeq(W3Task *t);


/* Effect-owned copy of a character's model packets and draw state. */
typedef struct RcefChrDraw {
    s32 w00;
    Chr *chr;
    MdcHdr *models;
    u8 pad0C[4];
    OpMdDrawBlock draw;
    Matrix4 projected;     /* 0x80 */
    Matrix4 root;          /* 0xC0 */
} RcefChrDraw;

void *rcefChrAlloc(void);
void rcefChrDelete(void *obj);


void rcefChrInit(void *work)
{
    RcefChrDraw *obj = work;
    OpMdDrawReq *sub = &obj->draw.request;

    obj->w00 = 0;
    obj->chr = 0;
    obj->models = 0;
    memset(&obj->draw, 0, sizeof(obj->draw));
    sub->flags = RCEF_MODEL_FLAGS;
    sub->workBuffer = g_SgPacketPtr;
    *(u8 *)&sub->alphaBlend = RCEF_ALPHA_SOURCE_OVER;
    sub->color.channel[3] = RCEF_LIGHT_UNITY;
    sub->color.channel[2] = RCEF_LIGHT_UNITY;
    sub->color.channel[1] = RCEF_LIGHT_UNITY;
    sub->color.channel[0] = RCEF_LIGHT_UNITY;
    sub->matrix = &obj->projected;
    sub->lightColors = Sg_GetLightColorMatrix();
    sub->lightPositions = Sg_GetLightDirMatrix();
    sub->localMatrix = &obj->root;
    sub->lightLevel = RCEF_LIGHT_UNITY;
    sub->baseLevel = RCEF_LIGHT_UNITY;
    sceVu0UnitMatrix(&obj->projected);
    sceVu0UnitMatrix(&obj->root);
}void rcefChrFini(void *work);


int op_mdc_size_get(Chr *chr, int mode, int skipHidden);

void rcefChrNew(RcefChrDraw *o, int id, int mode, int skipHidden);
void rcefChrDraw(RcefChrDraw *obj);


enum {
    RCEF_TARGET_SLOTS = 16,
    RCEF_TARGET_ALIGNED = 1,
    RCEF_TARGET_DONE = 2
};

typedef struct RcefTarget {
    u16 flags;
    s16 timer;
    s32 id;
    float distance;
    float angle;
    float height;
    u8 pad14[0xC];
    Vec4 direction;
} RcefTarget;

typedef struct RcefTargetGroup {
    RcefTarget slots[RCEF_TARGET_SLOTS];
    s16 count;
    s16 init_timer;
    float originAngle;
    u8 pad308[8];
    float center[4];
} RcefTargetGroup;

extern RcefTargetGroup g_RcefTargetGroup;
extern s16 g_RcefTargetCount;
extern s16 g_RcefTargetDelay;
extern float g_RcefTargetOriginAngle;
extern float g_RcefTargetCenter[4];

extern float rcefGetChrDir(int id);
extern float rcefDirToAngle(float direction);
extern void rcefGetChrPosOpt(int id, int optPos, float *position);
extern float rcefVecToAngle(Vec4 *v);

void rcefSetTargets(int casterAnchor, int casterUseOptPos, int targetAnchor, int targetUseOptPos);

void rcefAngleToDir(Vec4 *out, float angle);

void rcefTargetUpdateAngle(float angle);
s32 rcefTargetIsDone(s32 index);
void rcefTargetClear(int i);
int rcefTargetGetCount(void);
void rcefTargetSetDelay(int frames);
float rcefTargetGetDist(s32 index);
float rcefTargetGetOriginAngle(void);
float rcefTargetGetAngle(s32 index);
float rcefTargetGetHeight(s32 index);
void rcefGetTargetCenter(float *dst);
int rcefIsBattle(void);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B15E8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B17B8);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1BB0);



Chr *rcefGetChrHandle(int id)
{
    if (rcefIsBattle() != 0) {
        return MsGetChrHandle(id);
    }
    return AtelGetCharHandleFromBindPC(id);
}Chr *rcuiMotionProc(int chrId);
void rcefEffectReady(s32 ready);
void rcefResetCasterMotion(void);
void rcefSetMove(int id, int mode, int targetId, int frames, int accelRatio, int brakeRatio,                  float initialSpeed, float targetOffset, float offset14C, float heightScale, float verticalAccel);
void rcefSetMotion(int id, int motionId);
void rcefResetMotion(s32 id);
void rcefShuffleTargets(void);
void rcefReverseList(void);
void MsSetChrPos_thunk(s32 id, float *position);
void rcefSetChrDirTarget2(s32 id, s32 targetId, s32 rampFrames, s32 holdFrames);
void rcefSetChrDirTarget(s32 id, s32 rampFrames, s32 holdFrames);
void rcefBindEffDrawOn(Chr *chr);
void rcefBindEffDrawOff(Chr *chr);
void rcefScaleMatrix100(float *matrix);
void rcefScaleMatrix001(float *matrix);
void rcMat4fSetScale001(float *p);
void rcMat4fSetScale0001(float *p);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1C18);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1E78);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1EB8);



void rcefVecToField(float *v)
{
    float k = -RC_ANGLE_PER_RADIAN;

    vu0_scale_xyz_vf31(v, k);
    k = RC_QUARTER_TURN;
    v[1] -= k;
}void rcefGetChrMatrix(int id, int element, float *matrix);
void rcefGetChrMatrixY0(int id, int element, float *matrix);
void rcefGetChrMatrixOpt(int id, int optPos, float *matrix);
void rcefGetChrMatrixOptY0(int id, int optPos, float *matrix);
void rcefGetChrPos(int id, int element, float *position);
void rcefGetChrElemPos(int id, int element, float *local, float *world);
void rcefGetChrPosY0(int id, int element, float *position);
void rcefGetChrPosOpt(int id, int optPos, float *position);
void rcefGetChrPosOptY0(int id, int optPos, float *position);
int rcefGetChrElemNo(int id, int optPos);
float rcefGetChrFixHeight(int id);
float rcefGetChrEyeHeight(int id);
float rcefGetChrWidth(int id);
float rcefGetChrWidthBtl(int id);


int MsSetChrDirF(int id, float v);
void rcefSetChrDirAngle(s32 id, float angle);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1F30);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B1FA0);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B2020);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B2120);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B21A0);



float rcefGetChrDir(int id) {
    float v = 0.0f;

    MsGetChrDir(id, &v);
    v = rcefAngleWrap(v);
    return v;
}

double fmod(double, double);

#define RCEF_FULL_TURN_RAD 6.2831855f
#define RCEF_HALF_TURN_RAD 3.1415927f
float rcefAngleWrap(float angle);
INCLUDE_ASM("build/ee_asm/game/rc/rcefBattle", func_001B2320);



float rcefVecToAngle(Vec4 *v) {
    float r = acosf(-v->z);

    if (v->x > 0.0f) {
        r = RCEF_FULL_TURN_RAD - r;
    }
    return r;
}

void rcefAngleToDir(Vec4 *out, float angle) {
    out->x = -sinf(angle);
    out->y = 0.0f;
    out->z = -cosf(angle);
    out->w = 0.0f;
}float rcefDirToAngle(float direction);
float rcAngleDiff(float a, float b);
void MsSetChrVisible_thunk(s32 id, s32 visible);
void rcefWeaponSetHide(s32 id, s32 visible);
void rcefWeapon2SetHide(s32 id, s32 visible);


/* EE rand() returns a 31-bit value. Map each component to [-1, 1]. */
#define RCEF_RANDOM_COMPONENT() ((float)rand() * (1.0f / 2147483648.0f) * 2.0f - 1.0f)

void rcefRandomDir3D(Vec4 *v);
void rcRandomDirXZ(Vec4 *v);


/* The sine table has 4096 entries per turn. The interpolator supplies
 * 16-bit phase angles and discards the low four fractional bits. */
static inline float rcefSinPhase(float phase)
{
    return eff_sin_t[((u32)(int)phase >> 4) & 0xFFF];
}float rcefLerp(int mode, float start, float end, float t);
void rcefColorSet(u8 r, u8 g, u8 b, u8 a, int frames);
void rcefColorFade(u8 startR, u8 startG, u8 startB, u8 startA, u8 endR, u8 endG, u8 endB, u8 endA, int frames);
void rcefColorSwap(void);
void rcefSetDamage(s32 targetSelector, s32 flags);
void rcefScreenShakeStart(int mode, int duration, int amplitude, int randomRange, float phaseStep);
void rcefBlurStart(int mode, int intensity, int duration);
void rcefCreateChrClut(s32 id);
void rcefCalcChrClutAddMul(int id, float *add, float *mul);
void rcefDisposeChrClut(s32 id);
void rcefSetChrOrgMatrix(s32 id, float *matrix);


extern float g_RcefChrBaseMatrix[16];
float Ch_GetDataScale(Chr *);
void Ch_GetScale(Chr *, float *, float *, float *);

void rcefSetChrBaseMatrix(s32 id, float *src, float *dst);
void rcefResetChrBaseMatrix(s32 id);


extern void rcefVecToField(float *v);
extern void rcMat4fSetScale001(float *m);

void rcefCalcChrRotMatrix(int id, void *dst, float *rotation);


extern void rcMat4fSetScale0001(float *m);

void rcefCalcChrElemRotMatrix(int id, int elem, float *dst, float *rotation);
void rcefCalcChrElemRotBaseMatrix(int id, int elem, float *dst, float *rotation);
void rcefCalcChrElemRotMatrixAng(int id, int elem, float *dst, float *rotation, float yaw);
void rcefGetChrElemOff(int id, int element, float *out);
void rcefGetChrElemOffOpt(s32 id, s32 optPos, float *out);
void rcefGetChrFrontVec(int id, Vec4 *out);
void rcefCalcRotMatrix(float *m, float *rot);
void rcefPlaySe(s32 id);
void rcefPlayStream(s32 id, s32 cue);
void rcefPlaySeIfCueIdle(s32 id);
void rcefSetVibrate(s32 id, s32 effect);


#ifndef FFX_PARTIAL_EE
/* rcefSetTargets clears the sixteen slots together with the target count,
 * initial delay, angle and center that follow them. */
RcefTargetGroup g_RcefTargetGroup PAL_DATA("rcef_target_group") = { 0 };
#endif
