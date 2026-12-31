/* tu_023 0x116cb8-0x117d38: medium; ~Ch (config/tu_map.tsv) */
/* Texture and palette tables of characters. It turns the texture block of a loaded model into upload records for
 * images and palettes (CLUTs) and GS TEX0 settings, and prepares the shared specular texture, which Ch_DrawMain sends
 * when needed. It also makes a private copy of a character's palettes, so that effects can recolor it; opu_color.c
 * changes hue, saturation and value of the copy. A petrified character gets no new copy. */
#include "ffx/source_lines.h"
#include "common.h"
#include "ch_func_check.h"
#ifdef FFX_TARGET_OPM
extern char g_ChTextureIndexExpr[], g_ChTextureWidthExpr[], g_ChTextureHeightExpr[];
extern char g_ChTextureClutIndexExpr[], g_ChTextureSizeExpr[];
extern char g_ChrClutDisposeFmt[], g_ChrClutCreateFmt[];
#endif
#include "ffx/gs_psm.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_fx_slot.h"
#include "ffx/chr_gs_packet.h"
#include "chr_packet.h"


void Ch_TexDataMapping(ChrParamSub *s)
{
    s32 diff;
    s32 i;

    if (s == 0 || s->version < 0x1029) {
        return;
    }
    diff = DISC_ADDR(s) - s->mappedBase;
    if (diff == 0) {
        return;
    }
    DISC_MOVE(ChrTextureLink, s->links, diff);
    DISC_MOVE(ChrPaletteSource, s->palettes, diff);
    DISC_MOVE(ChrTextureImage, s->images, diff);
    s->mappedBase = DISC_ADDR(s);
    if (s->version >= 0x1126 && s->animation != 0) {
        s->animation += diff;
    }
    for (i = 0; i < s->paletteCount; i++) {
        DISC_MOVE(u8, CHR_TEX_PALETTES(s)[i].data, diff);
        if (DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[0] == 0 && DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[1] == 0xFF && DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[2] == 0) {
            u8 *p = DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data);
            p[0] = p[1] = p[2] = p[3] = 0;
        }
        if (DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[0] == 0xFF && DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[1] == 0 && DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data)[2] == 0) {
            u8 *p = DISC_GET(u8, CHR_TEX_PALETTES(s)[i].data);
            p[0] = p[1] = p[2] = p[3] = 0;
        }
    }
    for (i = 0; i < s->imageCount; i++) {
        if (CHR_TEX_IMAGES(s)[i].data != 0) {
            CHR_TEX_IMAGES(s)[i].data += diff;
        }
    }
}

s32 Sg_GsloadSetBase(ChrTextureUpload *t)
{
    t->pk.bitbltbuf.DBP = t->tbp;
    NO_RESULT;
}

QwPkt *Ch_TextureUploadPktWrite(QwPkt *pkt, ChrTextureUpload *t)
{
    QwPkt *ret;

    pkt->dma.address = 0;
    pkt->dma.vif = 0;
    pkt->dma.tag = 0x10000006;
    pkt++;
    ret = pkt + 6;
    *(V0GsLoadPk *)pkt = t->pk;
    return ret;
}

void Sg_GsloadInitPacket(V0GsLoadPk *p, int dbw, int dpsm, int dsax, int dsay, int rrw, int rrh)
{
    memset(p, 0, sizeof(V0GsLoadPk));
    p->vif1 = 0x51000005;
    p->giftag.NLOOP = 4;
    p->giftag.EOP = 1;
    p->giftag.FLG = 0;
    p->giftag.NREG = 1;
    p->giftag.REGS0 = 0xE;
    p->bitbltbufaddr = 0x50;
    p->bitbltbuf.DBW = dbw;
    p->bitbltbuf.DPSM = dpsm;
    p->trxposaddr = 0x51;
    p->trxpos.DSAX = dsax;
    p->trxpos.DSAY = dsay;
    p->trxregaddr = 0x52;
    p->trxreg.RRW = rrw;
    p->trxreg.RRH = rrh;
    p->trxdiraddr = 0x53;
}

void Ch_TextureSetImage(ChrTextureImage *h, ChrTextureUpload *t)
{
    t->tbw = h->w >> 6;
    t->data = h->data;
    t->blocks = h->blocks;
    Sg_GsloadInitPacket(&t->pk, t->tbw, h->psm, h->x, h->y, h->w, h->h);
}

void Ch_TextureSetClut(ChrPaletteSource *in, ChrTextureUpload *t)
{
    int rrh;

    if (in->count <= 16) {
        t->clutBlocks = 1;
        rrh = 2;
    } else {
        t->clutBlocks = 4;
        rrh = 16;
    }
    t->data = in->data;
    t->blocks = t->clutBlocks;
    Sg_GsloadInitPacket(&t->pk, 1, SCE_GS_PSMCT32, 0, 0, 16, rrh);
}

void Ch_TextureSetRegs(const ChrTextureLink *src, ChrTextureInfo *dst)
{
    s32 th = 0;
    s32 tw = 0;

    dst->clutIndex = src->clutIndex;
    dst->imageIndex = src->imageIndex;
    dst->imageWidth = src->width;
    dst->imageHeight = src->height;
    dst->alphaMode = src->offsets & 0xFF;
    dst->alphaFix = src->offsets >> 8;
    dst->height = 1;
    dst->width = 1;
    while (dst->height < src->height) {
        dst->height <<= 1;
        th++;
    }
    while (dst->width < src->width) {
        dst->width <<= 1;
        tw++;
    }
    dst->tex0.bits.TBW = dst->imageWidth / 64;
    dst->tex0.bits.TW = tw;
    dst->tex0.bits.TH = th;
    dst->tex0.bits.PSM = src->format;
    dst->tex0.bits.TCC = 1;
    dst->tex0.bits.TFX = 0;
    dst->tex0.bits.CPSM = SCE_GS_PSMCT32;
    dst->tex0.bits.CSM = 0;
    dst->tex0.bits.CSA = 0;
    dst->tex0.bits.CLD = 1;
}ChrTextureUpload *Ch_TextureGetClutUploads(void);
s32 func_00117340(void);
ChrTextureUpload *Ch_TextureGetImageUploads(void);
s32 func_00117360(void);
s32 func_00117370(void);
void Ch_TextureReMapping(Chr *chr);
u16 Ch_TextureGetNbImage(Chr *chr);
u16 Ch_TextureGetNbClut(Chr *chr);
void *Ch_TextureGetImagePtr(Chr *chr, s32 i, s32 *width, s32 *height);
void *Ch_TextureGetClutPtr(Chr *chr, int i, s32 *out);


extern ChrParamSub *g_ChrSpecularTexData;
extern ChrTextureUpload g_ChrSpecularImageUpload;
extern ChrTextureUpload g_ChrSpecularClutUpload;

void Ch_TextureSpecInitAll(void);
ChrTextureInfo *Sg_TextureGetSpecular(void);


typedef struct {
    u8 pad[0x7FEC];
    u32 vif1;
    u32 gif;
} TexDataHdr;

INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120DD8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120DE8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120DF8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120E08);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120E18);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00120E28);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121008);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_001210C8);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121188);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121330);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121490);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121578);

QwPkt *Ch_TextureSendSpecular(QwPkt *pkt)
{
    ChrTextureUpload *t;
    s32 d;

    t = &g_ChrSpecularImageUpload;
    pkt->dma.tag = 0x30000006;
    pkt->dma.address = DISC_ADDR(t);
    pkt->dma.vif = 0;
    pkt++;
    {
        TexDataHdr *h;
        d = t->data;
        h = DISC_PTR(TexDataHdr, d - 0x8000);
        h->vif1 = (u16)h->vif1 | 0x51000000;
        pkt->dma.tag = ((h->gif & 0x7FFF) + 2) | 0x30000000;
    }
    pkt->dma.address = t->data - 0x20;
    pkt->dma.vif = 0;
    pkt++;
    t = &g_ChrSpecularClutUpload;
    pkt->dma.tag = 0x30000006;
    pkt->dma.address = DISC_ADDR(t);
    pkt->dma.vif = 0;
    pkt++;
    {
        TexDataHdr *h;
        d = t->data;
        h = DISC_PTR(TexDataHdr, d - 0x8000);
        h->vif1 = (u16)h->vif1 | 0x51000000;
        pkt->dma.tag = ((h->gif & 0x7FFF) + 2) | 0x30000000;
    }
    pkt->dma.address = t->data - 0x20;
    pkt->dma.vif = 0;
    return pkt + 1;
}void Ch_TextureSetup(Chr *chr);
void Ch_ClutEnable(Chr *chr, int v);
void Ch_ClutDispose(void *p);


static inline s32 clutCopySize(const u8 *src)
{
    return ((*(const u32 *)(src - 0x10) & 0x7FFF) + 2) << 4;
}void Ch_ClutMapping(Chr *chr, s32 copy);


extern char g_ChrClutMemLabelFmt[];

void Ch_ClutCreate(Chr *chr);
s16 Ch_ClutGetNb(Chr *chr);
s32 Ch_ClutGetSize(Chr *chr, s32 i);
u8 *Ch_ClutGetPtr(Chr *chr, s32 i);
void *Ch_ClutGetOrgPtr(Chr *chr, s32 i);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121648);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121720);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121768);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_001217E0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121910);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121A80);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121A88);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121AC0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_texture", func_00121AE0);



void Ch_ClutSetGray(Chr *chr)
{
    int i, j;
    int n = Ch_ClutGetNb(chr);

    for (i = 0; i < n; i++) {
        int size = Ch_ClutGetSize(chr, i);
        u8 *dst = Ch_ClutGetPtr(chr, i);
        u8 *src = Ch_ClutGetOrgPtr(chr, i);

        for (j = 0; j < size; j++) {
            int v = (src[0] + src[1] + src[2]) / 3;

            src += 4;
            dst[2] = v;
            dst[1] = v;
            dst[0] = v;
            dst += 4;
        }
    }
}

#ifndef FFX_PARTIAL_EE
/* Ch_TextureSpecInitAll maps the offsets in the embedded specular texture. */
extern ChrParamSub D_00303980;
ChrParamSub *g_ChrSpecularTexData PAL_DATA("chr_specular_texture") = &D_00303980;
#endif
