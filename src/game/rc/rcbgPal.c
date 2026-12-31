/* tu_155 0x198860-0x198cd8: medium; unk_198860 (config/tu_map.tsv) */
/* Palette animation of the background layers, run every frame for each layer by rcbgLayerProc in rcbgDebug.c. It
 * writes the palette into the last frame of the layer's palette picture and selects that frame for sending: a plain
 * copy, all white with the old alpha, colors rotating, or colors shifting out with zeros behind them. The first
 * function gives the particle drawing in pppYanagi.c the draw request of a simulated model. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
OpMdDrawReq *rcbgPSimGetDrawRequest(R2ObjA8 *sim);
void rcbgPalInit(RcPaletteAnimation *p);
void rcbgPalFini(RcPaletteAnimation *p);
void rcbgPalAlloc(RcPaletteAnimation *b, int n);
u8 *rcbgPalGetEntryData(RcPaletteAnimation *b, int n);


void rcbgPalProc(RcPaletteAnimation *n) {
    if (n->flags & 1) {
        rcbgPalWhite(n);
        return;
    }
    switch (n->mode) {
    case 1:
        rcbgPalRotate(n);
        break;
    case 2:
        rcbgPalShift(n);
        break;
    default:
        rcbgPalCopyToLast(n);
        break;
    }
}

typedef struct RcPalette {
    u32 colors[256];
} RcPalette;

u8 *rcbgPalGetLastEntryData(RcPaletteAnimation *b);

void rcbgPalCopyToLast(RcPaletteAnimation *n);
void rcbgPalWhite(RcPaletteAnimation *n);


static inline void advancePalette(RcPaletteAnimation *anim)
{
    u16 ticks = ++anim->ticks;

    if (anim->delay < (s16)ticks) {
        u32 offset = (u16)anim->colorOffset;

        offset++;
        anim->colorOffset = offset;
        if ((s16)offset >= 256) {
            anim->colorOffset = offset - 256;
        }
        anim->ticks = 0;
    }
}INCLUDE_ASM("build/ee_asm/game/rc/rcbgPal", func_001A7A10);



void rcbgPalRotate(RcPaletteAnimation *anim)
{
    u32 *src = (u32 *)rcbgPalGetEntryData(anim, anim->sourceFrame);
    u32 *dst = (u32 *)rcbgPalGetLastEntryData(anim);
    int offset = anim->colorOffset;
    int rest = 256 - offset;
    RcbgTrx *img;

    memcpy(dst, &src[offset], rest * 4);
    memcpy(&dst[rest], src, anim->colorOffset * 4);
    img = anim->img;
    rcbgTrxSetNo(img, img->frameCount - 1);
    advancePalette(anim);
}

void rcbgPalShift(RcPaletteAnimation *anim)
{
    u32 *src = (u32 *)rcbgPalGetEntryData(anim, anim->sourceFrame);
    u32 *dst = (u32 *)rcbgPalGetLastEntryData(anim);
    int offset = anim->colorOffset;
    int rest = 256 - offset;
    RcbgTrx *img;

    memcpy(dst, &src[offset], rest * 4);
    memset(&dst[rest], 0, anim->colorOffset * 4);
    img = anim->img;
    rcbgTrxSetNo(img, img->frameCount - 1);
    advancePalette(anim);
}void rcbgPalSetNo(RcPaletteAnimation *blk, int v);
INCLUDE_ASM("build/ee_asm/game/rc/rcbgPal", func_001A7D40);



u8 *rcbgPalGetLastEntryData(RcPaletteAnimation *b) {
    RcbgTrx *img = b->img;

    return rcbgTrxGetEntryData(img, img->frameCount - 1);
}
