/* tu_001 0x103c28-0x1041c8: low; unk_103C28 (config/tu_map.tsv) */
/* Turns a TIM image with 4-bit or 8-bit pixels and a palette into a texture for the GS. It rounds width and height up
 * to powers of two, converts the 15-bit colors to 32 bits in GS palette order, assigns the next free place in video
 * memory and builds the two load packets; a second function sends image and palette. No C code in the game calls
 * these functions. */
#include "ffx/source_lines.h"
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/gs_image.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/chr_fx_slot.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_gs_packet.h"

void Ch_TexSetVramBases(s32 textureBase, s32 paletteBase);


u32 Ch_RelocOffsetTable(u32 *p)
{
    u32 i;

    for (i = 1; i <= p[0]; i++) {
        p[i] += DISC_ADDR(p); /* offsets to addresses */
    }
    return p[0];
}void Ch_TimSetSource(ChrTimHeader *tim);
ChrTimView *Ch_TimGetView(ChrTimView *out);


extern char g_ChrTexEmptyName[];

typedef struct ChrTexture {
    u16 cbp;
    u16 tbp;
    u16 stride;
    s8 bpp;
    s8 clut_h;
    u8 *img_buf;
    u8 *clut_buf;
    GsLoadImage img_dma;
    GsLoadImage clut_dma;
    u16 tex_w;
    u16 tex_h;
    u16 src_w;
    u16 src_h;
} ChrTexture;

void Ch_TexInitFromTim(ChrTexture *tex, ChrTimHeader *tim_addr);
INCLUDE_ASM("build/ee_asm/game/chr/ch_tim", func_00105BF0);
INCLUDE_ASM("build/ee_asm/game/chr/ch_tim", func_00105C00);
INCLUDE_ASM("build/ee_asm/game/chr/ch_tim", func_00105C88);



void Ch_TexSendToGs(ChrTexture *p)
{
    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&p->img_dma, p->img_buf);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&p->clut_dma, p->clut_buf);
    sceGsSyncPath(0, 0);
}char *func_001041B8(Chr *chr);
void func_001041C0(void);

