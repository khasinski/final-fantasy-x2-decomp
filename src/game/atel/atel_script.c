/* tu_074 0x13ca80-0x141ff0: low; ~Atel (config/tu_map.tsv) */
/* The interpreter of the event script bytecode (Atel). Its main function runs one actor: it fetches commands, works
 * on the actor's stack and variables, calls the natives and sends requests to other actors. The default handlers
 * around each run are here too: they move and turn the actor, copy that to its character model, and test whether the
 * player touches it or crosses its trigger line or box. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_fx_slot.h"
#include "ffx/movie_work.h"
#ifdef FFX_TARGET_SEP28
extern char g_AtelAcrossRequest[], g_AtelForcePosFmt[], g_AtelForcePosX[], g_AtelForcePosY[], g_AtelForcePosZ[];
extern char g_AtelMoveWarningFmt[], g_AtelExecSpaceFmt[], g_AtelExecCharFmt[], g_AtelExecPcFmt[];
extern char g_AtelSystemCommandFmt[], g_AtelBadOpcodeFmt[];


#else
#define ATEL_TRACE_CROSS() ((void)0)
#endif

int Math_FacingWithin(float yaw, float angle, float x, float z, float targetX, float targetZ);
void Ch_SetVelY(Chr *chr, float v);

int AtelGetJumpTarget(Actor *actor, int index);
int AtelGetJumpTargetFromID(int id, int index);


/* Changing the PC starts a new instruction, including the first poll of a native. */
void AtelSetBindPCOffset(Actor *actor, ActorBind *bind, int offset) {
    bind->externalState = 0;
    bind->pc = (char *)actor->blob + actor->blob->codeOffset + offset;
}

void AtelSetPC(int id, int slot, int offset) {
    Actor *actor = AtelGetBasicWork(id);

    AtelSetBindPCOffset(actor, AtelGetSlotBind(actor, slot), offset);
}

int AtelGetBindPCOffset(Actor *actor, ActorBind *bind) {
    return bind->pc - ((char *)actor->blob + actor->blob->codeOffset);
}

/* In a nested call the callee supplies the jump table. The code base stays with the executing actor. */
void AtelJumpToTarget(Actor *actor, ActorBind *bind, int index) {
    if (bind->callDepth <= 0) {
        AtelSetBindPCOffset(actor, bind, AtelGetJumpTarget(actor, index));
    } else {
        AtelSetBindPCOffset(actor, bind, AtelGetJumpTarget(AtelGetBasicWork(bind->callActors[bind->callDepth - 1]), index));
    }
}char *AtelGetBindPC(Actor *actor, ActorBind *bind);
char *AtelGetCodeAddress(Actor *s, int off);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_00149DE0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_00149DE8);



char *AtelGetOffsetTableEntry(Actor *s, int i) {
    ActorHdr *h = s->hdr;
    char *b = (char *)s->blob;
    u32 *offset = (u32 *)(b + h->offsetTableOffset);
    offset += i;
    return b + *offset;
}int AtelGetVarDescCount(Actor *s, int i);
int AtelGetVarArrayRange(Actor *s, int i);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_00149E28);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_00149E48);



u32 AtelGetVarInfoAdrs(Actor *s, int i) {
    ActorHdr *h = s->hdr;
    AtelVarDescriptor *table = (AtelVarDescriptor *)((char *)s->blob + h->varDescriptorsOffset);
    table += i;
    return table->operand;
}int AtelCommandHasOperand(int opcode);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_00149E88);



/* The bytecode stores a little-endian operand after an opcode with bit 7 set.
 * A breakpoint replaces the opcode, so resuming can explicitly request the operand. */
int AtelFetchCommandMain(int forceOperand, u8 *pc) {
    int opcode = pc[0];
    int operand;

    if (AtelCommandHasOperand(opcode) || forceOperand) {
        opcode &= 0x7F;
        operand = pc[1] | (pc[2] << 8);
    } else {
        operand = 0;
    }
    return (opcode << 24) | operand;
}

int AtelFetchCommand(Actor *s, ActorBind *e) {
    return AtelFetchCommandMain(0, (u8 *)AtelGetBindPC(s, e));
}

void AtelSkipCommand(Actor *actor, ActorBind *bind, int savedOpcode) {
    int opcode;
    int pos;
    int step;

    if (savedOpcode < 0) {
        opcode = *(u8 *)AtelGetBindPC(actor, bind);
    } else {
        opcode = savedOpcode & 0xFF;
    }
    pos = AtelGetBindPCOffset(actor, bind);
    step = AtelCommandHasOperand(opcode) ? 3 : 1;
    AtelSetBindPCOffset(actor, bind, pos + step);
}

void AtelSkipCommandFromID(int id, int savedOpcode) {
    Actor *actor = AtelGetBasicWork(id);

    AtelSkipCommand(actor, AtelGetSlotBind(actor, actor->slotIdx), savedOpcode);
}

void AtelPushStackFloat(Actor *a, ScriptCtx *ctx, float value) {
    int n = ctx->argc;

    if (n >= ATEL_STACK_LIMIT) {
        AtelReportError(a, ATEL_ERROR_STACK_OVERFLOW);
        return;
    }
    ctx->tag[n] = ATEL_STACK_FLOAT;
    /* A float member assignment omits the stack frame used by the overflow call. */
    ctx->values[n++].integer = *(int *)&value;
    ctx->argc = n;
}

int Script_TopTwoInts(Actor *a, ScriptCtx *k)
{
    if (k->tag[k->argc - 1] == k->tag[k->argc - 2]) {
        if (k->tag[k->argc - 1] == ATEL_STACK_INTEGER) {
            return 1;
        }
    }
    return 0;
}

void AtelPushStackInteger(Actor *a, ScriptCtx *ctx, sptr value) {
    int n = ctx->argc;

    if (n >= ATEL_STACK_LIMIT) {
        AtelReportError(a, ATEL_ERROR_STACK_OVERFLOW);
        return;
    }
    ctx->tag[n] = ATEL_STACK_INTEGER;
    ctx->values[n++].integer = value;
    ctx->argc = n;
}

sptr AtelPopStackInteger(Actor *a, ScriptCtx *ctx) {
    int n = ctx->argc;
    sptr r;

    if (n <= 0) {
        AtelReportError(a, ATEL_ERROR_STACK_UNDERFLOW);
        return 0;
    }
    n--;
    if (ctx->tag[n] == ATEL_STACK_INTEGER) {
        r = ctx->values[n].integer;
    } else {
        r = (int)(n + ctx->values)->real;
    }
    ctx->argc = n;
    return r;
}

sptr AtelFetchStackInteger(Actor *a, ScriptCtx *ctx) {
    int n = ctx->argc;
    sptr r;

    if (n <= 0) {
        AtelReportError(a, ATEL_ERROR_STACK_UNDERFLOW);
        return 0;
    }
    n--;
    if (ctx->tag[n] == ATEL_STACK_INTEGER) {
        r = ctx->values[n].integer;
    } else {
        r = (int)(n + ctx->values)->real;
    }
    return r;
}

float AtelPopStackFloat(Actor *a, ScriptCtx *ctx) {
    /* Keep the stack in a2 until the underflow branch, where printf needs the PC offset. */
    register sptr stackOrPc EE_ONLY(__asm__("$6")) = (sptr)ctx;
    int n = ((ScriptCtx *)stackOrPc)->argc;
    float r;

    if (n <= 0) {
        ActorBind *b;
        char *fmt;
        int id;
        printf(g_AtelPopStackFloatFmt);
        b = AtelGetSlotBind(a, a->slotIdx);
        fmt = g_AtelStackIdPcFmt;
        id = a->id;
        stackOrPc = AtelGetBindPCOffset(a, b);
        printf(fmt, id, stackOrPc);
        AtelReportError(a, ATEL_ERROR_STACK_UNDERFLOW);
        return 0.0f;
    }
    n--;
    if (((ScriptCtx *)stackOrPc)->tag[n] == ATEL_STACK_FLOAT) {
        r = (n + ((ScriptCtx *)stackOrPc)->values)->real;
    } else {
        r = (float)(n + ((ScriptCtx *)stackOrPc)->values)->integer;
    }
    ((ScriptCtx *)stackOrPc)->argc = n;
    return r;
}void *AtelGetVarAdrs(Actor *a, int i);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A250);



enum AtelVarKind AtelGetVarType(Actor *s, int i) {
    return AtelGetVarInfoAdrs(s, i) >> ATEL_VAR_KIND_SHIFT;
}int AtelGetVarDescCount_thunk(Actor *s, int i);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A2A0);



int AtelGetValueIncValue(enum AtelVarKind kind) {
    int r = 0;

    switch (kind) {
    case ATEL_VAR_U16:
    case ATEL_VAR_S16:
        r = 2;
        break;
    case ATEL_VAR_U32:
    case ATEL_VAR_S32:
    case ATEL_VAR_FLOAT:
        r = 4;
        break;
    case ATEL_VAR_U8:
    case ATEL_VAR_S8:
    case ATEL_VAR_BYTE7:
        r = 1;
        break;
    }
    return r;
}

/* Array access saturates at either end of the range, independently of value clipping on stores. */
void *AtelGetValueAdrs(Actor *a, int idx, int element) {
    u32 w = AtelGetVarInfoAdrs(a, idx);
    enum AtelVarKind kind = w >> ATEL_VAR_KIND_SHIFT;
    int cnt = AtelGetVarDescCount(a, idx);
    char *addr = AtelGetRealVarAdrs(a, w);

    if (element < 0) {
        element = 0;
    }
    if (element >= cnt) {
        element = cnt - 1;
    }
    return addr + AtelGetValueIncValue(kind) * element;
}

void AtelSetValueInteger(Actor *a, int idx, int element, int val, int clamp)
{
    void *p = AtelGetValueAdrs(a, idx, element);
    enum AtelVarKind kind = AtelGetVarType(a, idx);

    switch (kind) {
    case ATEL_VAR_U8:
        if (clamp) {
            int hi = 255;
            int t = val > -1 ? val : 0;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(u8 *)p = val;
        break;
    case ATEL_VAR_S8:
        if (clamp) {
            int hi = 127;
            int t = val > -129 ? val : -128;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(s8 *)p = val;
        break;
    case ATEL_VAR_U16:
        if (clamp) {
            int hi = 65535;
            int t = val > -1 ? val : 0;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(u16 *)p = val;
        break;
    case ATEL_VAR_S16:
        if (clamp) {
            int hi = 32767;
            int t = val > -32769 ? val : -32768;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(s16 *)p = val;
        break;
    case ATEL_VAR_U32:
    case ATEL_VAR_S32:
        *(s32 *)p = val;
        break;
    case ATEL_VAR_FLOAT:
        *(float *)p = val;
        break;
    }
}

void AtelSetValueFloat(Actor *a, int idx, int element, int clamp, float value)
{
    void *p = AtelGetValueAdrs(a, idx, element);
    enum AtelVarKind kind = AtelGetVarType(a, idx);
    int val = (int)value;

    switch (kind) {
    case ATEL_VAR_U8:
        if (clamp) {
            int hi = 255;
            int t = val > -1 ? val : 0;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(u8 *)p = val;
        break;
    case ATEL_VAR_S8:
        if (clamp) {
            int hi = 127;
            int t = val > -129 ? val : -128;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(s8 *)p = val;
        break;
    case ATEL_VAR_U16:
        if (clamp) {
            int hi = 65535;
            int t = val > -1 ? val : 0;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(u16 *)p = val;
        break;
    case ATEL_VAR_S16:
        if (clamp) {
            int hi = 32767;
            int t = val > -32769 ? val : -32768;

            if (t > hi) {
                t = hi;
            }
            val = t;
        }
        *(s16 *)p = val;
        break;
    case ATEL_VAR_U32:
    case ATEL_VAR_S32:
        *(s32 *)p = val;
        break;
    case ATEL_VAR_FLOAT:
        *(float *)p = value;
        break;
    }
}

int AtelGetValueInteger(Actor *a, int idx, int element)
{
    void *p = AtelGetValueAdrs(a, idx, element);
    int r = 0;

    switch (AtelGetVarType(a, idx)) {
    case ATEL_VAR_U8:
        r = *(u8 *)p;
        break;
    case ATEL_VAR_S8:
        r = *(s8 *)p;
        break;
    case ATEL_VAR_U16:
        r = *(u16 *)p;
        break;
    case ATEL_VAR_S16:
        r = *(s16 *)p;
        break;
    case ATEL_VAR_U32:
    case ATEL_VAR_S32:
        r = *(s32 *)p;
        break;
    case ATEL_VAR_FLOAT:
        r = (int)*(float *)p;
        break;
    }
    return r;
}

float AtelGetValueFloat(Actor *a, int idx, int element)
{
    void *p = AtelGetValueAdrs(a, idx, element);
    enum AtelVarKind kind = AtelGetVarType(a, idx);
    float r = 0;

    switch (kind) {
    case ATEL_VAR_U8:
        r = *(u8 *)p;
        break;
    case ATEL_VAR_S8:
        r = *(s8 *)p;
        break;
    case ATEL_VAR_U16:
        r = *(u16 *)p;
        break;
    case ATEL_VAR_S16:
        r = *(s16 *)p;
        break;
    case ATEL_VAR_U32:
        r = *(u32 *)p;
        break;
    case ATEL_VAR_S32:
        r = *(s32 *)p;
        break;
    case ATEL_VAR_FLOAT:
        r = *(float *)p;
        break;
    }
    return r;
}

void Script_PushVar(Actor *a, ScriptCtx *ctx, int idx, int element) {
    if ((AtelGetVarInfoAdrs(a, idx) >> ATEL_VAR_KIND_SHIFT) == ATEL_VAR_FLOAT) {
        AtelPushStackFloat(a, ctx, AtelGetValueFloat(a, idx, element));
    } else {
        AtelPushStackInteger(a, ctx, AtelGetValueInteger(a, idx, element));
    }
}void AtelPushVarFirstElem(Actor *a, ScriptCtx *ctx, int idx);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A868);



void Script_PushVarElem(Actor *a, ScriptCtx *ctx, int idx) {
    Script_PushVar(a, ctx, idx, AtelPopStackInteger(a, ctx));
}

/* Preserve the bank and scalar tag when indexing a reference on the VM stack. */
void Script_PushVarRef(Actor *a, ScriptCtx *ctx, int idx) {
    int base = AtelGetVarInfoAdrs(a, idx);
    enum AtelVarKind kind = AtelGetVarType(a, idx);
    int element = AtelPopStackInteger(a, ctx);
    int count = AtelGetVarDescCount(a, idx);

    if (element < 0) {
        element = 0;
    }
    if (element >= count) {
        element = count - 1;
    }
    AtelPushStackInteger(a, ctx, base + AtelGetValueIncValue(kind) * element);
}int AtelGetStackCount(ScriptCtx *p);
void AtelSetStackCount(ScriptCtx *ctx, int count);
void AtelClearStack(ScriptCtx *p);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A978);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A980);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014A988);



AtelSignal *AtelSearchReplySignal(Actor *a, ActorBind *op) {
    AtelOpState *pending = &op->pending;
    u16 entry = pending->signal.entry;
    u16 level = pending->signal.level;
    u16 sender = pending->signal.actor;
    AtelSignal *reply = 0;
    AtelSignal *n;
    AtelSignal *next;

    for (n = a->signals.first; n != 0; n = next) {
        next = n->next;
        if (n->meta.bytes.kind == ATEL_SIGNAL_REPLY && n->sender == sender && n->entry == entry &&
            (n->meta.half.flags & ATEL_SIGNAL_LEVEL_MASK) == level) {
            reply = n;
        }
    }
    return reply;
}float AtelGetFrameAdvance(Actor *a);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AA00);



void AtelSetActorSpeed(int id, float speed) {
    AtelGetBasicWork(id)->frameScale = speed;
}void AtelSetGameSpeed(float speed);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AA40);



int AtelGetDistanceToPoint(Actor *a, float radius, float x, float y, float z) {
    ActorState *st = AtelGetPosWorkAdrs(a);

    return Math_InRadius(radius, x - st->x, y - st->y, z - st->z);
}

int AtelGetDistanceXZToPoint(Actor *a, float radius, float x, float y, float z) {
    ActorState *st = AtelGetPosWorkAdrs(a);

    return Math_InRadius(radius, x - st->x, 0.0f, z - st->z);
}void Atel_CalcSpline(float *out, ScriptSpline *path, float t);
void Atel_CalcSplineTangent(float *out, ScriptSpline *path, float t);
void Atel_CalcSpline3Tangent(float *out, ScriptSpline *path, float t);
void Atel_CalcSpline3(float *out, ScriptSpline *path, float t);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AB10);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AB48);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AB80);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014ABB8);



/* Retain the previous position for trigger crossings and encounter distance. */
void Atel_SyncWorkerPos(Actor *a, ActorBind *op)
{
    ActorState *st = AtelGetPosWorkAdrs(a);
    EvGameState *g;

    st->px = st->x;
    st->py = st->y;
    st->pz = st->z;
    if (a->bindingType == ATEL_BIND_CHARACTER && a->character != 0) {
        Ch_GetPos(a->character, &st->x, &st->y, &st->z);
        a->config.bytes.savedFieldMode = Ch_GetFieldMode(a->character);
    }
    g = g_AtelCurCtrlWork;
    if (a->id == g->controlledActorId) {
        g->motion.previous[0] = g->motion.current[0];
        g->motion.previous[1] = g->motion.current[1];
        g->motion.previous[2] = g->motion.current[2];
        g->motion.previous[3] = g->motion.current[3];
        g->motion.current[0] = st->x;
        g->motion.current[1] = st->y;
        g->motion.current[2] = st->z;
        g->motion.current[3] = 1.0f;
        if (a->character != 0) {
            AtelSetBattleSceneGroup(Ch_IdGetEncount(a->character));
            AtelSetSaveDicIndex(Ch_IdGetDictionary(a->character));
        } else {
            AtelSetBattleSceneGroup(0);
            AtelSetSaveDicIndex(0);
        }
    }
}

float Math_AngleStepMode(int mode, float a, float b, float c);

/* Ease an overdue turn faster, up to eight times the requested angular step. */
enum { ATEL_LAST_ELAPSED_FRAME = 0x7ffe };
void Atel_MoveUpdate(Actor *a, ActorBind *op);


enum {
    TURN_IDLE = 0, TURN_STEP = 1, TURN_EASE_STEP = 2,
    TURN_LINEAR = 3, TURN_EASE_IN_OUT = 4, TURN_CONTINUOUS = 5
};

void Atel_TurnUpdate(Actor *a, void *op);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014AD20);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_script/rodata", jtbl_00485F90);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014B338);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_script/rodata", jtbl_00485FC0);



void Atel_SyncChrDir(Actor *a) {
    ActorState *st = AtelGetPosWorkAdrs(a);

    if (a->bindingType == ATEL_BIND_CHARACTER && a->character != 0) {
        st->moveYaw = Ch_GetDir(a->character);
    }
}void Atel_SyncChrRot(Actor *a);
void AtelSyncChrRotFromDir(Actor *a);
void Atel_ApplyChrDir(Actor *a, ActorBind *op);
void AtelApplyChrRot(Actor *a, ActorBind *op);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014BAB0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014BB10);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014BB70);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014BC10);



void Atel_SetLevelTarget(Actor *a, int target) {
    ActorBind *b = AtelGetSlotBind(a, a->slotIdx);
    ActorState *st = AtelGetPosWorkAdrs(AtelGetBasicWork(target));

    b->movement->targetActor = target;
    Atel_SetLevelVectors(a, st->x, st->y, st->z);
}void Atel_TurnToPoint(Actor *a, float x, float y, float z);
void Atel_TurnToWorker(Actor *a, int target);


static inline unsigned int AtelMoveMode(u16 flags)
{
    return flags & ATEL_MOVE_MODE;
}INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014BFD0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014C068);



void AtelApplyMoveToChr(Actor *a, ActorBind *op_p)
{
    ActorState *st = AtelGetPosWorkAdrs(a);
    ActorMovement *s = op_p->movement;
    float spd = 0.0f;

    if (s->flags != 0) {
        spd = st->speed;
    }
    if (a->bindingType == ATEL_BIND_CHARACTER && a->character != 0) {
        int m = Ch_GetFieldMode(a->character);
        if (m != 0) {
            if (m == 2) {
                float sx = sinf(st->movePitch) * spd;

                spd *= cosf(st->movePitch);
                Ch_SetVelY(a->character, sx);
            }
        } else {
            switch (AtelMoveMode(s->flags)) {
            case ATEL_MOVE_XYZ:
            case ATEL_MOVE_ACCEL_XYZ: {
                float sx;
                sx = sinf(st->movePitch) * spd;
                spd *= cosf(st->movePitch);
                Ch_SetVelY(a->character, sx);
                break;
            }
            case ATEL_MOVE_SPLINE:
            case ATEL_MOVE_SPLINE_ALT: {
                float sx;
                spd *= cosf(st->movePitch);
                sx = sinf(st->movePitch) * spd;
                spd *= 10.0f;
                Ch_SetVelY(a->character, sx * 10.0f);
                break;
            }
            case ATEL_MOVE_LINEAR:
            case ATEL_MOVE_ARC:
                if (a->character != 0) {
                    spd = 0.0f;
                    Ch_SetPos3_thunk(a->character, st->x, st->y, st->z);
                }
                break;
            }
        }
        Ch_SetSp(a->character, spd);
    }

    switch (AtelMoveMode(s->flags)) {
    case ATEL_MOVE_IDLE:
        switch (a->bindingType) {
        case ATEL_BIND_CHARACTER:
            if (a->character != 0 && (s->flags & ATEL_MOVE_SNAP_POSITION)) {
                Ch_SetPos3_thunk(a->character, s->target.x, s->target.y, s->target.z);
                s->flags &= ~ATEL_MOVE_SNAP_POSITION;
            }
            break;
        case ATEL_BIND_GROUP:
        case ATEL_BIND_DOBJ:
            AtelSetBindObject(a);
            break;
        }
        break;
    case ATEL_MOVE_LINEAR:
    case ATEL_MOVE_ARC:
        if (s->progress > s->durationOrStep) {
            Script_StopMove(a, ATEL_CURRENT_SLOT);
            s->flags = 0;
            st->x = s->target.x;
            st->y = s->target.y;
            st->z = s->target.z;
        }
        break;
    case ATEL_MOVE_SPLINE:
    case ATEL_MOVE_SPLINE_ALT:
        if (s->progress > s->durationOrStep) {
            Script_StopMove(a, ATEL_CURRENT_SLOT);
            s->flags = 0;
            s->spline = 0;
        }
        break;
    default: {
        int r;
        if (s->flags & ATEL_MOVE_CHECK_HEIGHT) {
            r = AtelGetDistanceToPoint(a, s->arrivalRadius, s->target.x, s->target.y, s->target.z);
        } else {
            r = AtelGetDistanceXZToPoint(a, s->arrivalRadius, s->target.x, s->target.y, s->target.z);
        }
        if (r != 0) {
            if (AtelMoveMode(s->flags)) {
                Script_StopMove(a, ATEL_CURRENT_SLOT);
            }
            s->flags = 0;
        }
        if (s->flags & ATEL_MOVE_REACHED) {
            if (AtelMoveMode(s->flags)) {
                Script_StopMove(a, ATEL_CURRENT_SLOT);
                s->flags &= ATEL_MOVE_SNAP_POSITION;
            }
        }
        break;
    }
    }
}

int Math_SegmentsCross(float *a, float *b, float *c, float *d);
float Math_CrossHeightGap(float *a, float *b, float *c, float *d);

/* The default crossing stores the side on the line actor. Extra targets each retain their own side. */
void Atel_CheckLineCross(Actor *a, ActorBind *op, int id, AtelCrossingTarget *entry) {
    float start[4];
    float end[4];
    float previous[4];
    float current[4];
    ActorState *st = AtelGetPosWorkAdrs(a);
    float halfHeight;

    if (id == ATEL_NO_ACTOR) {
        previous[0] = g_AtelCurCtrlWork->motion.previous[0];
        previous[1] = g_AtelCurCtrlWork->motion.previous[1];
        previous[2] = g_AtelCurCtrlWork->motion.previous[2];
        current[0] = g_AtelCurCtrlWork->motion.current[0];
        current[1] = g_AtelCurCtrlWork->motion.current[1];
        current[2] = g_AtelCurCtrlWork->motion.current[2];
    } else {
        ActorState *target = AtelGetPosWorkAdrs(AtelGetBasicWork(id));
        previous[0] = target->px;
        previous[1] = target->py;
        previous[2] = target->pz;
        current[0] = target->x;
        current[1] = target->y;
        current[2] = target->z;
    }
    start[0] = st->x;
    start[1] = st->y;
    start[2] = st->z;
    end[0] = st->pose.lineEnd.x;
    end[1] = st->pose.lineEnd.y;
    end[2] = st->pose.lineEnd.z;
    halfHeight = st->halfHeight;
    if (previous[0] != current[0] || previous[2] != current[2] || (a->flags34.w & ATEL_TRIGGER_DIRTY)) {
        int res;
        a->flags34.w &= ~ATEL_TRIGGER_DIRTY;
        res = Math_SegmentsCross(previous, current, start, end);
        if (res != 0) {
            float d = Math_CrossHeightGap(previous, current, start, end);
            if (halfHeight <= 0.0f || d <= halfHeight) {
                if (entry == 0) {
                    if (res > 0) {
                        a->flags34.w = (a->flags34.w & ~ATEL_ACTOR_CROSSING_SIDE) |
                                       (ATEL_CROSSING_POSITIVE << ATEL_ACTOR_CROSSING_SIDE_SHIFT);
                    } else {
                        a->flags34.w &= ~ATEL_ACTOR_CROSSING_SIDE;
                    }
                    AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_CROSS);
                    ATEL_TRACE_CROSS();
                } else {
                    if (res > 0) {
                        entry->side = ATEL_CROSSING_POSITIVE;
                    } else {
                        entry->side = ATEL_CROSSING_NONPOSITIVE;
                    }
                    AtelEventSystemRequestQueueEntry(ATEL_NO_ACTOR, a->id, ATEL_EVENT_CROSS, entry->signalEntry);
                    ATEL_TRACE_CROSS();
                }
            }
        }
    }
}

void Atel_CheckLineCrosses(Actor *a, ActorBind *op) {
    AtelExtraSignalPool *pool;
    int i;

    Atel_CheckLineCross(a, op, AtelGetPosWorkAdrs(a)->targetActor, 0);
    pool = a->work.compact.extraPool;
    if (pool) {
        for (i = 0; i < ATEL_CROSSING_TARGETS; i++) {
            u16 id = pool->targets[i].actorId;
            u16 signalEntry = pool->targets[i].signalEntry;

            if (id != ATEL_CROSSING_UNUSED && signalEntry) {
                Atel_CheckLineCross(a, op, id, &pool->targets[i]);
            }
        }
    }
}

float Math_SegmentNearestT(float *a, float *b, float *c);

void Atel_CheckLineTouch(Actor *a, ActorBind *op, Actor *target) {
    float start[4];
    float end[4];
    float previous[4];
    float current[4];
    ActorState *st = AtelGetPosWorkAdrs(a);
    ActorState *st2 = AtelGetPosWorkAdrs(target);
    int crossed = 0;
    float halfHeight;
    float t;
    float cx, cy, cz;
    float dist2;
    int prev;

    start[0] = st->x;
    start[1] = st->y;
    start[2] = st->z;
    end[0] = st->pose.lineEnd.x;
    end[1] = st->pose.lineEnd.y;
    end[2] = st->pose.lineEnd.z;
    previous[0] = g_AtelCurCtrlWork->motion.previous[0];
    previous[1] = g_AtelCurCtrlWork->motion.previous[1];
    previous[2] = g_AtelCurCtrlWork->motion.previous[2];
    current[0] = g_AtelCurCtrlWork->motion.current[0];
    current[1] = g_AtelCurCtrlWork->motion.current[1];
    current[2] = g_AtelCurCtrlWork->motion.current[2];
    halfHeight = st->halfHeight;
    if (previous[0] != current[0] || previous[2] != current[2] || (a->flags34.w & ATEL_TRIGGER_DIRTY)) {
        a->flags34.w &= ~ATEL_TRIGGER_DIRTY;
        crossed = Math_SegmentsCross(previous, current, start, end);
        if (crossed != 0) {
            float d = Math_CrossHeightGap(previous, current, start, end);
            if (halfHeight <= 0.0f || d <= halfHeight) {
                if (crossed > 0) {
                    a->flags34.w = (a->flags34.w & ~ATEL_ACTOR_CROSSING_SIDE) |
                                   (ATEL_CROSSING_POSITIVE << ATEL_ACTOR_CROSSING_SIDE_SHIFT);
                } else {
                    a->flags34.w &= ~ATEL_ACTOR_CROSSING_SIDE;
                }
                crossed = 1;
                AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_CROSS);
                ATEL_TRACE_CROSS();
            } else {
                crossed = 0;
            }
        }
    }
    t = Math_SegmentNearestT(current, start, end);
    {
        float playerX = current[0];
        float playerY = current[1];
        float playerZ = current[2];

        cx = (end[0] - start[0]) * t + start[0];
        cz = (end[2] - start[2]) * t + start[2];
        cy = (end[1] - start[1]) * t + start[1];
        dist2 = TkMtSquareAdd(cx - playerX, 0.0f, cz - playerZ);
        /* Reading the bitfield directly changes the branch delay slot. */
        prev = (a->flags34.u >> ATEL_ACTOR_TOUCHING_SHIFT) & 1;
        t = st->contactRadius * st->contactRadius;
        if (dist2 <= t && (halfHeight <= 0.0f || (playerY <= cy + halfHeight && cy - halfHeight <= playerY))) {
            a->flags34.w |= ATEL_ACTOR_TOUCHING;
            AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_TOUCH);
            if (!prev) {
                AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
            }
        } else {
            a->flags34.w &= ~ATEL_ACTOR_TOUCHING;
            if (crossed) {
                AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
            }
            if (prev == 1 || crossed) {
                AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_LEAVE);
            }
        }
        if ((a->systemEventMask & (1 << ATEL_EVENT_INTERACT)) && g_AtelCurCtrlWork->interactionActive == 1) {
            float r = st->interaction.radius + g_AtelCurCtrlWork->interactionRadiusBonus;
            t = r * r;

            if (dist2 <= t && (halfHeight <= 0.0f || (playerY <= cy + halfHeight && cy - halfHeight <= playerY))) {
                if (g_AtelCurCtrlWork->interactionActorId == ATEL_NO_ACTOR || t < g_AtelCurCtrlWork->interactionScore) {
                    if (Math_FacingWithin(st2->pose.rotation.yaw, st->interaction.facingAngle, playerX, playerZ, cx, cz)) {
                        g_AtelCurCtrlWork->interactionScore = t;
                        g_AtelCurCtrlWork->interactionActorId = a->id;
                    }
                }
            }
        }
    }
}

/* Each endpoint has a bit per face it lies beyond, in box space.
 * A common bit rules out a crossing. */
enum {
    BOX_POS_X = 1, BOX_NEG_X = 2,
    BOX_POS_Z = 4, BOX_NEG_Z = 8,
    BOX_POS_Y = 16, BOX_NEG_Y = 32
};

void Atel_CheckBoxTouch(Actor *a, ActorBind *op)
{
    ActorState *st;
    float sx, sy, sz;
    float angle;
    float hz, hx;
    float halfHeight;
    float prev_x, prev_y, prev_z;
    float cur_x, cur_y, cur_z;
    float s, c;
    int startMask, endMask;
    int crossed = 0;
    int inside = 0;
    int prev;

    st = AtelGetPosWorkAdrs(a);
    sy = st->y;
    hz = st->pose.box.halfDepth;
    angle = -st->pose.box.yaw;
    hx = st->pose.box.halfWidth;
    halfHeight = st->halfHeight;
    sx = st->x;
    sz = st->z;
    if (st->targetActor == ATEL_NO_ACTOR) {
        EvGameState *g = g_AtelCurCtrlWork;
        prev_x = g->motion.previous[0];
        prev_y = g->motion.previous[1];
        prev_z = g->motion.previous[2];
        cur_x = g->motion.current[0];
        cur_y = g->motion.current[1];
        cur_z = g->motion.current[2];
    } else {
        ActorState *st2 = AtelGetPosWorkAdrs(AtelGetBasicWork(st->targetActor));
        prev_x = st2->px;
        prev_y = st2->py;
        prev_z = st2->pz;
        cur_x = st2->x;
        cur_y = st2->y;
        cur_z = st2->z;
    }
    s = sinf(angle);
    c = cosf(angle);
    prev_x -= sx;
    prev_z -= sz;
    cur_x -= sx;
    cur_z -= sz;
    a->flags34.w &= ~ATEL_TRIGGER_DIRTY;
    {
        float px = c * prev_x + (-s) * prev_z;
        float pz = s * prev_x + c * prev_z;
        prev_x = px;
        prev_z = pz;
        sx = c * cur_x + (-s) * cur_z;
        sz = s * cur_x + c * cur_z;
    }
    prev_y -= sy;
    cur_y -= sy;
    startMask = 0;
    endMask = 0;
    if (prev_x >= hx) {
        startMask |= BOX_POS_X;
    }
    if (prev_x <= -hx) {
        startMask |= BOX_NEG_X;
    }
    if (prev_z >= hz) {
        startMask |= BOX_POS_Z;
    }
    if (prev_z <= -hz) {
        startMask |= BOX_NEG_Z;
    }
    if (halfHeight > 0.0f) {
        if (prev_y >= halfHeight) {
            startMask |= BOX_POS_Y;
        }
        if (prev_y <= -halfHeight) {
            startMask |= BOX_NEG_Y;
        }
    }
    prev_x = sx;
    prev_z = sz;
    if (sx >= hx) {
        prev_x = hx;
        endMask |= BOX_POS_X;
    }
    if (sx <= -hx) {
        prev_x = -hx;
        endMask |= BOX_NEG_X;
    }
    if (sz >= hz) {
        prev_z = hz;
        endMask |= BOX_POS_Z;
    }
    if (sz <= -hz) {
        prev_z = -hz;
        endMask |= BOX_NEG_Z;
    }
    if (halfHeight > 0.0f) {
        if (cur_y >= halfHeight) {
            endMask |= BOX_POS_Y;
        }
        if (cur_y <= -halfHeight) {
            endMask |= BOX_NEG_Y;
        }
    }
    if ((startMask & endMask) == 0) {
        if ((startMask | endMask) != 0) {
            crossed = 1;
        }
    }
    prev = (a->flags34.u >> ATEL_ACTOR_TOUCHING_SHIFT) & 1;
    if (endMask == 0) {
        a->flags34.w |= ATEL_ACTOR_INSIDE_BOX;
        inside = 1;
    } else {
        a->flags34.w &= ~ATEL_ACTOR_INSIDE_BOX;
        if (halfHeight <= 0.0f || (prev_y <= halfHeight && prev_y >= -halfHeight)) {
            if (TkMtSquareAdd(sx - prev_x, 0.0f, sz - prev_z) <= st->contactRadius * st->contactRadius) {
                inside = 1;
            }
        }
    }
    a->flags34.w = (a->flags34.w & ~ATEL_ACTOR_TOUCHING) | (inside << ATEL_ACTOR_TOUCHING_SHIFT);
    if (inside) {
        if (!prev) {
            AtelEventSystemRequestFreeEntry(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
        }
    } else {
        if (crossed && !prev) {
            AtelEventSystemRequestFreeEntry(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
        }
        if (prev == 1 || crossed) {
            AtelEventSystemRequestFreeEntry(ATEL_NO_ACTOR, a->id, ATEL_EVENT_LEAVE);
        }
    }
}

void Atel_CheckBoxTrigger(Actor *a, ActorBind *op, Actor *target)
{
    ActorState *st;
    ActorState *st2;
    float angle;
    float prev_x, prev_y, prev_z;
    float cur_x, cur_y, cur_z;
    float hz, hx, halfHeight;
    float endX, startCos, startSin, endCos, endZ;
    int startMask;
    int crossed = 0;
    int inside = 0;
    int endMask = 0;
    int prev;

    st = AtelGetPosWorkAdrs(a);
    st2 = AtelGetPosWorkAdrs(target);
    angle = -st->pose.box.yaw;
    endX = st->x;
    prev_x = g_AtelCurCtrlWork->motion.previous[0];
    prev_y = g_AtelCurCtrlWork->motion.previous[1];
    prev_x -= endX;
    cur_y = g_AtelCurCtrlWork->motion.current[1];
    startCos = st->z;
    prev_y -= st->y;
    prev_z = g_AtelCurCtrlWork->motion.previous[2];
    cur_y -= st->y;
    cur_z = g_AtelCurCtrlWork->motion.current[2];
    hx = st->pose.box.halfWidth;
    prev_z -= startCos;
    cur_x = g_AtelCurCtrlWork->motion.current[0];
    cur_z -= startCos;
    hz = st->pose.box.halfDepth;
    halfHeight = st->halfHeight;
    cur_x -= endX;
    /* Reuse the center coordinates during rotation. Separate start and
     * end vectors force a spill across the EE sine and cosine calls. */
    startCos = cosf(angle) * prev_x;
    endX = startCos - sinf(angle) * prev_z;
    startSin = sinf(angle) * prev_x;
    prev_x = endX;
    prev_z = startSin + cosf(angle) * prev_z;
    endCos = cosf(angle) * cur_x;
    endX = endCos - sinf(angle) * cur_z;
    endZ = sinf(angle) * cur_x;
    endZ = endZ + cosf(angle) * cur_z;
    a->flags34.w &= ~ATEL_TRIGGER_DIRTY;
    startMask = 0;
    if (prev_x >= hx) {
        startMask |= BOX_POS_X;
    }
    if (prev_x <= -hx) {
        startMask |= BOX_NEG_X;
    }
    if (prev_z >= hz) {
        startMask |= BOX_POS_Z;
    }
    if (prev_z <= -hz) {
        startMask |= BOX_NEG_Z;
    }
    if (halfHeight > 0.0f) {
        if (prev_y >= halfHeight) {
            startMask |= BOX_POS_Y;
        }
        if (prev_y <= -halfHeight) {
            startMask |= BOX_NEG_Y;
        }
    }
    /* Reuse the start point for the nearest point on the box. */
    prev_x = endX;
    prev_z = endZ;
    if (endX >= hx) {
        prev_x = hx;
        endMask |= BOX_POS_X;
    }
    if (endX <= -hx) {
        prev_x = -hx;
        endMask |= BOX_NEG_X;
    }
    if (endZ >= hz) {
        prev_z = hz;
        endMask |= BOX_POS_Z;
    }
    if (endZ <= -hz) {
        prev_z = -hz;
        endMask |= BOX_NEG_Z;
    }
    if (halfHeight > 0.0f) {
        if (cur_y >= halfHeight) {
            endMask |= BOX_POS_Y;
        }
        if (cur_y <= -halfHeight) {
            endMask |= BOX_NEG_Y;
        }
    }
    if ((startMask & endMask) == 0) {
        if ((startMask | endMask) != 0) {
            crossed = 1;
        }
    }
    if (crossed && !(a->flags34.w & ATEL_ACTOR_INSIDE_BOX)) {
        AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_CROSS);
    }
    prev = (a->flags34.u >> ATEL_ACTOR_TOUCHING_SHIFT) & 1;
    if (endMask == 0) {
        a->flags34.w |= ATEL_ACTOR_INSIDE_BOX;
        inside = 1;
    } else {
        a->flags34.w &= ~ATEL_ACTOR_INSIDE_BOX;
        if (halfHeight <= 0.0f || (prev_y <= halfHeight && prev_y >= -halfHeight)) {
            if (TkMtSquareAdd(endX - prev_x, 0.0f, endZ - prev_z) <= st->contactRadius * st->contactRadius) {
                inside = 1;
            }
        }
    }
    a->flags34.w = (a->flags34.w & ~ATEL_ACTOR_TOUCHING) | (inside << ATEL_ACTOR_TOUCHING_SHIFT);
    if (inside) {
        AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_TOUCH);
        if (!prev) {
            AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
        }
    } else {
        if (crossed && !prev) {
            AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_ENTER);
        }
        if (prev == 1 || crossed) {
            AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_LEAVE);
        }
    }
    if (a->systemEventMask & (1 << ATEL_EVENT_INTERACT)) {
        int hit = 0;
        if (g_AtelCurCtrlWork->interactionActive == 1) {
            float r = st->interaction.radius + g_AtelCurCtrlWork->interactionRadiusBonus;
            float r2 = r * r;

            if (endMask == 0) {
                hit = 1;
            } else if ((halfHeight <= 0.0f || (prev_y <= halfHeight && prev_y >= -halfHeight)) &&
                       TkMtSquareAdd(endX - prev_x, 0.0f, endZ - prev_z) <= r2) {
                hit = 1;
            }
            if (hit) {
                if (g_AtelCurCtrlWork->interactionActorId == ATEL_NO_ACTOR || r2 < g_AtelCurCtrlWork->interactionScore) {
                    if (Math_FacingWithin(st2->pose.rotation.yaw, st->interaction.facingAngle, g_AtelCurCtrlWork->motion.current[0], g_AtelCurCtrlWork->motion.current[2], st->x, st->z)) {
                        g_AtelCurCtrlWork->interactionScore = r2;
                        g_AtelCurCtrlWork->interactionActorId = a->id;
                    }
                }
            }
        }
    }
}

float fabsf(float);
int Atel_CheckTouchTalk(Actor *a, ActorBind *op, Actor *player)
{
    enum { CONTROL_FLAGS = ATEL_ACTOR_USER_CONTROLLED | ATEL_ACTOR_UC_ENABLED | ATEL_ACTOR_CTRL_CHAR_ENABLED };
    int ret = 0;
    ActorState *st = AtelGetPosWorkAdrs(a);
    ActorState *st2 = AtelGetPosWorkAdrs(player);
    int hit;
    float cy, py, cx, pz, px, cz;
    float halfHeight;
    float dist;
    u32 flags;
    int characterBinding = ATEL_BIND_CHARACTER;
    HOST_ONLY(hit = ret;)
    __asm__("" : "=r"(hit) : "0"(ret)); /* A direct assignment folds both zeroes and changes the saved registers. */

    flags = a->flags34.w;
    halfHeight = st->halfHeight;
    px = st->x;
    py = st->y;
    pz = st->z;
    cx = g_AtelCurCtrlWork->motion.current[0];
    cy = g_AtelCurCtrlWork->motion.current[1];
    cz = g_AtelCurCtrlWork->motion.current[2];
    if (a->bindingType != characterBinding) {
        return 0;
    }
    a->flags34.w = flags & ~ATEL_TRIGGER_DIRTY;
    if (fabsf(cy - py) < halfHeight) {
        float t = TkMtSquareAdd(cx - px, 0.0f, cz - pz);
        dist = st->contactRadius * st->contactRadius;
        if (t <= dist) {
            hit = 1;
        }
    }
    if (hit != 0) {
        ret = AtelEventSystemRequestFreeLevel(ATEL_NO_ACTOR, a->id, ATEL_EVENT_TOUCH);
    }
    a->flags34.w = (a->flags34.w & ~ATEL_ACTOR_TOUCHING) | (hit << ATEL_ACTOR_TOUCHING_SHIFT);
    if (a->systemEventMask & (1 << ATEL_EVENT_INTERACT)) {
        hit = 0;
        if (g_AtelCurCtrlWork->interactionActive == 1) {
            float r;
            float r2;
            px = st->x;
            py = st->y;
            pz = st->z;
            cx = g_AtelCurCtrlWork->motion.current[0];
            cy = g_AtelCurCtrlWork->motion.current[1];
            cz = g_AtelCurCtrlWork->motion.current[2];
            if (st->interactionHalfHeight < 0.0f) {
                dist = TkMtSquareAdd(cx - px, cy - py, cz - pz);
            } else {
                dist = TkMtSquareAdd(cx - px, 0.0f, cz - pz);
            }
            r = st->interaction.radius + g_AtelCurCtrlWork->interactionRadiusBonus;
            r2 = r * r;
            if (st->interactionHalfHeight < 0.0f) {
                if (dist < r2) {
                    if ((a->flags34.w & CONTROL_FLAGS) == 0) {
                        hit = 1;
                    }
                }
            } else {
                if (dist < r2 && (a->flags34.w & CONTROL_FLAGS) == 0 && fabsf(cy - py) < st->interactionHalfHeight) {
                    hit = 1;
                }
            }
            if (hit != 0) {
                if (g_AtelCurCtrlWork->interactionActorId == ATEL_NO_ACTOR || dist < g_AtelCurCtrlWork->interactionScore) {
                    if (Math_FacingWithin(st2->pose.rotation.yaw, st->interaction.facingAngle, cx, cz, px, pz)) {
                        g_AtelCurCtrlWork->interactionScore = dist;
                        g_AtelCurCtrlWork->interactionActorId = a->id;
                    }
                }
            }
        }
    }
    return ret;
}void Atel_ApplyPolarMove(Actor *a, ActorBind *op);
void Atel_WorkerPlaceChr(Actor *a, ActorBind *op);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014D740);
INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014D8B0);



void Atel_WorkerFrame(Actor *a, ActorBind *op)
{
    u16 id;

    if (!(a->flags34.w & ATEL_TRIGGER_ENABLED)) {
        return;
    }
    id = g_AtelCurCtrlWork->controlledActorId;
    switch (a->hdr->type) {
    case ATEL_ACTOR_LINE:
        if (id != ATEL_NO_ACTOR) {
            Atel_CheckLineTouch(a, op, AtelGetBasicWork(id));
        }
        break;
    case ATEL_ACTOR_COMPACT_LINE:
        Atel_CheckLineCrosses(a, op);
        break;
    case ATEL_ACTOR_BOX:
        if (id != ATEL_NO_ACTOR) {
            Atel_CheckBoxTrigger(a, op, AtelGetBasicWork(id));
        }
        break;
    case ATEL_ACTOR_COMPACT_BOX:
        Atel_CheckBoxTouch(a, op);
        break;
    case ATEL_ACTOR_CHARACTER:
        Atel_MoveUpdate(a, op);
        Atel_TurnUpdate(a, op);
        if (!(a->flags34.w & ATEL_ACTOR_USER_CONTROLLED)) {
            AtelApplyMoveToChr(a, op);
            Atel_ApplyChrDir(a, op);
            AtelApplyChrRot(a, op);
            Atel_ApplyPolarMove(a, op);
        } else {
#ifdef FFX_TARGET_SEP28
            if (op->movement->flags) {
                printf(g_AtelMoveWarningFmt, a->id);
            }
#endif
            Atel_SyncChrDir(a);
            Atel_SyncChrRot(a);
        }
        if (id != ATEL_NO_ACTOR) {
            Atel_CheckTouchTalk(a, op, AtelGetBasicWork(id));
        }
        break;
    }
}int AtelAllowSignalDefault(void);


/* The opcode byte uses bit 7 for the presence of a 16-bit operand. */
enum ScriptOpcode {
    OP_NOP = 0x00, OP_LOGICAL_OR = 0x01, OP_LOGICAL_AND = 0x02,
    OP_OR = 0x03, OP_XOR = 0x04, OP_AND = 0x05, OP_EQ = 0x06, OP_NE = 0x07,
    OP_GT_UNSIGNED = 0x08, OP_LT_UNSIGNED = 0x09, OP_GT = 0x0a, OP_LT = 0x0b,
    OP_GE_UNSIGNED = 0x0c, OP_LE_UNSIGNED = 0x0d, OP_GE = 0x0e, OP_LE = 0x0f,
    OP_BIT_SET = 0x10, OP_BIT_CLEAR = 0x11, OP_SHIFT_LEFT = 0x12, OP_SHIFT_RIGHT = 0x13,
    OP_ADD = 0x14, OP_SUB = 0x15, OP_MUL = 0x16, OP_DIV = 0x17, OP_MOD = 0x18,
    OP_NOT = 0x19, OP_NEG_FLOAT = 0x1a, OP_COMPLEMENT = 0x1c,
    OP_LOAD_VAR = 0x1f, OP_STORE_VAR = 0x20, OP_STORE_VAR_CLAMP = 0x21,
    OP_LOAD_ELEM = 0x22, OP_STORE_ELEM = 0x23, OP_STORE_ELEM_CLAMP = 0x24,
    OP_STORE_LOCAL_FLOAT = 0x25, OP_LOAD_LOCAL_FLOAT = 0x26, OP_VAR_REF = 0x27,
    OP_LOAD_LOCAL_0 = 0x28, OP_LOAD_LOCAL_1 = 0x29, OP_STORE_LOCAL_0 = 0x2a,
    OP_DUP_INT = 0x2b, OP_STORE_LOCAL_1 = 0x2c, OP_CONST_INT = 0x2d,
    OP_IMMEDIATE = 0x2e, OP_CONST_FLOAT = 0x2f,
    OP_JUMP = 0x30, OP_JUMP_TRUE = 0x31, OP_JUMP_FALSE = 0x32,
    OP_CALL_ACTOR = 0x33, OP_RETURN_CALL = 0x34, OP_NATIVE = 0x35,
    OP_REQ = 0x36, OP_REQ_START = 0x37, OP_REQ_END = 0x38,
    OP_PARTY_REQ = 0x39, OP_PARTY_REQ_START = 0x3a, OP_PARTY_REQ_END = 0x3b,
    OP_RETURN = 0x3c, OP_RETURN_LEVEL = 0x3d, OP_RESTART = 0x3e, OP_RESTART_LEVEL = 0x3f,
    OP_BREAKPOINT = 0x40,
    /* Each group distinguishes queueing from requiring a free entry or level.
     * Checked requests also consult the controller's allowSignal callback. */
    OP_QUEUE = 0x45, OP_REQ_ENTRY = 0x46, OP_CHECK_REQ = 0x47,
    OP_CHECK_QUEUE = 0x48, OP_CHECK_REQ_ENTRY = 0x49,
    OP_QUEUE_START = 0x4a, OP_REQ_ENTRY_START = 0x4b, OP_CHECK_REQ_START = 0x4c,
    OP_CHECK_QUEUE_START = 0x4d, OP_CHECK_REQ_ENTRY_START = 0x4e,
    OP_QUEUE_END = 0x4f, OP_REQ_ENTRY_END = 0x50, OP_CHECK_REQ_END = 0x51,
    OP_CHECK_QUEUE_END = 0x52, OP_CHECK_REQ_ENTRY_END = 0x53,
    OP_RETURN_BASE = 0x54, OP_POP_JUMP = 0x55, OP_POP_JUMP_TRUE = 0x56, OP_POP_JUMP_FALSE = 0x57,
    OP_NATIVE_FLOAT = 0x58, OP_STORE_INT_REG = 0x59, OP_STORE_FLOAT_REG = 0x5d,
    OP_LOAD_INT_REG = 0x67, OP_LOAD_FLOAT_REG = 0x6b, OP_REG_REF = 0x75,
    OP_SYSTEM = 0x76, OP_WAIT_ENTRY = 0x77, OP_WAIT_PARTY_ENTRY = 0x78,
    OP_SET_SYSTEM_ENTRY = 0x79, OP_SET_CROSSING_TARGET = 0x7a
};

INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014DB60);

/* All requests pop entry, receiver and level, then push whether they queued.
 * The two waiting forms also remember the request to match its reply. */
int Script_OpReqSw(u8 op, Actor *a, ActorBind *bind, ScriptCtx *ctx, int unusedRunning)
{
    int allowed = 1;
    int entry, receiver, level;
    int queued;

    switch (op) {
    case OP_CHECK_REQ_START:
    case OP_CHECK_QUEUE_START:
    case OP_CHECK_REQ_ENTRY_START:
        allowed = g_AtelCurCtrlWork->allowSignal();
        break;
    }
    entry = AtelPopStackInteger(a, ctx);
    receiver = AtelPopStackInteger(a, ctx);
    level = AtelPopStackInteger(a, ctx);
    if (allowed && entry) {
        switch (op) {
        case OP_REQ_ENTRY_START:
        case OP_CHECK_REQ_ENTRY_START:
            queued = AtelRegistSignalWithoutSameTag(a->id, receiver, ATEL_SIGNAL_WAIT_START, level, entry);
            break;
        case OP_QUEUE_START:
        case OP_CHECK_QUEUE_START:
            queued = AtelRegistSignal(a->id, receiver, ATEL_SIGNAL_WAIT_START, level, entry);
            break;
        case OP_REQ_START:
        default:
            queued = AtelRegistSignalWithoutSameLevel(a->id, receiver, ATEL_SIGNAL_WAIT_START, level, entry);
            break;
        }
    } else {
        queued = 0;
    }
    AtelPushStackInteger(a, ctx, queued);
    if (queued) {
        AtelOpState *slot = &bind->pending;

        slot->signal.entry = entry;
        slot->signal.actor = receiver;
        slot->signal.level = level;
        bind->waitKind = ATEL_WAIT_REPLY;
    }
    return 0;
}

int Script_OpReqEw(u8 op, Actor *a, ActorBind *bind, ScriptCtx *ctx, int unusedRunning)
{
    int allowed = 1;
    int entry, receiver, level;
    int queued;

    switch (op) {
    case OP_CHECK_REQ_END:
    case OP_CHECK_QUEUE_END:
    case OP_CHECK_REQ_ENTRY_END:
        allowed = g_AtelCurCtrlWork->allowSignal();
        break;
    }
    entry = AtelPopStackInteger(a, ctx);
    receiver = AtelPopStackInteger(a, ctx);
    level = AtelPopStackInteger(a, ctx);
    if (allowed && entry) {
        switch (op) {
        case OP_REQ_ENTRY_END:
        case OP_CHECK_REQ_ENTRY_END:
            queued = AtelRegistSignalWithoutSameTag(a->id, receiver, ATEL_SIGNAL_WAIT_END, level, entry);
            break;
        case OP_QUEUE_END:
        case OP_CHECK_QUEUE_END:
            queued = AtelRegistSignal(a->id, receiver, ATEL_SIGNAL_WAIT_END, level, entry);
            break;
        case OP_REQ_END:
        default:
            queued = AtelRegistSignalWithoutSameLevel(a->id, receiver, ATEL_SIGNAL_WAIT_END, level, entry);
            break;
        }
    } else {
        queued = 0;
    }
    AtelPushStackInteger(a, ctx, queued);
    if (queued) {
        AtelOpState *slot = &bind->pending;

        slot->signal.entry = entry;
        slot->signal.actor = receiver;
        slot->signal.level = level;
        bind->waitKind = ATEL_WAIT_REPLY;
    }
    return 0;
}

void Script_OpReq(u8 op, void *unused, Actor *a, ScriptCtx *ctx)
{
    int allowed = 1;
    int entry, receiver, level;
    int queued;

    switch (op) {
    case OP_CHECK_REQ:
    case OP_CHECK_QUEUE:
    case OP_CHECK_REQ_ENTRY:
        allowed = g_AtelCurCtrlWork->allowSignal();
        break;
    }
    entry = AtelPopStackInteger(a, ctx);
    receiver = AtelPopStackInteger(a, ctx);
    level = AtelPopStackInteger(a, ctx);
    if (allowed && entry) {
        switch (op) {
        case OP_REQ_ENTRY:
        case OP_CHECK_REQ_ENTRY:
            queued = AtelRegistSignalWithoutSameTag(a->id, receiver, ATEL_SIGNAL_REQUEST, level, entry);
            break;
        case OP_QUEUE:
        case OP_CHECK_QUEUE:
            queued = AtelRegistSignal(a->id, receiver, ATEL_SIGNAL_REQUEST, level, entry);
            break;
        case OP_REQ:
        default:
            queued = AtelRegistSignalWithoutSameLevel(a->id, receiver, ATEL_SIGNAL_REQUEST, level, entry);
            break;
        }
    } else {
        queued = 0;
    }
    AtelPushStackInteger(a, ctx, queued);
}

extern int g_ScriptOp75ConstTable[];
int AtelGetEntryPoint(Actor *a, int n);
int AtelGetPartyWorker(int id);
int Script_SetCrossingTarget(Actor *a, int id, int signalEntry);

#ifdef FFX_TARGET_SEP28
/* A void call lets the compiler merge both float element stores with
 * the scalar stores. The preview has separate calls for array elements. */
#define ATEL_STORE_FLOAT_ELEM EE_PROTO(int (*)(Actor *, int, int, int, float), AtelSetValueFloat)
/* The preview reads each constant pool offset into v1, leaving a3 for the scaled index. */
#define ATEL_CONST_OFFSET(name) register int name EE_ONLY(__asm__("$3"))
#else
#define ATEL_STORE_FLOAT_ELEM AtelSetValueFloat
#define ATEL_CONST_OFFSET(name) int name
#endif

int Script_Run(Actor *a, int mode, int runHooks);


#ifndef FFX_PARTIAL_EE
/* OP_REG_REF pushes a tagged byte offset relative to Actor.intRegs.
 * The ten float registers immediately follow the four integers. */
enum {
    REG_BANK = ATEL_BANK_REGISTERS << ATEL_VAR_BANK_SHIFT,
    INT_REG = REG_BANK | (ATEL_VAR_S32 << ATEL_VAR_KIND_SHIFT),
    FLOAT_REG = REG_BANK | (ATEL_VAR_FLOAT << ATEL_VAR_KIND_SHIFT) | (ATEL_INT_REGS * 4)
};
int g_ScriptOp75ConstTable[] PAL_DATA("atel_op75") = {
    INT_REG, INT_REG + 4, INT_REG + 8, INT_REG + 12,
    FLOAT_REG, FLOAT_REG + 4, FLOAT_REG + 8, FLOAT_REG + 12,
    FLOAT_REG + 16, FLOAT_REG + 20, FLOAT_REG + 24, FLOAT_REG + 28,
    FLOAT_REG + 32, FLOAT_REG + 36
};
#endif

INCLUDE_ASM("build/ee_asm/game/atel/atel_script", func_0014DFC0);
INCLUDE_RODATA("build/ee_asm/game/atel/atel_script/rodata", jtbl_00486170);
