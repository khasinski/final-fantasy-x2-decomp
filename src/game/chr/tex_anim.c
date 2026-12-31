/* tu_106 0x160780-0x161aa0: high; tex_anim (config/tu_map.tsv) */
/* Texture animation of the characters: pieces of a character's texture are replaced by the images of its animation
 * file. For each of the 64 slots this file calls the code for the version of its animation file, the old one in
 * tex_anim_old.c or the new one, most of which is here. The character update steps the animations, and the texture
 * upload in ch_draw.c appends the new images. In between are a few movie debug text functions. */
#include "ffx/source_lines.h"
#include "common.h"
#include "ffx/yi_map.h"
#include "ffx/atel_movie.h"
#include "ffx/movie_work.h"
#include "ffx/tex_anim.h"

void tex_anim_no_set_new(int slot, int channel, int animation, int flags);

void tex_anim_pos_set(int slot, int channel, int value);


/* The low byte of value selects the animation, the next one sets its flags. */
void tex_anim_no_set(int slot, int channel, int value) {
    switch (g_TexAnimSlots[slot].version) {
    case 0:
        tex_anim_no_set_old(slot, channel, value & 0xFF);
        break;
    case 1:
        tex_anim_no_set_new(slot, channel, value & 0xFF, (value >> 8) & 0xFF);
        break;
    }
}

int TexAnim_GetVersion(int slot) {
    return g_TexAnimSlots[slot].version;
}void chr_texanim_main(int slot);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016D8C8);



void *chr_texanim_draw(int index, void *packet, int unused)
{
    sptr address = (sptr)packet;

    switch (g_TexAnimSlots[index].version) {
    case 0:
        address = chr_texanim_draw_sub_old(index, address);
        break;
    case 1:
        address = chr_texanim_draw_sub_new(index, address);
        break;
    }
    return (void *)address;
}

/* Keep -fno-strict-aliasing for the original ordering of pointer/word stores. */
void chr_texanim_init(void) {
    int i, j;

    for (i = 0; i < 64; i++) {
        g_TexAnimSlots[i].header = 0;
        g_TexAnimSlots[i].work = 0;
        g_TexAnimSlots[i].animation = 0;
        g_TexAnimSlots[i].version = 0;
        g_TexAnimSlots[i].speed = 1;
        for (j = 31; j >= 0; j--) {
            g_TexAnimSlots[i].flags[j] = 0;
        }
    }
    g_ChrMovieActive = 0;
    g_ChrMovieIndex = -1;
}


void ChrMovie_MainIfActive(void)
{
    if (g_ChrMovieActive && g_ChrMovieIndex >= 0) {
        chr_movie_main(g_ChrMovieIndex);
    }
}void MovieDebug_PrintStub(s32 x, s32 y, char *str);


void MovieDebug_ExpandFontChar(u8 *out, int ch);
void IpuBuildUploadChain(uptr chain, uptr image, s32 x, s32 y, s32 w, s32 h, s32 bufferWidth, s32 tbp, s32 stepRows, s32 output16, s32 output32);
void GsGifDmaStartChain(sptr chain);

enum { MOVIE_FONT_SIZE = 16, MOVIE_FONT_BYTES = MOVIE_FONT_SIZE * MOVIE_FONT_SIZE * 4 };

INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DA48);

/* Upload one character into the back buffer, or into both when bothBuffers
 * is set. work holds the image and, behind it, the upload packet. */
void MovieDebug_DrawChar(s32 x, s32 y, s32 c, sptr work, s32 bothBuffers)
{
    s32 bufferY[2];
    s32 buffer;
    sptr chain = work + MOVIE_FONT_BYTES;

    bufferY[0] = 416;
    bufferY[1] = 0;
    if (bothBuffers == 0) {
        EE_PROTO(void (*)(s32 *), Sg_GetDBuffDC)(&buffer); /* no result is reserved here, other callers use it */
        buffer &= 1;
        MovieDebug_ExpandFontChar((u8 *)work, c);
        IpuBuildUploadChain(chain, work, x, y + bufferY[buffer], MOVIE_FONT_SIZE, MOVIE_FONT_SIZE, 512, 0, 0, 0, 0);
        GsGifDmaStartChain(chain);
        sceGsSyncPath(0, 0);
    } else {
        for (buffer = 0; buffer < 2; buffer++) {
            MovieDebug_ExpandFontChar((u8 *)work, c);
            IpuBuildUploadChain(chain, work, x, y + bufferY[buffer], MOVIE_FONT_SIZE, MOVIE_FONT_SIZE, 512, 0, 0, 0, 0);
            GsGifDmaStartChain(chain);
            sceGsSyncPath(0, 0);
        }
    }
}

void MovieDebug_DrawString(s32 x, s32 y, u8 *str, sptr work, s32 bothBuffers)
{
    u8 c;

    sceGsSyncPath(0, 0);
    while ((c = *str++) != 0) {
        if ((u32)(c - ' ') < 0x60) {
            MovieDebug_DrawChar(x, y, c, work, bothBuffers);
        }
        x += MOVIE_FONT_SIZE;
    }
}

void MovieDebug_SyncWaitMsgStub(void)
{
    if (TODebugGetPadPrintFlag()) {
        MovieDebug_PrintStub(0x20, 0x4C, g_MovieSyncWaitMsg);
    }
}

int tex_anim_dlg(int slot) {
    if (FFXIsPC() == 1) {
        return func_2072900(slot);
    }
    return 0;
}sptr MovieGetMsgWorkBase(void);
int MovieGetMsgWorkSize(void);
void TexAnim_StartNew(int slot, int channel, int mode);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DCC0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DCD0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DCD8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD00);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD10);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD20);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD30);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD40);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DD68);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DDA0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DDA8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DDB0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DE38);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016DF10);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E098);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E120);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E288);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E290);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E298);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E2E0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E300);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E310);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E458);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E490);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E598);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E6E8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E770);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016E7B8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016EA88);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016EAB8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016EAE8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016F530);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016F710);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016F780);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016F818);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016F838);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA08);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA38);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA50);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA68);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA70);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA78);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA80);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA88);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA90);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FA98);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAA0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAA8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAB0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAB8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAC0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAC8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAD0);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAD8);
INCLUDE_ASM("build/ee_asm/game/chr/tex_anim", func_0016FAE0);



void tex_anim_timer(int slot, int speed) {
    g_TexAnimSlots[slot].speed = speed;
}void chr_texanim_memory_move_new(ChrParamSub *sub, int idx);


extern char g_TexAnimNewSrcFileName[];
void TexAnim_ResetPos(int slot, int channel, int key);

/* Start of the file, a TexAnimHeader whose channel map is copied to the work */
typedef struct {
    u8 kind;
    u8 channelCount;
    u8 pad02[6];
    s32 dataOffset; /* TaNewData[] */
    TaBytes32 map;
} TaFileHdrNew;

/* One channel of the file */
typedef struct {
    float stepX, stepY;           /* of TEX_ANIM_SCROLL, in texels per frame */
    s16 x, y, textureIndex, h0E;  /* where the images go */
    TexAnimSequence anim[32];     /* keys per animation, offsets from the header */
} TaNewData;

void chr_texanim_set_new(int idx, Chr *owner, ChrParamSub *sub);


/* Animations played in the first pass. Entry 3 is replaced by the current one, -1 ends the list. */
typedef struct {
    s8 b[6];
} TaNewInitList;

extern TaNewInitList g_TexAnimNewPassInitList;

/* The checks of addresses record where a damaged file or work was found.
 * The number stops the drawing, and the US releases print it. */
#define TEX_ANIM_LAST_ADDRESS 0x1FFFFFFU

/* TexAnimSlot.flags, per animation */
enum { TEX_ANIM_FLAG_ON_TOP = 1, TEX_ANIM_FLAG_OFF = 2 };

void chr_texanim_main_sub_new(int idx);


u16 Ch_TextureGetImageBase(Chr *o, s32 i);
u32 *setLoadImageTagsTexAnim(u32 *tag, u32 *data, u32 x, u32 y, int w, int h, int tbw, u32 tbp);

sptr chr_texanim_draw_sub_new(int index, sptr value);

