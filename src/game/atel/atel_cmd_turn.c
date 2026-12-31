/* tu_054 0x12c2d0-0x12c788: low; unk_12C2D0 (config/tu_map.tsv) */
/* Atel script functions of table 0, which the script interpreter calls by opcode; most serve the turn of an actor.
 * They tell whether a turn or a move is running, keep the four turn motions of the script, tell the direction of the
 * turn and whether it is a half turn, and shorten the turn motion frames when the angle left is small. */
#include "common.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_misc_ext.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
int Native_00c3_TurnIsActive(Actor *a);


int Native_00c4_MoveIsActive(Actor *a) {
    return (a->movements[a->slotIdx].flags & ATEL_MOVE_MODE) != 0;
}int Native_00c5_SetTurnMotions(Actor *a, AtelOpState *op, ScriptCtx *ctx);


float AtelGetHalfTurnAngle(void);

s32 Native_00c6_GetTurnKind(Actor *a);
int Native_00c7_GetTurnMotion(Actor *a, AtelOpState *op, ScriptCtx *ctx);


float fabsf(float x);

int Native_00c8_GetTurnFrames(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_0228_TurnTargetDistance(Actor *a, AtelOpState *op, ScriptCtx *ctx);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_turn", func_00138820);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_turn", func_001388B0);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_turn", func_00138950);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_turn", func_00138988);
INCLUDE_ASM("build/ee_asm/game/atel/atel_cmd_turn", func_00138B10);



float Native_00c9_GetEntranceAtCameraEntry(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int cameraIndex = AtelPopStackInteger(a, ctx);
    return AtelGetCameraInfo(a, cameraIndex)->entrance;
}
