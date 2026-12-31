/* tu_288 0x268680-0x26a9a8: medium; ~ppp (config/tu_map.tsv) */
/* Field particles (Fp): the particle effects of the current map. yiMap.c loads their table with the map and calls
 * the loop that runs and draws them through pppMain.c; effects without an id are skipped when out of view. The
 * rest is the interface by effect id or group for the field scripts: start, stop, hide, attach to a character bone or
 * map object, and save and restore the state around a battle. It also manages their point lights. */
#include "common.h"
#include "ffx/particle_step.h"
#include "ffx/oef2_range.h"
#include "vu0.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/particle_prog_ext.h"

/* On which sides of the screen a point is. A cylinder is out of view when all its corners share a side. */
enum {
    VIEW_LEFT = 1,
    VIEW_RIGHT = 2,
    VIEW_ABOVE = 4,
    VIEW_BELOW = 8,
    VIEW_OUTSIDE = 0xF
};

int pppViewOutCode(float x, float y)
{
    int code;

    if (x < -0.5f) {
        code = VIEW_LEFT;
    } else if (x >= 0.5f) {
        code = VIEW_RIGHT;
    } else {
        code = 0;
    }
    if (y < -0.5f) {
        code |= VIEW_ABOVE;
    } else if (y >= 0.5f) {
        code |= VIEW_BELOW;
    }
    return code;
}

s32 pppCheckViewCylinder(void *camera, void *position, float maxDepth, float radius, float halfHeight) {
    float view[4];
    float z;
    float inv;
    float x, y;
    float left, right, top, bottom;
    s32 res;

    if (maxDepth < 0.0f) {
        return 0;
    }
    sceVu0ApplyMatrix(view, camera, position);
    if (maxDepth < view[2]) {
        return VIEW_OUTSIDE;
    }
    z = view[2] + radius;
    view[2] = z;
    if (z <= 0.0f) {
        return VIEW_OUTSIDE;
    }
    inv = 1.0f / z;
    x = view[0] * inv;
    y = view[1] * inv;
    left = x - radius * inv;
    right = x + radius * inv;
    bottom = y + halfHeight * inv;
    top = y - halfHeight * inv;
    res = pppViewOutCode(left, bottom);
    res &= pppViewOutCode(right, bottom);
    res &= pppViewOutCode(left, top);
    res &= pppViewOutCode(right, top);
    return res;
}

void pppSetFpTex(Oef2Hdr *oef)
{
    int i;

    op_fp_effect_init();
    op_oef2_set2(oef);
    for (i = 0; i < oef->cnt[2]; i++) {
        op_oef2_texture_load(op_oef2_a_get(oef, 2, i), 1);
    }
    for (i = 0; i < oef->cnt[3]; i++) {
        op_oef2_clut_load(op_oef2_a_get(oef, 3, i), 1);
    }
}void pppSetFpTex2(char *src, int size);


extern void *g_pppFpPacketBuf;
extern HBlk *g_pppFpHeapBlock;
extern s32 g_pppFpPdtActiveFlag;
extern u8 g_pppFpHeapBuf[];
extern char g_pppFpHeapAllocName[];
extern char g_pppFpPacketAllocName[];
void pppFpInitHeapDisplay(HeapMgr *heap);
void sceVu0UnitMatrix(void *);

void pppSetFpPdt(FpPdtTbl *pdt);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269658);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269700);



void pppFpInitHeapDisplay(HeapMgr *heap)
{
    op_heap_display_set(0x601);
    op_heap_display_set_heap((sptr)heap, 0x8603);
    g_pppFpHeapDisplayFlag = 1;
}

int pppFpGetHeapSize(void)
{
    int size = 0;

    if (g_pppFpHeapMgr.main.last != 0 && g_pppFpHeapMgr.main.first != 0) {
        size = (u8 *)g_pppFpHeapMgr.main.last - (u8 *)g_pppFpHeapMgr.main.first + 0x10;
    }
    if (g_pppFpHeapMgr.sub.last != 0 && g_pppFpHeapMgr.sub.first != 0) {
        size += 0x10 + ((u8 *)g_pppFpHeapMgr.sub.last - (u8 *)g_pppFpHeapMgr.sub.first);
    }
    return size;
}int pppFpGetHeapUsed(void);
int pppFpGetHeapMaxUseSize(void);
int pppFpGetPacketSize(void);
int pppFpGetPacketUsed(void);
int pppFpGetPacketPeak(void);


extern char g_pppFpWoodMatrixRow1[];
extern void sceVu0OuterProduct(void *d, void *a, void *b);

INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_002699F8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269A08);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269A18);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269A28);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269A38);

void pppFpSetWoodMatrix(void) {
    float side[4];
    float up[4];
    float front[4];
    float *camera = (float *)g_pppCameraMatrix;
    u_long128 *upRow;
    u_long128 *matrix;

    up[3] = 0;
    up[0] = camera[4];
    up[1] = camera[5];
    up[2] = camera[6];
    sceVu0Normalize(up, up);
    upRow = (u_long128 *)g_pppFpWoodMatrixRow1;
    *upRow = *(u_long128 *)up;
    side[0] = up[1];
    side[1] = -up[0];
    side[2] = 0;
    side[3] = 0;
    sceVu0Normalize(side, side);
    matrix = upRow - 1;
    matrix[0] = *(u_long128 *)side;
    sceVu0OuterProduct(front, side, up);
    sceVu0Normalize(front, front);
    matrix[3] = *(u_long128 *)(g_pppCameraMatrix + 0x30);
    matrix[2] = *(u_long128 *)front;
}

static inline void scaleBasis(Vec4 *v, float scale)
{
    VU0_SCALE_XYZ_BITS_INPLACE(v, scale);
}

void pppFpSetRotMatrix(Slot80 *slot, int order) {
    ParticleModelMatrix *world;

    switch (order & 0xFF) {
    case 0:
        pppGetRotMatrixXYZ(g_pppWorldMatrix, slot->pose.angles);
        break;
    case 1:
        pppGetRotMatrixXZY(g_pppWorldMatrix, slot->pose.angles);
        break;
    case 2:
        pppGetRotMatrixYXZ(g_pppWorldMatrix, slot->pose.angles);
        break;
    case 3:
        pppGetRotMatrixYZX(g_pppWorldMatrix, slot->pose.angles);
        break;
    case 4:
        pppGetRotMatrixZXY(g_pppWorldMatrix, slot->pose.angles);
        break;
    case 5:
        pppGetRotMatrixZYX(g_pppWorldMatrix, slot->pose.angles);
        break;
    default:
        pppGetRotMatrixXYZ(g_pppWorldMatrix, slot->pose.angles);
        break;
    }
    world = g_pppWorldMatrix;
    scaleBasis(&world->basis[0], slot->pose.scale[0]);
    scaleBasis(&world->basis[1], slot->pose.scale[1]);
    scaleBasis(&world->basis[2], slot->pose.scale[2]);
    world->x = slot->pose.position.x;
    world->y = slot->pose.position.y;
    world->z = slot->pose.position.z;
}

void pppFpSetDrawMatrix(s32 kind) {
    switch (kind & 0xFF) {
    case 0:
        sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
        sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
        return;
    case 1:
        sceVu0CopyMatrix(g_pppWorldViewMatrix, g_pppWorldMatrix);
        sceVu0ApplyMatrix(&g_pppWorldViewMatrix[3], g_pppCameraMatrix, &g_pppWorldMatrix[0].x);
        sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
        return;
    case 2:
        sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppFpWoodMatrix, g_pppWorldMatrix);
        sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
        return;
    default:
        sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
        sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
        return;
    }
}
extern char g_pppFpInfCamPosFmt[];
extern char g_pppFpInfPlyPosFmt[];
extern char g_pppFpInfDistFmt[];
void sceVu0CopyVector(void *, void *);
void op_num_xy_set(s32, s32);
void op_num(const char *fmt, ...);
struct Blk64;
int yiGetMatrixGroup(int id, struct Blk64 *out);
int yiGetMatrixDObj(u32 i, Blk64 *out);

void pppFpLoopMatrix(Slot80 *slot, ParticleAttachment *attachment, FpPdtEntry *entry);
void pppFpInfPrint(void);


extern char g_pppFpLoopPacketErrFmt[];
void MsCopyScreenMatrix(void *);
void MsCopyCameraMatrix(void *);
void pppFpPointLightInit(void);
void yiGetColorScale(void *);
void sceVu0ScaleVector(void *, void *, float);
s32 _pppRunPartFp(void *, s32);
void pppFpPointLightProc(void);

void pppFpLoop(void);
void pppFpFree(void);
void pppFpIDon(int arg);
void pppFpIDoff(u16 id);
void pppFpIDfree(u16 id);
void pppFpIDdispOn(int arg);
void pppFpIDdispOff(int arg);
void pppFpIDonThenStop(u16 id);
void pppFpSetDisp(int on);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_00269DF0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A040);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A100);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A4F0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A5F8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A698);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A730);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A818);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A8C0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026A960);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AA00);



int pppGetMngStatus(Slot80 *slot)
{
    int state;

    if (slot->status == PPP_SLOT_IDLE) {
        state = FP_STATE_INACTIVE;
    } else {
        if (slot->stopMode != PPP_STOP_NONE) {
            state = FP_STATE_STOPPING;
        } else {
            state = FP_STATE_ACTIVE;
        }
    }
    return state;
}int Fp_IdState(u16 id);
void pppFpGetMngPtr(int id, Slot80 **slotOut, ParticleAttachment **attachmentOut);


static inline ParticleAttachment *getParticleAttachment(int id)
{
    ParticleAttachment *attachment;

    pppFpGetMngPtr(id, 0, &attachment);
    return attachment;
}void pppFpSetStickChr(int id, Chr *character, int boneIndex);
void pppFpSetStickMap(int id, int objectId);
void pppFpSetStickMapDObj(int id, int objectId);
void pppFpResetStick(int id);
void pppFpSetStickPos(int id, float *position);
void pppFpIDonAll(void);
void pppFpFreeAll(void);
void pppFpSaveStat(FieldParticleSnapshot *snapshot);
void pppFpLoadStat(const FieldParticleSnapshot *snapshot);
void pppFpDispDebug(void);
u16 pppFpGetMngCnt(void);
void pppFpGetMngPtrFromNo(int index, Slot80 **slotOut, ParticleAttachment **attachmentOut);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AA68);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AAF8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026ABC8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AC70);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026ACE0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AD50);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026ADB8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AE80);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AF10);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026AFF0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B108);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B230);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B410);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B628);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B638);



void pppFpPointLightEnableAllChr(void)
{
    Chr *chr;

    if (g_pppFpPointLightMax > 0) {
        Ch_HandleRewind();
        while ((chr = Ch_HandleGetNext()) != 0) {
            Ch_PLightSetEnable(chr, g_pppFpPointLightMask);
        }
    }
}void pppFpPointLightInit(void);


extern char g_pppFpPointLightAllocName[];
void Sg_PLightGetPos(int idx, float *x, float *y, float *z);
float Sg_PLightGetRadius(int idx);
void Sg_PLightGetColor(int idx, int *r, int *g, int *b);
int Sg_PLightGetLight(int idx);
void Sg_PLightAllocate(int n);
void Sg_PLightSetEnable(int idx, int en);

typedef struct {
    float x;
    float y;
    float z;
    float radius;
    s32 r;
    s32 g;
    s32 b;
    s32 light;
    float attenuation;
} PLightSave;

void pppFpPointLightProc(void);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B6F8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppField", func_0026B710);



void pppFpPointLightDispose(void)
{
    if (g_pppFpPointLightMax > 0) {
        Sg_PLightDispose();
        g_pppFpPointLightMax = 0;
    }
}void Fp_RestartGroup(u16 id);
void Fp_EndGroup(u16 id);
void pppFpGrpForceOff(u16 id);
void pppFpGroupDispOn(u16 id);
void pppFpGroupDispOff(u16 id);
void pppFpIDresetTime(u16 id);
void pppFpRestartAll(void);


#ifndef FFX_PARTIAL_EE
extern char D_00574138[], D_00574130[], D_00574128[];
extern char D_00574160[], D_00574158[], D_00574150[], D_00574148[], D_00574140[];
char *g_pppFpDebugStateNameTable[3] PAL_DATA("fp_states") = {
    D_00574138, D_00574130, D_00574128
};
char *g_pppFpDebugKindNameTable[5] PAL_DATA("fp_kinds") = {
    D_00574160, D_00574158, D_00574150, D_00574148, D_00574140
};
#endif

#ifndef FFX_PARTIAL_EE
#include "ppp_property_ops.h"

/* Field effect property IDs are indices into this table, including the
 * unused slots at 15 and 125. */
T6_PrOps g_pppPropOps[145] PAL_DATA("ppp_fp") = {
    /* 0 */
    { PPP_FRAME(pppFloat4KeyIntegrateB), PPP_CREATE(pppFloat4KeyClearRateB), PPP_LOOP(pppFloat4KeyClearRateB) },
    { PPP_FRAME(pppInt4KeyIntegrateB), PPP_CREATE(pppInt4KeyClearRateB), PPP_LOOP(pppInt4KeyClearRateB) },
    { PPP_FRAME(pppFloat4Key2IntegrateB), PPP_CREATE(pppFloat4Key2ClearRateB), PPP_LOOP(pppFloat4Key2ClearRateB) },
    { PPP_FRAME(pppShort4KeyIntegrateB), PPP_CREATE(pppShort4KeyClearRateB), PPP_LOOP(pppShort4KeyClearRateB) },
    { PPP_FRAME(pppFloat4KeyIntegrate), PPP_CREATE(pppFloat4KeyClearRate), PPP_LOOP(pppFloat4KeyClearRate) },
    { PPP_FRAME(pppInt4KeyIntegrate), PPP_CREATE(pppInt4KeyClearRate), PPP_LOOP(pppInt4KeyClearRate) },
    { PPP_FRAME(pppFloat4Key2Integrate), PPP_CREATE(pppFloat4Key2ClearRate), PPP_LOOP(pppFloat4Key2ClearRate) },
    { PPP_FRAME(pppShort4KeyIntegrate), PPP_CREATE(pppShort4KeyClearRate), PPP_LOOP(pppShort4KeyClearRate) },
    { PPP_FRAME(pppFloat4KeyAdd), PPP_CREATE(pppFloat4KeyClear), PPP_LOOP(pppFloat4KeyClear) },
    { PPP_FRAME(pppInt4KeyAdd), PPP_CREATE(pppInt4KeyClear), PPP_LOOP(pppInt4KeyClear) },
    { PPP_FRAME(pppFloat4Key2Add), PPP_CREATE(pppFloat4Key2Clear), PPP_LOOP(pppFloat4Key2Clear) },
    { PPP_FRAME(pppShort4KeyAdd), PPP_CREATE(pppShort4KeyClear), PPP_LOOP(pppShort4KeyClear) },
    { PPP_FRAME(pppRandFV) },
    { PPP_FRAME(pppRandIV) },
    { PPP_FRAME(pppSRandFV) },
    { { 0 } },

    /* 16 */
    { PPP_FRAME(pppMatrixXYZ) },
    { PPP_FRAME(pppMatrixScl) },
    { PPP_FRAME(pppMatrixParentLoc) },
    { PPP_AFTER_FRAME(pppDrawMatrix) },
    { PPP_AFTER_FRAME(pppDrawMatrixFront) },
    { PPP_AFTER_FRAME(pppDrawMdlDraw) },
    { PPP_AFTER_FRAME(pppDrawMdlSemiDraw) },
    { PPP_AFTER_FRAME(pppDrawMdlTsDraw), PPP_CREATE(pppDrawMdlTsCon), PPP_LOOP(pppDrawMdlTsCon) },
    { PPP_CLASS(pppDrawShape), PPP_CREATE(pppDrawShapeCon), PPP_LOOP(pppDrawShapeCon) },
    { PPP_FRAME(KeShpTrail_Record), PPP_AFTER_FRAME(KeShpTrail_Draw), PPP_CREATE(KeShpTrail_Con) },
    { PPP_FRAME(KeShpTrailGrad_Record), PPP_AFTER_FRAME(KeShpTrailGrad_Draw), PPP_CREATE(KeShpTrailGrad_Con) },
    { PPP_FRAME(pppPointSpawnWorldStep), PPP_CREATE(pppPointSpawnWorldInit) },
    { PPP_FRAME(pppPointSpawnLocalStep), PPP_CREATE(pppPointSpawnLocalInit), PPP_LOOP(pppPointSpawnLocalInit) },
    { PPP_FRAME(pppRandUpFV) },
    { PPP_FRAME(pppRandDownFV) },
    { PPP_FRAME(KeBornPtDirTimed_Step), PPP_CREATE(KeBornPtDirTimed_Con) },

    /* 32 */
    { PPP_AFTER_FRAME(pppKeLnsLpDraw), PPP_CREATE(pppKeLnsLpCon), PPP_LOOP(pppKeLnsLpCon2) },
    { PPP_AFTER_FRAME(KeLnsAttach_Step), PPP_CREATE(KeLnsAttach_Con) },
    { PPP_AFTER_FRAME(KeLnsLine_Step), PPP_CREATE(KeLnsLine_Con) },
    { PPP_AFTER_FRAME(KeLnsStretch_Step), PPP_CREATE(KeLnsStretch_Con) },
    { PPP_AFTER_FRAME(KeLnsScale_Step), PPP_CREATE(KeLnsScale_Con) },
    { PPP_FRAME(pppSRandDownFV) },
    { PPP_FRAME(pppRandDownHCV) },
    { PPP_FRAME(pppSRandUpFV) },
    { PPP_FRAME(pppRandDownIV) },
    { PPP_FRAME(pppSpawnChildAtOrigin), PPP_CREATE(pppSpawnChildAtOriginCon) },
    { PPP_AFTER_FRAME(pppTexFade_Step), PPP_CREATE(pppTexFade_Con), PPP_LOOP(pppTexFade_Con) },
    { PPP_FRAME(KeDirAngle_Step) },
    { PPP_AFTER_FRAME(pppKeDMatDraw) },
    { PPP_FRAME(KeHaze_Step), PPP_AFTER_FRAME(KeHaze_Draw), PPP_CREATE(KeHaze_Con), PPP_LOOP(KeHaze_Con) },
    { PPP_FRAME(KeShpRibbon_Step), PPP_AFTER_FRAME(KeShpRibbon_Draw),
      PPP_CREATE(KeShpRibbon_Con), PPP_LOOP(KeShpRibbon_Con2) },
    { PPP_FRAME(KeLnsLens_DeltaStep), PPP_CREATE(KeLnsLens_DeltaCon), PPP_LOOP(KeLnsLens_DeltaCon) },

    /* 48 */
    { PPP_AFTER_FRAME(pppDrawMatrixWood), PPP_BEFORE_STEP(pppDrawMatrixWoodSta) },
    { PPP_AFTER_FRAME(pppDrawShapeFieldDraw), PPP_CREATE(pppDrawShapeFieldCon), PPP_DELETE(pppDrawShapeFieldDes) },
    { PPP_AFTER_FRAME(pppRefract_Step), PPP_CREATE(pppRefract_Con), PPP_LOOP(pppRefract_Con2) },
    { PPP_AFTER_FRAME(pppDrawMdlSeaDraw), PPP_CREATE(pppDrawMdlSeaCon),
      PPP_LOOP(pppDrawMdlSeaCon2), PPP_DELETE(pppDrawMdlSeaDes) },
    { PPP_AFTER_FRAME(pppKeDMatFrDraw) },
    { PPP_FRAME(pppKeHitBall), PPP_CREATE(pppKeHitBallCon) },
    { PPP_FRAME(pppKeHitChkPxB), PPP_CREATE(pppKeHitChkPxBCon) },
    { PPP_AFTER_FRAME(pppDrawMdl2Draw) },
    { PPP_CREATE(pppKeThRes16Con) },
    { PPP_FRAME(pppKeDrct), PPP_CREATE(pppKeDrctCon) },
    { PPP_FRAME(pppMatrixLoc) },
    { PPP_FRAME(pppKeThPath), PPP_CREATE(pppKeThPathCon) },
    { PPP_FRAME(KeThAttr_Step), PPP_CREATE(KeThAttr_Con), PPP_LOOP(KeThAttr_Con) },
    { PPP_FRAME(pppKeTh), PPP_AFTER_FRAME(pppKeThDraw), PPP_CREATE(pppKeThCon),
      PPP_LOOP(pppKeThCon2), PPP_DELETE(pppKeThDes) },
    { PPP_FRAME(KeBornPtOri_Step), PPP_CREATE(KeBornPtOri_Con) },
    { PPP_FRAME(KeBornPtDir_Step), PPP_CREATE(KeBornPtDir_Con) },

    /* 64 */
    { PPP_FRAME(pppSRandHCV) },
    { PPP_CREATE(pppKeThRes32Con) },
    { PPP_FRAME(pppSRandCV) },
    { PPP_FRAME(KeBornPtOriTimed_Step), PPP_CREATE(KeBornPtOriTimed_Con) },
    { PPP_CREATE(pppKeThRes40Con) },
    { PPP_CREATE(pppKeThRes64x4Con) },
    { PPP_FRAME(KeBornPtPaired_Step), PPP_CREATE(KeBornPtPaired_Con) },
    { PPP_AFTER_FRAME(pppDrawMdlTs2Draw), PPP_CREATE(pppDrawMdlTs2Con), PPP_LOOP(pppDrawMdlTs2Con) },
    { PPP_FRAME(pppEiWindFun), PPP_CREATE(pppEiWindFunCon) },
    { PPP_CREATE(pppKeThRes24x4Con) },
    { PPP_CREATE(pppKeThRes16x4Con) },
    { PPP_CREATE(pppKeThRes64x16Con) },
    { PPP_CREATE(pppKeThRes48x4Con) },
    { PPP_AFTER_FRAME(pppKeZCrctDraw) },
    { PPP_AFTER_FRAME(pppDrawMdlTs3Draw), PPP_CREATE(pppDrawMdlTs3Con), PPP_LOOP(pppDrawMdlTs3Con) },
    { PPP_AFTER_FRAME(pppKeZCrctShpDraw) },

    /* 80 */
    { PPP_AFTER_FRAME(pppDrawMdl3Draw) },
    { PPP_CLASS(pppDrawShapeX), PPP_CREATE(pppDrawShapeXCon), PPP_LOOP(pppDrawShapeXCon) },
    { PPP_FRAME(pppEiWfacc) },
    { PPP_FRAME(pppMatrixXZY) },
    { PPP_FRAME(pppKeShpTailX), PPP_AFTER_FRAME(pppKeShpTailXDraw), PPP_CREATE(pppKeShpTailXCon) },
    { PPP_FRAME(pppRandHCV) },
    { PPP_AFTER_FRAME(pppPointMorphStep), PPP_CREATE(pppPointMorphInit),
      PPP_LOOP(pppPointMorphReset), PPP_DELETE(pppPointMorphFree) },
    { PPP_FRAME(pppRandFloat) },
    { PPP_AFTER_FRAME(pppDrawMdlInfDraw), PPP_CREATE(pppDrawMdlInfCon),
      PPP_LOOP(pppDrawMdlInfCon2), PPP_DELETE(pppDrawMdlInfDes) },
    { PPP_AFTER_FRAME(pppDrawMdlSemi2Draw) },
    { PPP_CREATE(pppKeThRes24Con) },
    { PPP_CREATE(pppKeThRes8Con) },
    { PPP_FRAME(pppKeGrvTgt), PPP_CREATE(pppKeGrvTgtCon) },
    { PPP_FRAME(pppKeGrvEff), PPP_CREATE(pppKeGrvEffCon) },
    { PPP_AFTER_FRAME(pppDrawMdlSemi3Draw) },
    { PPP_FRAME(pppRandDownFloat) },

    /* 96 */
    { PPP_FRAME(pppSRandDownHCV) },
    { PPP_AFTER_FRAME(pppDrawRainDraw), PPP_CREATE(pppDrawRainCon), PPP_DELETE(pppDrawRainDes) },
    { PPP_FRAME(pppEmptyStep2) },
    { PPP_FRAME(pppKeShpTail2X), PPP_AFTER_FRAME(pppKeShpTail2XDraw), PPP_CREATE(pppKeShpTail2XCon) },
    { PPP_FRAME(pppFpPointLight), PPP_CREATE(pppFpPointLightCon), PPP_LOOP(pppFpPointLightCon2) },
    { PPP_AFTER_FRAME(pppDrawMdlPSimDraw), PPP_CREATE(pppDrawMdlPSimCon),
      PPP_LOOP(pppDrawMdlPSimCon2), PPP_DELETE(pppDrawMdlPSimDes) },
    { PPP_AFTER_FRAME(pppDrawShapeFieldCameraDraw), PPP_CREATE(pppDrawShapeFieldCameraCon),
      PPP_DELETE(pppDrawShapeFieldCameraDes) },
    { PPP_FRAME(pppRandUpHCV) },
    { PPP_FRAME(pppAngMoveLoop), PPP_CREATE(pppAngMoveLoopCon), PPP_LOOP(pppAngMoveLoopCon2) },
    { PPP_FRAME(pppPointLoop), PPP_CREATE(pppPointLoopCon), PPP_LOOP(pppPointLoopCon2) },
    { PPP_FRAME(pppAngleLoop), PPP_CREATE(pppAngleLoopCon), PPP_LOOP(pppAngleLoopCon2) },
    { PPP_FRAME(pppScaleLoop), PPP_CREATE(pppScaleLoopCon), PPP_LOOP(pppScaleLoopCon2) },
    { PPP_FRAME(pppMatrixLoop) },
    { PPP_AFTER_FRAME(pppDrawMatrixLoop) },
    { PPP_AFTER_FRAME(pppDrawMdlLoopDraw), PPP_CREATE(pppDrawMdlLoopCon),
      PPP_LOOP(pppDrawMdlLoopCon2), PPP_DELETE(pppDrawMdlLoopDes) },
    { PPP_FRAME(pppNeiLightEikyo), PPP_CREATE(pppNeiLightEikyoCon), PPP_LOOP(pppNeiLightEikyoCon) },

    /* 112 */
    { PPP_AFTER_FRAME(pppDrawMdlCameraDraw), PPP_CREATE(pppDrawMdlCameraCon),
      PPP_LOOP(pppDrawMdlCameraCon2), PPP_DELETE(pppDrawMdlCameraDes) },
    { PPP_AFTER_FRAME(pppDrawMdlCameraLoopDraw), PPP_CREATE(pppDrawMdlCameraLoopCon),
      PPP_LOOP(pppDrawMdlCameraLoopCon2), PPP_DELETE(pppDrawMdlCameraLoopDes) },
    { PPP_FRAME(pppPointGroupPickWorld) },
    { PPP_FRAME(pppMatrixYXZ) },
    { PPP_FRAME(pppPointSpawnIndexStep), PPP_CREATE(pppPointSpawnIndexInit), PPP_LOOP(pppPointSpawnIndexInit) },
    { PPP_FRAME(pppSclMoveLoop), PPP_CREATE(pppSclMoveLoopCon), PPP_LOOP(pppSclMoveLoopCon2) },
    { PPP_FRAME(pppVertexApDisPos), PPP_CREATE(pppVertexApDisPosCon) },
    { PPP_AFTER_FRAME(pppDrawShapeRevDraw), PPP_CREATE(pppDrawShapeRevCon), PPP_LOOP(pppDrawShapeRevCon) },
    { PPP_AFTER_FRAME(pppDrawMdlLoopZDraw), PPP_CREATE(pppDrawMdlLoopZCon),
      PPP_LOOP(pppDrawMdlLoopZCon2), PPP_DELETE(pppDrawMdlLoopZDes) },
    { PPP_AFTER_FRAME(pppDrawMdlLoopDisPosDraw), PPP_CREATE(pppDrawMdlLoopDisPosCon),
      PPP_LOOP(pppDrawMdlLoopDisPosCon2), PPP_DELETE(pppDrawMdlLoopDisPosDes) },
    { PPP_AFTER_FRAME(pppDrawMatrixSclLoc) },
    { PPP_AFTER_FRAME(pppDrawShapeFieldRevDraw), PPP_CREATE(pppDrawShapeFieldRevCon),
      PPP_DELETE(pppDrawShapeFieldRevDes) },
    { PPP_FRAME(pppKeShpTail3X), PPP_AFTER_FRAME(pppKeShpTail3XDraw),
      PPP_CREATE(pppKeShpTail3XCon), PPP_LOOP(pppKeShpTail3XCon2) },
    { { 0 } },
    { PPP_FRAME(pppNeiPointLight), PPP_CREATE(pppNeiPointLightCon), PPP_LOOP(pppNeiPointLightCon) },
    { PPP_AFTER_FRAME(pppDrawShapeCameraDisPosDraw), PPP_CREATE(pppDrawShapeCameraDisPosCon),
      PPP_DELETE(pppDrawShapeCameraDisPosDes) },

    /* 128 */
    { PPP_CREATE(pppKeThRes48Con) },
    { PPP_FRAME(pppFpPointLightModel), PPP_CREATE(pppFpPointLightModelCon), PPP_LOOP(pppFpPointLightModelCon2) },
    { PPP_FRAME(pppFpPointLightVsf), PPP_CREATE(pppFpPointLightVsfCon), PPP_LOOP(pppFpPointLightVsfCon2) },
    { PPP_AFTER_FRAME(pppDrawShapeFieldSpdDraw), PPP_CREATE(pppDrawShapeFieldSpdCon),
      PPP_DELETE(pppDrawShapeFieldSpdDes) },
    { PPP_FRAME(pppKeMatSN), PPP_CREATE(pppKeMatSNCon) },
    { PPP_AFTER_FRAME(pppDrawShapeFieldGlobalDraw), PPP_CREATE(pppDrawShapeFieldGlobalCon),
      PPP_DELETE(pppDrawShapeFieldGlobalDes) },
    { PPP_FRAME(pppFpPointLightModelScl), PPP_CREATE(pppFpPointLightModelSclCon), PPP_LOOP(pppFpPointLightModelSclCon2) },
    { PPP_FRAME(pppFpPointLightVsfScl), PPP_CREATE(pppFpPointLightVsfSclCon), PPP_LOOP(pppFpPointLightVsfSclCon2) },
    { PPP_CREATE(pppKeThRes32x4Con) },
    { PPP_FRAME(pppMatrixZXY) },
    { PPP_AFTER_FRAME(pppDrawFilterDraw), PPP_CREATE(pppDrawFilterCon),
      PPP_LOOP(pppDrawFilterCon2), PPP_DELETE(pppDrawFilterDes) },
    { PPP_AFTER_FRAME(pppDrawMatrixNoRot) },
    { PPP_AFTER_FRAME(pppKeLnsLpTDraw), PPP_CREATE(pppKeLnsLpTCon),
      PPP_LOOP(pppKeLnsLpTCon2), PPP_DELETE(pppKeLnsLpTDes) },
    { PPP_AFTER_FRAME(KeLnsAttachOt_Update), PPP_CREATE(KeLnsAttachOt_Con), PPP_DELETE(KeLnsAttachOt_Des) },
    { PPP_AFTER_FRAME(KeLnsScaleOt_Update), PPP_CREATE(KeLnsScaleOt_Con), PPP_DELETE(KeLnsScaleOt_Des) },
    { PPP_AFTER_FRAME(KeLnsLineOt_Update), PPP_CREATE(KeLnsLineOt_Con), PPP_DELETE(KeLnsLineOt_Des) },
    { PPP_AFTER_FRAME(KeLnsStretchOt_Update), PPP_CREATE(KeLnsStretchOt_Con), PPP_DELETE(KeLnsStretchOt_Des) }
};
#endif
