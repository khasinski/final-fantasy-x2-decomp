/* tu_324 0x2af1d0-0x2b0fc0: low; ~opp (config/tu_map.tsv) */
/* Draw functions for the units of effect scripts; the draw loop in opp_anim.c picks one by the draw selector of the
 * unit. They draw effect models and copies of character models, plain or with up to four parallel or point lights, a
 * line between two units, and the trail of a weapon. A first group draws debug pictures: a spline, a texture, bone
 * lines and a circle test. Effect overlays use the model and light setup too. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_values.h"
#include "ffx/gs_prim.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "ffx/model_draw.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_vector.h"
#include "ffx/opus_operand.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"
#include "op_vu0.h"
#include "opp_vu0.h"

/* First halfword in the debug draw list. */
enum {
    OPP_DEBUG_SPLINE = 1, OPP_DEBUG_TEXTURE, OPP_DEBUG_BONE,
    OPP_DEBUG_LINE, OPP_DEBUG_LINE_CIRCLE
};
void opp_dbg(ScriptThread *thread, OpusPool *pool);


extern char g_OppDbgDrawSplErrStr[];
void op_num(const char *fmt, ...);
struct ScriptSub;
/* The spline of this unit (id 0) or another one */
void opp_dbg_draw_spl(ScriptThread *thread, OpusPool *pool)
{
    ScriptSub *sub = thread->sub;
    s16 id = sub->scratch.drawArgs[1];
    ScriptSub *source;
    OpuSplBuf *spline;
    void *loc;

    if (id == 0) {
        source = sub;
    } else {
        source = opus_no_get(pool, sub, id);
    }
    spline = source->work.spline;
    if (spline == 0) {
        if (g_OpDebugControls.b2 != 0) {
            op_num(g_OppDbgDrawSplErrStr);
        }
        return;
    }
    loc = opus_local_get(thread, sub);
    if (spline->local != 0) {
        op_unit_m_scale(thread, 1.0f / 16.0f);
        sceVu0MulMatrix(thread, loc, thread);
        sceVu0MulMatrix(thread, thread->screenMatrix, thread);
    } else {
        sceVu0MulMatrix(thread, thread->screenMatrix, loc);
    }
    op_spline_draw_path3(spline->path.values, spline->table, spline->count, thread, pool->slots.workBuffer);
}

/* TEX0 and TEX1 precede the sprite. The direct path also writes ALPHA.
 * The last A+D entry restores TEX1 in both packets. */
#define OPP_SPRITE_REGS (GIF_REGS4(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2, GIF_REG_ST) | \
                         (GIF_REGS2(GIF_REG_XYZF2, GIF_REG_AD) << 16))
#define OPP_LINE_REGS (GIF_REG_AD | (GIF_REGS4(GIF_REG_RGBAQ, GIF_REG_XYZF2, GIF_REG_RGBAQ, GIF_REG_XYZF2) << 4))
#define OPP_MARKER_REGS GIF_REGS4(GIF_REG_AD, GIF_REG_RGBAQ, GIF_REG_XYZF2, GIF_REG_XYZF2)
enum {
    OPP_TEXTURE_PRIM = GS_PRIM_SPRITE | GS_PRIM_TEXTURED,
    OPP_LINE_PRIM = GS_PRIM_LINE | GS_PRIM_GOURAUD | GS_PRIM_BLEND,
    OPP_CIRCLE_MARKS = 64
};

typedef struct OppTextureHeader {
    OpChain10 dma;
    GifPacketTag gif;
    u16 tex0[4];
    u64 tex0Reg, tex1, tex1Reg;
} OppTextureHeader;

typedef struct OppSprite {
    u_long128 st0, rgba, xyz0, st1, xyz1, restore;
} OppSprite;

typedef struct OppTexturePacket {
    OppTextureHeader header;
    OppSprite sprite;
} OppTexturePacket;

typedef struct OppBlendPacket {
    OppTextureHeader header;
    u32 alphaLow, alphaHigh;
    u64 alphaReg;
    OppSprite sprite;
    u_long128 reserved[5];
} OppBlendPacket;

/* A sprite with the TEX0 that stands behind the list, by the offset in its second word */
void opp_dbg_draw_texture(ScriptThread *thread, OpusPool *pool)
{
    OppTexturePacket *packet = (OppTexturePacket *)pool->packetCursor;
    s16 *args = thread->sub->scratch.drawArgs;
    u16 *tex0 = (u16 *)((u8 *)args + args[1]);

    packet->header.gif.tag = SCE_GIF_SET_TAG(1, 1, 1, OPP_TEXTURE_PRIM, 0, 8);
    packet->header.gif.registers = GIF_REGS_AD(2) | (OPP_SPRITE_REGS << 8);
    packet->header.tex0[0] = tex0[0];
    packet->header.tex0[1] = tex0[1];
    packet->header.tex0[2] = tex0[2];
    packet->header.tex0[3] = tex0[3];
    packet->header.tex0Reg = GS_REG_TEX0_1;
    packet->header.tex1 = SCE_GS_SET_TEX1(1, 0, 0, 0, 0, 0, 0);
    packet->header.tex1Reg = GS_REG_TEX1_1;
    packet->sprite.st0 = U128(000000003F800000, 0000000000000000);
    packet->sprite.rgba = U128(0000008000000080, 0000008000000080);
    packet->sprite.xyz0 = U128(00000000FFFFFFFE, 0000780000007200);
    packet->sprite.st1 = U128(000000003F800000, 3F8000003F800000);
    packet->sprite.xyz1 = U128(00000000FFFFFFFE, 0000880000008000);
    {
        GsEnvPacket *env = &g_GsEnvInitPacket;
        packet->sprite.restore = gsEnvQuad(&env->tex1);
    }
    op_packet_add_ot_after_ppp(&packet->header.dma, sizeof(*packet) / sizeof(Qword), 0, 0);
    pool->packetCursor = (u8 *)(packet + 1);
}void opp_dbg_draw_texture_direct(u16 *tex0);


typedef union OppPacketWord {
    u64 q;
    u8 b[8];
    s8 signedByte[8];
} OppPacketWord;

typedef union OppLineVector {
    u_long128 packed;
    s32 lane[4];
    u8 bytes[16];
    s8 signedByte[16];
} OppLineVector;

typedef struct OppLinePacket {
    u_long128 dma;
    GifPacketTag gif;
    OppPacketWord alpha, alphaReg;
    OppLineVector color0, position0, color1, position1;
} OppLinePacket;

/* Each marker uses one ALPHA write, a packed colour and two corners. */
typedef struct OppMarker {
    OppPacketWord alpha, alphaReg;
    OppLineVector color, low, high;
} OppMarker;

typedef struct OppMarkerPacket {
    u_long128 dma;
    GifPacketTag gif;
    OppMarker markers[1]; /* as many as the tag counts */
} OppMarkerPacket;

void op_xyz_scale(void *, void *, float);
void opus_chara_root_m_get(void *, void *);
void opus_get_bone_matrix(void *, void *, int);
void op_apply_m_w1(void *, void *, void *);
void op_rtp_w1(void *, void *, void *);
void op_packet_add_ot_model(void *, s32, s32, s32);
void op_mul_m(void *product, void *left, void *right);

/* dst and src: quadword-aligned vectors, copied in one piece */
#define OP_COPY_QUAD(dst, src) do { *(u_long128 *)(dst) = *(const u_long128 *)(src); } while (0)

static inline void oppInitDebugLine(OppLinePacket *line)
{
    line->gif.tag = SCE_GIF_SET_TAG(1, 1, 1, OPP_LINE_PRIM, 0, 5);
    line->gif.registers = OPP_LINE_REGS;
    line->alpha.signedByte[0] = -0x78;
    line->alphaReg.q = GS_REG_ALPHA_1;
    line->color0.bytes[4] = 0;
}

/* A line from bone params[1].x of the character to the point params[0] in the space of that bone */
void opp_dbg_line_en_bone3(ScriptThread *thread, OpusPool *pool)
{
    ScriptSub *sub = thread->sub;
    void *offset = thread->drawMatrix;
    void *boneMatrix = thread->workMatrix.values;
    void *start = thread->modelMatrix;
    void *tip = thread->modelMatrix[1];
    OppLinePacket *line;
    Chr *chr;
    int bone;
    float scale;
    void *local;
    u8 *end;

    line = (OppLinePacket *)pool->packetCursor;
    chr = (Chr *)owu_chr_hd[sub->characterId];
    bone = (int)sub->params[1].xyz[0];
    scale = 10.0f / Ch_GetDataScale(chr);
    op_xyz_scale(offset, sub->params[0].xyz, scale);
    opus_chara_root_m_get(thread, chr);
    opus_get_bone_matrix(boneMatrix, chr, bone);
    op_mul_m(thread, thread, boneMatrix);
    MMI_COPY_VEC_V0(start, thread->translation);
    op_apply_m_w1(tip, thread, offset);
    local = opus_local_get(thread, sub);
    op_mul_m(thread, thread->screenMatrix, local);
    oppInitDebugLine(line);
    op_store_rgba_words(&line->color0.packed, 0xF0F0F0F0);
    op_rtp_w1(&line->position0, thread, start);
    op_store_rgba_words(&line->color1.packed, 0xF00000F0);
    op_rtp_w1(&line->position1, thread, tip);
    end = (u8 *)(line + 1);
    op_packet_add_ot_model(pool->packetCursor, (s32)(end - pool->packetCursor) / 16, 0, 0);
    pool->packetCursor = end;
}

/* A line between two units */
void opp_dbg_draw_line(ScriptThread *thread, OpusPool *pool)
{
    ScriptSub *sub = thread->sub;
    u8 *packet = pool->packetCursor;
    OppLinePacket *line;
    s16 *args = sub->scratch.drawArgs;
    s16 firstId = args[1];
    s16 secondId = args[2];
    ScriptSub *first = opus_no_get(pool, sub, firstId);
    ScriptSub *second = opus_no_get(pool, sub, secondId);
    void *loc = opus_local_get(thread, sub);

    op_mul_m(thread, thread->screenMatrix, loc);
    line = (OppLinePacket *)packet;
    oppInitDebugLine(line);
    op_store_rgba_words(&line->color0.packed, 0xF0F0F0F0);
    op_rtp_w1(&line->position0, thread, first->pos);
    op_store_rgba_words(&line->color1.packed, 0xF00000F0);
    op_rtp_w1(&line->position1, thread, second->pos);
    packet = (u8 *)(line + 1);
    op_packet_add_ot_model(pool->packetCursor, (s32)(packet - pool->packetCursor) / 16, 0, 0);
    pool->packetCursor = packet;
}

extern u32 g_OpFrameCounter;
void op_point_mirror_rot_y(void *, void *, void *, float);
s32 op_point_get_line_circle(void *, void *, float, float, float, float, float, float, float);

void opp_dbg_draw_line_circle(ScriptThread *thread, sptr poolAddress);


void op_rt_m(void *, void *, void *, void *);

/* The Korean renderer keeps fractional texture offsets by scaling on VU0 before conversion. */
#ifndef FFX_TARGET_INTL
#define OPP_STORE_UV VU0_FTOI0_SHL16_SW
#elif VU0_ASM
#define OPP_STORE_UV(dst, doff, src, soff) \
    __asm__ volatile( \
        "lw $3, %3(%1)\n" \
        "lui $2, 0x4780\n" \
        "qmtc2.ni $3, $vf31\n" \
        "qmtc2.ni $2, $vf30\n" \
        "vmul.x $vf29, $vf30, $vf31\n" \
        "vftoi0.xyzw $vf29, $vf29\n" \
        "qmfc2.ni $2, $vf29\n" \
        "sw $2, %2(%0)" \
        : : "r"(dst), "r"(src), "i"(doff), "i"(soff) : "$2", "$3", "memory")
#else
static inline void OPP_STORE_UV(void *dst, int doff, const void *src, int soff)
{
    float value = *(const float *)((const u8 *)src + soff);
    *(s32 *)((u8 *)dst + doff) = vu0m_ftoi(value * 65536.0f);
}
#endif

void opp_md(ScriptThread *thread, OpusPool *pool);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C6718);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C6860);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C6968);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C6DA8);



/* Draw function 16, model of the effect file with point lights.
 * List of the unit: a word not used here, model, four light units (0: none). */
void opp_md_point4(ScriptThread *thread, OpusPool *pool)
{
    void *modelMatrix = thread->modelMatrix;
    void *drawMatrix = thread->drawMatrix;
    ScriptSub *sub = thread->sub;
    s16 *args = sub->scratch.drawArgs;
    s16 *lights = args + 1;
    float scale = sub->params[0].w;
    OpMdDrawReq *req;
    OmdH *model;

    MMI_COPY_VEC_V0_MEM(thread->result.values[0], &sub->params[0]);
    thread->result.words[0] = 0;
    req = &thread->scratch.draw;
    op_unit_m_scale(modelMatrix, scale * (1.0f / 2097152.0f));
    op_rt_m(modelMatrix, modelMatrix, sub->params[0].xyz, sub->pos);
    op_mul_m(drawMatrix, opus_local_get(thread, sub), modelMatrix);
    op_mul_m(drawMatrix, thread->screenMatrix, drawMatrix);
    model = opps_md_init_notc(req, thread, pool, sub, args[1]);
    thread->scratch.draw.flags |= MODEL_REQ_POINT_LIGHTS;
    opps_md_point4_init(req, thread, pool, sub, lights);
    pool->packetCursor = op1_md_draw(model, req);
}

#ifdef FFX_TARGET_INTL
u8 *op_md_point4_overlay_draw(OmdH *model, OpMdDrawReq *req, float strength, float scale);

typedef struct OppPointOverlay {
    s16 baseModel, baseTexture;
    s16 overlayModel;
    union {
        s16 overlayTexture;
        s16 lightArgs[5]; /* skipped texture index followed by four light slots */
    } pass;
    s16 strength, radius;
} OppPointOverlay;

void opp_md_point4_overlay(ScriptThread *thread, OpusPool *pool);

#endif

/* Two neighbouring words of a draw request cleared by one 64-bit store */
static inline void opMdClearPair(unsigned long *pair)
{
    *pair = 0;
}INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C7180);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C72E0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C7450);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C75B0);



/* Fills a draw request from the unit; returns the model with that index, or NULL for a negative one */
void *opps_md_init_notc(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, s32 index)
{
    u32 *textureOffsets = &req->textureOffsets.packed;
    const u16 *alphaBlend = &sub->data.draw.mode.alphaBlend;

    req->color.packed = sub->data.draw.color.word;
    req->specular = 0;
    opMdClearPair(&req->uv.packed);
    req->flags = sub->data.draw.flags;
    req->workBuffer = pool->slots.workBuffer;
    req->baseLevel = 0x80;
    req->lightLevel = 0x80;
    req->secondMatrix = 0;
    *textureOffsets = 0;
    req->drawParams = 0;
    MODEL_GEOMETRY_CLEAR(&req->geometry);
    req->lightColors = thread->result.vectors;
    req->packet = pool->packetCursor;
    req->lightPositions = thread->workMatrix.vectors;
    req->localMatrix = thread->modelMatrix;
    req->matrix = thread->drawMatrix;
    req->alphaBlend = *alphaBlend;
    if (index >= 0) {
        return op_oef2_a_get(pool->resources[sub->resourceIndex].effect, OEF2_TABLE_MODELS, index);
    }
    return 0;
}

static inline int opLightLevel(float value)
{
    s32 intensity = (s32)value;
    s32 level = intensity / 2;

    if (level >= 0x80) {
        intensity = 0x80;
    } else {
        intensity = level;
    }
    if (intensity < 0) {
        intensity = 0;
    }
    return intensity;
}

static inline void opSetLightLevels(OpMdDrawReq *req, ScriptSub *sub)
{
    req->baseLevel = opLightLevel(sub->params[0].xyz[0]);
    req->lightLevel = opLightLevel(sub->params[1].w);
}

static inline void opParallelLights(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, const s16 *args)
{
    Vec4 *positions = req->lightPositions;
    Vec4 *colors = req->lightColors;
    const s16 *ids = args + 1;
    u32 scratch;
    s32 i;

    OPP_ZERO_TWO_MATRICES(colors, positions);
    scratch = OP_SPR_LAST_PAGE;
    for (i = 3; i >= 0; colors++, positions++, ids++, i--) {
        if (*ids != 0) {
            register ScriptSub *light EE_ONLY(__asm__("$4")) = opus_no_get(pool, sub, *ids); /* DEBT(REG): otherwise VU loads use v1. */

            OPP_PARALLEL_LIGHT(sub, light, positions, colors);
            __asm__ volatile("" : "+r"(scratch) : "r"(thread)); /* DEBT(ORDER): the match keeps the scratchpad address and the thread in registers through the loop, no instruction reads them */
        }
    }
    opSetLightLevels(req, sub);
}void opps_md_parallel4_init(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, const s16 *args);


/* Point lights clear each row separately. Grouping the stores as in
 * OPP_ZERO_TWO_MATRICES changes the register holding the ID list. */
static inline void clearPointLightRows(Vec4 *colors, Vec4 *positions)
{
    MMI_SQ_ZERO(0x0, colors);
    MMI_SQ_ZERO(0x10, colors);
    MMI_SQ_ZERO(0x20, colors);
    MMI_SQ_ZERO(0x30, colors);
    MMI_SQ_ZERO(0x0, positions);
    MMI_SQ_ZERO(0x10, positions);
    MMI_SQ_ZERO(0x20, positions);
    MMI_SQ_ZERO(0x30, positions);
}INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C77A8);



/* The same with point lights at the positions of the units */
void opps_md_point4_init(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, const s16 *args)
{
    Vec4 *colors = req->lightColors;
    Vec4 *positions = req->lightPositions;
    const s16 *ids = args + 1;
    u32 scratch;
    u32 zero;
    register s32 i EE_ONLY(__asm__("$19")); /* DEBT(REG): without s3 the light counter and output cursor swap registers. */

    clearPointLightRows(colors, positions);
    scratch = OP_SPR_LAST_PAGE;
    zero = 0;
    for (i = 3; i >= 0; colors++, positions++, ids++, i--) {
        if (*ids != 0) {
            register ScriptSub *light EE_ONLY(__asm__("$4")) = opus_no_get(pool, sub, *ids); /* DEBT(REG): otherwise VU loads use v1. */

            OPP_POINT_LIGHT(light, positions, colors);
            __asm__ volatile("" : : "r"(scratch), "r"(zero)); /* DEBT(ORDER): the match keeps the scratchpad address and a zero in registers through the loop, no instruction reads them */
        }
    }
    opSetLightLevels(req, sub);
}

/* Draw function 6, a line from this unit to another, each end in the colour of its unit */
void opp_gline(ScriptThread *thread, OpusPool *pool)
{
    ScriptSub *sub = thread->sub;
    ScriptSub *other = opus_no_get(pool, sub, sub->scratch.h);
    u8 *packet = pool->packetCursor;
    OppLinePacket *line;
    void *loc = opus_local_get(thread, sub);

    op_mul_m(thread, thread->screenMatrix, loc);
    line = (OppLinePacket *)packet;
    line->gif.tag = SCE_GIF_SET_TAG(1, 1, 1, OPP_LINE_PRIM, 0, 5);
    line->gif.registers = OPP_LINE_REGS;
    line->alpha.b[0] = sub->data.draw.mode.alpha.low;
    {
        u8 fix = sub->data.draw.mode.alpha.high;
        line->alphaReg.q = GS_REG_ALPHA_1;
        line->color0.bytes[4] = fix;
    }
    op_store_rgba_words(&line->color0.packed, sub->data.draw.color.word);
    op_rtp_w1(&line->position0, thread, sub->pos);
    op_store_rgba_words(&line->color1.packed, other->data.draw.color.word);
    op_rtp_w1(&line->position1, thread, other->pos);
    packet = (u8 *)(line + 1);
    op_packet_add_ot_model(pool->packetCursor, (s32)(packet - pool->packetCursor) / 16, 0, 0);
    pool->packetCursor = packet;
}

void opus_rt_m_chara(void *dst, int id, float scale, void *angles, void *position, int inBattle);

/* Draw function 13, model copy of the character (see opu_mdc) */
void opp_mdc(ScriptThread *thread, OpusPool *drawPool) {
    MdcHdr *model;
    ScriptSub *sub;
    OpMdDrawReq *draw;
    OpusPool *pool;
    void *transform;
    void *actorMatrix;
    void *cameraMatrix;

    actorMatrix = thread->modelMatrix;
    sub = thread->sub;
    transform = thread->drawMatrix;
    cameraMatrix = thread->screenMatrix;
    draw = &thread->scratch.draw;
    opus_rt_m_chara(actorMatrix, sub->characterId, sub->params[0].w, sub->params[0].xyz, sub->pos, thread->inBattle);
    pool = &thread->pool;
    op_mul_m(transform, opus_local_get(thread, sub), actorMatrix);
    op_mul_m(transform, cameraMatrix, transform);
    opps_mdc_init(draw, thread, pool, sub, -1);
#ifdef FFX_OP_PRE_US
    draw->baseLevel = 0x80;
    draw->lightLevel = 0;
#endif
    model = opps_mdc_init(draw, thread, pool, sub, sub->scratch.h);
#ifndef FFX_OP_PRE_US
    draw->baseLevel = 0x80;
    draw->lightLevel = 0;
#endif
    pool->packetCursor = op1_mdc_draw(model, draw, actorMatrix, thread->localMatrix, cameraMatrix);
}

/* Draw function 14, the same with parallel lights. List of the unit: model, four light units. The x angle is not used. */
void opp_mdc_parallel4(ScriptThread *thread, OpusPool *pool)
{
    void *modelMatrix = thread->modelMatrix;
    void *drawMatrix = thread->drawMatrix;
    OpMdDrawReq *request = &thread->scratch.draw;
    ScriptSub *sub = thread->sub;
    s16 *args = sub->scratch.drawArgs;
    MdcHdr *model;

    MMI_COPY_VEC_V0_MEM(thread->result.values[0], &sub->params[0]);
    thread->result.words[0] = 0;
    opus_rt_m_chara(modelMatrix, sub->characterId, sub->params[0].w, thread, sub->pos, thread->inBattle);
    op_mul_m(drawMatrix, opus_local_get(thread, sub), modelMatrix);
    op_mul_m(drawMatrix, thread->screenMatrix, drawMatrix);
    model = opps_mdc_init(request, thread, pool, sub, *args);
    opps_mdc_parallel4_init(request, thread, pool, sub, args);
    pool->packetCursor = op1_mdc_draw(model, request, modelMatrix, thread->localMatrix, thread->screenMatrix);
}void opp_mdc_point4(ScriptThread *thread, OpusPool *pool);
void *opps_mdc_init(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, s32 index);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C7E50);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C7F80);



/* The same without loading the textures */
void *opps_mdc_init_notc(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, s32 index)
{
    const u16 *alphaBlend = &sub->data.draw.mode.alphaBlend;
    s32 none = -1;

    req->specular = sub->data.draw.color.word;
    req->color.packed = 0x808080;
    ((u8 *)&req->specular)[3] = 0;
    req->color.channel[3] = sub->data.draw.color.channel[3];
    req->uv.packed = 0;
    req->flags = sub->data.draw.flags;
    req->textureOffsets.packed = 0;
    req->drawParams = sub->data.draw.params.word;
    req->workBuffer = pool->slots.workBuffer;
    req->baseLevel = 0x80;
    req->lightLevel = 0x80;
    req->secondMatrix = 0;
    MODEL_GEOMETRY_CLEAR(&req->geometry);
    req->lightColors = thread->result.vectors;
    req->packet = pool->packetCursor;
    req->lightPositions = thread->workMatrix.vectors;
    req->localMatrix = thread->modelMatrix;
    req->matrix = thread->drawMatrix;
    req->alphaBlend = *alphaBlend;
    if (index != none) {
        return op_oef2_a_get(pool->resources[sub->resourceIndex].effect, OEF2_TABLE_MODELS, index);
    }
    return 0;
}void opps_mdc_parallel4_init(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, const s16 *args);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8170);



/* As opps_md_point4_init, but params[0].w of a light scales its colour */
int opps_mdc_point4_init(OpMdDrawReq *req, ScriptThread *thread, OpusPool *pool, ScriptSub *sub, const s16 *args)
{
    Vec4 *colors = req->lightColors;
    Vec4 *positions = req->lightPositions;
    const s16 *ids = args + 1;
    u32 scratch;
    u32 zero;
    register s32 i EE_ONLY(__asm__("$19")); /* DEBT(REG): keep the same counter as the OMD point-light loop. */

    clearPointLightRows(colors, positions);
    scratch = OP_SPR_LAST_PAGE;
    zero = 0;
    for (i = 3; i >= 0; colors++, positions++, ids++, i--) {
        if (*ids != 0) {
            ScriptSub *light = opus_no_get(pool, sub, *ids);

            OPP_POINT_LIGHT_MDC(light, positions, colors);
            __asm__ volatile("" : : "r"(scratch), "r"(zero)); /* DEBT(ORDER): the match keeps the scratchpad address and a zero in registers through the loop, no instruction reads them */
        }
    }
    opSetLightLevels(req, sub);
    NO_RESULT;
}void opp_weapon_shadow(ScriptThread *thread, OpusPool *pool);
void opp_et_ovl(ScriptThread *thread, OpusPool *pool);


INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C84E8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8570);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8578);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C85A0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8668);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8728);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8890);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8948);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8A00);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8AB8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8B68);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8C10);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8D20);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8E58);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C8F98);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C90F8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C92D8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9498);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9690);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9868);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9930);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C99C8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C99D8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C99E0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9AC0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9BD0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9BD8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9C58);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9CC8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9EA0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9F48);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9F50);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002C9FE0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA058);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA060);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA088);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA1D0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA1D8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA428);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA430);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA4E0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA5B8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA5E0);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA618);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA6F8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA7A8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CA850);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAA50);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAC88);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CACC8);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAD20);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAE00);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAE90);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CAF18);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CB230);
INCLUDE_ASM("build/ee_asm/game/op/opp_model", func_002CB500);
