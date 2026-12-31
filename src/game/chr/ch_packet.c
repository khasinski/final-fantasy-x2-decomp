/* tu_013 0x10ea50-0x110158: low; ~Sg (config/tu_map.tsv) */
/* Builds the VU1 draw packet of one character model. The setters at the top take the options of the next model:
 * culling, texture, shadow, specular light, color and alpha. The packet then gets the matrices, optional shadow and
 * specular data, and for each part of the model its material, texture and vertices, and goes out through the MFIFO.
 * The character renderer in ch_draw.c sets the options and calls the builder once per visible model. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/ee_regs.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_gs_packet.h"
#include "ffx/globals.h"
#include "chr_packet.h"

void func_0010EA50(s32 v);
void Ch_PacketSetCull(int vArg);
int Ch_PacketSetTexture(int vArg);
int Ch_PacketSetShadow(int vArg);
void Ch_PacketSetShadowSemi(u8 v);
int Ch_PacketSetShadowColor(int a, int b, int c);
int Ch_PacketSetShadowTexture(int vArg);
int Ch_PacketSetFSpecular(int vArg);
void Ch_PacketSetSpecular(s8 v);
void Ch_PacketSetSpecSize(float v);
void Ch_PacketSetSpecCoefficient(float v);
void Ch_PacketSetSpecColor(int a, int b, int c, int d);


s32 Ch_IsShadowDrawDeferred(void)
{
    return (yiGetRenderStatus() >> 14) & 1;
}void Ch_PacketSetName(u32 v);
INCLUDE_ASM("build/ee_asm/game/chr/ch_packet", func_00115540);



void Ch_EffectSetAlpha(float v)
{
    g_ChrEffectAlpha = (s32)(v * 128.0f);
}

void Ch_EffectSetColor(float a, float b, float c)
{
    g_ChrEffectColorR = a;
    g_ChrEffectColorG = b;
    g_ChrEffectColorB = c;
}s32 *Ch_EffectPacketGetBuffer(void);
void Ch_EffectToggleTexLinear(void);


typedef union {
    u_long128 q;
    struct {
        u64 NLOOP : 15;
        u64 EOP   : 1;
        u64 pad16 : 16;
        u64 id    : 14;
        u64 PRE   : 1;
        u64 PRIM  : 11;
        u64 FLG   : 2;
        u64 NREG  : 4;
        u64 REGS0 : 4;
        u64 REGS1 : 4;
        u64 REGS2 : 4;
        u64 REGS3 : 4;
        u64 REGS4 : 4;
        u64 REGS5 : 4;
        u64 REGS6 : 4;
        u64 REGS7 : 4;
        u64 REGS8 : 4;
        u64 REGS9 : 4;
        u64 REGS10: 4;
        u64 REGS11: 4;
        u64 REGS12: 4;
        u64 REGS13: 4;
        u64 REGS14: 4;
        u64 REGS15: 4;
    } bf;
} GifTagBF;

extern u64 g_ChrPacketGifTag[2];
void yiGetFogParam(float *a, float *b, float *c);

INCLUDE_ASM("build/ee_asm/game/chr/ch_packet", func_00115590);
INCLUDE_ASM("build/ee_asm/game/chr/ch_packet", func_001155A0);

void *Ch_PacketBuildDrawSetup(QwPkt *pkt)
{
    GifTagBF tag0;
    GifTagBF tag1;
    float f0, f1, f2;
    ChrTextureInfo *p;

    pkt->d[1] = 0;
    pkt->d[0] = 0x1000001A;
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0x11000000;
    pkt->w[3] = 0x51000008;
    pkt++;

    pkt->d[0] = 0x1000000000008007ULL;
    pkt->d[1] = 0xE;
    pkt++;

    pkt->d[0] = 0x5000F;
    pkt->d[1] = GS_REG_TEST_1;
    pkt++;

    pkt->d[0] = 0x0000008000000068ULL;
    pkt->d[1] = GS_REG_ALPHA_1;
    pkt++;

    pkt->d[0] = 0;
    pkt->d[1] = GS_REG_PABE;
    pkt++;

    pkt->d[0] = 5;
    pkt->d[1] = GS_REG_TEX1_1;
    pkt++;

    pkt->d[1] = GS_REG_TEXFLUSH;
    pkt++;

    pkt->d[0] = 5;
    pkt->d[1] = GS_REG_CLAMP_1;
    p = Sg_TextureGetSpecular();
    pkt++;

    pkt->d[0] = p->tex0.value;
    pkt->d[1] = GS_REG_TEX0_1;
    g_ChrPacketGifTag[0] = 0x1000000000000001ULL;
    g_ChrPacketGifTag[1] = (g_ChrPacketTexture != 0) ? 0xE : 0xF;
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C010027;
    pkt++;
    pkt->d[0] = g_ChrPacketGifTag[0];
    pkt->d[1] = g_ChrPacketGifTag[1];
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C010213;
    pkt++;
    pkt->d[0] = g_ChrPacketGifTag[0];
    pkt->d[1] = g_ChrPacketGifTag[1];
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C0100DE;
    pkt++;
    pkt->d[0] = g_ChrPacketGifTag[0];
    pkt->d[1] = g_ChrPacketGifTag[1];
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C0102CA;
    pkt++;
    pkt->d[0] = g_ChrPacketGifTag[0];
    pkt->d[1] = g_ChrPacketGifTag[1];
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C010028;
    pkt++;
    pkt->d[0] = p->tex0.value;
    pkt->d[1] = 0x16;
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C010214;
    pkt++;
    pkt->d[0] = p->tex0.value;
    pkt->d[1] = 0x16;
    pkt++;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C010026;
    yiGetFogParam(&f0, &f1, &f2);
    pkt++;

    pkt->f[0] = -(255.0f / (f1 - f0));
    pkt->f[1] = 255.0f - f2;
    pkt->f[2] = -f0;
    pkt->w[3] = 0;
    pkt++;

    tag0.bf.NLOOP = 0;
    tag0.bf.EOP = 0;
    tag0.bf.PRE = 1;
    tag0.bf.PRIM = 0x50;
    tag0.bf.FLG = 0;
    tag0.bf.NREG = 3;
    tag0.bf.REGS0 = 2;
    tag0.bf.REGS1 = 1;
    tag0.bf.REGS2 = 4;

    tag1 = tag0;
    tag0.bf.PRIM |= 4;
    tag1.bf.PRIM |= 3;

    pkt->d[0] = 0;
    pkt->w[2] = 0;
    pkt->w[3] = 0x6C020024;
    pkt++;

    pkt->q = tag0.q;
    pkt++;
    pkt->q = tag1.q;
    return pkt + 1;
}void *Ch_EffectPacketBuildSetup(QwPkt *pkt);


extern u_long128 g_ChrVu1SetupRefTag;

INCLUDE_ASM("build/ee_asm/game/chr/ch_packet", func_00115978);

void *Ch_DrawBuildSetupPacket(QwPkt *pkt) {
    Ch_EffectPacketBuildSetup((QwPkt *)&g_ChrEffectPacket);
    pkt->q = g_ChrVu1SetupRefTag;
    return Ch_PacketBuildDrawSetup(pkt + 1);
}

QwPkt *Ch_PacketAppendFlush(QwPkt *pkt)
{
    pkt->d[0] = 0x10000001;
    pkt->w[2] = 0x11000000;
    pkt->w[3] = 0x11000000;
    pkt++;
    pkt->d[1] = 0x11000000;
    pkt->d[0] = 0;
    return pkt + 1;
}

void *Ch_PacketSetMaterialColor(QwPkt *pkt, s32 idx)
{
    u8 *p = DISC_PTR(u8, DISC_PTR(u32, g_ChrPacketMaterialTable)[idx]);
    QwPkt unused;

    pkt->d[0] = 0x10000002;
    pkt->w[2] = 0x10000000;
    pkt->w[3] = 0x6C010023;
    pkt++;
    pkt->f[0] = (float)p[4] * g_ChrEffectColorR * 2.0f;
    pkt->f[1] = (float)p[5] * g_ChrEffectColorG * 2.0f;
    pkt->f[2] = (float)p[6] * g_ChrEffectColorB * 2.0f;
    pkt->f[3] = (float)g_ChrEffectAlpha;
    pkt++;
    pkt->d[0] = 0x14000000;
    pkt->d[1] = 0;
    return pkt + 1;
}

extern s32 g_ChrPacketTexMode;
extern ChrTextureInfo *g_ChrPacketTexEntry;

QwPkt *Ch_PacketSetTex0Alpha(QwPkt *pkt, s32 idx)
{
    ChrTextureInfo *tex;

    if (g_ChrCurTextureLinks == 0) {
        return pkt;
    }
    tex = &g_ChrCurTextureLinks[idx];
    g_ChrPacketTexEntry = tex;
    if (g_ChrPacketTexMode == 2) {
        pkt->q = 0x10000007;
        pkt++;
    } else {
        pkt->q = 0x10000009;
        pkt++;
    }
    pkt->q = 0;
    pkt->w[2] = 0x10000000;
    pkt->w[3] = 0x51000004;
    pkt++;
    pkt->d[0] = 0x3000000000008001ULL;
    pkt->d[1] = 0xEEE;
    pkt++;
    pkt->d[1] = GS_REG_TEXFLUSH;
    pkt++;
    pkt->d[0] = tex->tex0.value;
    pkt->d[1] = 7;
    pkt++;
    pkt->w[0] = tex->alphaMode;
    pkt->w[1] = tex->alphaFix;
    pkt->d[1] = GS_REG_ALPHA_2;
    pkt++;
    if (g_ChrPacketTexMode == 2) {
        pkt->q = 0;
        pkt->w[3] = 0x6C010027;
        pkt++;
        pkt->d[0] = tex->tex0.value;
        pkt->d[1] = 0x17;
        pkt++;
    } else {
        pkt->q = 0;
        pkt->w[3] = 0x6C0100DF;
        pkt++;
        pkt->d[0] = tex->tex0.value;
        pkt->d[1] = 0x17;
        pkt++;
        pkt->q = 0;
        pkt->w[3] = 0x6C0102CB;
        pkt++;
        pkt->d[0] = tex->tex0.value;
        pkt->d[1] = 0x17;
        pkt++;
    }
    return pkt;
}

s32 Ch_PacketSetTexMode(QwPkt *pkt, s32 mode)
{
    s32 ret = 0;
    ChrTextureInfo *p;

    if (mode == 0 && g_ChrPacketTexMode != 0) {
        g_ChrPacketTexMode = 0;
        mode = 1;
    } else {
        g_ChrPacketTexMode = mode;
    }
    if (mode == 1) {
        pkt->d[0] = 0;
        pkt->w[2] = 0;
        pkt->w[3] = 0x6C010027;
        pkt++;
        pkt->d[0] = g_ChrPacketGifTag[0];
        pkt->d[1] = g_ChrPacketGifTag[1];
        pkt++;
        if (g_ChrPacketTexEntry != 0) {
            p = g_ChrPacketTexEntry;
            pkt->q = 0;
            pkt->w[3] = 0x6C0100DF;
            pkt++;
            pkt->d[0] = p->tex0.value;
            pkt->d[1] = 0x17;
            pkt++;
            pkt->q = 0;
            pkt->w[3] = 0x6C0102CB;
            pkt++;
            pkt->d[0] = p->tex0.value;
            pkt->d[1] = 0x17;
        } else {
            pkt->q = 0;
            pkt->w[3] = 0x6C0100DF;
            pkt++;
            pkt->d[0] = 0;
            pkt->d[1] = 1;
            pkt++;
            pkt->q = 0;
            pkt->w[3] = 0x6C0102CB;
            pkt++;
            pkt->d[0] = 0;
            pkt->d[1] = 1;
        }
        ret = 6;
    } else if (mode == 2) {
        if (g_ChrPacketTexEntry != 0) {
            p = g_ChrPacketTexEntry;
            pkt->q = 0;
            pkt->w[3] = 0x6C010027;
            pkt++;
            pkt->d[0] = p->tex0.value;
            pkt->d[1] = 0x17;
            ret = 2;
        }
    }
    return ret;
}

typedef struct {
    u64 NLOOP : 15;
    u64 EOP : 1;
    u64 id : 14;
    u64 pad1 : 16;
    u64 PRE : 1;
    u64 PRIM : 11;
    u64 FLG : 2;
    u64 NREG : 4;
    u64 REGS0 : 4;
    u64 REGS1 : 4;
    u64 REGS2 : 4;
    u64 REGS3 : 4;
    u64 REGS4 : 4;
    u64 REGS5 : 4;
    u64 REGS6 : 4;
    u64 REGS7 : 4;
    u64 REGS8 : 4;
    u64 REGS9 : 4;
    u64 REGS10 : 4;
    u64 REGS11 : 4;
    u64 REGS12 : 4;
    u64 REGS13 : 4;
    u64 REGS14 : 4;
    u64 REGS15 : 4;
} ChrGifTag;

void Ch_PacketBuildShadowTags(u8 *dst)
{
    ChrGifTag tag0;
    ChrGifTag tag1;
    ChrGifTag tag2;
    ChrGifTag tag3;
    u32 rgba[4];
    u32 reg[4];
    s32 flag;

    *(u_long128 *)&tag0 = 0;
    tag0.NLOOP = 1;
    tag0.EOP = 0;
    tag0.PRE = 0;
    tag0.FLG = 0;
    tag0.NREG = 2;
    tag0.REGS0 = 1;
    tag0.REGS1 = 0xE;

    *(u_long128 *)&tag2 = 0;
    *(u_long128 *)&tag1 = 0;

    rgba[0] = *(u8 *)&g_ChrPacketShadowColorR;
    rgba[1] = *(u8 *)&g_ChrPacketShadowColorG;
    rgba[2] = *(u8 *)&g_ChrPacketShadowColorB;
    rgba[3] = 0xFF;

    reg[0] = ((u8)g_ChrPacketShadowSemi != 0) ? 2 : 0;
    reg[2] = 0x22;

    flag = g_ChrPacketShadowTexture;
    if (*(u8 *)&g_ChrPacketShadowColorR != 0 || *(u8 *)&g_ChrPacketShadowColorG != 0 || *(u8 *)&g_ChrPacketShadowColorB != 0) {
        flag = 0;
    }

    tag2.NLOOP = 0;
    tag2.EOP = 0;
    tag2.PRE = 1;
    tag2.PRIM = (flag != 0) ? 0x350 : 0x200;
    tag2.FLG = 0;
    tag2.NREG = 2;
    tag2.REGS0 = 3;
    tag2.REGS1 = 4;

    tag3 = tag2;
    tag2.PRIM |= 0xC;
    tag3.PRIM |= 0xB;

    tag1.NLOOP = 1;
    tag1.EOP = 1;
    tag1.PRE = 0;
    tag1.FLG = 0;
    tag1.NREG = 1;
    tag1.REGS0 = 0xE;

    *(u_long128 *)(dst + 0x170) = *(u_long128 *)&tag0;
    *(u_long128 *)(dst + 0x180) = *(u_long128 *)rgba;
    *(u_long128 *)(dst + 0x190) = *(u_long128 *)reg;
    *(u_long128 *)(dst + 0x1A0) = *(u_long128 *)&tag1;
    *(u_long128 *)(dst + 0x1B0) = *(u_long128 *)&tag2;
    *(u_long128 *)(dst + 0x1C0) = *(u_long128 *)&tag3;
}

void sceVu0OuterProduct(void *a, void *b, void *c);

void Sg_VectorToMatrix(float (*m)[4], float *v, int axes)
{
    float a[4];
    float b[4];
    float c[4];
    float d[4];
    float up[4];
    int r;

    up[2] = 1.0f;
    up[0] = 0.0f;
    up[1] = 0.0f;
    sceVu0Normalize(c, v);
    sceVu0OuterProduct(a, up, c);
    sceVu0Normalize(b, a);
    sceVu0OuterProduct(a, b, c);
    sceVu0Normalize(d, a);
    sceVu0UnitMatrix(m);
    r = (axes >> 8) & 0xF;
    m[r][0] = b[0];
    m[r][1] = b[1];
    m[r][2] = b[2];
    r = (axes >> 4) & 0xF;
    m[r][0] = d[0];
    m[r][1] = d[1];
    m[r][2] = d[2];
    r = axes & 0xF;
    m[r][0] = c[0];
    m[r][1] = c[1];
    m[r][2] = c[2];
}

extern V2Vec4 g_ChrSpecLightMatrix[4];
extern V2Vec4 g_ChrSpecLightCamPos;
extern V2Vec4 g_ChrSpecLightDir;
float *Sg_CameraGetPos(float *out);
void sceVu0TransposeMatrix(void *, void *);

typedef struct Dst10F818 {
    u8 pad0[0x1D0];
    u32 w1D0;
    u32 w1D4;
    u32 w1D8;
    u32 w1DC;
    u_long128 q1E0;
    u_long128 q1F0;
    u_long128 q200;
    u_long128 q210;
    u_long128 q220;
} Dst10F818;

void Ch_PacketBuildSpecLight(Dst10F818 *dst)
{
    float mat0[4][4];
    float mat1[4][4];

    sceVu0UnitMatrix(mat1);
    mat1[2][2] = 1000.0f;
    mat1[1][1] = 1000.0f;
    mat1[0][0] = 1000.0f;
    sceVu0MulMatrix(mat0, g_ChrPacketLocalWorldMatrix, mat1);
    Sg_CameraGetPos(g_ChrSpecLightCamPos.f);
    g_ChrSpecLightCamPos.f[0] -= mat0[3][0];
    g_ChrSpecLightCamPos.f[1] -= mat0[3][1];
    g_ChrSpecLightCamPos.f[2] -= mat0[3][2];
    g_ChrSpecLightDir = g_ChrSpecLightCamPos;
    sceVu0TransposeMatrix(mat0, mat0);
    sceVu0ApplyMatrix(g_ChrSpecLightCamPos.f, mat0, g_ChrSpecLightCamPos.f);
    g_ChrSpecLightCamPos.f[0] *= -1000.0f;
    g_ChrSpecLightCamPos.f[1] *= -1000.0f;
    g_ChrSpecLightCamPos.f[2] *= -1000.0f;
    sceVu0ApplyMatrix(g_ChrSpecLightDir.f, mat0, g_ChrSpecLightDir.f);
    sceVu0Normalize(g_ChrSpecLightDir.f, g_ChrSpecLightDir.f);
    Sg_VectorToMatrix((float (*)[4])g_ChrSpecLightMatrix, g_ChrSpecLightDir.f, 0x12);
    sceVu0TransposeMatrix(g_ChrSpecLightMatrix, g_ChrSpecLightMatrix);
    g_ChrSpecLightCamPos.f[3] = g_ChrPacketSpecSize;
    g_ChrSpecLightDir.f[3] = g_ChrPacketSpecCoefficient;
    dst->w1D0 = (u8)g_ChrPacketSpecColorR;
    dst->w1D4 = (u8)g_ChrPacketSpecColorG;
    dst->w1D8 = (u8)g_ChrPacketSpecColorB;
    dst->w1DC = (u8)g_ChrPacketSpecColorA;
    dst->q220 = g_ChrSpecLightDir.q;
    dst->q210 = g_ChrSpecLightCamPos.q;
    dst->q1E0 = g_ChrSpecLightMatrix[0].q;
    dst->q1F0 = g_ChrSpecLightMatrix[1].q;
    dst->q200 = g_ChrSpecLightMatrix[2].q;
}void func_0010F9E0(u8 v);


typedef struct { s8 a, b, c; } Vu1Mode;
extern const Vu1Mode g_ChrVu1DrawModeTable[];
extern QwPkt g_ChrVu1GifTag;

QwPkt *Ch_CreateVu1Packet(ChrEnt *arg);


#ifndef FFX_PARTIAL_EE
s32 g_ChrEffectTexLinear PAL_DATA("chr_effect_linear") = 1;
#endif
