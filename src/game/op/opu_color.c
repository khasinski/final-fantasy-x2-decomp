/* tu_320 0x2a2220-0x2a43d8: medium; ~opu_rgba_en (config/tu_map.tsv) */
/* Commands of the effect script interpreter (Opus) for color, light, textures and the screen. They set the shade
 * color and alpha of a character and its weapons, change and restore the scene lights, load textures and palettes,
 * start a blur, copy the frame buffer and fill the Z buffer. The HSV functions shift the hue, saturation and value of
 * a character's palettes; yiPalette.c uses them for map palettes too. */
#include "ffx/gs_regs.h"
#include "common.h"
#include "ffx/op_debug.h"
#include "ffx/disc_ptr.h"
#include "ffx/opus_operand.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_psm.h"
#include "ffx/gs_values.h"
#include "ffx/effect_overlay.h"
#include "ffx/oef2.h"
#include "ffx/chr_shade.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/oef2_range.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "op_vu0.h"
#include "opp_vu0.h"
#include "opu/opu_vu0.h"

void opus_chara_weapon_rgba_set(Chr *chr, int rgba, s32 inBattle);
void Ch_ModelSetAlpha(Chr *chr, s32 index, float alpha);

enum {
    RGBA_PRIMARY = 0,
    RGBA_DIRECT = 0x800,
    RGBA_ALPHA = 0x1000,
    RGBA_ALPHA_SLOT = 0x2000,
    RGBA_SECONDARY = 0x3000,
    RGBA_READ_SHADE = 0x4000,
    RGBA_MODEL_AND_ALPHA_SLOT = 0x5000,
    RGBA_WEAPON = 0x6000
};

u16 *opu_rgba_en(ScriptThread *th, u16 *instruction);
void opus_chara_rgba_set(Chr *chr, int rgba, s32 inBattle);


#ifndef FFX_OP_PRE_US
void opus_chara_weapon_rgba_set(Chr *chr, int rgba, s32 inBattle);

#endif

void opus_chara_status_rgb_set(Chr *chr, s32 inBattle);


void *op_malloc(void *heap, int size);
void Sg_LightSetDir(int index, void *direction);
void Sg_LightSetColor(int index, void *color);

/* Only the color is saved for the fourth light. */
typedef struct SavedLight {
    V2Vec4 direction;
    V2Vec4 color;
} SavedLight;

enum {
    LIGHT_SAVE = 0,
    LIGHT_RESTORE = 0x1000,
    LIGHT_BLEND = 0x2000,
    LIGHT_FOCUS_OFF = 0x3000,
    LIGHT_FOCUS_RESTORE = 0x4000
};

u16 *opu_ffxlight(ScriptThread *th, u16 *instruction)
{
    s16 *pc = (s16 *)instruction;
    OpusPool *pool = &th->pool;
    ScriptSub *sub = th->sub;
    SavedLight *saved;

    switch (th->flags & OPUS_MODE_MASK) {
    case LIGHT_SAVE: {
        SavedLight *lights = op_malloc(th->pool.heap, 4 * sizeof(*lights));
        sub->work.lights = lights;
        saved = lights;
        Sg_LightGetDir(0, &saved[0].direction);
        Sg_LightGetDir(1, &saved[1].direction);
        Sg_LightGetDir(2, &saved[2].direction);
        Sg_LightGetColor(0, &saved[0].color);
        Sg_LightGetColor(1, &saved[1].color);
        Sg_LightGetColor(2, &saved[2].color);
        Sg_LightGetColor(3, &saved[3].color);
        pc += 1;
        break;
    }
    case LIGHT_RESTORE:
        saved = sub->work.lights;
        Sg_LightSetDir(0, &saved[0].direction);
        Sg_LightSetDir(1, &saved[1].direction);
        Sg_LightSetDir(2, &saved[2].direction);
        Sg_LightSetColor(0, &saved[0].color);
        Sg_LightSetColor(1, &saved[1].color);
        Sg_LightSetColor(2, &saved[2].color);
        Sg_LightSetColor(3, &saved[3].color);
        op_free(th->pool.heap, sub->work.ptr);
        sub->work.ptr = 0;
        pc += 1;
        break;
    case LIGHT_BLEND:
        saved = sub->work.lights;
        if (saved != 0) {
            /* The four current lights are built over the start of the thread. */
            SavedLight *current = (SavedLight *)th;
            V2Vec4 *parts[6];
            SavedLight *dst = current;
            s16 *operand = pc;
            ScriptSub *src;
            int i;

            {
                V2Vec4 *part;
                part = &current[0].color; parts[5] = part;
                part = &current[1].direction; parts[0] = part;
                part = &current[1].color; parts[2] = part;
                part = &current[2].direction; parts[3] = part;
                part = &current[2].color; parts[4] = part;
                part = &current[3].color; parts[1] = part;
            }
            for (i = 0; i < 4; i++) {
                if (operand[1] != 0) {
                    src = opus_no_get(pool, sub, operand[1]);
                    op_light_from_slot(dst, sub, src);
                } else {
                    /* Original zero operand path copies to the operand stream.
                     * It does not update src for the blend below. */
                    SavedLight *dst_light = (SavedLight *)operand;
                    u_long128 qv;
                    qv = saved->direction.q;
                    dst_light->direction.q = qv;
                    qv = saved->color.q;
                    dst_light->color.q = qv;
                }
                sceVu0Normalize(dst->direction.f, dst->direction.f);
                {
                    float blend = src->params[1].w;
                    u32 scale = 0x3B800000U; /* 1.0f / 256.0f */
                    u32 limit;
                    op_light_blend_direction(dst, saved, blend, scale);
                    limit = 0x3F800000U; /* 1.0f */
                    op_light_blend_color(dst, saved, limit);
                }
                operand += 1;
                dst++;
                saved++;
            }
            Sg_LightSetDir(0, &current[0].direction);
            Sg_LightSetColor(0, parts[5]);
            Sg_LightSetDir(1, parts[0]);
            Sg_LightSetColor(1, parts[2]);
            Sg_LightSetDir(2, parts[3]);
            Sg_LightSetColor(2, parts[4]);
            Sg_LightSetColor(3, parts[1]);
        }
        pc += 5;
        break;
    case LIGHT_FOCUS_OFF:
        opus_ffxfocus_off();
        pc += 1;
        break;
    case LIGHT_FOCUS_RESTORE:
        opus_ffxfocus_free();
        pc += 1;
        break;
    }
    return (u16 *)pc;
}

void opus_ffxfocus_free(void) {
    if (g_OpSysFlags.hasSavedFocus) {
        Sg_EnFocus(g_OpSysFlags.savedFocus);
        g_OpSysFlags.hasSavedFocus = 0;
    }
}

void opus_ffxfocus_off(void) {
    s32 previous = Sg_EnFocus(0);

    if (!g_OpSysFlags.hasSavedFocus) {
        g_OpSysFlags.savedFocus = previous;
        g_OpSysFlags.hasSavedFocus = 1;
    }
}

extern s8 g_OpuTcLoadSlotMaskTable[];
extern char g_OpuTcNoBlockMonsterDebugMsg[];
extern char g_OpuTcNoBlockMonsterMsg[];

int opus_get_monster_gstex(int idx);
int opus_get_monster_gsclut(int idx);
struct Oef2Hdr;
void op_oef2_tex0_remap(struct Oef2Hdr *base, u16 oldTexture, u16 oldClut, u16 newTexture, u16 newClut);
void func_002EA328(int code);
void op_oef2_tex_clut_ovl_clear(u32 mask);

enum {
    TC_QUEUE_PAIR = 0,
    TC_RESERVE_MONSTER = 0x1000,
    TC_BIND_MONSTER = 0x2000,
    TC_WAIT = 0x3000,
    TC_QUEUE_SEPARATE = 0x4000,
    TC_LOAD_NOW = 0x5000,
    TC_CLEAR_OVERLAY = 0x6000
};

u16 *opu_tc_load(ScriptThread *th, u16 *instruction);


/* The CLUT opcode selects one of eight 16 KiB slots by palette index. */
enum {
    CLUT_UPLOAD = 0,
    CLUT_SNAPSHOT = 0x1000,
    CLUT_TINT = 0x2000,
    CLUT_RELEASE = 0x3000,
    CLUT_REPLACE = 0x4000,
    CLUT_TINT_IGNORE_STONE = 0x5000,
    CLUT_UPLOAD_TINTED = 0x6000,
    CLUT_SCRATCH_SLOTS = 8
};

typedef struct OpPaletteScratch {
    OpHsv hsv[512];
    u8 rgba[0x1000];
    union { Oef2Clut clut; u_long128 q; } descriptor;
    u8 pad2010[0x1FF0];
} OpPaletteScratch;

/* The byte length is u16, so a four-byte color count fits in 14 bits. */
static inline s16 opClutColorCount(const Oef2Clut *clut)
{
    return clut->size16 / sizeof(u32);
}INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B50A0);



u16 *opu_clut_load(ScriptThread *th, u16 *instruction)
{
    s16 *pc = (s16 *)instruction;
    ScriptSub *sub = th->sub;
    Chr *chr = (Chr *)owu_chr_hd[sub->characterId];
    Oef2Hdr *effect = th->pool.resources[sub->resourceIndex].effect;
    int size;
    u8 *pixels;

    /* DEBT(CAST): CLUT, texture, blur and frame commands load flags with lh. */
    switch ((s16)th->flags & OPUS_MODE_MASK) {
    case CLUT_UPLOAD:
        op_oef2_clut_load(op_oef2_a_get(effect, OEF2_TABLE_CLUTS, pc[1]), 1);
        pc += 2;
        break;
    case CLUT_SNAPSHOT:
        Ch_ClutCreate(chr);
        size = op_chara_hsv_size_get(chr);
        if (size != 0) {
            op_free(th->pool.heap, sub->work.ptr);
            sub->work.palette = op_malloc(th->pool.heap, size);
            op_chara_hsv_make(chr, sub->work.palette);
        } else {
            sub->work.palette = 0;
        }
        pc += 1;
        break;
    case CLUT_TINT:
        if (sub->work.palette != 0) {
            op_chara_hsv(chr, sub->work.palette, (int)sub->params[1].xyz[0], (int)sub->params[1].xyz[1],
                         (int)sub->params[1].xyz[2], (int)sub->params[0].w);
        }
        pc += 1;
        break;
    case CLUT_TINT_IGNORE_STONE:
        if (sub->work.palette != 0) {
            OpCharacterStatus *status = &owu_chr_status[opus_get_chr_status_index(chr, 0, 0)];
            int value = status->statusFlags;

            status->statusFlags = value & ~OP_STATUS_STONE;
            op_chara_hsv(chr, sub->work.palette, (int)sub->params[1].xyz[0], (int)sub->params[1].xyz[1],
                         (int)sub->params[1].xyz[2], (int)sub->params[0].w);
            status->statusFlags = value;
        }
        pc += 1;
        break;
    case CLUT_RELEASE:
        if (sub->work.palette != 0) {
            op_free(th->pool.heap, sub->work.ptr);
            sub->work.ptr = 0;
        }
        Ch_ClutDispose(chr);
        pc += 1;
        break;
    case CLUT_REPLACE: {
        u8 *source = op_oef2_a_get(effect, OEF2_TABLE_DATA, pc[2]);
        int i;

        pixels = Ch_TextureGetClutPtr(chr, pc[1], &size);
        for (i = 0; i < size; i += 16) {
            *(u_long128 *)(pixels + i) = *(u_long128 *)(source + i);
        }
        pc += 3;
        break;
    }
#ifndef FFX_OP_EARLY
    case CLUT_UPLOAD_TINTED: {
        int palette = pc[1];
        Oef2Clut *source;
        OpPaletteScratch *buffers;
        OpPaletteScratch *slot;
        void *cursor;
        Oef2Clut *clut;

        pc += 2;
        source = op_oef2_a_get(effect, OEF2_TABLE_CLUTS, palette);
        buffers = op_malloc(th->pool.heap, CLUT_SCRATCH_SLOTS * sizeof(*buffers));
        cursor = &buffers[palette & (CLUT_SCRATCH_SLOTS - 1)];
        slot = cursor;
        /* DEBT(CAST): address the quadword directly, so the two source loads
         * can precede the store of the copied descriptor on EE. */
        *(u_long128 *)&slot->descriptor = *(u_long128 *)source;
        op_rgb_to_hsv(slot->hsv, DISC_PTR(void, source->data), opClutColorCount(source));
        pixels = slot->rgba;
        op_hsv_to_rgba(pixels, slot->hsv, opClutColorCount(source), (int)sub->params[1].xyz[0], (int)sub->params[1].xyz[1],
                       (int)sub->params[1].xyz[2], (int)sub->params[0].w);
        cursor = (u8 *)cursor + offsetof(OpPaletteScratch, descriptor);
        clut = cursor;
        clut->data = DISC_ADDR(pixels);
        op_oef2_clut_load(clut, 1);
        op_free(th->pool.heap, buffers);
        break;
    }
#endif
    }
    return (u16 *)pc;
}


enum {
    TEX_UPLOAD = 0,
    TEX_TRIGGER_ON = 0x1000,
    TEX_TRIGGER_OFF = 0x2000,
    TEX_REPLACE = 0x4000,
    TEX_DISABLE_ANIMATION = 0x5000
};

u16 *opu_texture_load(ScriptThread *th, u16 *instruction)
{
    s16 *pc = (s16 *)instruction;
    ScriptSub *sub = th->sub;
    Oef2Hdr *effect = th->pool.resources[sub->resourceIndex].effect;
    Chr *chr = (Chr *)owu_chr_hd[sub->characterId];
    int *source;
    u_long128 *image;
    int extent[2];
    int size;
    int i;

    switch ((s16)th->flags & OPUS_MODE_MASK) {
    case TEX_UPLOAD:
        op_oef2_texture_load(op_oef2_a_get(effect, OEF2_TABLE_TEXTURES, pc[1]), 1);
        pc += 2;
        break;
    case TEX_TRIGGER_ON:
        op_et_tex_load_triger(1);
        pc += 1;
        break;
    case TEX_TRIGGER_OFF:
        op_et_tex_load_triger(0);
        pc += 1;
        break;
    case TEX_REPLACE:
        source = op_oef2_a_get(effect, OEF2_TABLE_DATA, pc[2]);
        image = Ch_TextureGetImagePtr(chr, pc[1], &extent[0], &extent[1]);
        size = extent[0] * extent[1];
        for (i = 0; i < size; i += 16) {
            *(u_long128 *)((u8 *)image + i) = *(u_long128 *)((u8 *)source + i);
        }
        pc += 3;
        break;
    case TEX_DISABLE_ANIMATION:
        Ch_TextureAnimSetEnable(chr, 0);
        pc += 1;
        break;
    }
    return (u16 *)pc;
}

u16 *ope_blur(ScriptThread *th, u16 *pc) {
    ScriptSub *sub;

    sub = th->sub;
    switch ((s16)th->flags & OPUS_MODE_MASK) {
    case 0:
        sub->scratch.h = 0;
        sub->drawSelector = OPUS_BLUR_DRAW;
        pc++;
        opus_draw_on(&th->pool.slots, th->slotIndex);
        break;
    case 0x1000:
        pc++;
        opus_blur_path3(sub);
        break;
    }
    return pc;
}

extern u8 *op_tex_draw_to_frame_packet(u8 *pkt, Oef2Texture *tex, int base, int test, int prio, int texelX, int texelY, int color,
                                       u8 alphaLow, u8 alphaHigh);
extern void opus_frame_grab_path3(ScriptThread *, u8 *, int);

#ifdef FFX_TARGET_INTL
void op_filter_frame(void *arg, void *unused);
#endif

enum {
    FRAME_DRAW_TEXTURE = 0,
    FRAME_GRAB = 0x1000,
    FRAME_CLEAR = 0x2000,
    FRAME_CLEAR_DEPTH = 0x3000,
    FRAME_LOAD_IMAGE = 0x4000,
    FRAME_STORE_IMAGE = 0x5000,
    FRAME_CLEAR_DEPTH_FINAL = 0x6000,
    FRAME_FILL_DEPTH = 0x7000,
    FRAME_FILTER = 0x8000
};

u16 *opu_gs_etc(ScriptThread *th, u16 *instruction);



#ifdef FFX_TARGET_INTL
extern u64 g_GsEnvFrameEntry;
extern void *g_SgPacketPtr;
s32 g_OpFilterTileX[] = {0, 256, 0, 256};
s32 g_OpFilterTileY[] = {0, 0, 208, 208};
void op_filter_color(void *dst, void *src, int count, u32 color, float a, float b);

void op_filter_frame(void *arg, void *unused);

#endif

/* The packet of opus_frame_grab_path3, built over the script thread it gets (scratchpad): one frame buffer goes as a tinted
 * sprite to block 0x1A00 (FBP 0xD0), then the drawing environment is put back. */
typedef struct {
    struct { u64 ul64[2]; } dma;
    struct { u64 ul64[2]; } setupTag;   /* 0x10 */
    GsAdPacket texflush;
    GsAdPacket clamp;                   /* 0x30 */
    GsAdPacket test;
    GsAdPacket frame;                   /* 0x50 */
    GsAdPacket tex0;
    GsAdPacket texa;                    /* 0x70 */
    struct { u32 abcd, fix, reg, pad; } alpha;
    GsAdPacket tex1;                    /* 0x90 */
    GsAdPacket scissor;
    struct { u64 ul64[2]; } spriteTag;  /* 0xB0 */
    struct { float s, t, q, pad; } st0;
    struct { u_long128 ul128; } rgbaq;  /* 0xD0 */
    struct { s32 x, y; u32 z, f; } xyz0;
    struct { float s, t, q, pad; } st1; /* 0xF0 */
    struct { s32 x, y; u32 z, f; } xyz1;
    struct { u64 ul64[2]; } restoreTag; /* 0x110 */
    struct { u_long128 ul128; } restoreTest, restoreFrame, restoreTex1, restoreScissor, restoreTexa;
} OpFrameGrabPacket;
VU0_CHECK_OFFSET(OpFrameGrabPacket, rgbaq, 0xD0);

void opus_frame_grab_path3(ScriptThread *th, u8 *t, int oppositeBuffer);
void op_frame_clear(void);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B5A70);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6038);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6060);
INCLUDE_RODATA("build/ee_asm/game/op/opu_color/rodata", jtbl_00492790);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6238);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6378);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6630);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B68D0);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B6B70);



s32 op_chara_hsv_size_get(Chr *chr) {
    s32 total = 0;
    s32 paletteCount = Ch_ClutGetNb(chr);
    s32 i;

    if (paletteCount == 0) {
        return 0;
    }
    for (i = 0; i < paletteCount; i++) {
        total += Ch_ClutGetSize(chr, i) * sizeof(OpHsv);
    }
    total = (total + 0xF) & 0xFFFFFFF0;
    if (total != 0) {
        return total + sizeof(OpPaletteSnapshot);
    }
    return 0;
}

void op_chara_hsv_make(Chr *chr, OpPaletteSnapshot *snapshot)
{
    int paletteTotal;
    OpHsv *dst;
    int i;
    int colors;

    if (op_get_chr_status_stone(chr) == 0) {
        dst = snapshot->colors;
        snapshot->paletteCount = paletteTotal = Ch_ClutGetNb(chr);
        for (i = 0; i < paletteTotal; i++) {
            snapshot->colorCount[i] = colors = Ch_ClutGetSize(chr, i);
            if (colors != 0) {
                dst = op_rgb_to_hsv(dst, Ch_ClutGetOrgPtr(chr, i), colors);
            }
        }
    }
}

void op_chara_hsv(Chr *chr, OpPaletteSnapshot *snapshot, int hue, int saturation, int value, int blend)
{
    OpHsv *src;
    int paletteTotal;
    int i;
    int colors;

    if (op_get_chr_status_stone(chr) == 0) {
        paletteTotal = snapshot->paletteCount;
        src = snapshot->colors;
        for (i = 0; i < paletteTotal; i++) {
            colors = snapshot->colorCount[i];
            if (colors != 0) {
                src = op_hsv_to_rgba(Ch_ClutGetPtr(chr, i), src, colors, hue, saturation, value, blend);
            }
        }
    }
}

void op_map_hsv(u32 *dst, const u32 *src, int count, int hue, int saturation, int value, int blend)
{
    enum { blockColors = 256 };
    u32 *out;
    const u32 *in;
    OpHsv *buf;
    int blocks;

    buf = op_spr_alloc(blockColors * sizeof(*buf));
    out = dst;
    in = src;
    blocks = count / blockColors;
    while (blocks > 0) {
        op_rgb_to_hsv(buf, in, blockColors);
        in += blockColors;
        op_hsv_to_rgba(out, buf, blockColors, hue, saturation, value, blend);
        out += blockColors;
        blocks--;
    }
    blocks = count / blockColors;
    if (count == blocks * blockColors) {
        op_rgb_to_hsv(buf, in, 0);
        op_hsv_to_rgba(out, buf, 0, hue, saturation, value, blend);
    }
    op_spr_free(blockColors * sizeof(*buf));
}

/* Each of the six HSV sectors spans 128 units. Saturation and blend use
 * 256 for unity. A transparent black entry stays zero in both directions. */
enum { HSV_SECTOR = 128, HSV_TURN = 6 * HSV_SECTOR, HSV_ONE = 256 };

OpHsv *op_rgb_to_hsv(OpHsv *out, const void *src, long n)
{
    const u8 *in = src;
    int r, g, b;
    int max, min, range;
    int h, s;

    for (; n > 0; n--) {
        if (*(const u32 *)in == 0) {
            *(u64 *)out = 0;
        } else {
            r = in[0];
            g = in[1];
            b = in[2];
            if (r >= g) {
                max = r;
            } else {
                max = g;
            }
            if (r <= g) {
                min = r;
            } else {
                min = g;
            }
            if (max < b) {
                max = b;
            }
            if (b < min) {
                min = b;
            }
            range = max - min;
            if (range == 0) {
                s = 0;
                h = 0;
            } else {
                if (max == 0) {
                    s = 0;
                } else {
                    s = (range << 8) / max;
                }
                if (r == max) {
                    h = ((g - b) << 7) / range;
                } else if (g == max) {
                    h = ((b - r) << 7) / range + 2 * HSV_SECTOR;
                } else {
                    h = ((r - g) << 7) / range + 4 * HSV_SECTOR;
                }
            }
            out->h = h;
            out->s = s;
            out->v = max;
            out->a = in[3];
        }
        in += 4;
        out++;
    }
    return out;
}

OpHsv *op_hsv_to_rgba(void *rgba, OpHsv *src, long n, int hue, int saturation, int value, int blendAmount)
{
    u8 *dst = rgba;
    long r, g, b;
    long s_ofs = saturation;
    long v_ofs = value;
    long blend = blendAmount;
    long target_h = (int)((float)hue / (4096.0f / HSV_TURN)) % HSV_TURN;

    if (blend > HSV_ONE) {
        blend = HSV_ONE;
    } else if (blend < 0) {
        blend = 0;
    }

    for (; n > 0; n--, dst += 4, src++) {
        if (*(u64 *)src == 0) {
            *(u32 *)dst = 0;
        } else {
            long h = src->h;
            long s;
            long v;
            long hi;
            long f;
            long p;
            long q;
            long t;

            /* Blend along the shorter arc around the hue circle. */
            if (h < target_h) {
                p = target_h - h;
                if (p >= HSV_TURN / 2) {
                    h += HSV_TURN;
                }
            } else {
                p = h - target_h;
                if (p >= HSV_TURN / 2) {
                    target_h += HSV_TURN;
                }
            }

            h += ((target_h - h) * blend) / HSV_ONE;
            if (h >= HSV_TURN) {
                h -= HSV_TURN;
            } else if (h < 0) {
                h += HSV_TURN;
            }

            s = src->s + s_ofs;
            if (s > HSV_ONE) {
                s = HSV_ONE;
            } else if (s < 0) {
                s = 0;
            }

            v = src->v + v_ofs;
            if (v >= 0x100) {
                v = 0xFF;
            } else if (v < 0) {
                v = 0;
            }

            hi = h / HSV_SECTOR;
            f = h - (hi << 7);
            p = (v * (HSV_ONE - s)) / HSV_ONE;
            q = (v * (HSV_ONE * HSV_SECTOR - s * f)) / (HSV_ONE * HSV_SECTOR);
            t = (v * (HSV_ONE * HSV_SECTOR - s * (HSV_SECTOR - f))) / (HSV_ONE * HSV_SECTOR);

            if (hi == 0) {
                r = v;
                g = t;
                b = p;
            } else if (hi == 1) {
                r = q;
                g = v;
                b = p;
            } else if (hi == 2) {
                r = p;
                g = v;
                b = t;
            } else if (hi == 3) {
                r = p;
                g = q;
                b = v;
            } else if (hi == 4) {
                r = t;
                g = p;
                b = v;
            } else if (hi == 5) {
                r = v;
                g = p;
                b = q;
            }

            dst[0] = r;
            dst[1] = g;
            dst[2] = b;
            dst[3] = src->a;
        }
    }
    return src;
}void op_oef2_tex0_get_thunk(Oef2Hdr *resource, s16 id, Oef2TextureCopy *out);
INCLUDE_ASM("build/ee_asm/game/op/opu_color", func_002B7350);



void opus_all_clut_dispose(void) {
    s32 i;

    for (i = 0; i < OP_EXTRA_HANDLES; i++) {
        if (owu_chr_status[i].chr != 0) {
            Ch_ClutDispose(owu_chr_status[i].chr);
        }
    }
}

u16 *opu_local_link(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = th->sub;
    s16 flags = th->flags;

    switch (flags & OPUS_MODE_MASK) {
    case 0:
        sub->control.local.id = pc[1];
        sub->matrixFlags &= ~OPUS_ALT_MATRIX;
        break;
    case 0x1000:
        sub->control.local.id = pc[1];
        sub->matrixFlags |= OPUS_ALT_MATRIX;
        break;
    }
    return pc + 2;
}

#ifndef FFX_PARTIAL_EE
/* Texture loads reserve up to four slots. An operand of zero selects all. */
s8 g_OpuTcLoadSlotMaskTable[4] PAL_DATA("op_texture_masks") = { 0xF, 1, 3, 7 };
#endif
