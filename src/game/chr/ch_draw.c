/* tu_009 0x10ad70-0x10d0a0: low; ~Ch (config/tu_map.tsv) */
/* Drawing of all characters. Ch_DrawMain, called by Sg_MainLoop, tests each character against the screen, computes
 * skin, cloth and light, and sorts the visible ones by depth. For each it then sends the textures and palettes and
 * builds the VU1 packets of its models with color, specular, light and shadow settings. The simple round shadow is a
 * dark circle at ground height; the other shadow is the model projected flat. */
#include "common.h"
#include "ch_func_check.h"
#ifdef FFX_TARGET_OPM
extern char g_ChDrawIndexExpr[], g_ChDrawAlphaError[];
extern char g_ChCalcPoolFmt[], g_ChCalcPoolWarning[], g_ChCalcPoolDetailFmt[], g_ChCalcPoolTitle[];
extern char g_ChDrawEntitiesExpr[], g_ChDrawModelDataExpr[], g_ChDrawSlotsExpr[], g_ChDrawHeaderExpr[];
extern char g_ChDrawIndexFmt[], g_ChDrawIndexError[], g_ChDrawShadeRExpr[], g_ChDrawShadeGExpr[], g_ChDrawShadeBExpr[];
extern char g_ChDrawShadowLowExpr[], g_ChDrawShadowHighExpr[], g_ChDrawShadowError[], g_ChDrawVif1HandlerFmt[];
void DebugPrintfEuc(char *fmt, ...);
void Sg_DbBoxX(s32 left, s32 top, s32 right, s32 bottom);
int AddDmacHandler(int channel, int (*handler)(void), int next);
int Ch_Vif1ChainEndHandler(void);
int EnableDmac(int channel);
int EnableIntc(int cause);
#endif
#include "ffx/dma_channel.h"
#include "ffx/ee_regs.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_gs_packet.h"
#include "ffx/globals.h"
#include "chr_packet.h"

extern char g_ChrCheckLineFmt[];

void Ch_Check(const char *file, s32 line);
int Ch_CheckNbBattleChr(void);


s32 Ch_EnableSetTexture(s32 on)
{
    s8 old = g_ChrEnableTexture;

    g_ChrEnableTexture = on & 1;
    if (on != old && ffx_debugmode) {
        func_2035A80();
    }
    return old;
}s8 Ch_EnableGetTexture(void);
s8 Ch_SysSetSwitch7d8(s32 on);
void Ch_SysToggleSwitch7d8(void);


extern float g_ChrCircleCos[];
extern float g_ChrCircleSin[];

void Ch_InitCircleTable(void);
void Ch_ShadowSetHeight(Chr *chr, float height);


extern void *g_ChrShadowPacketHead;

typedef union {
    struct {
        u64 q0;
        u64 q8;
    } q;
    struct {
        u32 w0, w4, w8, wC;
    } w;
    struct {
        u8 r, g, b, a;
        u32 pad4;
        u64 q8;
    } rgba;
} ShadowPkt;

typedef struct {
    float x, y, z, w;
} ShadowVec4;

INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00110CA8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00110CB8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00110CD0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00110CE8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00110D90);

ShadowPkt *Ch_ShadowBuildCirclePacket(void *mat, ShadowPkt *pkt, float r, float alpha, float y)
{
    float center[4];
    u8 pad10[0xA0];
    ShadowVec4 ring[13];
    u8 pad180[0x30];
    ShadowPkt *orig = pkt;
    ShadowVec4 *vp;
    s32 i;
    s32 clipped;

    vp = ring;
    for (i = 0; i < 13; i++, vp++) {
        vp->x = g_ChrCircleCos[i] * r;
        vp->y = y;
        vp->z = g_ChrCircleSin[i] * r;
        vp->w = 1.0f;
    }
    pkt->q.q0 = 0; /* in the original code too: sd $0,0($16) at 0x10B030, overwritten at 0x10B068 */
    g_ChrShadowPacketHead = pkt;
    pkt->q.q0 = 0x0126C00000008001ULL;
    pkt->q.q8 = 0x4444444444444E4EULL;
    pkt++;
    pkt->w.w8 = 0;
    pkt->rgba.b = 0;
    pkt->rgba.g = 0;
    pkt->rgba.r = 0;
    pkt->rgba.a = (s32)(alpha * 104.0f);
    pkt->q.q8 = 1;
    pkt++;
    center[0] = 0.0f;
    center[1] = y;
    center[2] = 0.0f;
    center[3] = 1.0f;
    sceVu0RotTransPers(pkt, mat, center, 0);
    if ((s32)pkt->w.w0 < 0x6E70) {
        return orig;
    }
    if ((s32)pkt->w.w0 > 0x9190) {
        return orig;
    }
    if ((s32)pkt->w.w4 < 0x71C0) {
        return orig;
    }
    if ((s32)pkt->w.w4 > 0x8E40) {
        return orig;
    }
    if (pkt->w.w8 > 0x7FFFFFFU) {
        return orig;
    }
    pkt++;
    pkt->w.w8 = 0;
    pkt->q.q8 = 1;
    pkt->rgba.b = 0;
    pkt->rgba.g = 0;
    pkt->rgba.r = 0;
    pkt->rgba.a = 0;
    pkt++;
    clipped = 0;
    for (i = 0; i < 13; i++) {
        sceVu0RotTransPers(pkt, mat, &ring[i], 0);
        pkt->w.wC = 0;
        if ((s32)pkt->w.w0 < 0x6E70) {
            pkt->w.w0 = 0x6E70;
        } else if ((s32)pkt->w.w0 > 0x9190) {
            pkt->w.w0 = 0x9190;
        }
        if ((s32)pkt->w.w4 < 0x71C0) {
            pkt->w.w4 = 0x71C0;
        } else if ((s32)pkt->w.w4 > 0x8E40) {
            pkt->w.w4 = 0x8E40;
        }
        if (pkt->w.w8 > 0x7FFFFFFU) {
            clipped = 1;
            pkt->w.wC |= 0x8000;
        } else if (clipped != 0) {
            clipped = 0;
            pkt->w.wC |= 0x8000;
        }
        pkt++;
    }
    return pkt;
}

extern float g_ChrWorldToScreen[4][4];

ShadowPkt *Ch_DrawSingleShadow(Chr *chr, void *unused, ShadowPkt *pkt);
void Ch_SetDrawIcon(s32 on);
s8 Ch_GetDrawIcon(void);
void Ch_SetDrawIcon2(s32 on);
s8 Ch_GetDrawIcon2(void);


extern s8 g_ChrScreenBoundOptpos[];
struct Chr;

s32 Ch_CalcScreenBounds(Chr *chr, void *worldToScreen);


s32 Ch_CalcScreenBounds(Chr *chr, void *worldToScreen);

s32 Ch_CullByDistance(Chr *chr);
void Ch_TextureSetTex0(Chr *chr);
void Ch_DrawEnEffect(Chr *chr, s32 on);
void Ch_ModelGetMatrix(Chr *chr, s32 i, void *dst);
void *Ch_ModelGetBaseMatrix(Chr *chr, s32 i, void *dst);
s32 Ch_ModelCalcSizeEffectPacket(Chr *chr, int i);
void Ch_ModelCreateEffectPacket(Chr *chr, s32 index, sptr value);
s32 Ch_GetNbModel(Chr *chr);
u16 Ch_GetNbElem(Chr *chr);
V2Vec4 *Ch_PacketGetLocalLightMatrixPtr(void);
void func_0010B968(s32 v);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001110F0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111220);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111230);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111240);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111250);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111260);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001114C8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111650);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111708);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111738);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111780);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111960);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001119B0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111A30);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111A58);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111A68);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111A78);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111A88);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111AA0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111AB0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111AC0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111AC8);



ChrDmaTag *Ch_EffectPacketAddRefTag(Chr *unused, ChrDmaTag *p)
{
    p->tag = 0x30000008;
    p->address = (u32)(uptr)Ch_EffectPacketGetBuffer();
    p->vif = 0;
    return p + 1;
}void Ch_TextureAnimSetEnable(Chr *chr, s32 on);
void Sg_GuiSetTextureAnim(s8 on);
s8 Sg_GuiGetTextureAnim(void);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111B10);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111BE8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111BF8);



s32 Chr_RangeClass(s32 start, s32 end, s32 otherStart, s32 otherEnd)
{
    if (start == end) {
        return 1;
    }
    if (start < end) {
        if (otherStart >= start && otherStart < end) {
            return 2;
        }
        if (otherEnd >= start && otherEnd < end) {
            return 4;
        }
    } else {
        if (otherStart >= start || otherStart < end) {
            return 3;
        }
        if (otherEnd >= start || otherEnd < end) {
            return 5;
        }
    }
    return 0;
}

typedef struct {
    u8 pad[0x7FEC];
    u32 vif1;
    u32 gif;
} TexDataHdr;

extern s32 g_ChrTexDynCursor;
extern s32 g_ChrTexDynLimit;
extern s32 g_ChrTexDynBase;
extern s32 g_ChrImagePrevStart;
extern s32 g_ChrImagePrevEnd;
extern s32 g_ChrClutVramCursor;
extern s32 g_ChrClutVramLimit;
extern s32 g_ChrClutVramBase;
extern s32 g_ChrClutPrevStart;
extern s32 g_ChrClutPrevEnd;

QwPkt *Ch_TextureUploadDynamic(Chr *chr, QwPkt *pkt);
s8 Ch_TextureGetFixedUploaded(void);
QwPkt *Ch_TextureUploadFixed(Chr *chr, QwPkt *pkt);
void Ch_CalcHeight(Chr *chr);
void Ch_DrawSetCull(Chr *chr, s32 on);
void Ch_SetEnableClothSystem(s8 on);
s8 Ch_GetEnableClothSystem(void);
void Ch_EngineSetFast(Chr *chr, int fast);
void Ch_DrawSetParaEdit(s8 on);
s8 Ch_DrawGetParaEdit(void);
void Ch_DrawSetFourceSpec(s8 on);
s8 Ch_DrawGetFourceSpec(void);
void Ch_DrawSetDisableSpec(s8 on);
s8 Ch_DrawGetDisableSpec(void);
u8 Ch_DrawGetShadowMode(void);
u8 Ch_DrawGetShadowSemi(void);
void Ch_DrawSetShadowMode(u8 mode);
void Ch_DrawSetShadowSemi(u8 on);
void Ch_DrawSetShadowColor(s8 r, s8 g, s8 b);
void Ch_DrawGetShadowColor(s32 *r, s32 *g, s32 *b);
void Ch_DrawSetShadowDir(s32 angle, s32 elevation);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00111C90);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112028);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112038);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001121A0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112250);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112288);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112298);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122A8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122B0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122C0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122D0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122E0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001122F0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112300);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112310);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112320);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112330);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112340);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112350);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112370);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001123A8);



void Ch_DrawGetShadowDir(s32 *angle, s32 *elevation)
{
    if (angle != 0) {
        *angle = g_ChrShadowDirAngle;
    }
    if (elevation != 0) {
        *elevation = g_ChrShadowDirElev;
    }
}void Ch_SetShadowDirH(Chr *chr, s32 degrees);
s32 Ch_GetShadowDirH(Chr *chr);
void Ch_DrawCalcShade(Chr *chr, float *x, float *y, float *z);
float Ch_DrawGetModelAlpha(Chr *chr, s32 i);


void Ch_PacketSetCull(s32);
void Ch_PacketSetShadowSemi(u8);
void Ch_PacketSetSpecular(s8);
void Ch_PacketSetSpecSize(float);
void Ch_PacketSetSpecCoefficient(float);
void Ch_PacketSetSpecColor(s32, s32, s32, s32);
void Ch_PacketSetName(u32);
void Ch_EffectSetAlpha(float);
void Ch_EffectSetColor(float, float, float);
void Sg_LightSetChr(Chr *);
s32 Ch_IsShadowHidden(Chr *);
void Ch_TextureSetTex0(Chr *);
void Sg_CreateVectorFromHV(float *, float, float);
void sceVu0DropShadowMatrix(float *out, float *p, float x, float y, float z, int flag);

void Ch_DrawSetPacketParams(Chr *chr, void *unused);


void Sg_DbColor8(s32 a);
void Sg_DbVertex(void *a);
void Sg_DbCircle(void *a, float b);

void Ch_DrawIcons(Chr *c);
void Ch_DrawInitAll(void);
s32 Ch_CompareDrawOrder(Chr **a, Chr **b);
void Ch_SysDrawSetSituation(int situation);
void Ch_DrawSetSituation(Chr *chr, int situation);


s32 Ch_IsShadowHidden(Chr *chr);

void Ch_DrawShadow(s32 use_spad);


void Apply_Envelope(Chr *chr);
int Sg_ClothStep(Chr *chr);
void Ch_PLightCalc(Chr *chr);
void *Ch_DrawBuildSetupPacket(void *p);
void qsort(void *base, s32 nmemb, s32 size, s32 (*compar)(Chr **, Chr **));

void Ch_DrawMain(void);


#ifndef FFX_PARTIAL_EE
/* The six positions projected by Ch_CalcScreenBounds. */
s8 g_ChrScreenBoundOptpos[] PAL_DATA("chr_bound_positions") = { 1, 4, 5, 6, 7, 8 };
s8 EnableClothSystem PAL_DATA("chr_cloth_enabled") = 1;
#endif

#ifndef FFX_PARTIAL_EE
/* Ch_ModelCreateEffectPacket selects the texture links. Ch_DrawSetPacketParams
 * transforms each model and its projected shadow separately. */
ChrTextureInfo *g_ChrCurTextureLinks PAL_DATA("chr_texture_links") = 0;
V2Vec4 g_ChrPacketLocalLightMatrix[4] PAL_DATA("chr_local_light") = { 0 };
V2Vec4 g_ChrPacketLocalScreenMatrix[4] PAL_DATA("chr_local_screen") = { 0 };
float g_ChrPacketLocalWorldMatrix[4][4] PAL_DATA("chr_local_world") = { 0 };
V2Vec4 g_ChrPacketLocalClipMatrix[4] PAL_DATA("chr_local_clip") = { 0 };
V2Vec4 g_ChrPacketShadowClipMatrix[4] PAL_DATA("chr_shadow_clip") = { 0 };
V2Vec4 g_ChrPacketShadowScreenMatrix[4] PAL_DATA("chr_shadow_screen") = { 0 };
#endif

INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001123E8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112458);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112460);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112598);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001126C8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112B00);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112B90);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112BE8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112C00);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112C10);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112C18);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00112F18);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_00113478);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw", func_001134B8);
