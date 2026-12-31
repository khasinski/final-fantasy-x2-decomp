/* tu_061 0x135510-0x135b90: low; unk_135510 (config/tu_map.tsv) */
/* The last Atel script functions of table 0, which the script interpreter calls by opcode; most change settings of
 * the game. They allow or forbid pause and soft reset, read the hard disk state, set the kind of sphere grid in the
 * save options and build the grid new, set the message speed, and switch the texts to English or back. One other
 * resets the save data to the start of a new game and reads the battle data. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/inventory_ids.h"
#include "ffx/menu_queue.h"

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char g_AtelTraceShapeEnable[];
extern const char g_AtelTraceWeaponInvisible[];
extern const char g_AtelTraceEdgeOn[];
extern const char g_AtelTraceEdgeOff[];
extern const char g_AtelTraceRippleOn[];
extern const char g_AtelTraceRippleOff[];
extern const char g_AtelTraceBubbleOn[];
extern const char g_AtelTraceBubbleOff[];
extern const char g_AtelTraceHddMode[];
extern const char g_AtelTraceHideEvent[];
extern const char g_AtelTraceForceHideOff[];
extern const char g_AtelTraceInitAbilityMap[];
extern const char g_AtelTraceInitAbilityMapDone[];
#else
#define ATEL_TRACE(args...) ((void)0)
int Native_023a_SetDolby(Actor *a, AtelOpState *op, ScriptCtx *ctx);


/* Later releases also wait for the initial battle data here. */
int Native_023d_SetStartGame(void) {
    MsSetSaveStartGame();
#ifndef FFX_MSG_EARLY
    MsBattleReadData();
    TkCdReadSync(0);
#endif
    return 1;
}int Native_023e_SepLock(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_023f_SetShapeEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_0240_SetWeaponInvisible(Actor *a, AtelOpState *op, ScriptCtx *ctx);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001415F0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141628);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141660);



int Native_0241_SetPauseEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;
    EvGameState *g = AtelGetCurCtrlWork();

    g->eventFlags.w = (g->eventFlags.w & ~ATEL_PAUSE_ENABLE) | (on << ATEL_PAUSE_ENABLE_SHIFT);
    return on;
}

int Native_024d_SetSoftResetEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;
    EvGameState *g = AtelGetCurCtrlWork();

    g->eventFlags.w = (g->eventFlags.w & ~ATEL_RESET_ENABLE) | (on << ATEL_RESET_ENABLE_SHIFT);
    return on;
}int Native_0242_GetHddStatus(void);
int Native_0243_GetHddInstallError(void);
int Native_0244_ChrFieldModeUpdate(void);
int Native_0245_EtBindDefaultSetBit11(void);
int Native_0246_EtBindDefaultClearBit13(void);
int Native_0247_EtBindDefaultSetBit13(void);
int Native_0248_EtBindDefaultClearBit12(void);
int Native_0249_EtBindDefaultSetBit12(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141768);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141788);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001417A8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001417C8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001417E8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141808);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141828);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141848);



int Native_024a_SetHddConfig(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    u32 *flags = &MsGetSaveMenu()->options.mask;
    int on = AtelPopStackInteger(a, ctx) != 0;

    ATEL_TRACE(g_AtelTraceHddMode, on);
    *flags = (*flags & ~(1 << SAVE_OPTION_HDD)) | (on << SAVE_OPTION_HDD);
    TkRefreshHDD();
    return on;
}int Native_024b_ChrSetHideEvent(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_024c_ForceDisableHide(Actor *a);


#ifndef FFX_TARGET_JP
int Native_0253_GetLang(void);
int Native_0255_GetSphereGridType(void);
int Native_0254_SetSphereGridType(Actor *a, AtelOpState *op, ScriptCtx *ctx);

#endif

int Native_0256_MsgWinSetItalic(Actor *a, AtelOpState *op, ScriptCtx *ctx);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001418D8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141978);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_00141990);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001419B0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001419B8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_config", func_001419C0);



int Native_0257_MsgWinClearExtraFlags(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int window = AtelPopStackInteger(a, ctx);

    AtelGetMesWinWork(window)->extraTypeFlags = 0;
    return window;
}
#endif

#ifndef FFX_MSG_EARLY
enum { LANGUAGE_SWAP_IDLE = -1, LANGUAGE_SWAP_PENDING = 0 };

void Native_0258_SetEnglishMode(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;

    if (on != TkGetSaveConfigEnglish()) {
        op->args.v0 = LANGUAGE_SWAP_PENDING;
        MsSetSaveConfigEnglish(on);
        TOSwapInternationalEnvInit(TkGetSaveConfigEnglish());
    } else {
        op->args.v0 = LANGUAGE_SWAP_IDLE;
    }
}

int Native_0258_SetEnglishMode_Poll(Actor *a, AtelOpState *op) {
    int result = 0;

    if (op->args.v0 == LANGUAGE_SWAP_PENDING) {
        if (TOSwapInternationalEnvExec()) {
            result = ATEL_POLL_DONE | ATEL_POLL_CONTINUE;
            op->args.v0 = LANGUAGE_SWAP_IDLE;
        }
    } else {
        result = ATEL_POLL_DONE | ATEL_POLL_CONTINUE;
    }
    return result;
}
#endif

#ifndef FFX_MSG_LEGACY
float Native_0259_SetMessageSpeed(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    float speed = AtelPopStackFloat(a, ctx);
    int language = AtelPopStackInteger(a, ctx);

    TkSetMessageSpeed(language, speed);
    return speed;
}int Native_025a_GetAsiaMode(void);

#endif
