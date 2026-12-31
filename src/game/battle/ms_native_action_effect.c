/* tu_215 0x1ea000-0x1ef4e8: low; unk_1EA000 (config/tu_map.tsv) */
/* ATEL script functions of the battle group (0x70xx and 0x71xx) that start visual effects on a character: normal and
 * hit effects, critical hits, the weapon afterimage and the bind effect. They also start magic effects and wait until
 * the normal effects of a character are over. The first four do other work: two read the result of Wakka's overdrive
 * reels, one forces the camera at the end of an action, one returns the number of Doublecast actions. */
#include "common.h"
#include "ffx/effect_overlay.h"
#include "ffx/battle_excel.h"
#include "ffx/battle_tables.h"
#include "ffx/battle_party_stats.h"
#include "ffx/battle_number_event.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_queue.h"
#include "ffx/battle_ui_ext.h"
#include "ffx/menu_caption.h"
int Native_710e_btlGetWakkaLimitSkill(void);
int Native_710f_btlGetWakkaLimitNum(void);
void Native_711b_btlSetCameraStandard(Actor *a, AtelOpState *op, ScriptCtx *ctx);
s8 Native_711e_BtlGetCommand3029Count(void);
int Native_7017_btlSetNormalEffect(Actor *a, AtelOpState *op, ScriptCtx *ctx);


int Native_7082_btlSetFreeEffect(Actor *a, AtelOpState *op, ScriptCtx *ctx)
{
    int entry = AtelPopStackInteger(a, ctx);
    int table = AtelPopStackInteger(a, ctx);

    return MsSetChrEffect(*AtelGetBattleIdAdrs2(a), table, EFFECT_KIND_CHARACTER, entry, 1);
}int Native_7083_btlSetAfterImage(Actor *a, AtelOpState *op, ScriptCtx *ctx);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F13B0);



int Native_7084_btlResetAfterImage(Actor *ctx)
{
    MsResetAfterImage(MsGetChr(*AtelGetBattleIdAdrs2(ctx)));
    return 0;
}

int Native_7062_btlSetHitEffect(Actor *a, AtelOpState *op, ScriptCtx *ctx)
{
    int entry = AtelPopStackInteger(a, ctx);
    int table = AtelPopStackInteger(a, ctx);

    return MsSetChrEffect8(*AtelGetBattleIdAdrs2(a), table, entry, 1);
}

int Native_7090_btlSetCriticalEffect(Actor *a, AtelOpState *op, ScriptCtx *ctx)
{
    int v = AtelPopStackInteger(a, ctx);

    MsEtCriticalEffect(*AtelGetBattleIdAdrs2(a), v);
    return 0;
}int Native_70d3_btlSetNomEff(Actor *a, AtelOpState *unused, ScriptCtx *ctx);
int Native_70e5_btlSetNomEffReg(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_70e6_btlSetHitEffReg(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_70d4_btlSetHitEff(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_705d_btlSetBindEffect(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_705e_btlResetBindEffect(Actor *a);
int Native_7020_btlCheckStartEffect(Actor *a);
int Native_7040_btlMagicStart(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_7041_btlMagicEnd(Actor *a);
int Native_7051_btlWaitNormalEffect(Actor *ctx);


INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F1558);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F1620);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F16C0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F1760);
INCLUDE_ASM("build/ee_asm/game/battle/ms_native_action_effect", func_001F1800);
