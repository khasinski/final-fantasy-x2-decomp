/* tu_085 0x14d940-0x14f3e0: low; ~Atel (config/tu_map.tsv) */
/* Life cycle of an event: loads the event file with its script, texts and sounds, then the music and the map, runs it
 * every frame, and removes it again when the scene changes. The frame function also steps sprites, sound and rumble
 * and checks for pause and soft reset. The file manages the movie that an event keeps in memory, and the event and
 * movie fields of the save data. */
#include "common.h"
#include "ffx/atel_rumble.h"
#include "ffx/atel_movie.h"
#include "ffx/chr_atel_ext.h"
#include "ffx/cd_hdd_install.h"
#include "ffx/battle_ids.h"
#include "ffx/effect_overlay.h"
#include "ffx/inventory_ids.h"
#include "ffx/menu_screens.h"
#include "ffx/op_pad.h"

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char g_AtelTraceFreeActorBuffer[];
extern const char g_AtelTraceAllocActorBuffer[];
extern const char g_AtelTraceFreeBinHdrBuffer[];
extern const char g_AtelTraceMovieFreeWork[];
extern const char g_AtelTraceMovieFreeTask[];
extern const char g_AtelTraceMovieFreeData[];
extern const char g_AtelTraceMovieStart[];
extern const char g_AtelTraceMovieFileInfo[];
extern const char g_AtelTraceMovieReady[];
extern const char g_AtelTraceMovieFileNo[];
extern const char g_AtelTraceMovieMode[];
extern const char g_AtelTraceMovieData[];
extern const char g_AtelTraceMovieWork[];
extern const char g_AtelTraceMovieTask[];
extern const char g_AtelTraceMovieSame[];
extern const char g_AtelTraceMovieChangeMode[];
extern const char g_AtelTracePause[];
extern const char g_AtelTraceNoEvent[];
extern const char g_AtelTraceAutoMusic[];
extern const char g_AtelTraceSpk[];
extern const char g_AtelTraceOpEffectFree[];
extern const char g_AtelTraceOpEffectFreed[];
extern const char g_AtelTraceRemoveEventEffect[];
extern const char g_AtelTraceDisposeBattle[];
extern const char g_AtelTraceRemoveSound3D[];
extern const char g_AtelTraceRemoveFoot[];
extern const char g_AtelTraceRemoveSound[];
extern const char g_AtelTraceRemoveSound2[];
extern const char g_AtelTraceRemoveWave[];
extern const char g_AtelTraceRemoveCtrl[];
extern const char g_AtelTraceRemoveGuideMap[];
extern const char g_AtelTraceRemoveActor[];
extern const char g_AtelTraceRemoveBinhdr[];
extern const char g_AtelTraceRemoveMap[];
extern const char g_AtelTraceRemoveChar[];
extern const char g_AtelTraceCapture[];
extern const char g_AtelTraceClearOtakara[];
extern const char g_AtelTraceSetOtakara[];
#else
#define ATEL_TRACE(args...) ((void)0)
void AtelRegistMusicNumber(s32 musicId);
s32 AtelGetMusicNumber(void);
void AtelSetVagStreamVolume(int volume);
void AtelSetVoicePan(int pan);
u8 AtelGetVagStreamVolume(void);
u8 AtelGetVoicePan(void);
void AtelSetEventMode(int mode);


int AtelGetEventMode(void)
{
    if (g_AtelEventMode == ATEL_DEFAULT_MODE) {
        return FFXGetDefaultEventMode();
    }
    return g_AtelEventMode;
}void AtelEventSetUpHookStub(void);
void yiReset_thunk(void);
void AtelFreeActorBuffer(int i);
void *AtelAllocActorBuffer(int i, int bytes);
void AtelFreeBinHdrBuffer(int i);
void AtelSetBinHdrBuffer(int i, void *event);
void AtelSetMovieState(s32 state);
void AtelSetMovieId(s32 movieId);
void AtelSetMovieFlags(s32 flags);
s32 AtelGetMovieState(void);
s32 AtelGetSaveMovieId(void);
s32 AtelGetSaveMovieFlags(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BE48);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BE50);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BE58);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BEB8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BF20);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BF88);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BFD0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015BFF8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C020);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C048);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C068);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C088);



void AtelClearBattleEndFlags(void)
{
    SaveData *r = TkGetSaveEventAddress();

    r->battleEnd = 0;
    r->dispatchAllBattleEndSignals = 0;
}void AtelSetDispatchBattleEndSignals(int enabled);
u16 AtelGetBattleEndTagAlways(void);
void AtelSetBattleEnd(s32 ended);
s32 AtelGetBattleEnd(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C0D0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C0F8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C118);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C140);



void Atel_InitMovieState(void)
{
    AtelSetMovieState(ATEL_MOVIE_IDLE);
    g_AtelMovieHeader = 0;
    g_AtelMovieTaskBuffer.allocation = 0;
    g_AtelMovieBuffer.allocation = 0;
}

void AtelMovieReleaseBuffers(int all)
{
    MovieStopAndRelease();
    if (all) {
        if (g_AtelMovieBuffer.allocation) {
            ATEL_TRACE(g_AtelTraceMovieFreeWork);
            TkFree(g_AtelMovieBuffer.allocation);
            g_AtelMovieBuffer.allocation = 0;
        }
        if (g_AtelMovieTaskBuffer.allocation) {
            ATEL_TRACE(g_AtelTraceMovieFreeTask);
            TkFree(g_AtelMovieTaskBuffer.allocation);
            g_AtelMovieTaskBuffer.allocation = 0;
        }
        if (g_AtelMovieHeader) {
            ATEL_TRACE(g_AtelTraceMovieFreeData);
            TkFree(g_AtelMovieHeader);
            g_AtelMovieHeader = 0;
        }
    }
}void AtelEvent_FreeMovie(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C218);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_event/rodata", jtbl_00486770);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C278);



int AtelMovieStartPlay(void)
{
    int r = 0;

    switch (AtelGetMovieState()) {
    case ATEL_MOVIE_READY:
    case ATEL_MOVIE_CHANGE_FLAGS:
    case ATEL_MOVIE_STOP_KEEP_BUFFERS:
        r = 1;
        MovieStartFromMemory(AtelGetSaveMovieFlags(), g_AtelMovieHeader, g_AtelMovieCdSize, g_AtelMovieBuffer.work, g_AtelMovieTaskBuffer.group);
        AtelSetMovieState(ATEL_MOVIE_PLAYING);
        ATEL_TRACE(g_AtelTraceMovieStart);
        break;
    }
    return r;
}

/* Changing playback flags keeps the data and both work allocations. */
void AtelMoviePrepareBuffers(void)
{
    int group;
    int file;

    switch (AtelGetMovieState()) {
    case ATEL_MOVIE_CHANGE_FLAGS:
        AtelPs2DebugString(g_AtelStrMovieInitRdy2);
        AtelMovieReleaseBuffers(0);
        break;
    case ATEL_MOVIE_LOAD: {
        s32 *fileSize = &g_AtelMovieCdSize;
        MovieHeader **header = &g_AtelMovieHeader;
        AtelPs2DebugString(g_AtelStrMovieInitWait);
        AtelMovieReleaseBuffers(1);
        MovieGetCdFileInfo(AtelGetSaveMovieId(), &group, &file);
        ATEL_TRACE(g_AtelTraceMovieFileInfo, AtelGetSaveMovieId(), group, file);
        *fileSize = TkCdSize(group, file);
        *header = TkCdReadWithMalloc(group, file);
        AtelPs2DebugString(g_AtelStrMovieInitSaTask);
        {
            int bytes = sa_task_buff_size_get(1);
            AtelPs2DebugString(g_AtelStrMovieInitMalloc1);
            g_AtelMovieTaskBuffer.allocation = TkMalloc(bytes);
        }
        AtelPs2DebugString(g_AtelStrMovieInitMalloc1Done);
        {
            int bytes = MovieCalcMemWorkSize(*header);
            AtelPs2DebugString(g_AtelStrMovieInitMalloc2);
            g_AtelMovieBuffer.allocation = TkMalloc(bytes);
        }
        AtelPs2DebugString(g_AtelStrMovieInitMalloc2Done);
        ATEL_TRACE(g_AtelTraceMovieReady);
        ATEL_TRACE(g_AtelTraceMovieFileNo, AtelGetSaveMovieId());
        ATEL_TRACE(g_AtelTraceMovieMode, AtelGetSaveMovieFlags());
        ATEL_TRACE(g_AtelTraceMovieData, *header);
        ATEL_TRACE(g_AtelTraceMovieWork, g_AtelMovieBuffer.work);
        ATEL_TRACE(g_AtelTraceMovieTask, g_AtelMovieTaskBuffer.group);
        ATEL_TRACE(g_AtelTraceMovieReady);
        AtelPs2DebugString(g_AtelStrMovieInitChange);
        AtelSetMovieState(ATEL_MOVIE_READY);
        break;
    }
    case ATEL_MOVIE_IDLE:
    case ATEL_MOVIE_READY:
    case ATEL_MOVIE_STOP_KEEP_BUFFERS:
    case ATEL_MOVIE_PLAYING:
    case ATEL_MOVIE_RELEASE:
    default:
        break;
    }
}

void AtelSetOnMemoryMovieFileWait(int movieId, int flags)
{
    AtelSetMovieState(ATEL_MOVIE_LOAD);
    AtelSetMovieId(movieId);
    AtelSetMovieFlags(flags);
}

void AtelMovieReload(void)
{
    switch (AtelGetMovieState()) {
    case ATEL_MOVIE_READY:
    case ATEL_MOVIE_CHANGE_FLAGS:
    case ATEL_MOVIE_STOP_KEEP_BUFFERS:
    case ATEL_MOVIE_PLAYING:
        AtelSetMovieState(ATEL_MOVIE_LOAD);
        break;
    }
}

void AtelMovieStopKeepBuffers(void)
{
    switch (AtelGetMovieState()) {
    case ATEL_MOVIE_READY:
    case ATEL_MOVIE_CHANGE_FLAGS:
    case ATEL_MOVIE_STOP_KEEP_BUFFERS:
    case ATEL_MOVIE_PLAYING:
        AtelSetMovieState(ATEL_MOVIE_STOP_KEEP_BUFFERS);
        break;
    }
}

void Atel_SetMovieTexture(int movieId, int flags)
{
    switch (AtelGetMovieState()) {
    case ATEL_MOVIE_READY:
    case ATEL_MOVIE_CHANGE_FLAGS:
    case ATEL_MOVIE_STOP_KEEP_BUFFERS:
    case ATEL_MOVIE_PLAYING:
        if (movieId == AtelGetSaveMovieId()) {
            if (flags == AtelGetSaveMovieFlags()) {
                ATEL_TRACE(g_AtelTraceMovieSame);
            } else {
                ATEL_TRACE(g_AtelTraceMovieChangeMode);
                AtelSetMovieState(ATEL_MOVIE_CHANGE_FLAGS);
                AtelSetMovieFlags(flags);
            }
        } else {
            AtelSetOnMemoryMovieFileWait(movieId, flags);
        }
        break;
    default:
        AtelSetOnMemoryMovieFileWait(movieId, flags);
        break;
    }
}

void AtelReleaseMovie(void)
{
    AtelSetMovieState(ATEL_MOVIE_RELEASE);
    AtelSetMovieId(-1);
}

#ifdef FFX_TARGET_SEP28
/* The September build draws up to three pages of diagnostics from the
 * event frame hook. The later releases retain only the empty hooks. */
extern char g_AtelDebugSoundStatus[];
extern char g_AtelDebugSoundRead[];
extern char g_AtelDebugVoiceRead[];
extern char g_AtelDebugShoutRead[];
extern char g_AtelDebugVagRead[];
extern char g_AtelDebugVoiceStandby[];
extern char g_AtelDebugSoundReport[];
extern char g_AtelDebugTextureCount[];
extern char g_AtelDebugWaveFlags[];
extern char g_AtelDebugSlash[];
extern void chr_texanim_count(s32 *used, s32 *capacity);
extern void TODapsInteger(int value);
extern void TODapsString(char *text);
extern int AtelGetCallbackQueState(int i);
extern char *AtelGetCallbackQueName(int i);
extern int AtelCountCallbackQue(int i);

void AtelDebugSoundStatus(int x, int y, const char *label, u32 status);
void AtelDebugSoundRead(EvGameState *gs);


extern char g_AtelDebugScenario[];
extern char g_AtelDebugBattleMap[];
extern char g_AtelDebugDisabled[];
extern char g_AtelDebugSpace[];
extern char g_AtelDebugIn[];
extern char g_AtelDebugOut[];
extern char g_AtelDebugFileRead[];
extern char g_AtelDebugBindP3[];
extern char g_AtelDebugCtrl[];
extern char g_AtelDebugEffectNop[];
extern char g_AtelDebugEffectComplete[];
extern char g_AtelDebugEffectRead[];
extern char g_AtelDebugEffectReadComplete[];
extern char g_AtelDebugEffectExec[];
extern char g_AtelDebugEffectUnknown[];
extern char g_AtelDebugEffect[];
extern char g_AtelDebugOverlayNone[];
extern char g_AtelDebugOverlayEffect[];
extern char g_AtelDebugOverlayMovie[];
extern char g_AtelDebugOverlayMenu[];
extern char g_AtelDebugOverlayEffectDone[];
extern char g_AtelDebugOverlayMovieDone[];
extern char g_AtelDebugOverlayMenuDone[];
extern char g_AtelDebugOverlayError[];
extern char g_AtelDebugOverlay[];
extern char g_AtelDebugSif[];
extern char g_AtelDebugSummons[];
extern char g_AtelDebugOn[];
extern char g_AtelDebugOff[];
extern char g_AtelDebugBattle[];
extern char g_AtelDebugSector[];
extern char g_AtelDebugBattleSys[];
extern char g_AtelDebugBattleDummy[];
extern char g_AtelDebugSystem[];
extern char g_AtelDebugError[];
extern char *g_AtelPartyDebugFormats[BTL_MAIN_PARTY];
extern u32 AtelGetLoveParamDisable(void);
extern int Atel_CtrlRunning(int strict);
extern int AtelGetBattleStatusDummyEnc(void);
extern u32 AtelGetBindMaskStatus(void);
extern int SndSqsIopSoundErrorStatus(void);

void AtelDebugEventState(EvGameState *gs);


extern char g_AtelDebugLangJP[];
extern char g_AtelDebugLangUS[];
extern char g_AtelDebugLangDE[];
extern char g_AtelDebugLangFR[];
extern char g_AtelDebugLangIT[];
extern char g_AtelDebugLangES[];
extern char g_AtelDebugLangUK[];
extern char g_AtelDebugLangError[];
extern char g_AtelDebugMovieWait[];
extern char g_AtelDebugMovieExec[];
extern char g_AtelDebugMovieReady[];
extern char g_AtelDebugMovieReady2[];
extern char g_AtelDebugMoviePause[];
extern char g_AtelDebugMovieRemove[];
extern char g_AtelDebugCoordinate[];
extern char g_AtelDebugHeap[];
extern char g_AtelDebugPacket[];
extern char g_AtelDebugFrame[];
extern char *Atel_GetBinHdrExpandName(ScrBlobQ *script);

void AtelDebugEventInfo(EvGameState *gs);
void AtelDebugSoundReport(EvGameState *gs);
void Atel_EventFrameHookStub(void);

#else
void func_0014E180(void);
void func_0014E188(void);
void func_0014E190(void);
void func_0014E198(void);
void func_0014E1A0(void);
void Atel_EventFrameHookStub(void);

#endif

void AtelClearPauseFlag(void);
void AtelSetPauseFlag(void);


extern int AtelGetTotalActorNumber2(void);
extern int get_hdd_err(void);

void Atel_CheckPause(void);
void AtelExecSoftWareReset(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C5E0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C660);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C758);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C770);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015C790);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_event/rodata", jtbl_00486B60);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_event/rodata", jtbl_00486B80);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015CBE0);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_event/rodata", jtbl_00486C50);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_event/rodata", jtbl_00486C70);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D048);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D0C0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D318);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D330);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D340);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D350);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D630);



void AtelExecVibrate(int update)
{
    int volume[2];

    if (update & 1) {
        Vibrate_UpdateVolume();
    }
    TkGetVibrateVolume(&volume[0], &volume[1]);
    Pad_SetActuatorFF(0, 0, volume[0] * 2);
    Pad_SetActuatorFE(0, 0, volume[1] * 2);
}

void Atel_EventFrame(void)
{
    AtelApplyPendingPage();
    AtelExec();
    AtelUpdateBattleStatus();
    Atel_StepSprites();
    Atel_StepSprites();
    Atel_EventFrameHookStub();
    AtelExecVibrate(1);
    Atel_CheckPause();
    AtelExecSoftWareReset();
    if (TkGetSoundSyncVFlag3()) {
        AtelExecSound();
        AtelExecEventSound();
        TkClearSoundSyncVFlag3();
    }
}

void AtelExecMenuCtrl(void)
{
    AtelMenuExec();
    if (AtelCheckCallbackQue(0)) {
        AtelExecCallbackQue(0);
    }
}void func_0014E6F8(void);
void AtelDrawNoTrans(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D8D0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D8D8);



/* Forced display overrides the menu option, but the first three frames
 * of the event always suppress the guide map. */
void AtelDrawSemiTrans(void)
{
    EvGameState *gs = AtelGetCtrlWork(ATEL_EVENT_CTRL);
    u32 flags;
    int on;

    if (!(gs->flags.u & ATEL_CTRL_ACTIVE)) {
        return;
    }
    if (MsBattleCheck_thunk()) {
        return;
    }
    flags = gs->flags.u;
    on = 0;
    if (flags & ATEL_CTRL_BLITZ_MAP) {
        on = 1;
    }
    if (flags & ATEL_CTRL_HIDE_MAP) {
        on = 0;
    }
    if (flags & ATEL_CTRL_DRAW_MAP) {
        on = 1;
    }
    if (!((MsGetSaveMenu()->options.flags >> SAVE_OPTION_GUIDE_MAP) & 1)) {
        on = 0;
    }
    if (gs->flags.u & ATEL_CTRL_FORCE_MAP) {
        on = 1;
    }
    if (gs->activeFrames < 3) {
        on = 0;
    }
    Yn_GuideMapProcEx(on);
}void func_0014E7F8(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015D9D0);



void AtelRemoveActorBuffer(void)
{
    int i;

    if (TkIsDebug()) {
        func_20591E8();
    }
    for (i = 0; i < 2; i++) {
        AtelFreeActorBuffer(i);
    }
}

extern char g_AtelSetupMsgInitWork[];
extern char g_AtelSetupMsgInitOnmemMovie[];
extern char g_AtelSetupMsgInitOnmemMovieDone[];
extern char g_AtelSetupMsgLoadEvent[];
extern char g_AtelSetupMsgLoadEventDone[];
extern char g_AtelSetupMsgNoEvent[];
extern char g_AtelSetupMsgInitBinHdr[];
extern char g_AtelSetupMsgInitBinHdrDone[];
extern char g_AtelSetupMsgInitBattle[];
extern char g_AtelSetupMsgInitBattleDone[];
extern char g_AtelSetupMsgInitActorBuf[];
extern char g_AtelSetupMsgInitActorBufDone[];
extern char g_AtelSetupMsgRegistFtc[];
extern char g_AtelSetupMsgRegistFtcDone[];
extern char g_AtelSetupMsgActorSetup[];
extern char g_AtelSetupMsgActorSetupDone[];
extern char g_AtelSetupMsgCdReadSync1[];
extern char g_AtelSetupMsgCdReadSync1Done[];
extern char g_AtelSetupMsgLoadMusic[];
extern char g_AtelSetupMsgLoadMusicDone[];
extern char g_AtelSetupMsgRegistSep[];
extern char g_AtelSetupMsgRegistSepDone[];
extern char g_AtelSetupMsgClearFoot[];
extern char g_AtelSetupMsgSetupFoot3D[];
extern char g_AtelSetupMsgLoadMap[];
extern char g_AtelSetupMsgLoadMapDone[];
extern char g_AtelSetupMsgSetupGuideMap[];
extern char g_AtelSetupMsgSetupGuideMapDone[];
extern char g_AtelSetupMsgRegistFoot[];
extern char g_AtelSetupMsgRegistFootDone[];
extern char g_AtelSetupMsgSetEventSnd[];
extern char g_AtelSetupMsgSetEventSndDone[];
extern char g_AtelSetupMsgKickBg[];
extern char g_AtelSetupMsgKickBgDone[];
extern char g_AtelSetupMsgKickIop[];
extern char g_AtelSetupMsgKickIopDone[];
extern char g_AtelSetupMsgPlayMusic[];
extern char g_AtelSetupMsgPlayMusicDone[];
extern char g_AtelSetupMsgKickIop2[];
extern char g_AtelSetupMsgKickIop2Done[];
extern char g_AtelSetupMsgRegistVolume[];
extern char g_AtelSetupMsgRegistVolumeDone[];
extern char g_AtelSetupMsgCdReadSync2[];
extern char g_AtelSetupMsgEventSetupTerminate[];

extern void AtelResetMsgWindowBanks(void);
extern int MsBattleExeClear(void);
extern void AtelClearLoveParamDisable(void);
extern void AtelClearEffectParam(void);
extern void func_2058750(void);
extern int AtelGetBinHdrExpandSpFlags(ScrBlobQ *);
extern int AtelGetMapIndex(ScrBlobQ *, int);
extern void MsBattleInitAtEvent(int);
extern int func_20590E8(int, int);
extern void func_2058FE8(int, int);
extern char *func_2058D28(int, int);
extern int func_2058D48(int, int);
extern void *func_2058D08(int, int);
extern void TkMemUnlock(void *);
extern void TkMemLock(void *);
extern int func_2058CF0(int);
extern int TkCdReadSync(int);
extern void AtelEventLoadMusic(ScrBlobQ *script);
extern void AtelEventSetUpSep(ScrBlobQ *script, AtelSepHeader *header, int keepHeader);
extern void AtelEventSetUpFoot3d(ScrBlobQ *);
extern void AtelMapLoadNoCache(int);
extern void AtelMapLoad(int);
extern void AtelEventSetupGuideMap(void);
extern char *AtelGetBinHdrExpandSoundEvent(ScrBlobQ *p);
extern void AtelEventPlayMusic(ScrBlobQ *script);
extern void AtelAllClearEffectFlags2(void);

void AtelEventSetUp(int id);
void AtelEventRemove(void);
void AtelInitActorBuffer(void);
void AtelClearMenuOtakaraFlag(void);
void AtelSetMenuOtakaraFlag(void);
s8 AtelCheckMenuOtakaraFlag(void);
int TkCdSizeKBCached(void);
char *AtelGetSummonNameforFinalBattleSelector(int id);
int AtelCheckCaptMonster(int mode, int group, int minimum, int unused);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015DA20);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E108);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E2B8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E320);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E330);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E340);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E350);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E388);
INCLUDE_ASM("build/ee_asm/game/atel/atel_event", func_0015E398);



int MsSetSaveCommandWithPrefix(int character, int command, int on)
{
    return MsSetSaveCommand(character, (command & TABLE_ROW_MASK) | (TABLE_COMMAND << 12), on);
}u16 AtelGetItemMapX(void);
u16 AtelGetItemMapY(void);


#ifndef FFX_PARTIAL_EE
/* The September debug display above indexes one format per party member. */
extern char g_AtelPartyTidusFmt[], g_AtelPartyYunaFmt[], g_AtelPartyAuronFmt[];
extern char g_AtelPartyKimahriFmt[], g_AtelPartyWakkaFmt[], g_AtelPartyLuluFmt[], g_AtelPartyRikkuFmt[];
char *g_AtelPartyNameFormats[BTL_MAIN_PARTY] PAL_DATA("atel_party") = {
    g_AtelPartyTidusFmt, g_AtelPartyYunaFmt, g_AtelPartyAuronFmt,
    g_AtelPartyKimahriFmt, g_AtelPartyWakkaFmt, g_AtelPartyLuluFmt, g_AtelPartyRikkuFmt
};
#endif

#ifndef FFX_PARTIAL_EE
/* AtelCheckCaptMonster uses the row index to read the capture count.
 * The two group columns are selected by modes 0 and 1, respectively. */
MonsterCaptureEntry g_AtelMonsterCaptureGroups[CAPTURE_GROUP_ENTRY_COUNT]
    PAL_DATA("capture_groups") = {
    {1, 1001, 3}, {2, 1001, 4}, {3, 1001, 5}, {4, 1001, 5},
    {5, 1001, 6}, {6, 1002, 7}, {7, 1002, 8}, {8, 1002, 9},
    {9, 1003, 2}, {10, 1003, 3}, {11, 1003, 4}, {12, 1003, 5},
    {13, 1003, 10}, {14, 1003, 6}, {15, 1003, 11}, {16, 1004, 2},
    {17, 1004, 7}, {18, 1004, 4}, {19, 1004, 5}, {20, 1004, 6},
    {21, 1004, 11}, {22, 1005, 12}, {23, 1005, 3}, {24, 1005, 7},
    {25, 1005, 8}, {26, 1005, 5}, {27, 1005, 9}, {28, 1006, 2},
    {29, 1006, 4}, {30, 1006, 10}, {31, 1007, 12}, {32, 1007, 4},
    {33, 1007, 5}, {34, 1007, 6}, {35, 1008, 3}, {36, 1008, 8},
    {37, 1008, 5}, {38, 1008, 11}, {39, 1000, 12}, {40, 1000, 11},
    {44, 1000, 7}, {45, 1000, 10}, {46, 1000, 10}, {47, 1000, 13},
    {50, 1000, 9}, {52, 1000, 11}, {54, 1000, 11}, {55, 1009, 3},
    {56, 1009, 9}, {57, 1009, 11}, {59, 1010, 3}, {60, 1010, 7},
    {61, 1010, 8}, {62, 1010, 10}, {63, 1010, 9}, {64, 1000, 6},
    {65, 1000, 13}, {66, 1000, 6}, {67, 1000, 11}, {70, 1000, 2},
    {73, 1000, 11}, {77, 1011, 12}, {78, 1011, 3}, {79, 1011, 7},
    {80, 1011, 8}, {81, 1011, 5}, {82, 1011, 9}, {83, 1011, 14},
    {84, 1012, 9}, {85, 1000, 11}, {86, 1000, 13}, {87, 1000, 5},
    {88, 1000, 6}, {89, 1000, 6}, {90, 1000, 14}, {95, 1000, 13},
    {181, 1013, 8}, {182, 1013, 13}, {184, 1013, 13}, {185, 1000, 4},
    {186, 1000, 6}, {187, 1000, 13}, {188, 1000, 14}, {189, 1000, 4},
    {190, 1000, 11}, {193, 1014, 3}, {194, 1014, 11}, {207, 1000, 8},
    {208, 1000, 10}, {209, 1000, 8}, {210, 1000, 13}, {214, 1015, 7},
    {215, 1015, 9}, {216, 1015, 13}, {217, 1000, 5}, {218, 1014, 14},
    {219, 1000, 14}, {220, 1000, 13}, {223, 1000, 9}, {224, 1000, 14},
    {239, 1005, 14}, {240, 1001, 14}, {242, 1008, 14}, {244, 1000, 14},
    {276, 1000, 100}, {277, 1000, 100}, {105, 1000, 100}, {279, 1000, 100},
    {280, 1000, 100}, {281, 1000, 100}, {282, 1000, 100}, {283, 1000, 100},
    {292, 1000, 101}, {293, 1000, 101}, {294, 1000, 101}, {295, 1000, 101},
    {296, 1000, 101}, {297, 1000, 101}, {298, 1000, 101}, {299, 1000, 101},
    {300, 1000, 102}, {301, 1000, 102}, {302, 1000, 101}, {303, 1000, 101},
    {304, 1000, 102}, {305, 1000, 102}, {306, 1000, 101}, {307, 1000, 102},
    {308, 1000, 102}, {309, 1000, 102}, {310, 1000, 101}, {311, 1000, 102},
    {312, 1000, 102}, {313, 1000, 101}, {314, 1000, 102}, {315, 1000, 102},
    {316, 1000, 101}, {317, 1000, 102}, {318, 1000, 102}
};
#endif

#ifndef FFX_PARTIAL_EE
/* TkCdSizeKBCached queries the disc only while the cache is negative. */
int g_TkCdSizeKBCached PAL_DATA("tk_cd_size_kb") = -1;
#endif

#ifndef FFX_PARTIAL_EE
/* Each event slot has an actor allocation and a script image. The
 * third pair is reset alongside them, its use is unknown. */
void *g_AtelActorBuffers[2] PAL_DATA("atel_actor_buffers") = { 0 };
void *g_AtelBinHdrBuffers[2] PAL_DATA("atel_header_buffers") = { 0 };
int D_0030BDE0[2] PAL_DATA("atel_slot_words") = { 0 };
#endif
