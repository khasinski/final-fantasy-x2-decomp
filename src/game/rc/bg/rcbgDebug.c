/* tu_148 0x190f20-0x193c80: medium; rcbgDebug (config/tu_map.tsv) */
/* Despite its name, mostly the 2D layers of the map background. It steps the frame animation and the scaling of a
 * layer and draws it as a textured quad or grid, for rcbgScene.c. It also holds shared helpers: view and projection
 * matrices, depth values and packets that set or restore GS registers. The debug part, run by rcbgProc in debug mode,
 * shows character circles, skeletons and points, a layer's texture and GS memory. */
#include "common.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "ffx/gs_image.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_values.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/rc_vu0.h"

enum {
    RCBG_ANIM_PAUSED = 1,
    RCBG_ANIM_BACKWARDS = 2,
    RCBG_ANIM_END_MASK = 0xF00,
    RCBG_ANIM_LOOP = 0,
    RCBG_ANIM_HOLD = 0x100,
    RCBG_ANIM_TICK = 256
};

R2AnimFrame *rcbgLayerAnimStep(R2Anim *a);
R2AnimFrame *rcbgAnimeGetFrame(R2Anim *a, int i);
R2AnimFrame *rcbgAnimeGetCurrent(R2Anim *a);
void rcbgDebugInitStub(void);
void rcbgDebugFiniStub(void);
void rcbgFpSaveSub(void);


void rcbgDelObjects(int id);
extern char g_RcbgFpLoadStartMsg[];
extern char g_RcbgFpDataPathFmt[];
extern char g_RcbgDebugLoadPathFmt[];
extern char g_RcbgFpLoadEndMsg[];
void rcbgFpLoadSub(void);


typedef struct R2DbgWorkFull {
    u8 pad0[0x34];
    int drawCallback;
    int w38;
    int drawGuides;
    u8 pad40[8];
    int showLayerTexture;
    int showVram;
    u8 pad50[8];
    int markerPhase;
    u8 pad5C[0x174 - 0x5C];
    char dir[0x828 - 0x174];
    int characterCount;
    u8 pad82C[0x874 - 0x82C];
    Chr *characters[16];
    int selectedCharacter;
    int showOptPositions;
    int elementCount;          /* 0x8BC */
    int singleElement;
    int firstElement;
    int selectedElement;
    Vec4 *screenPoints;        /* one projected point per skeleton element */
    int optPosCount;
    int selectedOptPos;
    u8 pad8D8[0xAEC - 0x8D8];
    int layerIndex;
    int textureBase;
    int textureBufferWidth;
    int psmIndex;
    int log2Width;
    int log2Height;
    int clutBase;
    int width;
    int height;
    int zoom;
    int wB14;
} R2DbgWorkFull;

typedef struct DbgRegs6 {
    u64 r[6];
} DbgRegs6;

extern DbgRegs6 g_RcbgDrawGuideGsRegsInit;
extern char g_RcbgMapObjDataPathFmt[];
extern char g_RcbgDebugAssertFmt[];
extern char g_RcbgAssertChunkGuideNull[];
extern char g_RcbgDebugSrcFileName[];
extern char g_RcbgGuideMapLoadStartMsg[];
extern char g_RcbgGuideMapLoadEndMsg[];
int func_2025BF0(int mapNo, char *mapName);
void func_20233D0(void);
void rcbgDrawGuidePackets(void *unused0, void *unused1);
void rcbgGuideMarker(R2Pkt *pkt, Chr *chr);
void rcbgGuideSkeleton(R2Pkt *pkt, Chr *chr);
void rcbgDrawGuidePoints(R2Pkt *pkt, Chr *chr);
void rcbgDebugDrawCallbackStub(void *unused0, void *unused1);
void rcbgDebugDrawLayerTex(int idx);
void RcuiDrawScreenRect(void *unused0, void *unused1);
void rcbgDebugDrawBeginStub(void);
void rcbgSetReg(u64 *regs);
void rcbgRestoreReg(void);

void rcReloadMapObjects(void);


extern R2DbgWorkFull *g_RcbgDebugWork __asm__("0x02000088");

void rcbgDebugDraw(void);
void rcbgDrawGuidePackets(void *unused0, void *unused1);


extern float g_RcbgDebugColors[][4];
void rcbgScaleMatrix100(float *matrix);
void rcCalcPersMatrix(void *, void *);
void sceVu0DivVectorXYZ(void *, void *, float);
void rcPacketRect(void *, void *, float, float, float, float);
void rcPacketLine(void *, void *, float, float, float, float);
void rcbgGuidePackPoints(void *, void *, int, void *, void *);
void rcbgGuideAxisMarkerUnit(R2Pkt *pkt, void *matrix);

typedef struct DbgAng4 {
    u32 a[4];
} DbgAng4;
extern DbgAng4 g_RcbgGuideMarkerAngles;

enum {
    GUIDE_SELECTED = 1,
    GUIDE_LINK = 5,
    GUIDE_NORMAL = 6,
    GUIDE_PAGE_SIZE = 10,
    GUIDE_CIRCLE_SEGMENTS = 32,
    GUIDE_PHASE_PER_STEP = 0x10000 / GUIDE_CIRCLE_SEGMENTS
};

void rcbgGuideMarker(R2Pkt *pkt, Chr *item);
void rcbgGuideSkeleton(R2Pkt *pkt, Chr *chr);
void rcbgDrawGuidePoints(R2Pkt *pkt, Chr *chr);


void rcbgGuideAxisMarker(R2Pkt *pkt, void *matrix, int brightness);
void rcbgGuideAxisMarkerUnit(R2Pkt *pkt, void *matrix);


extern float g_RcbgGuideAxisColors[][4];
extern float g_RcbgGuideAxisPointsX[][4];
extern float g_RcbgGuideAxisPointsY[][4];
extern float g_RcbgGuideAxisPointsZ[][4];
void rcPacketCircle(R2Pkt *pkt, float *color, float x, float y, float radius);

void rcbgGuideAxisMarker(R2Pkt *pkt, void *matrix, int brightness);
void rcbgDebugDrawCallbackStub(void *unused0, void *unused1);


u32 Yn_DepthToScreen(float z);
void rcCalcTex0Prm(int w, int h, int *tw, int *th, int *tbw);
R2Qw *rcbgTrxPacketMake(RcbgTrx *img, R2Qw *p);
void op_packet_add_ot_model(void *p, int qwc, int a, int b);
typedef struct RcbgLayerRect {
    float x, y, width, height;   /* screen pixels */
    float u, v, texWidth, texHeight;
} RcbgLayerRect;

enum {
    RCBG_IMAGE_BASE = 0x3C00,
    RCBG_CLUT_BASE = 0x2E00,
    RCBG_ZBUF_BASE = 0x108,
    RCBG_PREVIEW_PRIM = GS_PRIM_SPRITE | GS_PRIM_TEXTURED | GS_PRIM_UV,
    RCBG_LAYER_PRIM = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURED | GS_PRIM_BLEND | GS_PRIM_UV,
    /* GS pixel centres, shifted by half a pixel in 12.4 coordinates. */
    RCBG_CENTER = (2048 << 4) - 8,
    RCBG_PREVIEW_LEFT = RCBG_CENTER - (256 << 4),
    RCBG_PREVIEW_TOP = RCBG_CENTER - (200 << 4)
};

#define RCBG_UV_XYZ_PAIR GIF_REGS4(GIF_REG_UV, GIF_REG_XYZ2, GIF_REG_UV, GIF_REG_XYZ2)

R2Qw *rcbgLayerPackQuad(R2Qw *q, RcbgLayerRect *rect, float *zp, float ang, float sx, float sy);
R2Qw *rcbgLayerPackGrid(R2Qw *q, RcbgLayerRect *rect, float *zp, float ang, float sx, float sy);

typedef struct DbgPsm13 {
    u32 v[13];
} DbgPsm13;

extern DbgPsm13 g_RcbgDebugPsmTable;

void rcbgDebugDrawLayerTex(int idx);
void RcuiDrawScreenRect(void *unused0, void *unused1);
void rcbgDebugInitStub_Inner(void);
void rcbgDebugFiniStub_Inner(void);
void rcbgDebugDrawBeginStub(void);
void func_001921C0(void);
void func_001921C8(void);
void func_001921D0(void);
void func_001921D8(void);
void rcbgSetUnitMatrix(float *m);
void rcbgSetViewMatrix(void *out, float *eye, float *tgt, void *up, float ang);


float rcbgSetProjectionMatrixSub(void *out, int unused, float fov, float *focalLength, float ox, float oy);
float rcbgSetProjectionMatrix(void *out, float fov);


void sceVu0ViewScreenMatrix(void *a, float f0, float f1, float f2, float f3, float f4, float f5, float f6, float f7, float f8);

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A05A8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A07B8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A0A08);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A0B58);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A0CE0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A12A0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A12F8);

float rcbgSetProjectionMatrixSub(void *out, int unused, float fov, float *focalLength, float ox, float oy)
{
    MsScreen *scr = &ms_screen[0];
    int flag = 0;
    RcbgPre *core;
    RcbgScene *pool;
    float t;
    float d;
    float dy;

    core = (g_pMainWork != 0) ? g_pMainWork->core : 0;
    if (core != 0) {
        pool = RCBG_SCENE();
        if (pool != 0) {
            flag = pool->hasDepthLayers;
        }
    }
    t = tanf(fov * 0.5f * (3.14159265f / 180.0f));
    d = 512.0f / ((scr->screenDepth + scr->screenDepth) * t);
    dy = d * (7.0f / 6.0f);
    if (flag != 0) {
        sceVu0ViewScreenMatrix(out, scr->screenDepth, d, dy, scr->originX + ox, scr->originY + oy, scr->minZ, scr->maxZ, scr->nearPlane * 10.0f, scr->farPlane * 65536.0f * 2.0f);
    } else {
        sceVu0ViewScreenMatrix(out, scr->screenDepth, d, dy, scr->originX + ox, scr->originY + oy, scr->minZ, scr->maxZ, scr->nearPlane, scr->farPlane);
    }
    {
        float res = 256.0f / t;
        if (focalLength != 0) {
            *focalLength = res;
        }
    }
    return d;
}

u32 Yn_DepthToScreen(float z)
{
    RcbgScene *pool;
    float v[4];

    pool = RCBG_SCENE();
    if (pool != 0) {
        v[0] = 0;
        v[1] = 0;
        v[2] = z * pool->worldScale;
        v[3] = 1.0f;
    } else {
        v[0] = 0;
        v[1] = 0;
        v[2] = z * 10.0f;
        v[3] = 1.0f;
    }
    sceVu0ApplyMatrix(v, g_ScreenMatrix, v);
    return (u32)(v[2] / v[3]);
}

int rcbgGetZ(float z)
{
    RcbgScene *pool;
    float v[4];
    int out[4];

    pool = RCBG_SCENE();
    if (pool != 0) {
        v[0] = 0;
        v[1] = 0;
        v[2] = z * pool->worldScale;
        v[3] = 1.0f;
    } else {
        v[0] = 0;
        v[1] = 0;
        v[2] = z * 10.0f;
        v[3] = 1.0f;
    }
    sceVu0ApplyMatrix(v, g_ScreenMatrix, v);
    v[2] = v[2] / v[3];
    sceVu0FTOI4Vector(out, v);
    return out[2] / 0x3000;
}

void rcCalcPersMatrix(void *out, void *world) {
    sceVu0MulMatrix(out, ms_camera_matrix, world);
    sceVu0MulMatrix(out, g_ScreenMatrix, out);
}void rcbgScaleMatrix100(float *matrix);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A1700);



void rcCalcTex0Prm(int w, int h, int *tw, int *th, int *tbw) {
    if (tw != 0) {
        *tw = rcLog2(w);
    }
    if (th != 0) {
        *th = rcLog2(h);
    }
    if (tbw != 0) {
        *tbw = (w + 63) / 64;
        if (*tbw & 1) {
            *tbw = *tbw + 1;
        }
    }
}

void rcbgSetReg(u64 *regs) {
    int n;
    int i;
    R2Qw *q;
    R2Pkt pkt;

    /* regs: (data, address) pairs for A+D, ended by address -1 */
    n = 0;
    for (i = 1; regs[i] != -1; i += 2) {
        n++;
    }
    rcPacketDataInit(&pkt);
    rcPacketDataOpenAdr(&pkt, g_SgPacketPtr);
    q = pkt.cur;
    q->d.lo = SCE_GIF_SET_TAG(n, 0, 0, 0, 0, 1);
    q->d.hi = GIF_REG_AD;
    q++;
    for (i = 0; i < n; i++) {
        q->d.lo = regs[i * 2];
        q->d.hi = regs[i * 2 + 1];
        q++;
    }
    pkt.cur = q;
    rcPacketDataCloseAdr(&pkt);
    rcPacketDataDraw(&pkt);
}

void rcbgRestoreReg(void) {
    R2Pkt pkt;
    R2Qw *q;

    rcPacketDataInit(&pkt);
    rcPacketDataOpenAdr(&pkt, g_SgPacketPtr);
    q = pkt.cur;
    q = rcbgRestoreRegPacket(q);
    pkt.cur = q;
    rcPacketDataCloseAdr(&pkt);
    rcPacketDataDraw(&pkt);
}R2Qw *rcbgRestoreRegPacket(R2Qw *p);
int func_001928C0(void);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A1930);



struct GuideSrc *rcbgIDLoad(void)
{
    char path[0x100];
    int fd;
    int size;
    struct GuideSrc *ptr;

    ptr = 0;
    sprintf(path, g_RcbgMapIdPathFmt, g_RcbgDebugWork->dir);
    fd = sceOpen(path, 1);
    if (fd >= 0) {
        size = sceLseek(fd, 0, 2);
        sceLseek(fd, 0, 0);
        ptr = Sg_MemGetTmp(size);
        sceRead(fd, ptr, size);
        sceClose(fd);
        Sg_MapSetPtr(ptr);
        Ch_EnMapID(Sg_GetPlayer(), 1);
    }
    return ptr;
}

void rcbgLayerInit(RcbgLayer *v)
{
    memset(v, 0, sizeof(*v));
    rcbgAnimeInit(&v->anim);
    rcbgPalInit(&v->palette);
    v->parallaxX = v->parallaxY = 0x100;
    v->gsAlpha = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0);
    v->rgba[0] = v->rgba[1] = v->rgba[2] = v->alpha = 0x80;
    v->scaleX = v->scaleY = 1.0f;
}

void rcbgLayerFini(RcbgLayer *v) {
    if (v->anim.img != 0) {
        rcbgTrxDelete(&v->anim.img->item);
        v->anim.img = 0;
    }
    if (v->palette.img != 0) {
        rcbgTrxDelete(&v->palette.img->item);
        v->palette.img = 0;
    }
    rcbgLayerAnimeFini(&v->anim);
    rcbgPalFini(&v->palette);
}void rcbgLayerProc(RcbgLayer *v);
void rcbgLayerMoveProc(RcbgLayer *v);


u64 __fixunssfdi(float x);

void rcbgLayerDrawUpload(RcbgLayer *v, RcbgScene *pool, RcbgLayerRect *rect);
void rcbgLayerDrawResident(RcbgLayer *v, RcbgScene *pool, RcbgLayerRect *rect);

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A1B50);

void rcbgLayerDraw(RcbgLayer *v, int mode)
{
    RcbgLayerRect rect;
    RcbgScene *pool;
    R2AnimFrame *off;

    pool = RCBG_PRE() != 0 ? RCBG_PRE()->pool : 0;
    off = rcbgAnimeGetCurrent(&v->anim);
    rect.x = (float)v->x - (float)pool->scrollX * (float)v->parallaxX * (1.0f / 256.0f);
    rect.y = (float)v->y - (float)pool->scrollY * (float)v->parallaxY * (1.0f / 256.0f);
    rect.width = (float)v->width;
    rect.height = (float)v->height;
    rect.u = (float)v->u;
    rect.v = (float)v->v;
    rect.texWidth = (float)v->width;
    rect.texHeight = (float)v->height;
    if (off != 0) {
        rect.x += (float)off->x;
        rect.y += (float)off->y;
    }
    if (pool->highRes == 0) {
        rect.y *= 2.0f;
        rect.height *= 2.0f;
    }
    rect.x += pool->offsetX;
    rect.y += pool->offsetY + (float)pool->baseOffsetY - 16.0f;
    if (v->scaleX != 1.0f) {
        rect.texWidth /= v->scaleX;
        rect.u = v->centerX - rect.texWidth * 0.5f;
    }
    if (v->scaleY != 1.0f) {
        rect.texHeight /= v->scaleY;
        rect.v = v->centerY - rect.texHeight * 0.5f;
    }
    if (mode == 0) {
        rcbgLayerDrawUpload(v, pool, &rect);
    } else {
        if (v->anim.n >= 2) {
            rcbgTrxDraw(&v->anim.img->item);
        }
        rcbgTrxDraw(&v->palette.img->item);
        rcbgLayerDrawResident(v, pool, &rect);
    }
}

void FlushCache(int a);

enum {
    RCBG_LAYER_SKIP_MASK = 3, /* bit 0 set by Yn_PreBgLayerDispOff */
    RCBG_LAYER_GRID_SHIFT = 2,
    RCBG_LAYER_ZMASK_SHIFT = 5
};

void rcbgLayerDrawUpload(RcbgLayer *v, RcbgScene *pool, RcbgLayerRect *rect)
{
    int tw;
    int th;
    int tbw;
    u32 flags = v->flags;
    int maskZ;
    int grid;
    RcbgTrx *image;
    RcbgTrx *palette;
    R2Qw *base;
    R2Qw *q;
    u64 tex0;
    u64 clamp;
    int minu;
    int minv;
    DmaChannel *ch;

    if ((flags & RCBG_LAYER_SKIP_MASK) != 0) {
        return;
    }
    grid = (s32)flags >> RCBG_LAYER_GRID_SHIFT;
    maskZ = (s32)flags >> RCBG_LAYER_ZMASK_SHIFT;
    image = v->anim.img;
    palette = v->palette.img;
    rcCalcTex0Prm(v->width, v->height, &tw, &th, &tbw);
    maskZ &= 1;
    image->bitbltbuf = GS_SET_BITBLTBUF(0, 0, 0, RCBG_IMAGE_BASE, tbw, SCE_GS_PSMT8);
    palette->bitbltbuf = GS_SET_BITBLTBUF(0, 0, 0, RCBG_CLUT_BASE, 1, SCE_GS_PSMCT32);
    tex0 = SCE_GS_SET_TEX0(RCBG_IMAGE_BASE, tbw, SCE_GS_PSMT8, tw, th, 1, 0, RCBG_CLUT_BASE, SCE_GS_PSMCT32, 0, 0, 1);
    grid &= 1;
    base = rcbgTrxPacketMake(image, pool->packetCursor);
    base = rcbgTrxPacketMake(palette, base);
    q = base + 1;
    minu = (int)rect->u;
    minv = (int)rect->v;
    q->d.lo = SCE_GIF_SET_TAG(6, 0, 0, 0, 0, 1);
    q->d.hi = GIF_REG_AD;
    q++;
    q->d.hi = GS_REG_TEXFLUSH;
    q++;
    q->d.lo = tex0;
    q->d.hi = GS_REG_TEX0_1;
    q++;
    if (minu < 0) {
        minu = 0;
    }
    if (minv < 0) {
        minv = 0;
    }
    q->d.lo = v->gsAlpha;
    q->d.hi = GS_REG_ALPHA_1;
    q++;
    q->d.lo = (u64)v->rgba[0] | ((u64)v->rgba[1] << 8) | ((u64)v->rgba[2] << 16) | ((u64)v->alpha << 24);
    q->d.hi = GS_REG_RGBAQ;
    q++;
    clamp = (u64)minu << 4;
    {
        float h = rect->texHeight;
        clamp |= __fixunssfdi(rect->v + h - 1.0f) << 34;
    }
    {
        float w = rect->texWidth;
        u64 t = __fixunssfdi(rect->u + w - 1.0f);
        u64 regionClamp = SCE_GS_SET_CLAMP(2, 2, 0, 0, 0, 0);
        t = (t << 14) | regionClamp;
        clamp |= t;
        clamp |= (u64)minv << 24;
    }
    {
        u64 clampReg = GS_REG_CLAMP_1;
        u64 writeMask;
        q->d.lo = clamp;
        writeMask = (u64)maskZ << 32;
        q->d.hi = clampReg;
        q++;
        q->d.lo = SCE_GS_SET_ZBUF(RCBG_ZBUF_BASE, SCE_GS_PSMZ24, 0) | writeMask;
        q->d.hi = GS_REG_ZBUF_1;
        q++;
    }
    if (!grid) {
        q = rcbgLayerPackQuad(q, rect, v->depth, pool->roll, pool->projScaleX, pool->projScaleY);
    } else {
        q = rcbgLayerPackGrid(q, rect, v->depth, pool->roll, pool->projScaleX, pool->projScaleY);
    }
    q->d.lo = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    q->d.hi = 0;
    q++;
    base->q = 0;
    base->w[0] = DMA_TAG_END(((u32)((u8 *)q - (u8 *)base) >> 4) - 1);
    ch = sceDmaGetChan(DMA_CHAN_GIF);
    FlushCache(0);
    sceDmaSend(ch, pool->packetCursor);
    sceDmaSync(ch, 0, 0);
    pool->packetCursor = q;
}

void rcbgLayerDrawResident(RcbgLayer *v, RcbgScene *pool, RcbgLayerRect *rect)
{
    int tw;
    int th;
    int tbw;
    u32 flags = v->flags;
    int maskZ;
    int grid;
    R2Qw *base;
    R2Qw *q;
    u64 tex0;
    u32 qwc;

    if ((flags & RCBG_LAYER_SKIP_MASK) != 0) {
        return;
    }
    grid = (s32)flags >> RCBG_LAYER_GRID_SHIFT;
    maskZ = (s32)flags >> RCBG_LAYER_ZMASK_SHIFT;
    rcCalcTex0Prm(v->width, v->height, &tw, &th, &tbw);
    maskZ &= 1;
    tex0 = SCE_GS_SET_TEX0(v->tbp0, tbw, SCE_GS_PSMT8H, tw, th, 1, 0, v->cbp, SCE_GS_PSMCT32, 0, 0, 1);
    base = pool->packetCursor;
    q = base + 1;
    q->d.lo = SCE_GIF_SET_TAG(7, 0, 0, 0, 0, 1);
    q->d.hi = GIF_REG_AD;
    q++;
    q->d.lo = tex0;
    q->d.hi = GS_REG_TEX0_1;
    q++;
    grid &= 1;
    q->d.lo = v->gsAlpha;
    q->d.hi = GS_REG_ALPHA_1;
    q++;
    q->d.lo = (u64)v->rgba[0] | ((u64)v->rgba[1] << 8) | ((u64)v->rgba[2] << 16) | ((u64)v->alpha << 24);
    q->d.hi = GS_REG_RGBAQ;
    q++;
    q->d.lo = SCE_GS_SET_CLAMP(2, 2, rect->u, rect->u + rect->width - 1.0f, rect->v, rect->v + rect->height - 1.0f);
    q->d.hi = GS_REG_CLAMP_1;
    q++;
    q->d.lo = SCE_GS_SET_ZBUF(RCBG_ZBUF_BASE, SCE_GS_PSMZ24, maskZ);
    q->d.hi = GS_REG_ZBUF_1;
    q++;
    q->d.lo = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    q->d.hi = GS_REG_TEX1_1;
    q++;
    q->d.lo = SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 1, 2);
    q->d.hi = GS_REG_TEST_1;
    q++;
    if (!grid) {
        q = rcbgLayerPackQuad(q, rect, v->depth, pool->roll, pool->projScaleX, pool->projScaleY);
    } else {
        q = rcbgLayerPackGrid(q, rect, v->depth, pool->roll, pool->projScaleX, pool->projScaleY);
    }
    q = rcbgRestoreRegPacket(q);
    q->d.lo = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    q->d.hi = 0;
    q++;
    base->q = 0;
    qwc = (u32)((u8 *)q - (u8 *)base) >> 4;
    base->w[0] = DMA_TAG_END(qwc);
    op_packet_add_ot_model(base, qwc, rcbgGetZ(v->depth[0]), 0);
    pool->packetCursor = q;
}R2Qw *rcbgLayerPackQuad(R2Qw *q, RcbgLayerRect *rect, float *zp, float ang, float sx, float sy);
R2Qw *rcbgLayerPackGrid(R2Qw *q, RcbgLayerRect *rect, float *zp, float ang, float sx, float sy);



#ifndef FFX_PARTIAL_EE
/* Guide marker and skeleton RGBA colors. g_RcbgGuideAxisColors starts
 * at the red row, used by rcbgGuideAxisMarker for X, Y, Z and the origin. */
float g_RcbgDebugColors[8][4] PAL_DATA("rcbg_debug_colors") = {
    {   0,   0,   0, 128 },
    { 192,   0,   0, 128 },
    {   0, 192,   0, 128 },
    { 192, 192,   0, 128 },
    {   0,   0, 192, 128 },
    { 192,   0, 192, 128 },
    {   0, 192, 192, 128 },
    { 192, 192, 192, 128 },
};

/* rcbgGuidePackPoints draws each axis through the origin. */
float g_RcbgGuideAxisPointsX[3][4] PAL_DATA("rcbg_axis_x") = {
    { -10, 0, 0, 1 }, { 0, 0, 0, 1 }, { 10, 0, 0, 1 },
};
float g_RcbgGuideAxisPointsY[3][4] PAL_DATA("rcbg_axis_y") = {
    { 0, -10, 0, 1 }, { 0, 0, 0, 1 }, { 0, 10, 0, 1 },
};
float g_RcbgGuideAxisPointsZ[3][4] PAL_DATA("rcbg_axis_z") = {
    { 0, 0, -10, 1 }, { 0, 0, 0, 1 }, { 0, 0, 10, 1 },
};
#endif

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A24B8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgDebug", func_001A2810);
