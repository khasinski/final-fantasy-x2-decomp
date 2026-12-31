/* tu_078 0x145938-0x148660: low; ~Atel (config/tu_map.tsv) */
/* Moves the Atel event script world into a battle and back. Before a battle it stores the state of the actors,
 * lights, guide map and field particles and switches the music. The battle end callback starts the battle end entries
 * of the script and queues steps: first a movie or an effect if one was set, then restoring music, sound effects, map
 * and characters. It also initializes the Atel system at start and does the soft reset and the game over reset. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_movie.h"
#include "ffx/atel_actor_table.h"
#include "ffx/atel_rumble.h"
#include "ffx/chr_atel_ext.h"
#include "ffx/chr_motion_names.h"
#include "ffx/battle_ids.h"
#include "ffx/op_pad.h"
#include "ffx/menu_screens.h"
#include "ffx/yi_map.h"

enum { MOTION_FIELD = 0, MOTION_SWIM = 2 };
enum { LINK_KEEP_MOTION = 0x80, ACTOR_RESTORED = 1 };
enum { MUSIC_BATTLE = 0x10, MUSIC_FADE_FRAMES = 120 };
enum { REWARDS_MENU = ATEL_RESERVED_MENU | TK_MENU_MODE_BTL_END | 2 };

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char g_AtelTraceElemId[];
extern const char g_AtelTraceBindFP[];
extern const char g_AtelTraceBindDobj[];
extern const char g_AtelTraceBindMap[];
extern const char g_AtelTraceBindFPPos[];
extern const char g_AtelTraceRecoverSwim[];
extern const char g_AtelTraceRecoverField[];
extern const char g_AtelTraceHideElem[];
extern const char g_AtelTraceWorkRestore[];
extern const char g_AtelTraceHitRecover[];
extern const char g_AtelTraceHideActor[];
extern const char g_AtelTraceShadowMode[];
extern const char g_AtelTraceResetMotion[];
extern const char g_AtelTraceRestartBattle[];
extern const char g_AtelTraceSepWait[];
extern const char g_AtelTraceSepStop[];
extern const char g_AtelTraceFadeBG[];
extern const char g_AtelTraceStopMusic[];
extern const char g_AtelTracePushRenderState[];
extern const char g_AtelTraceBattleFPStart[];
extern const char g_AtelTraceHitKeep[];
extern const char g_AtelTraceWorkSwap[];
extern const char g_AtelTraceKeepMotion[];
extern const char g_AtelTraceSaveSphereHide[];
extern const char g_AtelTraceBattleFPDone[];
extern const char g_AtelTraceBattleGuideMapStart[];
extern const char g_AtelTraceBattleGuideMapDone[];
extern const char g_AtelTraceRemoveForBattle[];
extern const char g_AtelTraceDisposeStatus[];
extern const char g_AtelTraceGravityMode[];
extern const char g_AtelTraceMotionGroupField[];
extern const char g_AtelTraceMotionGroupSwim[];
extern const char g_AtelTraceDisposeMotion[];
extern const char g_AtelTraceDropElem0[];
extern const char g_AtelTraceDisposeElem0[];
extern const char g_AtelTraceDisposeDataElem0[];
extern const char g_AtelTraceDisposedElem0[];
extern const char g_AtelTraceDropElem1[];
extern const char g_AtelTraceDisposeElem1[];
extern const char g_AtelTraceDisposeDataElem1[];
extern const char g_AtelTraceDisposedElem1[];
extern const char g_AtelTraceDisposeElem[];
extern const char g_AtelTraceDisposeDataElem[];
extern const char g_AtelTraceDisposedElem[];
extern const char g_AtelTraceDropChr[];
extern const char g_AtelTraceDisposeChr[];
extern const char g_AtelTraceDisposeDataChr[];
extern const char g_AtelTraceDisposedChr[];
extern const char g_AtelTraceBattleScene[];
extern const char g_AtelTraceBattleActor[];
extern const char g_AtelTraceBattleTag[];
extern const char g_AtelTraceClearBattleSep[];
extern const char g_AtelTraceClearSoundDone[];
extern const char g_AtelTraceNoRecoverFadeOut[];
extern const char g_AtelTraceWaitClearSep[];
extern const char g_AtelTraceOtakara[];
extern const char g_AtelTraceRecoverCross[];
extern const char g_AtelTraceRecoverFadeOut[];
extern const char g_AtelTraceRestartBG[];
extern const char g_AtelTraceReadFieldTex[];
extern const char g_AtelTraceReadTexDone[];
extern const char g_AtelTraceReadFieldObj[];
extern const char g_AtelTracePopRenderState[];
extern const char g_AtelTraceReadObjDone[];
extern const char g_AtelTraceRecoverFP[];
extern const char g_AtelTraceRecoverFPDone[];
extern const char g_AtelTraceRecoverMap[];
extern const char g_AtelTraceBattlePos[];
extern const char g_AtelTraceBattleAngle[];
extern const char g_AtelTraceDropMotion[];
extern const char g_AtelTraceHideRikku[];
extern const char g_AtelTraceShowRikku[];
extern const char g_AtelTraceSaveSphereRecover[];
extern const char g_AtelTraceReadChr[];
extern const char g_AtelTraceReadElem[];
extern const char g_AtelTraceReadField[];
extern const char g_AtelTraceReadSwim[];
extern const char g_AtelTraceRestartChr[];
extern const char g_AtelTraceRestartBindEffect[];
extern const char g_AtelTraceRestartBindEffectOn[];
extern const char g_AtelTraceRestartElem[];
extern const char g_AtelTraceRecoverUc[];
extern const char g_AtelTraceRestartFadeBG[];
extern const char g_AtelTraceRecoverDone[];
extern const char g_AtelTraceForceTag[];
extern const char g_AtelTraceForceTagDone[];
extern const char g_AtelTraceFadeMovie[];
extern const char g_AtelTraceFadeMovieWhite[];
extern const char g_AtelTraceFadeMovieNormal[];
extern const char g_AtelTraceMovieDone[];
extern const char g_AtelTraceEffectReadError[];
extern const char g_AtelTraceEffectReadDone[];
extern const char g_AtelTraceEffectStart[];
extern const char g_AtelTraceEffectId[];
extern const char g_AtelTraceEffectEndWait[];
extern const char g_AtelTraceEffectWaitDone[];
extern const char g_AtelTraceFreeCamera[];
extern const char g_AtelTraceNoWinForm[];
extern const char g_AtelTraceWinForm[];
extern const char g_AtelTraceNoWinFadeOut[];
extern const char g_AtelTraceWinFadeOut[];
extern const char g_AtelTraceNoFanfare[];
extern const char g_AtelTraceFanfare[];
extern const char g_AtelTraceKeepRecover[];
extern const char g_AtelTraceEndCallback[];
extern const char g_AtelTraceExitType[];
extern const char g_AtelTraceRecoverType[];
extern const char g_AtelTraceBattleType[];
extern const char g_AtelTraceRecoverEffect[];
extern const char g_AtelTraceRecoverOtakara[];
extern const char g_AtelTraceRegistEffectDone[];
extern const char g_AtelTraceOpenOtakara[];
extern char g_AtelTraceJump[];
extern const char g_AtelTraceSoundStatus[];
extern const char g_AtelTraceSoundError[];
extern int SndSqsIopSoundErrorStatus(void);
extern void AtelDebugSoundStatus(int x, int y, const char *label, u32 status);
#else
#define ATEL_TRACE(args...) ((void)0)
#endif

Chr *Ch_WorkSwap(Chr *pool);

void AtelInitBattleEndStatus(void);


typedef struct Str5 {
    char b[5];
} Str5;
extern Str5 g_AtelInitNameFromLang1Src;
extern Str5 g_AtelInitNameToLang1Src;
extern char g_AtelHexZeroString[];
extern void TkInitMessageSpeed(void);
extern void Atel_PlayTimeUpdate(void);
extern AtelOperation g_AtelNativeTableId1[];
extern AtelOperation g_AtelNativeTableId0[];
extern AtelOperation g_AtelNativeTableId12[];
extern AtelOperation g_AtelNativeTableId6[];
extern AtelOperation g_AtelNativeTableId9[];
extern AtelOperation g_AtelNativeTableId5[];
extern AtelOperation g_AtelNativeTableId4[];
extern AtelOperation g_AtelNativeTableId11[];
extern AtelOperation g_AtelNativeTableId7[];
extern AtelOperation g_AtelNativeTableId8[];
extern AtelOperation g_AtelNativeDebugOpTable[];

void AtelInitTotal(void);
void AtelInitSaveWork(void);


int AtelGetElemId(int pcId, int attachment)
{
    int modelId;

    switch (attachment) {
    case MODEL_ARMOR:
        modelId = MsGetSaveChrArmorModel(pcId);
        break;
    case MODEL_WEAPON:
    default:
        modelId = MsGetSaveChrWeaponModel(pcId);
        break;
    }
    ATEL_TRACE(g_AtelTraceElemId, pcId, attachment, modelId);
    return modelId;
}void AtelDisposeFPForBattle(Actor *a);
void AtelRecoverFPFromBattle(Actor *a);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153388);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001533F0);



void AtelReadSavedSystemMotionGroups(Actor *a)
{
    if (a->flags34.b.savedMotionGroups & ATEL_SAVED_MGRP_2) {
        ATEL_TRACE(g_AtelTraceRecoverSwim, a->bindingId);
        ChN_ReadSystemMGRP(a->bindingId, MOTION_SWIM);
    }
    if (a->flags34.b.savedMotionGroups & ATEL_SAVED_MGRP_0) {
        ATEL_TRACE(g_AtelTraceRecoverField, a->bindingId);
        ChN_ReadSystemMGRP(a->bindingId, MOTION_FIELD);
    }
}void Atel_SetElemsHideEventShadowOff(Actor *a, int hide);
void Atel_RestoreActorModel(Actor *actor, s32 keepMotion, s32 applyPartyMask);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001535A8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153660);



void Atel_SetRunInBattle(void)
{
    int i;
    int n;
    EvGameState *saved;

    ATEL_TRACE(g_AtelTraceRestartBattle);
    if (AtelGetCtrlWorkStatus(ATEL_EVENT_CTRL)) {
        i = 0;
        saved = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);
        n = AtelGetCtrlworkActorTotal(AtelGetCurCtrlWork());
        for (; i < n; i++) {
            AtelGetBasicWork(i)->flags34.w |= ATEL_ACTOR_BATTLE_RESUMED;
        }
        AtelSetCurrentCtrl(saved);
    }
}int Atel_BattleMusicStep(s32 *st);
void AtelEventSetUpForBattleMusic(void);
void AtelEventSetUpForBattle(int unused);


extern void Atel_SaveLights(void);
extern int Yn_GuideMapGetMapNo(void);

void AtelEventRemoveForBattle(int battleMapNo);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153868);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_battle/rodata", jtbl_00486430);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153B00);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153B40);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00153D60);



void Atel_RequestBattleEndEntries(int battleKey)
{
    ScrBlobQ *script = g_AtelCurCtrlWork->script;
    int off;

    if (script != 0 && (off = script->battleEndSignalsOffset) != 0) {
        AtelBattleEndTable *table = (AtelBattleEndTable *)((u8 *)script + off);
        u32 i;

        for (i = 0; i < table->count; i++) {
            int key = table->signals[i].battleKey;
            ATEL_TRACE(g_AtelTraceBattleScene, key);
            if (key == battleKey || AtelGetBattleEndTagAlways() != 0) {
                u16 receiver = table->signals[i].receiver;
                u16 entry = table->signals[i].entry;

                ATEL_TRACE(g_AtelTraceBattleActor, receiver);
                ATEL_TRACE(g_AtelTraceBattleTag, entry);
                AtelRegistSignal(ATEL_NO_ACTOR, receiver, ATEL_SIGNAL_REQUEST, ATEL_ACTOR_SLOTS - 1, entry);
                AtelDecodeSignal(receiver, ATEL_CURRENT_SLOT);
            }
        }
    }
}void Atel_TraceClearBattleSep(void);


extern u8 g_AtelBattleEndMusicStepCount;

INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001542B8);

int Atel_BattleEndMusicStep(s32 *state)
{
    int ret = 0;

    switch (*state) {
    case 0:
        *state = 1;
        break;
    case 1:
        if (SndIsReadStatus_thunk() == 0) {
            ATEL_TRACE(g_AtelTraceClearSoundDone);
            if (AtelGetKeepPlayStatusRecover() != 0) {
                *state = 2;
            } else {
                if (SndGetNowPlayMusic() >= 0 && AtelGetKeepPlayStatusOtakara() == 0) {
                    ATEL_TRACE(g_AtelTraceNoRecoverFadeOut);
                    SndMusicVolumeFadeOut(SndGetNowPlayMusic(), MUSIC_FADE_FRAMES);
                }
                ret = 1;
            }
        } else {
            g_AtelBattleEndMusicStepCount++;
#ifdef FFX_TARGET_SEP28
            if (g_AtelBattleEndMusicStepCount & 0x20) {
                printf(g_AtelTraceWaitClearSep);
            }
#endif
        }
        break;
    case 2:
        if (AtelGetMusicNumber() >= 0) {
            SndMusicRead(AtelGetMusicNumber());
        }
        *state = 3;
        break;
    case 3:
        if (SndSyncMusicStandby(0) == 0) {
            ATEL_TRACE(g_AtelTraceOtakara, AtelGetKeepPlayStatusOtakara());
            if (AtelGetKeepPlayStatusNoStopFanfare() == 0 && AtelGetKeepPlayStatusOtakara() == 0) {
                if (AtelGetMusicNumber() >= 0) {
                    ATEL_TRACE(g_AtelTraceRecoverCross);
                    SndMusicCrossStart(AtelGetMusicNumber(), MUSIC_FADE_FRAMES);
                } else {
                    ATEL_TRACE(g_AtelTraceRecoverFadeOut);
                    SndMusicVolumeFadeOut(SndGetNowPlayMusic(), MUSIC_FADE_FRAMES);
                }
            }
            ret = 1;
        }
        break;
    }
    return ret;
}

/* Transfer the next sound group in use and wait for it (state 2), or go on when none is left (state 5). */
static inline void AtelBattleEndNextSepGroup(s32 *state)
{
    while (g_AtelBattleEndSepGroup < 7) {
        int mask = AtelGetSepGroupMask();
        int group = g_AtelBattleEndSepGroup++;

        if ((mask >> group) & 1) {
            Atel_TransSepGroup(g_AtelCurCtrlWork->script, g_AtelCurCtrlWork->sepHeader, 0, group, 1);
            *state = 2;
            return;
        }
    }
    *state = 5;
}

int Atel_BattleEndSepStep(s32 *state)
{
    int ret = 0;
    EvGameState *saved = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);

    switch (*state) {
    case 0:
        g_AtelBattleEndSepGroup = 0;
        *state = 1;
    case 1:
        /* This caller passes an unsigned word. The signed declaration extends -1 to 64 bits. */
        if (EE_PROTO(int (*)(u32), op_oef2_sound_cue_check)(0xFFFFFFFFU) == 0) {
            *state = 4;
        }
        break;
    case 2:
        if (SndIsReadStatus_thunk() == 0) {
            *state = 3;
        }
        break;
    case 3:
        if (SndIsReadStatus_thunk() == 0) {
            *state = 4;
        }
        break;
    case 4:
        AtelBattleEndNextSepGroup(state);
        break;
    case 5:
        if (SndIsReadStatus() == 0) {
            *state = 6;
        }
        break;
    case 6:
        {
            ATEL_TRACE(g_AtelTraceRestartBG);
            AtelEventKickBGSep(g_AtelCurCtrlWork->script, 0);
            ret = 1;
        }
        break;
    default:
        break;
    }
    AtelSetCurrentCtrl(saved);
    return ret;
}void AtelRegistBattleEndMusicStep(void);
void AtelRegistBattleEndSepStep(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001545B0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001545C8);



int Atel_BattleEndMapStep(s32 *state)
{
    int done = 0;
    EvGameState *saved = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);

    switch (*state) {
    case 0:
        ATEL_TRACE(g_AtelTraceReadFieldTex, TkGetNowEventJumpMapNo());
        yiFieldTexReadNB(TkGetNowEventJumpMapNo());
        *state = 1;
        break;
    case 1:
        if (yiGetRenderStatus() & YI_RENDER_TEXTURES_BUSY) {
            break;
        }
        ATEL_TRACE(g_AtelTraceReadTexDone);
        FlushCache(0);
        *state = 2;
        break;
    case 2: {
        int mapNo;
        ATEL_TRACE(g_AtelTraceReadFieldObj, TkGetNowEventJumpMapNo(), TkGetNowEventJumpMapIdNo());
        mapNo = TkGetNowEventJumpMapNo();
        yiFieldObjReadNB(mapNo, TkGetNowEventJumpMapIdNo());
        *state = 3;
        break;
    }
    case 3:
        if (yiGetRenderStatus() & YI_RENDER_OBJECTS_BUSY) {
            break;
        }
        *state = 4;
        break;
    case 4:
        ATEL_TRACE(g_AtelTracePopRenderState);
        yiPopRenderState();
        ATEL_TRACE(g_AtelTraceReadObjDone);
        ATEL_TRACE(g_AtelTraceRecoverFP);
        FlushCache(0);
        Yn_GuideMapSetMapNo(g_AtelBattleGuideMapNo);
        /* The caller reserves v0 after the call despite the void implementation. */
        EE_PROTO(int (*)(const FieldParticleSnapshot *), pppFpLoadStat)(&g_AtelBattleFieldParticles);
        ATEL_TRACE(g_AtelTraceRecoverFPDone);
        *state = 5;
    case 5:
        done = 1;
        ATEL_TRACE(g_AtelTraceRecoverMap);
        AtelRecoverPreBgPage();
        ATEL_TRACE(g_AtelTraceRecoverFPDone);
        yiSetDrawMask(g_AtelBattleDrawMask);
        AtelSetGuideMapFlag();
        Yn_Dummy();
        break;
    default:
        break;
    }
    AtelSetCurrentCtrl(saved);
    return done;
}void Atel_BattleEndMapStart(int battleMapNo);
void Atel_ReturnActorFromBattle(Actor *a, s32 deferEffectTarget);


extern s32 g_AtelChrRegIndex;
extern s32 g_AtelChrRegTotal;
extern void AtelBindElemOff(Actor *, int);
extern Chr *TkCh_Allocate2(int, int);
extern Chr *TkCh_Allocate(int);
extern void TkCh_BindToElem(int, Chr *, Chr *, int, int);

/* One step of the registration of the characters and their attached models; *st is where the next call goes on. A step that
 * needs no wait continues with the next one at once. ret becomes 1 in step 0 if the control work is not active, and at the end. */
static inline int Atel_ChrRegStep(s32 *st, int step, int ret)
{
    switch (step) {
    case 0:
        g_AtelChrRegIndex = 0;
        g_AtelChrRegTotal = AtelGetCtrlworkActorTotal(AtelGetCurCtrlWork());
        if (AtelGetCtrlWorkStatus(ATEL_EVENT_CTRL) == 0) {
            ret = 1;
        }
        *st = 1;
    case 1: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (a->bindingType == ATEL_BIND_CHARACTER) {
            return Atel_ChrRegStep(st, 2, ret);
        }
        AtelRecoverFPFromBattle(a);
        return Atel_ChrRegStep(st, 14, ret);
    }
    case 2: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (a->character == 0 || (a->eventLinkFlags & ATEL_LINK_RELOAD_CHARACTER)) {
            ATEL_TRACE(g_AtelTraceReadChr, a->bindingId);
            Ch_DataRead(a->bindingId);
            *st = 3;
            return Atel_ChrRegStep(st, 3, ret);
        }
        return Atel_ChrRegStep(st, 4, ret);
    }
    case 3:
        if (Ch_DataReadSync(AtelGetBasicWork(g_AtelChrRegIndex)->bindingId) == 1) {
            break;
        }
        return Atel_ChrRegStep(st, 4, ret);
    case 4: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (a->flags38.raw & ATEL_BATTLE_END_ELEM_0_OFF) {
            AtelBindElemOff(a, MODEL_WEAPON);
            a->flags38.raw &= ~ATEL_BATTLE_END_ELEM_0_OFF;
        }
        if (a->attachments.bindings.parts.characters[0] != 0 || !(a->attachmentMask & 1)) {
            return Atel_ChrRegStep(st, 6, ret);
        }
        ATEL_TRACE(g_AtelTraceReadElem, a->attachments.modelIds[0]);
        Ch_DataRead(a->attachments.modelIds[0]);
        *st = 5;
        return Atel_ChrRegStep(st, 5, ret);
    }
    case 5:
        if (Ch_DataReadSync(AtelGetBasicWork(g_AtelChrRegIndex)->attachments.modelIds[0]) == 1) {
            break;
        }
        return Atel_ChrRegStep(st, 6, ret);
    case 6: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (a->flags38.raw & ATEL_BATTLE_END_ELEM_1_OFF) {
            AtelBindElemOff(a, MODEL_ARMOR);
            a->flags38.raw &= ~ATEL_BATTLE_END_ELEM_1_OFF;
        }
        if (a->attachments.bindings.parts.characters[1] == 0 && (a->attachmentMask & 2)) {
            ATEL_TRACE(g_AtelTraceReadElem, a->attachments.modelIds[1]);
            if (a->attachments.modelIds[1] != 0) {
                Ch_DataRead(a->attachments.modelIds[1]);
                *st = 7;
                return Atel_ChrRegStep(st, 7, ret);
            }
        }
        return Atel_ChrRegStep(st, 8, ret);
    }
    case 7:
        if (Ch_DataReadSync(AtelGetBasicWork(g_AtelChrRegIndex)->attachments.modelIds[1]) == 1) {
            break;
        }
        return Atel_ChrRegStep(st, 8, ret);
    case 8: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (!(a->flags34.b.savedMotionGroups & ATEL_SAVED_MGRP_0)) {
            return Atel_ChrRegStep(st, 10, ret);
        }
        ATEL_TRACE(g_AtelTraceReadField, a->bindingId);
        ChN_ReadSystemMGRPstart(a->bindingId, MOTION_FIELD);
        *st = 9;
        return Atel_ChrRegStep(st, 9, ret);
    }
    case 9:
        if (ChN_ReadSystemMGRPsync(AtelGetBasicWork(g_AtelChrRegIndex)->bindingId, MOTION_FIELD) == 1) {
            break;
        }
        return Atel_ChrRegStep(st, 10, ret);
    case 10: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        if (!(a->flags34.b.savedMotionGroups & ATEL_SAVED_MGRP_2)) {
            return Atel_ChrRegStep(st, 12, ret);
        }
        ATEL_TRACE(g_AtelTraceReadSwim, a->bindingId);
        ChN_ReadSystemMGRPstart(a->bindingId, MOTION_SWIM);
        *st = 11;
        return Atel_ChrRegStep(st, 11, ret);
    }
    case 11:
        if (ChN_ReadSystemMGRPsync(AtelGetBasicWork(g_AtelChrRegIndex)->bindingId, MOTION_SWIM) == 1) {
            break;
        }
        *st = 12;
        break;
    case 12: {
        Actor *a = AtelGetBasicWork(g_AtelChrRegIndex);
        int i;
        if (a->character == 0 || (a->eventLinkFlags & ATEL_LINK_RELOAD_CHARACTER)) {
            a->character = TkCh_Allocate2(a->bindingId, a->id);
            ATEL_TRACE(g_AtelTraceRestartChr, a->bindingId, a->character);
            TkChSetBattleChrNum(a);
            if (a->flags38.raw & ATEL_BIND_EFFECT) {
                op_et_bindeff(a->character);
                ATEL_TRACE(g_AtelTraceRestartBindEffect, a->id, a->character);
                op_et_bindeff_draw_on(a->character);
                ATEL_TRACE(g_AtelTraceRestartBindEffectOn, a->id, a->character);
            }
            if (a->flags38.raw & ATEL_BIND_WALK) {
                AtelBindEff2On(a, 0);
            }
            if (a->flags38.raw & ATEL_BIND_BREATH) {
                AtelBindEff2On(a, 1);
            }
            if (a->flags38.raw & ATEL_BIND_WATER) {
                AtelBindEff2On(a, 2);
            }
        }
        a->eventLinkFlags &= ~ATEL_LINK_RELOAD_CHARACTER;
        for (i = 0; i < MODEL_ATTACHMENT_SLOTS; i++) {
            if (a->attachments.bindings.parts.characters[i] == 0 && ((a->attachmentMask >> i) & 1)) {
                a->attachments.modelIds[i] = AtelGetElemId(a->boundPcId, i);
                if (a->attachments.modelIds[i] != 0) {
                    a->attachments.bindings.parts.characters[i] = TkCh_Allocate(a->attachments.modelIds[i]);
                    Ch_SoundSetId(a->attachments.bindings.parts.characters[i], ATEL_FOOT_DEFAULT);
                    ATEL_TRACE(g_AtelTraceRestartElem, a->attachments.modelIds[i], a->attachments.bindings.parts.characters[i]);
                    TkCh_BindToElem(a->bindingId, a->attachments.bindings.parts.characters[i], a->character, a->attachments.bindings.parts.elementIds[i], i);
                }
            }
            if (a->attachments.bindings.parts.characters[i] != 0) {
                Ch_EnClip(a->attachments.bindings.parts.characters[i], a->attachments.clipFlags[i].enabled);
                Ch_Vu1SetClipmode(a->attachments.bindings.parts.characters[i], a->attachments.clipFlags[i].mode);
            }
        }
        if (!(a->flags34.w & ATEL_ACTOR_RUN_IN_BATTLE) && a->character != 0 && !(a->recoveryFlags & ACTOR_RESTORED)) {
            Atel_ReturnActorFromBattle(a, 1);
        }
        *st = 13;
        break;
    }
    case 13:
        *st = 14;
    case 14:
        g_AtelChrRegIndex++;
        if (g_AtelChrRegIndex >= g_AtelChrRegTotal) {
            *st = 15;
            return Atel_ChrRegStep(st, 15, ret);
        }
        *st = 1;
        return Atel_ChrRegStep(st, 1, ret);
    case 15: {
        int i;
        for (i = 0; i < g_AtelChrRegTotal; i++) {
            AtelGetBasicWork(i)->flags34.w |= ATEL_ACTOR_BATTLE_RESUMED;
        }
        ATEL_TRACE(g_AtelTraceRecoverUc);
        g_AtelCurCtrlWork->ucRecoveryFrames = 3;
        ret = 1;
        AtelClearNotAuronPatchFlag();
        break;
    }
    }
    return ret;
}int Atel_ChrRegCallback(s32 *st);
void AtelRegistBattleEndChrReg(void);
void Atel_BattleEndTranslateBGSeps(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00154738);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001547C8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00154A10);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_battle/rodata", jtbl_004864D0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155118);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155130);



int Atel_BattleEndDoneStep(int *state)
{
    EvGameState *saved = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);

    ATEL_TRACE(g_AtelTraceRecoverDone);
    g_AtelCurCtrlWork->flags.w &= ~ATEL_CTRL_BATTLE_MASK;
    Atel_BattleEndTranslateBGSeps();
    g_AtelCurCtrlWork->motion.previous[0] = g_AtelCurCtrlWork->motion.current[0];
    g_AtelCurCtrlWork->motion.previous[1] = g_AtelCurCtrlWork->motion.current[1];
    g_AtelCurCtrlWork->motion.previous[2] = g_AtelCurCtrlWork->motion.current[2];
    g_AtelCurCtrlWork->motion.previous[3] = g_AtelCurCtrlWork->motion.current[3];
    AtelClearMenuOtakaraFlag();
    AtelSetCurrentCtrl(saved);
    AtelRegistBattleEndMovieFadeout(-1, 0, 0);
    return 1;
}

int Atel_BattleEndDone2Step(int *state)
{
    Yn_GuideMapSetDispProg(1);
    Atel_BattleEndTranslateBGSeps();
    AtelRegistBattleEndMovieFadeout(-1, 0, 0);
    return 1;
}void AtelRegistBattleEndDone(int openRewards);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155210);



void AtelEventRequestBattleEndEntries(int startedByScript, int battleKey)
{
    EvGameState *saved;

    saved = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);
    ATEL_TRACE(g_AtelTraceForceTag);
    Atel_RequestBattleEndEntries(battleKey);
    ATEL_TRACE(g_AtelTraceForceTagDone);
    AtelSetCurrentCtrl(saved);
}

/* Start the movie once the disc and sound are idle. Only the last step reports completion. */
static inline int Atel_BattleEndMovieNext(s32 *state, int step, int ret)
{
    switch (step) {
    case 0:
        *state = 1;
    case 1:
        if (GetCD()->sync(1) == 0 && SndIsReadStatus() == 0) {
            *state = 2;
            return Atel_BattleEndMovieNext(state, 2, ret);
        }
        break;
    case 2:
        MovieStartById(g_AtelBattleEndMovieId, g_AtelBattleEndMovieArg);
        /* The following store uses v1 because this caller reserves v0. */
        EE_PROTO(int (*)(void), MovieReleaseStartHold)();
        *state = 3;
        break;
    case 3:
        {
            int status = MovieCheckEndAndRelease();
            int frame = MovieGetFrameNoScaled();
            if (g_AtelBattleEndMovieFadeoutTime > 0 && frame >= g_AtelBattleEndMovieFadeoutTime) {
                ATEL_TRACE(g_AtelTraceFadeMovie, frame, g_AtelBattleEndMovieFadeoutTime, g_AtelBattleEndMovieFadeoutFrames, g_AtelBattleEndMovieFadeoutWait);
                if (g_AtelBattleEndMovieFadeoutWait != 0) {
                    ATEL_TRACE(g_AtelTraceFadeMovieWhite);
                    Sg_FadeOutW(g_AtelBattleEndMovieFadeoutFrames);
                } else {
                    ATEL_TRACE(g_AtelTraceFadeMovieNormal);
                    Sg_FadeOut(g_AtelBattleEndMovieFadeoutFrames);
                }
                g_AtelBattleEndMovieFadeoutTime = -1;
            }
            if (status & 1) {
                MovieStopAndRelease();
                ATEL_TRACE(g_AtelTraceMovieDone);
                ret = 1;
            }
        }
        break;
    default:
        break;
    }
    return ret;
}

int Atel_BattleEndMovieStep(s32 *state)
{
    return Atel_BattleEndMovieNext(state, *state, 0);
}void AtelRegistBattleEndMovie(s32 movieId, s32 movieArg);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155400);



int Atel_EffectCallback(int *state)
{
    int r = 0;

    switch (*state) {
    case 0:
        AtelEventEffectRead(g_AtelEffectReadArg);
        if (MsEventEffectGetStat() != 1) {
            ATEL_TRACE(g_AtelTraceEffectReadError);
            *state = 0;
        } else {
            ATEL_TRACE(g_AtelTraceEffectReadDone);
            *state = 1;
        }
        break;
    case 1:
        if (AtelCheckEventEffectStart(g_AtelEffectStartArg) & ATEL_POLL_DONE) {
            ATEL_TRACE(g_AtelTraceEffectStart);
            r = 1;
        }
        break;
    }
    return r;
}void AtelRegistBattleEndEffect(s32 effectId, s32 target);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001554C0);



int Atel_EffectDoneCallback(int *st)
{
    int done = 0;
    int r = Atel_EffectEndPoll(g_AtelEffectStartArg);

    if (*st == 0) {
        ATEL_TRACE(g_AtelTraceEffectEndWait);
        *st = 1;
    }
    if (r & ATEL_POLL_DONE) {
        ATEL_TRACE(g_AtelTraceEffectWaitDone);
        done = 1;
    }
    return done;
}void AtelRegistBattleEndEffectDone(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155548);



s32 Atel_CameraCallback(s32 *st)
{
    s32 result;

    result = 0;
    if (*st != 0)
    {
        MsBattleCameraFree();
        ATEL_TRACE(g_AtelTraceFreeCamera);
        result = 1;
    }
    *st += 1;
    return result;
}void AtelRegistBattleEndCamera(void);
void AtelSetEncountBattleEndStatus(AtelBattleEndStatus status, s32 resource, s32 target);
int AtelGetStatusWinForm(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001555A8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001555C0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001555E0);



int AtelGetStatusWinFadeOut(void)
{
    if (g_AtelBattleEndStatus & ATEL_END_NO_WINDOW_FADE) {
        ATEL_TRACE(g_AtelTraceNoWinFadeOut);
        return 0;
    }
    ATEL_TRACE(g_AtelTraceWinFadeOut);
    return 1;
}int AtelGetPlayStatusFanfare(void);
int AtelGetPlayStatusGameOver(void);
int AtelGetKeepPlayStatusFanfare(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155610);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155628);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155640);



int AtelGetKeepPlayStatusNoStopFanfare(void)
{
    if (g_AtelBattleEndKeepStatus & ATEL_END_KEEP_FANFARE) {
        return 1;
    }
    return 0;
}int AtelSetBattleEndKeepRecoverType(s32 status);
int AtelGetKeepPlayStatusRecover(void);
int AtelGetKeepPlayStatusOtakara(void);
int AtelGetPlayStatusOtakara(void);
int AtelGetKeepPlayStatusFadeIn(void);
int AtelGetKeepPlayStatusWhiteInOut(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155670);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155688);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001556A0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001556B0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001556C0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_001556D8);



int TkCheckSoftWareReset(void)
{
    enum { RESET_BUTTONS = OP_PAD_SELECT | OP_PAD_START | OP_PAD_L1 | OP_PAD_R1 | OP_PAD_L2 | OP_PAD_R2 };
    int ret = 1;
    int i;

#ifndef FFX_TARGET_JP
    if (TkGetTGS() != 0) {
        return 0;
    }
#endif
    for (i = 0; i < 6; i++) {
        if (TkGetControlerHist(0, 0, -(i + 1)) != RESET_BUTTONS) {
            ret = 0;
        }
    }
    return ret;
}

void AtelResetScreenFilters(void)
{
    Sg_EnFocus(0);
    Sg_Blur(0);
    Sg_FilterReset();
    yiScreff_disable();
}

#ifndef FFX_MSG_EARLY
#ifdef FFX_MSG_US
static inline
#endif
void Atel_ResetTextLanguage(void)
{
    int old = TkGetSaveConfigEnglish();

#ifdef FFX_MSG_US
    MsSetSaveConfigEnglish(0);
#else
    if (TkGetAsiaMode() != 0) {
        MsSetSaveConfigEnglish(1);
    } else {
        MsSetSaveConfigEnglish(0);
    }
#endif
    if (old != TkGetSaveConfigEnglish()) {
        TOSwapInternationalEnvInit(TkGetSaveConfigEnglish());
        while (TOSwapInternationalEnvExec() == 0) {
            TkSyncV(0);
            FileReadMain();
        }
    }
}
#endif

void AtelResetForSoftReset(void);
void AtelResetForGameOver(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155830);
INCLUDE_ASM("build/ee_asm/game/atel/atel_battle", func_00155AC8);



void Atel_SetPartyMask(void)
{
    int ids[ATEL_PARTY_SIZE];
    int i;

    g_AtelPartyMask = 0;
    MsGetSavePartyMember(&ids[0], &ids[1], &ids[2]);
    for (i = 0; i < ATEL_PARTY_SIZE; i++) {
        if (ids[i] != BTL_NO_ACTOR) {
            g_AtelPartyMask |= 1 << ids[i];
        }
    }
}int AtelBattleEndCallback(int startedByScript, int battleKey, int battleMapNo, int result);

