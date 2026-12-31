/* tu_072 0x13a940-0x13ca30: low; ~Atel (config/tu_map.tsv) */
/* Core access and control of the script actors: finds the work of an actor by id, resolves script variable addresses,
 * and sets the position, movement and turning of an actor. It also collects the pad input for the scripts and runs
 * all actors of a script controller: the init pass first, then the scripts, the talk request to the chosen actor and
 * the waiting signals. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/inventory_ids.h"
#include "ffx/menu_queue.h"
#include "ffx/op_pad.h"

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char *g_AtelErrorNames[];
extern const char g_AtelTraceActorRange[];
extern const char g_AtelTraceNoBindPC[];
extern const char g_AtelTraceNoPC[];
extern const char g_AtelTraceNoElem[];
extern const char g_AtelTraceTalkRegist[];
extern const char g_AtelTraceInitDecode[];
extern const char g_AtelTraceEffectInit[];
extern char g_AtelTraceEventStart[];
extern const char g_AtelTraceEffectInitialized[];
extern const char g_AtelTraceFatal[];
extern const char g_AtelTraceActorFatal[];
extern const char g_AtelTraceActorMode[];
extern const char g_AtelTraceActorAccess[];
extern const char g_AtelTraceNoLocal[];
extern const char g_AtelTraceVarMode[];
extern const char g_AtelTraceVarFatal[];
extern const char g_AtelTraceVarAccess[];
#else
#define ATEL_TRACE(args...) ((void)0)
#endif

/* Combine all samples since the last sync. The original tests the
 * address of the getter here, so it never reads the step flag. */
void AtelUpdatePadState(void)
{
    if (TkGetCtrlStepDone != 0) {
        int i = TkGetLastSyncVCounter() - 1;
        g_AtelPadHeld2 = 0;
        g_AtelPadHeld = 0;
        i = -i;
        g_AtelPadRept = 0;
#ifndef FFX_TARGET_JP
        g_AtelPadRept2 = 0;
#endif
        g_AtelPadTrig = 0;
        g_AtelPadTrigR = 0;
        for (; i <= 0; i++) {
            g_AtelPadHeld2 |= TkGetControlerHist(1, 0, i);
            g_AtelPadHeld |= TkGetControlerHist(0, 0, i);
            g_AtelPadRept |= TkGetControlerReptHist(0, 0, i);
#ifndef FFX_TARGET_JP
            g_AtelPadRept2 |= TkGetControlerRept2Hist(0, 0, i);
#endif
            g_AtelPadTrig |= TkGetControlerTrigHist(0, 0, i);
            g_AtelPadTrigR |= TkGetControlerTrigRHist(0, 0, i);
        }
    } else {
        g_AtelPadHeld2 = 0;
        g_AtelPadRept = 0;
#ifndef FFX_TARGET_JP
        g_AtelPadRept2 = 0;
#endif
        g_AtelPadTrig = 0;
        g_AtelPadTrigR = 0;
    }
}int AtelGetPadHeld(void);
int AtelGetPadHeld2(void);
int AtelGetControlerRept(void);
int AtelGetPadRept2(void);
int AtelGetControler(void);
int AtelGetPadTrigR(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C30);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C40);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C50);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C60);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C70);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147C80);



/* Only consecutive high actor IDs share the eight-bit repeat counter. */
s32 AtelReportError(Actor *a, s32 error) {
#ifndef FFX_TARGET_SEP28
    s32 count;
#endif
    if (error != ATEL_ERROR_ID_OUT_OF_RANGE) {
        g_AtelErrorCount = 0;
    }
#ifdef FFX_TARGET_SEP28
    if (g_AtelErrorCount == 0) {
        printf(g_AtelTraceFatal, g_AtelCurCtrlWork->controllerId, g_AtelErrorNames[error]);
    }
    if (error == ATEL_ERROR_ID_OUT_OF_RANGE) {
        g_AtelErrorCount = (g_AtelErrorCount + 1) & 0xFF;
    }
    NO_RESULT;
#else
    /* DEBT(ORDER): keeps the second test of the error code apart from the first, 15 off without it */
    __asm__("");
    if (error == ATEL_ERROR_ID_OUT_OF_RANGE) {
        count = (g_AtelErrorCount + 1) & 0xFF;
        g_AtelErrorCount = count;
        /* DEBT(ORDER): both branches share one return, 5 off without it */
        __asm__("");
    } else {
        count = g_AtelErrorCount;
    }
    return count;
#endif
}AtelMessageWindow *AtelGetMesWinWork(int id);
int AtelGetCtrlworkActorTotal(EvGameState *p);
void Atel_TkCtrlHookStub(int v);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147CC0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147D20);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147D28);



int AtelGetCurrentActorTotal(void) {
    EvGameState *s = g_AtelCurCtrlWork;
    int r = 0;

    if (s->flags.w & ATEL_CTRL_ACTIVE) {
        r = s->actorCount;
    }
    return r;
}void AtelClearBasicWorkCache(void);


extern s16 g_AtelBasicWorkCacheCtrlId;
extern s16 g_AtelBasicWorkCacheId;

Actor *AtelGetBasicWork(int id);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147D58);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00147D68);



/* Decode the bank before stripping the type and bank bits. The event
 * controller also checks the result against the script and save ranges. */
void *AtelGetRealVarAdrs(Actor *a, u32 var) {
    enum { SAVE_CHECK_BYTES = 0x2000 };
    char *res = 0;
    u32 offset = var;
    enum AtelVarBank bank = (offset >> ATEL_VAR_BANK_SHIFT) & ATEL_VAR_BANK_MASK;
    offset &= ATEL_VAR_ADDRESS_MASK;

    switch (bank) {
    case ATEL_BANK_SAVE:
        offset &= ATEL_VAR_CLEAR_BANK;
        res = (char *)g_AtelCurCtrlWork->saveVars->bytes + offset;
        break;
    case ATEL_BANK_EXTERNAL:
#ifdef FFX_TARGET_SEP28
        if (!g_AtelCurCtrlWork->externalVars) {
            printf(g_AtelTraceNoLocal);
        }
#endif
        offset &= ATEL_VAR_CLEAR_BANK;
        res = g_AtelCurCtrlWork->externalVars + offset;
        break;
    case ATEL_BANK_SHARED:
        res = (char *)a->blob + a->blob->sharedVarsOffset;
        offset &= ATEL_VAR_CLEAR_BANK;
        res += offset;
        break;
    case ATEL_BANK_OFFSETS:
        res = (char *)a->blob + a->hdr->offsetTableOffset;
        offset &= ATEL_VAR_CLEAR_BANK;
        res += offset;
        break;
    case ATEL_BANK_LOCAL:
        if (g_AtelCurCtrlWork->resolveLocal == 0) {
            res = (char *)a->blob + a->hdr->localsOffset;
            offset &= ATEL_VAR_CLEAR_BANK;
            res += offset;
        } else {
            res = g_AtelCurCtrlWork->resolveLocal(a, offset & ATEL_VAR_CLEAR_BANK);
        }
        break;
    case ATEL_BANK_EMBEDDED:
        res = (char *)a->blob + a->hdr->embeddedDataOffset;
        offset &= ATEL_VAR_CLEAR_BANK;
        res += offset;
        break;
    case ATEL_BANK_REGISTERS:
        offset &= ATEL_VAR_CLEAR_BANK;
        res = (char *)a + (offset + offsetof(Actor, intRegs));
        break;
    default:
    {
        ActorBind *bind = AtelGetSlotBind(a, a->slotIdx);
        ATEL_TRACE(g_AtelTraceVarMode, a->id, AtelGetBindPCOffset(a, bind));
    }
        break;
    }
    if (g_AtelCurCtrlWork->controllerId == ATEL_EVENT_CTRL) {
        char *base = (char *)TkGetSaveEventAddress();
        char *blob = (char *)a->blob;
        if (!(res < blob + a->blob->byteSize && res >= blob)) {
            if (!(res >= base && res < base + SAVE_CHECK_BYTES)) {
                ActorBind *bind = AtelGetSlotBind(a, a->slotIdx);
                ATEL_TRACE(g_AtelTraceVarFatal);
                ATEL_TRACE(g_AtelTraceVarAccess, a->id, AtelGetBindPCOffset(a, bind), a->blob, res);
            }
        }
    }
    return res;
}

int AtelGetIDFromBindPC(int id) {
    int n = g_AtelCurCtrlWork->actorCount;
    int i;

    for (i = 0; i < n; i++) {
        if (id == AtelGetBasicWork(i)->boundPcId) {
            return i;
        }
    }
    return -1;
}

int AtelGetPartyWorker(int slotOrCharacter) {
    int party[ATEL_PARTY_SIZE];
    int worker;

    if (slotOrCharacter >= ATEL_PARTY_SIZE) {
        worker = -1;
    } else {
        MsGetSavePartyMember(&party[0], &party[1], &party[2]);
        /* Reuse the slot register for the character ID (s0 on EE). */
        slotOrCharacter = party[slotOrCharacter];
        if (slotOrCharacter == SLOT_EMPTY) {
            worker = -1;
        } else {
            worker = AtelGetIDFromBindPC(slotOrCharacter);
        }
    }
    return worker;
}int AtelGetBoundPcId(Actor *a);
int AtelGetBindPCFromID(int id);
int AtelGetHideStatus(Actor *a);
int AtelGetHideStatusFromID(int id);
int AtelGetKeepBattleParty(Actor *a);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001481C0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001481C8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001481F0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001481F8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148218);



int AtelGetKeepBattlePartyFromID(int id) {
    return AtelGetBasicWork(id)->flags38.bits.keepBattlePosParty;
}Chr *AtelGetCharHandleFromBindPC(int id);
Chr *AtelGetCharHandleFromBindPC2(int id);
int AtelGetElemHandleFromBindPC(int id, int idx);
int AtelGetElemHandleFromBindPC2(int id, int idx);
int AtelGetActorNumber(ScrBlobQ *bin);
int AtelGetLineNumber(ScrBlobQ *bin);
int AtelGetELineNumber(ScrBlobQ *bin);
int AtelGetBgNumber(ScrBlobQ *bin);
int AtelGetBgNumber_thunk(ScrBlobQ *bin);
int AtelGetNamespaceNumber(ScrBlobQ *bin);
ActorHdr *AtelGetIndexWork(ScrBlobQ *bin, int i);
float func_0013B2D8(ScrBlobQ *bin);
void AtelSetMoveFrameLimit(Actor *a, int slot, int frames);
void AtelSetTurnFrameLimit(Actor *a, int slot, int frames);
Chr *AtelGetCharHandle(Actor *a);
int AtelGetElemHandle(Actor *a, int i);
void AtelSetElemHandle(Actor *a, int i, int handle);
void AtelSetMoveFrameLimitAll(Actor *a, int frames);
void AtelSetTurnFrameLimitAll(Actor *a, int frames);
void AtelSetMoveArrivalRadius(Actor *a, int i, float radius);
void AtelSetMoveArrivalRadiusAll(Actor *a, float arrivalRadius);
void AtelSetCurMoveSpeed(Actor *a, float speed);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148250);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001482A8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148300);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148368);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001483D0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001483D8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001483E0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001483E8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001483F0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148410);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148418);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148430);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148438);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148450);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148468);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148470);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148480);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148490);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001484F0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148550);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148568);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148598);



void AtelSetCurMoveSpline(Actor *a, ScriptSpline *data) {
    a->movements[a->slotIdx].spline = data;
}void AtelSetCurMoveDuration(Actor *a, float duration);
void AtelSetCurMoveProgress(Actor *a, float progress);
void AtelSetCurMoveAcceleration(Actor *a, float acceleration);
void AtelSetMoveSpeedAll(Actor *a, float speed);
float AtelSetMoveYawStep(Actor *a, int i, float step);
float AtelSetMovePitchStep(Actor *a, int i, float step);
float AtelSetTurnSpeed(Actor *a, int i, float speed);
float AtelSetTurnAlternateSpeed(Actor *a, int i, float speed);
float AtelSetTurnPitchStep(Actor *a, int i, float step);
float AtelSetTurnRollStep(Actor *a, int i, float step);
void AtelSetMoveYawStepAll(Actor *a, float step);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001485C8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001485E0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001485F8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148610);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148640);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148658);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148670);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148688);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001486A0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001486B8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001486D0);



float AtelSetTurnAlternateSpeedAll(Actor *a, float speed)
{
    int i;

    for (i = 0; i < ATEL_ACTOR_SLOTS; i++) {
        AtelSetTurnAlternateSpeed(a, i, speed);
    }
    return speed;
}void AtelSetMovePitchStepAll(Actor *a, float step);
void AtelSetTurnSpeedAll(Actor *a, float speed);
void AtelSetTurnPitchStepAll(Actor *a, float step);
void AtelSetTurnRollStepAll(Actor *a, float step);
float AtelGetRotYawFromID(int id);
float AtelGetRotPitchFromID(int id);
float AtelGetRotRollFromID(int id);
float AtelGetMoveYawFromID(int id);
float AtelGetMovePitchFromID(int id);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148790);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001487F0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148850);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001488B0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148910);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148938);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148960);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148988);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001489B0);



int AtelIsBind(int id) {
    Actor *a = AtelGetBasicWork(id);

    if (a->bindingType == ATEL_BIND_CHARACTER && a->character) {
        return 1;
    }
    return 0;
}int AtelIsElemBind(int id, int idx);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148A18);



/* Synchronizing both samples prevents a teleport from counting as
 * distance walked. The first placement always resets the samples. */
void AtelSetPos(Actor *a, int resetMotion, float x, float z) {
    ActorState *st = AtelGetPosWorkAdrs(a);
    ActorState *st2;
    EvGameState *g;

    st->x = x;
    st->y = 0.0f;
    st->z = z;
    if (a->bindingType == ATEL_BIND_CHARACTER && a->character != 0) {
        Ch_SetPos(a->character, x, z);
        Ch_ClothReset(a->character);
    }
    if (a->id == g_AtelCurCtrlWork->controlledActorId) {
        st2 = AtelGetPosWorkAdrs(a);
        g = g_AtelCurCtrlWork;
        g->motion.previous[0] = g->motion.current[0];
        g->motion.previous[1] = g->motion.current[1];
        g->motion.previous[2] = g->motion.current[2];
        g->motion.previous[3] = g->motion.current[3];
        g->motion.current[0] = st2->x;
        g->motion.current[1] = st2->y;
        g->motion.current[2] = st2->z;
        g->motion.current[3] = 1.0f;
        if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE) || resetMotion) {
            g->motion.previous[0] = g->motion.current[0];
            g->motion.previous[1] = g->motion.current[1];
            g->motion.previous[2] = g->motion.current[2];
            g->motion.previous[3] = g->motion.current[3];
        }
        if (a->character != 0) {
            AtelSetBattleSceneGroup(Ch_IdGetEncount(a->character));
            AtelSetSaveDicIndex(Ch_IdGetDictionary(a->character));
        } else {
            AtelSetBattleSceneGroup(0);
            AtelSetSaveDicIndex(0);
        }
    }
    if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE) || resetMotion) {
        st->px = st->x;
        st->py = st->y;
        st->pz = st->z;
    }
    g_AtelCurCtrlWork->flags.w |= ATEL_CTRL_POSITION_SET;
}void Ch_SetPos3_thunk(Chr *c, float x, float y, float z);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148C20);



void AtelSetPos3d(Actor *a, int resetMotion, float x, float y, float z) {
    ActorState *st = AtelGetPosWorkAdrs(a);
    float v[4];

    if (st == 0) {
        return;
    }
    st->x = x;
    st->y = y;
    st->z = z;
    switch (a->bindingType) {
    case ATEL_BIND_CHARACTER:
        if (a->character != 0) {
            Ch_SetPos3_thunk(a->character, x, y, z);
            Ch_ClothReset(a->character);
        }
        break;
    case ATEL_BIND_CAMERA:
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
        MsCameraSetRect(a->cameraHandle, 1, v);
        break;
    }
    if (a->id == g_AtelCurCtrlWork->controlledActorId) {
        g_AtelCurCtrlWork->motion.previous[0] = g_AtelCurCtrlWork->motion.current[0];
        g_AtelCurCtrlWork->motion.previous[1] = g_AtelCurCtrlWork->motion.current[1];
        g_AtelCurCtrlWork->motion.previous[2] = g_AtelCurCtrlWork->motion.current[2];
        g_AtelCurCtrlWork->motion.previous[3] = g_AtelCurCtrlWork->motion.current[3];
        g_AtelCurCtrlWork->motion.current[0] = st->x;
        g_AtelCurCtrlWork->motion.current[1] = st->y;
        g_AtelCurCtrlWork->motion.current[2] = st->z;
        g_AtelCurCtrlWork->motion.current[3] = 1.0f;
        if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE) || resetMotion) {
            g_AtelCurCtrlWork->motion.previous[0] = g_AtelCurCtrlWork->motion.current[0];
            g_AtelCurCtrlWork->motion.previous[1] = g_AtelCurCtrlWork->motion.current[1];
            g_AtelCurCtrlWork->motion.previous[2] = g_AtelCurCtrlWork->motion.current[2];
            g_AtelCurCtrlWork->motion.previous[3] = g_AtelCurCtrlWork->motion.current[3];
        }
        if (a->character != 0) {
            AtelSetBattleSceneGroup(Ch_IdGetEncount(a->character));
            AtelSetSaveDicIndex(Ch_IdGetDictionary(a->character));
        } else {
            AtelSetBattleSceneGroup(0);
            AtelSetSaveDicIndex(0);
        }
    }
    if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE) || resetMotion) {
        st->px = st->x;
        st->py = st->y;
        st->pz = st->z;
    }
    g_AtelCurCtrlWork->flags.w |= ATEL_CTRL_POSITION_SET;
}

ActorMovement *AtelGetCurMoveBlock(Actor *a) {
    return &a->movements[a->slotIdx];
}

void Atel_SetLevelVectors(Actor *a, float x, float y, float z) {
    ActorState *st = AtelGetPosWorkAdrs(a);
    ActorMovement *s = &a->movements[a->slotIdx];

    s->target.x = x;
    s->target.y = y;
    s->target.z = z;
    s->start.x = st->x;
    s->start.y = st->y;
    s->start.z = st->z;
}void Atel_SetLevelVectorsXZ(Actor *a, float x, float z);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148EB8);



/* Detach every slot sharing the stopped movement and preserve its target. */
void Script_StopMove(Actor *actor, s32 slotIndex)
{
    ActorBind *bind;
    ActorMovement *destination;
    s32 selected;
    s32 i;
    ActorMovement *source;

    selected = slotIndex;
    if (selected < 0)
    {
        selected = actor->slotIdx;
    }
    source = AtelGetSlotBind(actor, selected)->movement;
    if (source->flags & ATEL_MOVE_STOP_TURN)
    {
        Script_StopTurn(actor, selected);
    }
    for (i = 0; i < ATEL_ACTOR_SLOTS; i++)
    {
        destination = &actor->movements[i];
        bind = AtelGetSlotBind(actor, i);
        if (bind->movement == source)
        {
            bind->movement = destination;
            destination->target.x = source->target.x;
            destination->flags = 0;
            destination->target.y = source->target.y;
            destination->target.z = source->target.z;
            destination->arrivalRadius = source->arrivalRadius;
            destination->f44 = source->f44;
            destination->f48 = source->f48;
            destination->progress = source->progress;
            destination->durationOrStep = source->durationOrStep;
        }
    }
}void Script_StopTurn(Actor *actor, s32 slotIndex);


/* Sharing stops at level seven even though each actor has nine slots. */
enum { LAST_SHARED_LEVEL = 7 };

INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00148FB0);

void Atel_ShareMoveBlock(Actor *a, int n, int mask, int flags) {
    ActorMovement *slot;
    int i = 0;

    AtelGetSlotBind(a, n)->movement = slot = &a->movements[n];
    mask |= 1 << n;
    if (flags & ATEL_SHARE_ALL_LEVELS) {
        n = LAST_SHARED_LEVEL;
    }
    if (n >= 0) {
        do {
            ActorBind *b = AtelGetSlotBind(a, i);

            if ((mask >> i) & 1) {
                if (!(flags & ATEL_PRESERVE_CONFIGURED) || !(b->movement->flags & ATEL_MOVE_OPTIONS)) {
                    b->movement = slot;
                }
            }
            i++;
        } while (i <= n);
    }
}void AtelShareTurnBlock(Actor *a, int n, int mask, int flags);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00149158);



void Atel_StartMoveBlock(Actor *a, int shareMask, int flags, int targetActor) {
    AtelGetSlotBind(a, a->slotIdx);
    a->movements[a->slotIdx].targetActor = targetActor;
    a->movements[a->slotIdx].flags = flags;
    a->movements[a->slotIdx].elapsedFrames = 0;
    Atel_ShareMoveBlock(a, a->slotIdx, shareMask, flags);
}void AtelStartTurnBlock(Actor *a, int shareMask, int flags, int targetActor);
void Atel_CopyTurnAngles(Actor *a, int mask);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001492E0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_00149330);



/* Finish every initializer before delivering any queued signals. */
void AtelExecInitFunc(EvGameState *ctrl) {
    int count = AtelGetCtrlworkActorTotal(ctrl);
    u8 debugMode = ctrl->debugMode;
    int id;

    for (id = 0; id < count; id++) {
        Actor *actor = AtelGetBasicWork(id);
        do {
            Script_Run(actor, debugMode, 1);
        } while (!(actor->flags34.w & ATEL_ACTOR_INIT_DONE));
    }
    for (id = 0; id < count; id++) {
        AtelDecodeSignal(id, -1);
    }
    ctrl->flags.u |= ATEL_CTRL_INIT_DONE;
}

void AtelSetInteractionEvent(int event) {
    g_AtelCurCtrlWork->interactionEvent = event;
    g_AtelCurCtrlWork->interactionActive = 1;
    g_AtelCurCtrlWork->interactionActorId = ATEL_NO_ACTOR;
}void AtelClearInteractionActive(void);


extern int AtelGetPadHeld2(void);
extern int Atel_WindowsBusy(void);
extern void Atel_AddLoveParam(int, int);
extern int g_AtelCtrlWorkIndex;

void Atel_RunCtrlWorkers(EvGameState *w, int fullPass, int clearPropagation);


extern char g_AtelCtrlEventIniFmt[];
extern char g_AtelMsgDecodeSignal[];
extern char g_AtelMsgEventStart[];
extern char g_AtelCtrlEventInitFmt[];
void op_event_effect_init(void);
void AtelClearPauseFlag(void);

INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001494A0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_actor", func_001494B0);

void AtelExecCtrlEventInit(EvGameState *w, int clearBattle)
{
    char buf[0x80];
    int total;
    int i;
    int done;
    int trig;

    if (clearBattle != 0) {
        MsBattleExeClear();
    }
    done = 1;
    total = AtelGetCtrlworkActorTotal(w);
    w->flags.init.closeMessage = 0;
    if (g_AtelCtrlWorkIndex < 2) {
        trig = TkGetControlerBind(0, 0, AtelGetControler());
    } else {
        trig = 0;
    }
    if (trig & OP_PAD_CIRCLE) {
        if (Atel_WindowsBusy() == ATEL_WINDOWS_WAIT) {
            w->flags.init.closeMessage = 1;
        }
    }
    if (w->script->initOffset != 0) {
        AtelPs2DebugString2((char *)w->script + w->script->initOffset);
    }
    for (i = 0; i < total; i++) {
        Actor *a;

        g_AtelCurActorIndex = i;
        sprintf(buf, g_AtelCtrlEventIniFmt, i, w->initPass);
        AtelPs2DebugString(buf);
        a = AtelGetBasicWork(g_AtelCurActorIndex);
        if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE)) {
            Script_Run(a, ATEL_DEBUG_NORMAL, 1);
        }
        if (!(a->flags34.w & ATEL_ACTOR_INIT_DONE)) {
            done = 0;
        }
    }
    w->flags.init.initDone = done;
    if (done != 0) {
        AtelPs2DebugString(g_AtelMsgDecodeSignal);
        ATEL_TRACE(g_AtelTraceInitDecode);
        for (i = 0; i < total; i++) {
            AtelDecodeSignal(i, -1);
        }
#ifdef FFX_TARGET_SEP28
        AtelPs2DebugString("EVENT START");
#else
        AtelPs2DebugString(g_AtelMsgEventStart);
#endif
        ATEL_TRACE(g_AtelTraceEventStart);
        ATEL_TRACE(g_AtelTraceEffectInit);
        op_event_effect_init();
        ATEL_TRACE(g_AtelTraceEffectInitialized);
        AtelClearPauseFlag();
        w->eventFlags.b.inputReady = 1;
    } else {
        sprintf(buf, g_AtelCtrlEventInitFmt, w->initPass);
        EE_PROTO(int (*)(const char *), AtelPs2DebugString)(buf); /* an int result is reserved here, AtelEventSetUp calls it as void */
        w->initPass++;
    }
}

void Atel_CtrlExec(EvGameState *w) {
    if (w->flags.w & ATEL_CTRL_INIT_DONE) {
        Atel_RunCtrlWorkers(w, 1, 1);
    } else {
        AtelExecCtrlEventInit(w, 0);
    }
}

/* The event gets two extra signal passes before clearing propagation. */
void AtelExecCtrlEvent(EvGameState *w) {
    if (w->flags.w & ATEL_CTRL_INIT_DONE) {
        Atel_RunCtrlWorkers(w, 1, 0);
        Atel_RunCtrlWorkers(w, 0, 0);
        Atel_RunCtrlWorkers(w, 0, 1);
    } else {
        AtelExecCtrlEventInit(w, 1);
    }
    if (AtelCheckCallbackQue(0)) {
        AtelExecCallbackQue(0);
    }
}

ActorBind *AtelGetSlotBind(Actor *a, int slot) {
    int t;

    slot = slot > -1 ? slot : 0;
    t = a->hdr->type;
    if (t < ATEL_ACTOR_INVALID) {
        if (t >= ATEL_ACTOR_COMPACT_LINE) {
            slot = slot < ATEL_COMPACT_SLOTS ? slot : ATEL_COMPACT_SLOTS - 1;
            return &a->work.compact.bindings[slot];
        }
    }
    slot = slot < ATEL_ACTOR_SLOTS ? slot : ATEL_ACTOR_SLOTS - 1;
    return &a->work.bindings[slot];
}

#ifndef FFX_PARTIAL_EE
/* PAL retains this directory even though only the September build
 * prints the native error description in the fatal error path. */
extern const char g_AtelErrorNone[], g_AtelErrorStackOverflow[], g_AtelErrorStackUnderflow[];
extern const char g_AtelErrorNoSignals[], g_AtelErrorCallOverflow[], g_AtelErrorCallUnderflow[];
extern const char g_AtelErrorExecutionLimit[], g_AtelErrorBadOpcode[], g_AtelErrorNoActorWork[];
extern const char g_AtelErrorNegativeId[], g_AtelErrorIdOutOfRange[];
const char *g_AtelErrorNames[11] PAL_DATA("atel_errors") = {
    g_AtelErrorNone, g_AtelErrorStackOverflow, g_AtelErrorStackUnderflow,
    g_AtelErrorNoSignals, g_AtelErrorCallOverflow, g_AtelErrorCallUnderflow,
    g_AtelErrorExecutionLimit, g_AtelErrorBadOpcode, g_AtelErrorNoActorWork,
    g_AtelErrorNegativeId, g_AtelErrorIdOutOfRange
};
#endif
