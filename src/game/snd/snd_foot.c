/* tu_340 0x2d6808-0x2d7090: low; ~Snd (config/tu_map.tsv) */
/* Footsteps, cloth and other sounds that the motion of a character triggers. A table gives the sound effect for each
 * kind of step, each of 16 characters and up to four ground types; the event loader fills it from the event script.
 * Ch_Sound and script commands play from it. Three bit masks switch the step, cloth and event sounds of each
 * character on and off, a fourth selects 3D sound; a battle saves and restores all four. */
#include "common.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/snd_trace.h"

#ifdef FFX_TARGET_SEP28
extern char g_SndKickMaskFmt[], g_SndKickEventErrFmt[], g_SndFootLargeFmt[], g_SndFootMinusFmt[];
#endif

s32 *SndGetFootSepWork(s32 a, s32 b, s32 c);

void TkSndSetFootKickStay(s32 v);


extern s32 g_SndFootSepWork[16][4];
extern s32 g_SndFootSepKind1[16][4];
extern s32 g_SndFootSepKind5[16][4];
extern s32 g_SndFootSepKind2[16];
extern s32 g_SndFootSepKind3[16];
extern s32 g_SndFootSepKind6[16];
extern s32 g_SndFootSepKind7[16];
extern s32 g_SndFootSepKind4[16];
extern s32 g_SndFootSepKind8[16][4];
extern s32 g_SndFootSepKind9[16][4];
extern s32 g_SndFootSepKind13[16][4];
extern s32 g_SndFootSepKind10[16];
extern s32 g_SndFootSepKind11[16];
extern s32 g_SndFootSepKind14[16];
extern s32 g_SndFootSepKind15[16];
extern s32 g_SndFootSepKind12[16];

s32 *SndGetFootSepWork(s32 a, s32 b, s32 c);
void SndClearFootSepWork(s32 unused);


void SndRemoveFootSepWork(void) {
    SndClearFootSepWork(1);
    g_SndFoot3dMask.cur = 0;
    g_SndFootMask.cur = 0xFFFFFFFF;
    g_SndKinuMask.cur = 0xFFFFFFFF;
    g_SndEventMask.cur = 0xFFFFFFFF;

    g_SndFoot3dCtrl = 0;
    g_SndEventSoundTable = 0;
}

void SndInitFootSepWork(void) {
    SndClearFootSepWork(0);
    g_SndFoot3dMask.cur = 0;
    g_SndFootMask.cur = 0xFFFFFFFF;
    g_SndKinuMask.cur = 0xFFFFFFFF;
    g_SndEventMask.cur = 0xFFFFFFFF;
    g_SndFoot3dCtrl = 0;
    g_SndEventSoundTable = 0;
}void SndClearFootStatus(void);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A5E0);



void SndResetFootStatus(void) {
    g_SndFoot3dMask.cur = 0;
    g_SndFootMask.cur = 0xFFFFFFFF;
    g_SndKinuMask.cur = 0xFFFFFFFF;
    g_SndEventMask.cur = 0xFFFFFFFF;
}

void SndPushFootStatus(void) {
    g_SndFoot3dMask.saved = g_SndFoot3dMask.cur;
    g_SndFootMask.saved = g_SndFootMask.cur;
    g_SndKinuMask.saved = g_SndKinuMask.cur;
    g_SndEventMask.saved = g_SndEventMask.cur;
}

void SndPopFootStatus(void) {
    g_SndFoot3dMask.cur = g_SndFoot3dMask.saved;
    g_SndFootMask.cur = g_SndFootMask.saved;
    g_SndKinuMask.cur = g_SndKinuMask.saved;
    g_SndEventMask.cur = g_SndEventMask.saved;
}void SndSetFoot3dStatus(s32 bit, s32 on);
void SndSetFootStatus(s32 bit, s32 on);
s32 SndGetFootMask(void);
s32 SndGetFoot3dMask(void);
s32 SndGetKinuMask(void);
s32 SndGetEventMask(void);
void SndSetKinuStatus(s32 bit, s32 on);
void SndSetEventStatus(s32 bit, s32 on);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A6C8);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A700);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A738);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A748);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A758);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A768);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A778);
INCLUDE_ASM("build/ee_asm/game/snd/snd_foot", func_0031A7B0);



void SndSetFootSep(s32 a, s32 b, s32 c, s32 d) {
    *SndGetFootSepWork(a, b, c) = d;
}

s32 SndKickFootEvent(u32 idx) {
    u32 *tbl = g_SndEventSoundTable;

    if (tbl == 0) {
        return 0;
    }
    if (idx >= tbl[0]) {
        SND_TRACE(g_SndKickEventErrFmt, idx);
        return 0;
    }
    return tbl[idx + 1];
}

extern void Snd3dFootRequest(Snd3dWork *a, int b, int c);

void SndKickFoot(s32 kind, s32 ch, s32 pan, s32 var);

