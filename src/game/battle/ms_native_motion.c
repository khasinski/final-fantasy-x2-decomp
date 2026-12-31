/* tu_214 0x1e7af0-0x1ea000: low; ~Ms (config/tu_map.tsv) */
/* Script functions 0x70xx and 0x71xx that battle scripts use to steer a character: play motions and wait for them,
 * turn it, measure distance and direction to its target, set scale, transparency and speed, link it to another
 * character, attach or detach its weapon, apply its damage to the targets and read the result. ms_motion_trans turns
 * general motion numbers into motion ids by the character's idle motion and attack type; ms_effect.c uses it too. */
#include "common.h"
#include "ffx/battle_menu_ext.h"
#include "ffx/battle_core_ext.h"
#include "ffx/battle_excel.h"
#include "ffx/battle_tables.h"
#include "ffx/battle_party_stats.h"
#include "ffx/battle_number_event.h"
#include "ffx/battle_ids.h"
#include "ms_move.h"

enum {
    MOTION_WAIT = 1,
    MOTION_RETURN_FIRST = 12,
    MOTION_RETURN_SECOND = 13,
    MOTION_NO_BLEND = 0x8000,
    MOTION_SPEED_SHIFT = 8,
    SCALE_ALL_AXES = 7,
    BALL_MIN_FRAMES = 4,
    BALL_MAX_FRAMES = 20
};

int Native_7039_btlTerminateDeath(Actor *a);
int Native_710c_btlTerminateStone(Actor *a);
int Native_7031_btlStartMotion(Actor *a);
int ms_motion_trans(BtlChr *c, int motion);


int MsMotBinFrame(int id, BtlChr *c, int mot, int old_mot);
void Ch_MotionSetHokan(Chr *chr, int v);

int Battle_ScriptPlayMotion(Actor *a, void *unused, ScriptCtx *ctx, int attackReturn);
int Native_7007_btlSetMotion(Actor *a, AtelOpState *u, ScriptCtx *c);
int Native_706f_btlSetMotion2(Actor *a, AtelOpState *u, ScriptCtx *c);
int Native_70a3_btlSetMotionAbs(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int MsWaitMotionPick(Chr *w, BtlChr *c, int r);
int Native_7008_btlWaitMotion(Actor *ctx);
int Native_709d_btlWaitMotion_avoid(Actor *a);
int Native_702b_btlCheckMotion(Actor *ctx);
int Native_7003_btlDirTarget(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
int Native_7006_btlDirBasic(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7108_btlDirBasic2(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7057_btlDirMove(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7112_btlDirMove2(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7115_btlDirResetLeave(Actor *a);
s32 Native_7023_btlDistTarget(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
s32 Native_70c1_btlDistTarget2(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
int Native_7045_btlDistTargetFrame(Actor *a, AtelOpState *unused, ScriptCtx *ctx);


#ifndef FFX_TARGET_JP
float MsCueMoveSpeed(BtlChr *c);

#endif

int Native_70b0_btlDistTargetFrame2(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_70b6_btlDistTargetFrameSpd(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7077_btlDistTargetFrameBall(Actor *a, AtelOpState *unused, ScriptCtx *ctx);


int Native_700e_btlSetDamage(Actor *ctx, AtelOpState *unused, ScriptCtx *arg)
{
    int v = AtelPopStackInteger(ctx, arg);
    u8 id = *AtelGetBattleIdAdrs2(ctx);

    if (id != BTL_NO_ACTOR) {
        MsSetDamage(id, v, 0);
    }
    return 0;
}

int Native_7013_btlChrSp(Actor *a, AtelOpState *unused, ScriptCtx *ctx) {
    float f = AtelPopStackFloat(a, ctx);
    int id = *AtelGetBattleIdAdrs2(a);
    if (id != BTL_NO_ACTOR) {
        BtlChr *c = MsGetChr(id);
        if (c->chr != 0) {
            Ch_SetSp(c->chr, f);
        }
    }
    return 0;
}int Native_701c_btlSetMotionLevel(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
int Native_701d_btlGetMotionLevel(Actor *a);
int Native_7026_btlSetWeak(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
int Native_7027_btlGetWeak(Actor *a);
int Native_701f_btlChgWaitMotion(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EB8E0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EB940);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EB988);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EB9E0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBA28);



/* Return the angular sector relative to the character's facing. The second mode
 * offsets the boundaries by half a sector so that sector zero faces forward. */
int MsGetDirDivide(float *from, float *to, int id, int div, int full) {
    float base;
    float ang;
    int q;
    int r;

    MsGetChrDir(id, &base);
    base = MsNearRag(0.0f, base);
    if (MsPointLen(from, to) == 0.0) {
        ang = 0.0f;
    } else {
        MsVectorRect2Polar(from, to, &ang, 0, 0);
        ang = MsNearRag(base, ang) - base;
    }
    if (full != 0) {
        q = (ang * 180.0f / 3.1415927f + 360.0f) * (float)div / 360.0f;
        r = q % div;
    } else {
        q = (ang * 180.0f / 3.1415927f + 360.0f) * (float)div / 180.0f;
        r = (q + 1) % (div * 2);
        r /= 2;
    }
    return r;
}int MsGetBasicDivide(int id, int div, int mode);
int Native_700d_btlDirPos(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBC28);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBD80);



int Native_708f_btlDirPosBasic(Actor *a, AtelOpState *unused, ScriptCtx *ctx) {
    int v = AtelPopStackInteger(a, ctx);
    return MsGetBasicDivide(*AtelGetBattleIdAdrs2(a), v, 1);
}int Native_7107_btlDirPosBasic2(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7028_btlSetScale(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_70bf_btlSetBindScale(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
float Native_70c0_btlGetHeight(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
float Native_702e_btlMoveTargetDist(Actor *a, AtelOpState *u, ScriptCtx *c);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBE68);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBF08);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EBFC8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC038);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC0A8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC108);



float Native_7059_btlMoveTargetDist2D(Actor *a, AtelOpState *u, ScriptCtx *c) {
    int v = AtelPopStackInteger(a, c);
    u8 id = *AtelGetBattleIdAdrs2(a);
    if (id != BTL_NO_ACTOR) {
        return MsGetMoveTargetDist(id, v, 1);
    }
    return 0.0f;
}s32 Native_7032_btlSetChrBtlDir(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
int Native_7036_btlSetTrans(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
s32 Native_7094_btlSetTransVisible(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
int Native_703a_btlSetSpeed(Actor *a, AtelOpState *u, ScriptCtx *ctx);
int Native_704d_btlSetDeathLevel(void);
int Native_704e_btlSetDeathPattern(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
void Native_704b_btlReqMotion(Actor *a, int *out, ScriptCtx *ctx);
int Native_704b_btlReqMotion_Poll(int unused, int *result);
void Native_7075_btlReqWeaponMotion(Actor *a, int *out, ScriptCtx *ctx);
int Native_7075_btlReqWeaponMotion_Poll(int unused, int *result);
int MsAnyChrMotion(int mask);
void Native_704c_btlWaitReqMotion(Actor *ctx, int *out, ScriptCtx *arg);
int Native_704c_btlWaitReqMotion_Poll(Actor *ctx, int *p);
int Native_7100_btlCheckReqMotion(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
int Native_7052_btlChrLink(Actor *a, AtelOpState *unused, ScriptCtx *ctx);


struct Chr;

int Native_7054_btlSetChrPosElem(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7058_btlCheckMotionNum(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_706b_btlSetModelHide(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_7073_btlAttachWeapon(Actor *a, AtelOpState *unused, ScriptCtx *ctx);


#ifndef FFX_TARGET_JP
int Native_7125_ChrAttachWeapon(Actor *ctx);
int Native_7123_ChrAttachWeapon(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);

#endif

int Native_7074_btlDetachWeapon(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_707a_btlGetCalcResult(Actor *ctx, AtelOpState *unused, ScriptCtx *arg);
int Native_70e4_btlGetCalcResultLimit(Actor *a, AtelOpState *unused, ScriptCtx *ctx);


INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC1D8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC2C8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC368);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC3E8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC498);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC500);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_motion", func_001EC508);
