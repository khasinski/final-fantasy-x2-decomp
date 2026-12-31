/* tu_010 0x10d0a0-0x10d6d0: low; ~Ch (config/tu_map.tsv) */
/* Texture upload of characters into GS memory. It sets the GS base address of a character's images and palettes
 * (CLUTs), sends them over the GIF DMA channel, and sends the current pictures of an animated texture over VIF1.
 * Particle effects and ATEL scripts call the upload directly. The rest is loose helpers: the VIF1 interrupt that
 * counts finished chains, a GS screen clear, and the save flag that forces projected shadows in battle. */
#include "common.h"
#include "ch_func_check.h"
#include "ffx/gs_regs.h"
#include "ffx/dma_channel.h"
#include "ffx/ee_regs.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"

#include "ffx/chr_gs_packet.h"
#include "ffx/chr_fx_slot.h"
#include "ffx/atel_actor_table.h"


extern char g_ChrVu1Label[];
extern void Sg_DumpWords(u32 *addr, int size, void *p);
extern void Sg_Break(void);

int func_0010D008(void);
s32 Ch_TextureSetBase(ChrTextureUpload *tbl, int cnt, int base, int idx);



void ch_TextureLoad(ChrTextureUpload *uploads, int cnt, int unused)
{
    ChrTextureUpload *tbl = uploads;
    s64 pkt[6];
    int i;
    int loaded = 0;

    for (i = 0; i < cnt; i++, tbl++) {
        if (tbl->fixedBase != -1) {
            s32 p;
            s32 qwc;

            tbl->tbp = tbl->fixedBase;
            Sg_GsloadSetBase(tbl);
            p = tbl->data;
            if (p != 0) {
                sceDmaSync(dmaGif, 0, 0);
                loaded = 1;
                ((s32 *)pkt)[1] = (s32)(uptr)tbl + 0x10;
                ((s32 *)pkt)[0] = 0x30000005;
                pkt[1] = 0;
                pkt[3] = 0;
                qwc = *DISC_PTR(s32, p - 0x10) & 0x7FFF;
                ((s32 *)pkt)[5] = tbl->data - 0x10;
                ((s32 *)pkt)[4] = qwc + 1;
                FlushCache(0);
                sceDmaSend(dmaGif, pkt);
            }
        }
    }
    if (loaded != 0) {
        sceDmaSync(dmaGif, 0, 0);
        pkt[0] = 0x70000002;
        pkt[2] = 0x1000000000008001L;
        pkt[3] = 0xE;
        pkt[5] = GS_REG_TEXFLUSH;
        pkt[1] = 0;
        FlushCache(0);
        sceDmaSend(dmaGif, pkt);
    }
    sceDmaSync(dmaGif, 0, 0);
}u16 Ch_TextureGetImageBase(Chr *o, s32 i);
u16 Ch_TextureGetClutBase(Chr *o, s32 i);
s32 Ch_TextureGetImageAddr(Chr *o, s32 i);
s32 Ch_TextureGetClutAddr(Chr *o, s32 i);
s32 Ch_TextureSetImageBase(Chr *chr, s32 v, s32 w);
s32 Ch_TextureSetClutBase(Chr *chr, s32 v, s32 w);
void Ch_TextureLoadImage(Chr *chr, int v);
void Ch_TextureLoadClut(Chr *chr, int v);


GsAdEntry *Sg_GsGet(void);
void Sg_GsInc(void);
void Sg_GsZBUF(int zmsk);
void Sg_GsXYZF2L(int x, int y, int z);

INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113758);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113788);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_001137B8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_001137E8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113818);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113840);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113868);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113A08);
INCLUDE_ASM("build/ee_asm/game/chr/ch_draw_tex", func_00113AD8);

void Sg_GsClear(int fbp, int fbw, int h, int rgba)
{
    GsAdEntry *p;

    Sg_GsSetPacket(0);
    Sg_GsStart();
    p = Sg_GsGet();
    p->data.raw = ((fbp / 0x800) & 0x1FF) | ((s64)((fbw / 0x40) & 0x3F) << 16);
    p->reg.d = GS_REG_FRAME_1;
    p->data.xyz.z = 0;
    p++;
    p->reg.d = GS_REG_XYOFFSET_1;
    p->data.raw = 0;
    p++;
    p->data.raw = ((s64)(fbw - 1) << 16) | ((s64)(h - 1) << 48);
    p->reg.d = GS_REG_SCISSOR_1;
    Sg_GsInc();
    Sg_GsInc();
    Sg_GsInc();
    Sg_GsTEST(0, 0, 0, 0, 0, 0, 0, 0);
    Sg_GsZBUF(1);
    Sg_GsPRIM(6);
    Sg_GsRGBAQ(rgba & 0xFF, (rgba >> 8) & 0xFF, (rgba >> 16) & 0xFF, (rgba >> 24) & 0xFF);
    Sg_GsXYZF2L(0, 0, 0);
    Sg_GsXYZF2L(fbw << 4, h << 4, 0);
    Sg_GsZBUF(0);
    Sg_GsEnd();
}

extern void *g_ChrShadowHideFlagPtr;
int Ch_IsShadowHidden(Chr *chr);
SgPointLight **Sg_PLightGetPtr(void);

