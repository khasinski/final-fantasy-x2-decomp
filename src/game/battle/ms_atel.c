/* tu_181 0x1b15c8-0x1b3388: medium; ~Ms (config/tu_map.tsv) */
/* Connects the battle to the Atel script engine. It registers three groups of scripts (battle scene, monsters, camera
 * script of the running effect), runs them through one update callback each, and finds the script actor that belongs
 * to a tag of a scene or monster. The request functions start camera and system scripts: they collect candidates
 * (battle scene, monster, effect, common scene) and run the first one that exists. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_tables.h"
#include "ffx/battle_excel.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/battle_party_stats.h"
#include "ffx/yi_snd_req.h"

#ifdef FFX_TARGET_SEP28
extern char g_MsAtelRequestSpaceFmt[], g_MsAtelRequestActorFmt[], g_MsAtelWeaponFmt[];
extern char g_MsAtelRequestCameraFmt[], g_MsAtelRequestMagicCameraFmt[], g_MsAtelBindCameraFmt[];
extern char g_MsAtelCamRegistFmt[];
#endif

void MsAtelBindCamera(int unused, int controller, int source, int tag);

void MsAtelRegistInit(void);
void MsAtelRegistFree(void);
int MsAtelRegist(int group, const void *name, ScrBlobQ *script);
void MsAtelSetUp(int group);
void MsAtelUpdate0(EvGameState *ctrl);
void MsAtelUpdate1(EvGameState *ctrl);
void MsAtelUpdate2(EvGameState *ctrl);
void MsAtelRequestInit(void);
void MsAtelRequestAdd(int controller, int source, int tag, int index);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C13D8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1440);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C14C0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1510);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1770);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1838);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C18E0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1988);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1998);



MsAtelTarget *MsAtelFindTarget(MsAtelRequestTable *p, int idx, int *out) {
    if (p != 0) {
        int entry = *out;
        u8 *map = p->map;
        int count = p->count;

        if (map[idx] != 0xFF && idx < count) {
            MsAtelTarget *target = (MsAtelTarget *)((u8 *)p + ((count + 1) & ~1) + offsetof(MsAtelRequestTable, map));
            u16 *entries;

            target += map[idx];
            entries = (u16 *)((u8 *)p + target->listOffset);
            if (entry < *entries++ && entries[entry] != 0xFFFF) {
                *out = entries[entry];
                return target;
            }
            *out = -1;
            return target;
        }
    }
    return 0;
}

extern u8 g_BtlChrScriptsReady;

MsAtelTarget *MsAtelGetHandler(int controller, int source, int tag, int *out);


void MsAtelBlur(void);

int MsAtelRequestExe(int controller, int source, int tag, int flags, Actor *caller, int *out_same);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1A98);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C1C48);



int MsAtelParseSysTag(int controller, int source, int tag) {
    int r = -1;
    EvGameState *save = AtelChangeCurrentCtrl(controller);
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        int id = p->actor + off;
        do {
            AtelDecodeCommand(id, 0);
            AtelDecodeSignal(id, -1);
        } while (AtelGetRequestLevel(id) >= 7);
        r = 0;
    }
    AtelSetCurrentCtrl(save);
    return r;
}

int MsAtelGetSysReq(int controller, int source, int tag) {
    int r = -1;
    EvGameState *save = AtelChangeCurrentCtrl(controller);
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        if (AtelGetRequestLevel(p->actor + off) == 7) {
            r = 0;
        }
    }
    AtelSetCurrentCtrl(save);
    return r;
}

u8 *MsAtelGetID(int controller, int source, int tag) {
    u8 *r = 0;
    EvGameState *save = AtelChangeCurrentCtrl(controller);
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        r = AtelGetBattleIdAdrs(p->actor + off);
    }
    AtelSetCurrentCtrl(save);
    return r;
}

int MsAtelSetHandlerByte(int controller, int source, int tag, int chrId) {
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        *AtelGetBattleIdAdrs(p->actor + off) = chrId;
#ifdef FFX_TARGET_SEP28
        printf(g_MsAtelWeaponFmt, chrId, p->actor + off);
#endif
        return 1;
    }
    return 0;
}int MsAtelChrInit(int ctrl);
void MsAtelChrInfoOne(int arg, int kind, float *out);


int AtelGetTotalActorNumber2(void);
int AtelIsBind(int id);
int AtelGetNowCtrlTopId(void);

INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C21A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2308);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C23B8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2448);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_atel/rodata", jtbl_0048B4D0);

int MsAtelChrInfo(int id, int kind, float *out) {
    int res = 0;
    int count = 0;
    int total = AtelGetTotalActorNumber2();
    float sp0[3];

    sp0[0] = 0.0f;
    sp0[1] = 0.0f;
    sp0[2] = 0.0f;
    switch (id) {
    case -21:
    case -5:
        for (id = 0; id < total; id++) {
            if (AtelIsBind(id) != 0) {
                MsAtelChrInfoOne(id, kind, sp0);
                count++;
            }
        }
        break;
    case -2:
        id = AtelGetNowCtrlTopId();
    default:
        if (id >= 0 && id < total) {
            MsAtelChrInfoOne(id, kind, sp0);
            count = 1;
        }
        break;
    }
    if (count > 0 && out != 0) {
        res = 1;
        out[0] = sp0[0] / (float)count;
        out[1] = sp0[1] / (float)count;
        out[2] = sp0[2] / (float)count;
        out[3] = 0.0f;
    }
    return res;
}void MsAtelBlur(void);
int MsAtelRequestCamera(int tag, int monsterId, int camera, int fallback, int restoreVisible, int flags, Actor *caller, int *same);
int MsAtelRequestMagicCamera(int tag, int monsterId, int camera, int fallback, int fallback2, int restoreVisible, int flags, Actor *caller, int *same);
s32 MsGetVoiceEventFlag(void);


extern u8 g_BtlSystemRequestIsVoice;

int MsAtelRequestSystem(int event, int flags, Actor *caller, int *same);
s32 MsAtelRequestSystemCheckExe(s32 eventIndex, s32 flags, Actor *caller, int *sameActor);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C26A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2728);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C28C8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2B28);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2B70);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2B88);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C2CD0);



void MsAtelActorWorkInit(int controller, int source, int tag) {
    int off;
    EvGameState *save = AtelChangeCurrentCtrl(controller);
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        AtelInitInternalActorWork(p->actor + off);
    }
    AtelSetCurrentCtrl(save);
}

void MsAtelBindCamera(int unused, int controller, int source, int tag) {
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);

    if (p) {
        MsBindCamera(AtelGetBasicWork(p->actor + off), 2, 0);
#ifdef FFX_TARGET_SEP28
        printf(g_MsAtelBindCameraFmt, controller, source, p->actor, off);
#endif
    }
}

void MsAtelCameraPriority(int controller, int source, int tag, int priorityOffset) {
    int off;
    MsAtelTarget *p = MsAtelGetHandler(controller, source, tag, &off);
    int *cameraId;

    if (p) {
        cameraId = AtelGetCameraWorkAdrs(AtelGetBasicWork(p->actor + off));
        if (*cameraId) {
            MsCameraPriority(*cameraId, priorityOffset);
        }
    }
}

int MsAtelRequestCancel(s32 controller, s32 source, s32 tag)
{
    int base;
    int result;
    EvGameState *saved;
    MsAtelTarget *entry;

    result = -1;
    saved = AtelChangeCurrentCtrl(controller);
    entry = MsAtelGetHandler(controller, source, tag, &base);
    if (entry != 0)
    {
        result = 0;
        AtelSkipReqLevel2(entry->actor + base, 0);
        AtelExecReturn2(entry->actor + base, 0, 0);
        AtelDecodeSignal(entry->actor + base, -1);
    }
    AtelSetCurrentCtrl(saved);
    return result;
}int MsAtelCamRegist(BattleEffectScript *o);
void MsAtelCamInit(void);


#ifdef FFX_TARGET_SEP28
extern char g_MsCameraFreeFmt[];
#endif

INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C3010);
INCLUDE_ASM("build/ee_asm/game/battle/ms_atel", func_001C30B0);


void MsAtelCamFree(void) {
    if (g_MsAtelCamActive != 0) {
#ifdef FFX_TARGET_SEP28
        if (btl.debugTrace != 0) {
            printf(g_MsCameraFreeFmt);
        }
#endif
        MsAtelCamInit();
        AtelCtrlRemove(4);
    }
}
