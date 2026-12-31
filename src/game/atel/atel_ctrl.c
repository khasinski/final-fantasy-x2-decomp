/* tu_077 0x143bd0-0x145938: low; ~Atel (config/tu_map.tsv) */
/* Sets up and runs the script controllers. It fills the controller and actor work with default values when an event,
 * battle or menu script starts, and runs the active controllers: 0 to 5 for event and battle from the event frame, 6
 * from the menu. It also tracks the message windows, and switches the player's control of the character on and off. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_movie.h"
#include "ffx/atel_actor_table.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_screens.h"

enum { ATEL_DEBUG_BUFFERS = 8, SYSTEM_EVENTS_ALL = (1 << ATEL_SYSTEM_EVENT_COUNT) - 1 };

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char g_AtelTraceRecoverUC[];
extern const char g_AtelTraceCtrlSeparator[];
extern const char g_AtelTraceCtrlExec[];
extern const char g_AtelTraceCtrlBasic[];
#else
#define ATEL_TRACE(args...) ((void)0)
#endif

void AtelClearCtrlBreakPointers(int id) {
    EvGameState *old = AtelChangeCurrentCtrl(id);
    int i;

    for (i = 3; i >= 0; i--) {
        g_AtelCurCtrlWork->breakpoints[i].key = -1;
    }
    AtelSetCurrentCtrl(old);
}

int AtelGetMyWorkSize(int id) {
    return (AtelGetBasicWork(id)->hdr->localBytes + 15) / 16 * 16;
}

/* A separate battle work area takes precedence over the script's embedded local variables. */
void AtelClearActorLocalVars(Actor *a) {
    ActorHdr *hdr = a->hdr;
    char *p = 0;
    int n = 0;

    if (hdr->localsOffset != 0) {
        p = (char *)a->blob + hdr->localsOffset;
        n = hdr->localBytes;
    }
    if (a->localVars != 0) {
        n = hdr->localBytes;
        p = a->localVars;
    }
    if (p != 0 && n != 0 && n > 0) {
        do {
            *p++ = 0;
            n--;
        } while (n > 0);
    }
}

void AtelSetMyWorkAdrs(int id, char *vars) {
    Actor *a = AtelGetBasicWork(id);

    a->localVars = vars;
    AtelClearActorLocalVars(a);
}

void AtelInitInternalActorWork(int id) {
    Actor *a = AtelGetBasicWork(id);
    int i;

    for (i = ATEL_INT_REGS - 1; i >= 0; i--) {
        a->intRegs[i] = 0;
    }
    for (i = ATEL_FLOAT_REGS - 1; i >= 0; i--) {
        a->floatRegs[i] = 0.0f;
    }
}

int AtelGetEventMapCameraId(void) {
    EvGameState *old = AtelChangeCurrentCtrl(ATEL_EVENT_CTRL);
    int cameraActorId = g_AtelCurCtrlWork->script->cameraActorId;

    AtelSetCurrentCtrl(old);
    return cameraActorId;
}

int AtelRequestMapCamera(ScrBlobQ *script) {
    int cameraActorId = script->cameraActorId;
    int requested = 0;
    int entry;

    if (cameraActorId != ATEL_NO_ACTOR) {
        entry = AtelGetBinHdrCamInfo(script, -1)->entrance;
        if (entry != 0) {
            AtelRegistSignal(ATEL_NO_ACTOR, cameraActorId, ATEL_SIGNAL_REQUEST, 1, entry);
            requested = 1;
        }
    }
    return requested;
}

/* Extend the compact actor's free list with all nodes from the additional pool. */
void Atel_FreeLineSignals(Actor *a)
{
    int type = a->hdr->type;
    AtelExtraSignalPool *pool;
    AtelSignalNode *node;
    AtelSignalLink *head;
    AtelSignalLink *next;
    int remaining;

    if (type < ATEL_ACTOR_INVALID) {
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            pool = a->work.compact.extraPool;
            if (pool != 0) {
                node = pool->nodes;
                head = &a->freeSignals;
                remaining = ATEL_SIGNAL_NODES - 1;
                do {
                    next = a->freeSignals.next;
                    if (next != 0) {
                        next->prev = &node->link;
                    }
                    a->freeSignals.next = &node->link;
                    remaining--;
                    node->link.next = next;
                    node->link.prev = head;
                    node++;
                } while (remaining >= 0);
            }
        }
    }
}

void Atel_ResetLineTable(Actor *a)
{
    int type = a->hdr->type;
    AtelExtraSignalPool *pool;
    int index;

    if (type < ATEL_ACTOR_INVALID) {
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            pool = a->work.compact.extraPool;
            if (pool != 0) {
                for (index = 0; index < ATEL_CROSSING_TARGETS; index++) {
                    pool->targets[index].actorId = ATEL_CROSSING_UNUSED;
                    pool->targets[index].signalEntry = 0;
                    pool->targets[index].side = ATEL_CROSSING_UNSET;
                }
            }
        }
    }
}

/* A negative ID accepts the first matching signal entry, regardless of the crossing actor. */
int Script_LineActorSide(Actor *a, int id)
{
    int type = a->hdr->type;
    int res = -1;
    AtelExtraSignalPool *pool;
    AtelSignal *signal;
    int i;

    if (type < ATEL_ACTOR_INVALID) {
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            pool = a->work.compact.extraPool;
            signal = a->activeSignal;
            if (pool != 0 && signal != 0) {
                u16 signalEntry = signal->entry;
                if (id >= 0) {
                    for (i = 0; i < ATEL_CROSSING_TARGETS; i++) {
                        if (pool->targets[i].signalEntry == signalEntry && pool->targets[i].actorId == id) {
                            res = pool->targets[i].side;
                            break;
                        }
                    }
                } else {
                    for (i = 0; i < ATEL_CROSSING_TARGETS; i++) {
                        if (pool->targets[i].signalEntry == signalEntry) {
                            res = pool->targets[i].side;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (res == ATEL_CROSSING_UNSET) {
        res = -1;
    }
    return res;
}

int Script_SetCrossingTarget(Actor *a, int id, int signalEntry)
{
    int type = a->hdr->type;
    int idx = -1;
    AtelExtraSignalPool *pool;
    int i;

    /* Update the actor in place or take the last free slot. */
    if (type < ATEL_ACTOR_INVALID) {
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            pool = a->work.compact.extraPool;
            if (pool != 0) {
                for (i = 0; i < ATEL_CROSSING_TARGETS; i++) {
                    if (pool->targets[i].actorId == id) {
                        idx = i;
                    }
                }
                if (idx < 0) {
                    for (i = 0; i < ATEL_CROSSING_TARGETS; i++) {
                        if (pool->targets[i].actorId == ATEL_CROSSING_UNUSED || pool->targets[i].signalEntry == 0) {
                            idx = i;
                        }
                    }
                }
                if (idx >= 0) {
                    pool->targets[idx].actorId = id;
                    pool->targets[idx].signalEntry = signalEntry;
                    pool->targets[idx].side = ATEL_CROSSING_UNSET;
                }
            }
        }
    }
    if (idx >= 0) {
        idx = 1;
    } else {
        idx = 0;
    }
    return idx;
}

void Atel_SetLineTable(Actor *a, AtelExtraSignalPool *pool) {
    int type = a->hdr->type;

    if (type < ATEL_ACTOR_INVALID) {
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            a->work.compact.extraPool = pool;
        }
    }
    Atel_FreeLineSignals(a);
    Atel_ResetLineTable(a);
}

void Atel_InitFreeSignals(Actor *a)
{
    int type = a->hdr->type;
    AtelSignalLink *head;
    AtelSignalLink *next;
    AtelSignalNode *node;
    int remaining;

    if (type < ATEL_ACTOR_INVALID) {
        head = &a->freeSignals;
        if (type >= ATEL_ACTOR_COMPACT_LINE) {
            a->work.compact.extraPool = 0;
            node = a->work.compact.signalNodes;
            remaining = ATEL_COMPACT_SIGNAL_NODES - 1;
            do {
                next = a->freeSignals.next;
                if (next != 0) {
                    next->prev = &node->link;
                }
                a->freeSignals.next = &node->link;
                remaining--;
                node->link.next = next;
                node->link.prev = head;
                node++;
            } while (remaining >= 0);
            return;
        }
    } else {
        head = &a->freeSignals;
    }
    node = a->signalNodes;
    remaining = ATEL_SIGNAL_NODES - 1;
    do {
        next = a->freeSignals.next;
        if (next != 0) {
            next->prev = &node->link;
        }
        a->freeSignals.next = &node->link;
        remaining--;
        node->link.next = next;
        node->link.prev = head;
        node++;
    } while (remaining >= 0);
}u8 *AtelGetBattleIdAdrs2(Actor *a);
u8 *AtelGetBattleIdAdrs(int id);


extern void AtelResetLevel(Actor *a, int i);

void AtelInitBasicWork(AtelBasicInitInfo *arg, int clearMyWork);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001516A0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001516A8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001516D0);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_ctrl/rodata", jtbl_00486360);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_ctrl/rodata", jtbl_00486380);



s32 AtelGetMyBufferSize(ScrBlobQ *bin) {
    int count;
    int i;
    int size = 0;
    ActorHdr *hdr;

    count = AtelGetActorNumber(bin);
    for (i = 0; i < count; i++) {
        hdr = AtelGetIndexWork(bin, i);
        size += ((hdr->localBytes + 15) / 16) * 16;
    }
    return size;
}

void AtelInitSourceCodeDebugWork(int id, AtelDbgWork *src)
{
    if (src != 0) {
        Actor *x = AtelGetBasicWork(id);
        int i = src->count - 1;
        i = (i >= 0) ? ((i < ATEL_DEBUG_BUFFERS) ? i : ATEL_DEBUG_BUFFERS - 1) : 0;
        for (; i >= 0; i--) {
            x->data.debugBuffers[i] = src->entries[i].buffer;
        }
    }
}

void AtelRemoveCtrlWork(int i) {
    EvGameState *r = AtelGetCtrlWork(i);

    r->flags.w &= ~ATEL_CTRL_ACTIVE;
    r->script = 0;
}

void Event_SetPlayer(int id)
{
    ActorState *st;
    EvGameState *s;
    float x, y, z;

    g_AtelCurCtrlWork->controlledActorId = id;
    if (id != ATEL_NO_ACTOR) {
        st = AtelGetPosWorkAdrs(AtelGetBasicWork(id));
        s = g_AtelCurCtrlWork;
        x = st->x;
        y = st->y;
        z = st->z;
        s->motion.previous[0] = x;
        s->motion.previous[1] = y;
        s->motion.previous[2] = z;
        s->motion.current[0] = x;
        s->motion.current[1] = y;
        s->motion.current[2] = z;
    }
}

void AtelSetMenuExecStatus(int v);

void Atel_ResetMsgWindowBank(s32 mode) {
    s32 old = AtelGetMenuExecStatus();
    AtelMessageWindow *win;
    s32 i;

    AtelSetMenuExecStatus(mode);
    for (i = 0; i < TO_MESSAGE_SLOTS; i++) {
        win = AtelGetMesWinWork(i);
        win->x = 0;
        win->y = 0;
        win->width = MENU_SCREEN_W;
        win->height = MENU_SCREEN_H;
        win->col.w = 0x50000080;
#ifndef FFX_ATEL_SHORT_WINDOW
        win->extraTypeFlags = 0;
#endif
        win->message = g_AtelEmptyMessage;
        win->status = TO_MSG_IDLE;
        win->options = 0;
        win->alignment = 0;
        win->flags = 0;
        win->initialChoice = 0;
        win->cancelChoice = 0;
    }
    AtelSetMenuExecStatus(old);
}void AtelResetMsgWindowBanks(void);
int Atel_GetWindowStatus(int id);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00151FE8);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152020);




/* Give the last waiting window focus and restore player control after battle and choices. */
void AtelUpdateWindowStatus(void)
{
    int activeWindow = 0;
    int refresh = 0;
    int hasSelection = 0;
    int i;

    for (i = 0; i < TO_MESSAGE_SLOTS; i++) {
        AtelMessageWindow *window = AtelGetMesWinWork(i);
        window->status = TOGetWindowStatus(i);
        if (window->status == TO_MSG_CLEAR) {
            window->status = TO_MSG_IDLE;
        }
        if (window->status != TO_MSG_IDLE) {
            if (window->flags & ATEL_MSG_CHOICE) {
                hasSelection = 1;
            }
        }
        if (window->status == TO_MSG_OPEN) {
            if (window->flags & (ATEL_MSG_CHOICE | ATEL_MSG_WAIT | ATEL_MSG_WAIT_CHOICE)) {
                activeWindow = i;
            }
        }
    }
    if (g_AtelCurCtrlWork->controllerId == ATEL_EVENT_CTRL) {
        if (g_AtelCurCtrlWork->ucRecoveryFrames != 0 && !AtelCheckMenuOtakaraFlag() && !AtelGetMenuExecStatus() && !MsBattleCheck_thunk()) {
            int c = g_AtelCurCtrlWork->ucRecoveryFrames;
            c--;
            if (c == 0) {
                g_AtelCurCtrlWork->flags.init.ucRecovery = 0;
                refresh = 1;
                ATEL_TRACE(g_AtelTraceRecoverUC);
            }
            if (c < 0) {
                c = 0;
            }
            g_AtelCurCtrlWork->ucRecoveryFrames = c;
        }
        if (g_AtelCurCtrlWork->flags.init.selecting != hasSelection) {
            if (!(g_AtelCurCtrlWork->flags.u & ATEL_CTRL_BLOCK_ON_CHOICE)) {
                g_AtelCurCtrlWork->flags.init.selecting = 0;
            } else {
                g_AtelCurCtrlWork->flags.init.selecting = hasSelection;
            }
            refresh = 1;
        }
        if (refresh) {
            Atel_UcRestore();
        }
        g_AtelCurCtrlWork->flags.init.hideMap = ((g_AtelCurCtrlWork->flags.u & (ATEL_CTRL_UC | ATEL_CTRL_SELECTING)) != ATEL_CTRL_UC);
    }
    TOSetMessageWindowFocus(activeWindow);
}

/* Return 2 for a choice, 1 for an ordinary message awaiting input and 0 for no blocking window. */
int Atel_WindowsBusy(void)
{
    int i;
    AtelMessageWindow *window;
    u8 flags;

    for (i = 0; i < TO_MESSAGE_SLOTS; i++)
    {
        window = AtelGetMesWinWork(i);
        if ((u32)(window->status - TO_MSG_OPENING) < 2U)
        {
            flags = window->flags;
            if (flags & (ATEL_MSG_CHOICE | ATEL_MSG_WAIT_CHOICE))
                return ATEL_WINDOWS_CHOICE;
            if (window->options)
                return ATEL_WINDOWS_WAIT;
            if (flags & ATEL_MSG_WAIT)
                return ATEL_WINDOWS_WAIT;
        }
    }
    return ATEL_WINDOWS_IDLE;
}void AtelSetVibrateStreamExt(AtelRumbleBank *v);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001522A0);



/* A multi-script battle controller supplies its counts separately in AtelBattleSetUp. */
EvGameState *AtelRequireCtrlWork(int controllerId, ScrBlobQ *script, u8 *actorWork, s32 actorWorkSize)
{
    EvGameState *r;
    int i;

    ATEL_TRACE(g_AtelTraceCtrlSeparator);
    ATEL_TRACE(g_AtelTraceCtrlExec, controllerId);
    ATEL_TRACE(g_AtelTraceCtrlBasic, actorWork);
    ATEL_TRACE(g_AtelTraceCtrlSeparator);
    r = AtelGetCtrlWork(controllerId);

    r->flags.init.active = 0;
    r->flags.init.closeMessage = 0;
    r->flags.init.initDone = 0;
    r->flags.init.eventJump = 1;
    r->flags.init.disableHyouka = 0;
    r->flags.init.debugNoEncounter = 0;
    r->flags.init.skipWalk = 0;
    r->flags.init.b9 = 0;
    r->flags.init.b14 = 0;
    r->flags.init.guideMap = 1;
    r->flags.init.selecting = 0;
    r->flags.init.rewardMessage = 0;
    r->flags.init.ucRecovery = 0;
    r->flags.init.blockOnChoice = 1;
    r->flags.init.battleState = ATEL_BATTLE_NONE;
    r->flags.init.interactLove = 1;
    r->flags.init.userControl = 0;
    r->flags.init.controlCharacter = 0;
    r->flags.init.savedActor = 0;
    r->flags.init.hyoukaMenu = 1;
    r->flags.init.b13 = 0;
    r->flags.init.cameraWater = 0;
    r->flags.init.inWater = 0;
    r->flags.init.overrideWater = 0;
    r->flags.init.waterKick = 1;
    r->flags.init.minimapCtrlTop = 1;
    r->flags.init.forceMap = 0;
    r->eventFlags.b.encounters = 1;
    r->eventFlags.b.jumpPending = 0;
    r->eventFlags.b.pauseRequested = 0;
    r->eventFlags.b.pauseEnabled = 1;
    r->eventFlags.b.inputReady = 0;
#ifndef FFX_TARGET_JP
    r->eventFlags.b.b5 = 0;
#endif
    r->actorWork = actorWork;
    r->actorWorkSize = actorWorkSize;
    r->onInit = AtelExecInitFunc;
    r->femaleLoveGain = 4;
    r->maleLoveGain = 2;
    r->lastLoveParamId = 0xFF;
    r->initPass = 0;
    r->getActor = 0;
    r->onOpcode = 0;
    r->saveVars = 0;
    r->externalVars = 0;
    r->onEvent = 0;
    r->beforeExec = 0;
    r->afterExec = 0;
    r->allowSignal = 0;
    r->messages = 0;
    r->controllerId = controllerId;
    r->rumbleBank = 0;
    r->ucRecoveryFrames = 0;
    r->w200 = 0;
    r->sepHeader = 0;
    r->scripts = 0;
    r->scriptFlags = 0;
    r->activeFrames = 0;
    r->resolveLocal = 0;
    r->debugMode = ATEL_DEBUG_NORMAL;
    r->controlledActorId = ATEL_NO_ACTOR;
    r->script = script;
    r->motion.previous[0] = 0;
    r->motion.previous[1] = 0;
    r->motion.previous[2] = 0;
    r->motion.previous[3] = 1.0f;
    r->motion.current[3] = 1.0f;
    r->interactionActorId = ATEL_NO_ACTOR;
    r->flags.init.hideMap = 1;
    r->flags.init.blitzMap = 1;
    r->flags.init.drawMap = 0;
#ifdef FFX_TARGET_JP
    r->eventFlags.b.b5 = 0;
#endif
    r->eventFlags.b.resetEnabled = 1;
#ifndef FFX_TARGET_JP
    r->w214 = -1;
#endif
    r->motion.current[0] = 0;
    r->motion.current[1] = 0;
    r->motion.current[2] = 0;
    r->interactionActive = 0;
    r->interactionScore = 0;
    r->interactionRadiusBonus = 0;
    r->cameraWaterLevel = 0;
    if (script != 0) {
        r->actorCount = AtelGetActorNumber(script);
        r->namespaceCount = AtelGetNamespaceNumber(script);
        r->h12 = r->actorCount;
        r->lineCount = AtelGetLineNumber(script);
        r->eventLineCount = AtelGetELineNumber(script);
        r->backgroundCount = AtelGetBgNumber(script);
    } else {
        r->actorCount = 0;
        r->namespaceCount = 0;
        r->h12 = 0;
        r->lineCount = 0;
        r->eventLineCount = 0;
        r->backgroundCount = 0;
    }
    AtelClearCtrlBreakPointers(controllerId);
    for (i = 0; i < 32; i++) {
        r->subA4[i].b0 = 0;
        r->subA4[i].b1 = 0;
    }
    for (i = 7; i >= 0; i--) {
        r->pairs1A4[i].w0 = 0;
    }
    AtelClearBasicWorkCache();
    return r;
}

void AtelSetUpCtrlWork(int i) {
    EvGameState *w = AtelGetCtrlWork(i);

    w->flags.w |= ATEL_CTRL_ACTIVE;
    if (w->actorWork == 0) {
        AtelReportError(0, ATEL_ERROR_NO_ACTOR_WORK);
    }
    if (w->getActor == 0) {
        w->getActor = AtelGetBasicWork;
    }
    if (w->saveVars == 0) {
        w->saveVars = &TkGetSaveEventAddress()->eventVars;
    }
    if (w->onEvent == 0) {
        w->onEvent = Atel_CtrlExec;
    }
    if (w->beforeExec == 0) {
        w->beforeExec = Atel_WorkerPlaceChr;
    }
    if (w->afterExec == 0) {
        w->afterExec = Atel_WorkerFrame;
    }
    if (w->allowSignal == 0) {
        w->allowSignal = AtelAllowSignalDefault;
    }
}

void AtelClearCtrlWorkActive(int id)
{
    EvGameState *r;

    AtelClearBasicWorkCache();
    r = AtelGetCtrlWork(id);
    r->activeFrames = 0;
    r->flags.w &= ~ATEL_CTRL_ACTIVE;
}int AtelGetCtrlWorkStatus(int id);
void AtelUcOff(void);
void AtelUcOn(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001526E0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152708);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_001528B0);



void Atel_UcResume(void)
{
    int requested = (g_AtelCurCtrlWork->flags.u & (ATEL_CTRL_UC | ATEL_CTRL_CHAR)) != 0;

    AtelUcOff();
    if (!(g_AtelCurCtrlWork->flags.u & ATEL_CTRL_UC_BLOCKED) && requested) {
        AtelUcOn();
    }
}

void Atel_UcRestore(void)
{
    int wasEnabled = (g_AtelCurCtrlWork->flags.u >> ATEL_CTRL_UC_SHIFT) & 1;

    Atel_UcResume();
    g_AtelCurCtrlWork->flags.init.userControl = wasEnabled;
}

int AtelSetActorUcEnable(Actor *a, int on)
{
    if (on) {
        a->flags34.b.ucEnabled = 1;
    } else {
        a->flags34.b.ucEnabled = 0;
    }
    return a->flags34.b.ucEnabled;
}

int AtelSetActorUcEnableCtrlChar(Actor *a, int on)
{
    if (on) {
        a->flags34.b.ucCtrlCharEnabled = 1;
    } else {
        a->flags34.b.ucCtrlCharEnabled = 0;
    }
    return a->flags34.b.ucCtrlCharEnabled;
}

int AtelGetNowCtrlTopId(void)
{
    int actorId = g_AtelCurCtrlWork->controlledActorId;

    if (actorId == ATEL_NO_ACTOR) {
        actorId = -1;
    }
    return actorId;
}int AtelEventGetNowCtrlTopId(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152C48);



int AtelGetTotalActorNumber(void)
{
    AtelGetCtrlworkActorTotal(g_AtelCurCtrlWork);
    return g_AtelCurCtrlWork->actorCount;
}

int AtelGetTotalActorNumber2(void)
{
    EvGameState *s = g_AtelCurCtrlWork;
    int a = s->lineCount;
    int c = s->backgroundCount;
    int b = s->eventLineCount;

    return AtelGetCtrlworkActorTotal(s) - (a + b + c);
}int AtelGetActorId(Actor *a);
int AtelGetActorController(Actor *a);
int AtelGetActorBin(Actor *a);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152D18);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152D20);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152D30);



/* Save the original actor once, even when control changes several times before restoration. */
void AtelSetCtrlChar(int actorId)
{
    if (actorId >= 0) {
        if (!(g_AtelCurCtrlWork->flags.u & ATEL_CTRL_SAVED_ACTOR)) {
            g_AtelCurCtrlWork->flags.u |= ATEL_CTRL_SAVED_ACTOR;
            g_AtelCurCtrlWork->savedActorId = g_AtelCurCtrlWork->controlledActorId;
        }
    } else {
        if (g_AtelCurCtrlWork->flags.u & ATEL_CTRL_SAVED_ACTOR) {
            actorId = g_AtelCurCtrlWork->savedActorId;
            g_AtelCurCtrlWork->flags.w &= ~ATEL_CTRL_SAVED_ACTOR;
        } else {
            actorId = -1;
        }
    }
    if (g_AtelCurCtrlWork->controlledActorId != ATEL_NO_ACTOR) {
        AtelSetActorUcEnableCtrlChar(AtelGetBasicWork(g_AtelCurCtrlWork->controlledActorId), 0);
        Atel_UcRestore();
    }
    if (actorId >= 0 && actorId != ATEL_NO_ACTOR) {
        Event_SetPlayer(actorId);
        AtelSetActorUcEnableCtrlChar(AtelGetBasicWork(actorId), 1);
        g_AtelCurCtrlWork->flags.u |= ATEL_CTRL_CHAR;
    } else {
        g_AtelCurCtrlWork->flags.w &= ~ATEL_CTRL_CHAR;
    }
    Atel_UcRestore();
}

void Atel_ExecCtrlWorks(int from, int to)
{
    EvGameState *saved = g_AtelCurCtrlWork;
    int i;

    AtelUpdatePadState();
    for (i = from; i < to; i++) {
        AtelChangeCurrentCtrl(i);
        g_AtelCtrlWorkIndex = i;
        if (g_AtelCurCtrlWork->debugMode < ATEL_DEBUG_PAUSED) {
            if (g_AtelCurCtrlWork->flags.u & ATEL_CTRL_ACTIVE) {
                g_AtelCurCtrlWork->onEvent(g_AtelCurCtrlWork);
                if (g_AtelCurCtrlWork->flags.u & ATEL_CTRL_INIT_DONE) {
                    g_AtelCurCtrlWork->activeFrames++;
                }
            }
            if (g_AtelCurCtrlWork->debugMode == ATEL_DEBUG_STEP || g_AtelCurCtrlWork->debugMode == ATEL_DEBUG_RUN_TO_PAUSE) {
                g_AtelCurCtrlWork->debugMode = ATEL_DEBUG_PAUSED;
            }
        }
    }
    g_AtelCurCtrlWork = saved;
    AtelUpdateWindowStatus();
}void AtelExec(void);
void AtelMenuExec(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152F48);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152F58);



void AtelInitActor(void)
{
    if (g_AtelCurCtrlWork->onInit) {
        g_AtelCurCtrlWork->onInit(g_AtelCurCtrlWork);
    }
}void AtelRemoveTotal(void);
INCLUDE_ASM("build/ee_asm/game/atel/atel_ctrl", func_00152F98);



void AtelBindActorHeader(int id, ScrBlobQ *bin, int scriptFlags, int index)
{
    Actor *x;
    int i;
    ActorHdr *hdr;

    x = AtelGetBasicWork(id);
    hdr = AtelGetIndexWork(bin, index);
    x->blob = bin;
    x->scriptFlags = scriptFlags;
    x->hdr = hdr;
    for (i = ATEL_DEBUG_BUFFERS - 1; i >= 0; i--) {
        x->data.debugBuffers[i] = 0;
    }
}
