/* tu_306 0x2803c0-0x2856f0: low; ~KeThBP_Update (config/tu_map.tsv) */
/* Jagged trails, and spawning at points. A trail runs with random kinks along a chain of path points, can branch, and
 * is drawn as a strip with soft edges; battle effect overlays use these functions too. The spawn programs create
 * particles at the points of a model and give them a direction. In between are helpers for other particle files:
 * vectors, random numbers, the two-color palette, model drawing and the haze sprite. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/dma_channel.h"
#include "ffx/haze.h"
#include "ffx/model_draw.h"
#include "vu0.h"
#include "ffx/particle_key.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "ke_vu0.h"

void KeThVtx_DetachChildren(KeThVtx *vertex, int flags) {
    KeThBP *child;

    flags |= KE_TH_DETACHED;
    for (child = vertex->chain; child != 0; child = child->link.next) {
        child->link.pprev = 0;
        child->flags |= flags;
    }
}

typedef struct KeThBPInitArg {
    KeThBP *bp;
    u8 maxSegs;
} KeThBPInitArg;

typedef struct KeThCp {
    KeThBP *head;
    u8 flags;                   /* KE_CP_* */
} KeThCp;

/* KeThCp.flags: the request to retract, and what KeThCp_AddBp gives to a new trail */
enum {
    KE_CP_RETRACT = 2,
    KE_CP_RETRACT_AT_END = 4,
    KE_CP_NORMALIZE = 8,
    KE_CP_FOLLOW = 0x10,
    KE_CP_REVERSED = 0x20
};

/* KeDmaFields.id */
enum { DMA_TAG_CNT = 0x10, DMA_TAG_END = 0x70 };

typedef struct KeThCpUpdateArg {
    KeThCp *cp;
    KeThPath *paths;
    KeThCfg *cfg;
    Pool *pool;
    Vec4 *pos;
    Vec4 *dir;
} KeThCpUpdateArg;

typedef struct KeThBPUpdateArg {
    u8 mat[0x40];
    KeThBP *bp;
    KeThPath *paths;
    Pool *pool;
    KeThCfg *cfg;
} KeThBPUpdateArg;

typedef struct KeDmaFields {
    u16 qwc;
    u8 reserved;
    u8 id;
    u32 address;
    u64 data;
} KeDmaFields;

typedef union KeStripDmaTag {
    u_long128 quad;
    KeDmaFields fields;
} KeStripDmaTag;

typedef struct KeStripEnd {
    u_long128 gifTag;
    u_long128 test;
} KeStripEnd;

typedef struct KeThDrawArg {
    void *camMtx;
    KeThBP *bp;
    u8 *pktPtr;
    void *color;
    void *scale;
    u64 *gifTag;
    u64 alpha1;     /* 0x18: goes out with GS register 0x42 (ALPHA_1) */
    u64 test1;      /* 0x20: goes out with GS register 0x47 (TEST_1) */
    void *texData;
} KeThDrawArg;

extern KeQw g_KeThGifTagTable[3];      /* GIF tags: [0] setup, [1] strip body, [2] strip start / end */
extern u_long128 g_KeThGifEndTag;

extern union {
    KeTestPacket test;
    u_long128 quad;
} g_GsEnvTestEntry;

/* Scratch memory of a KeStrip, in quadwords: 0x40 bytes on the EE */
#define KE_STRIP_SIZE ((sizeof(KeStrip) + 15) & ~15)

/* Offset of the vertex before v[0] in KeThBP: 0x10 on the EE */
#define KE_BP_BEFORE_V (offsetof(KeThBP, v) - sizeof(KeThVtx))

int KeThBP_MkGifPk(KeThDrawArg *a);


/*
 * Adapted from the kh1 decompilation (third-party code; notice below).
 *
 * KeThBP_Update is adapted from the kh1 decompilation's src/ppp/keth.nostrict.c
 * (func_001a7c50): renamed to this project's names and written with this unit's
 * declarations, with FFX's own flag 0x2000 and jitter scale.
 * The notice applies to these parts only; it does not relicense the rest of
 * this file or the repository.
 *
 * Source: https://github.com/ShayVD/kh1-decomp.git, commit 0f7498619c3832aced0e7526da4934f95fa99658,
 * LICENSE sha256 35c985989e3712042671e4a12e0070e83100e7f076527329b3fa749afbbfa0ad
 *
 * MIT License
 *
 * Copyright (c) 2026 kh1-decomp contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
void KeThBP_Init(KeThBPInitArg *a);
void sceVu0InterVector(Vec4 *dst, Vec4 *a, Vec4 *b, float t); /* DEBT(NAME): sceVu0InterVector in kh1 */
/* DEBT(NAME): {sceVu0RotMatrixX, sceVu0RotMatrixY, sceVu0RotMatrixZ, 0} in kh1; the layout fits, the identities
 * are not confirmed here */
extern void (*g_KeThBPWobbleFuncs[])(Vec4 *dst, void *src, float angle);

typedef struct KeThStep {
    float length;
    float dist;
    float weight;
    float baseWeight;
    float pullRadius;
    float reachRadius;
    float pullWeight;
    float untilOutside;
} KeThStep;

void KeThBP_Update(KeThBPUpdateArg *a);


typedef struct KeThTailKey {
    int frameId;
    ScriptWorkRef tailPosition;
    u8 enable;
} KeThTailKey;

enum { TAIL_EVERY_FRAME = 2 }; /* spawn at the end in every frame, not only once */

int KeThBP_MkGifPk(KeThDrawArg *a);

typedef union {
    u32 w[4];
    u8 b[16];
} KeThTailTag;

INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00282190);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002825F8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00282AC0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00282D28);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00282D68);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00282DA8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00283150);

void KeThBP_Init(KeThBPInitArg *a)
{
    KeThBP *o = a->bp;
    KeThTailTag *tail;

    o->flags = 0;
    o->self = o;
    o->maxSegs = a->maxSegs;
    o->v[0].w = 1.0f;
    o->qwc = ((u32)o->maxSegs * sizeof(KeThVtx) >> 4) + 2;
    o->dmaTagId = 0x70;
    o->vifCmd = 0x040000B0;
    o->pos = 0;
    o->t = 0.0f;
    o->headIdx = 0;
    o->tailIdx = 0;
    o->activeHead = 0;
    o->activeTail = 0;
    o->depth = 0;
    o->path = 0;
    o->pprev = 0;
    o->next = 0;
    o->link.pprev = 0;
    o->link.next = 0;
    o->v[0].chain = 0;
    tail = (KeThTailTag *)&o->v[o->maxSegs];
    tail->w[0] = 0;
    tail->w[1] = 0x11000000;
    tail->w[2] = 0x14000000;
    tail->w[3] = 0x11000000;
}

void KeThBP_Quit(KeThBP *o)
{
    KeThVtx *vertex = o->v;
    int retract = o->flags & KE_TH_RETRACT;
    int i;

    for (i = o->activeHead; i > 0; i--, vertex++) {
        KeThVtx_DetachChildren(vertex, retract);
    }
    vertex = &o->v[o->headIdx];
    for (i = o->activeTail; i > 0; i--, vertex++) {
        KeThVtx_DetachChildren(vertex, retract);
    }
    if (o->link.pprev != 0) {
        if (o->link.next != 0) {
            o->link.next->link.pprev = o->link.pprev;
        }
        *o->link.pprev = o->link.next;
    }
}

KeThBP *KeThResHd_BPAlloc(Pool *pool) {
    KeThBP *node = pool->free;

    if (node == 0) {
        return 0;
    }
    pool->free = node->next;
    return node;
}

void KeThResHd_Init(Pool *pool, u8 count, u8 size) {
    KeThBP *node;
    int stride;
    int i;

    pool->count = count;
    pool->size = size;
    node = (KeThBP *)(pool + 1);
    pool->free = node;
    stride = (u8)(size - 1) * sizeof(KeThVtx) + sizeof(KeThBP) + sizeof(KeThTailTag);
    pool->stride = stride;
    for (i = count - 1; i > 0; i--) {
        KeThBP *cur = node;
        node = (KeThBP *)((char *)node + stride);
        cur->next = node;
    }
    node->next = 0;
}

void KeThCp_Reset(KeThBP **list, Pool *pool)
{
    KeThBP *n = *list;
    KeThBP *cur;

    while (n != 0) {
        cur = n;
        n = n->next;
        KeThBP_Quit(cur);
        cur->next = pool->free;
        pool->free = cur;
    }
    *list = 0;
}

void KeThCp_AddBp(KeThCp *cp, Pool *pool, void *position, void *direction)
{
    KeThBPInitArg init;
    KeThBP *o = KeThResHd_BPAlloc(pool);
    int flags;

    if (o == 0) {
        return;
    }
    init.bp = o;
    init.maxSegs = pool->size;
    flags = KE_TH_ROOT;
    KeThBP_Init(&init);
    o->v[0].thinning = 0.0f;
    o->age = 0.0f;
    if (cp->flags & KE_CP_RETRACT_AT_END) {
        flags = KE_TH_ROOT | KE_TH_RETRACT_AT_END;
    }
    if (cp->flags & KE_CP_FOLLOW) {
        flags |= KE_TH_FOLLOW;
    }
    if (cp->flags & KE_CP_NORMALIZE) {
        flags |= KE_TH_NORMALIZE;
    }
    if (cp->flags & KE_CP_REVERSED) {
        flags |= KE_TH_REVERSED;
    }
    o->flags |= flags;
    KeVu0CopyVecXYZ(o->v[0].pos, position);
    KeVu0CopyVecXYZ(&o->v[0].dir, direction);
    if (cp->head != 0) {
        cp->head->pprev = &o->next;
    }
    o->next = cp->head;
    o->pprev = &cp->head;
    cp->head = o;
}

void KeThCp_Update(KeThCpUpdateArg *a)
{
    KeThCp *cp = a->cp;
    KeThBPUpdateArg u;
    KeThBP *o;
    int retract = 0;

    if (cp->flags & KE_CP_RETRACT) {
        cp->flags &= ~KE_CP_RETRACT;
        retract = KE_TH_RETRACT;
    }
    sceVu0UnitMatrix(&u);
    u.paths = a->paths;
    u.pool = a->pool;
    u.cfg = a->cfg;
    o = cp->head;
    while (o != 0) {
        if (o->flags & KE_TH_FOLLOW) {
            KeVu0CopyVecXYZ(o->v[o->headIdx].pos, a->pos);
            KeVu0CopyVecXYZ(&o->v[o->headIdx].dir, a->dir);
        }
        if (o->flags & KE_TH_ROOT) {
            o->flags |= retract;
        }
        u.bp = o;
        KeThBP_Update(&u);
        if (o->flags & KE_TH_FINISHED) {
            KeThBP *cur = o;
            o = o->next;
            if (cur->next != 0) {
                cur->next->pprev = cur->pprev;
            }
            *cur->pprev = cur->next;
            KeThBP_Quit(cur);
            cur->next = a->pool->free;
            a->pool->free = cur;
        } else {
            o = o->next;
        }
    }
}

void KeThCp_Draw(KeThCp *cp, void *screenMatrix, void *scale, void *config, u8 **pbuf, u64 alpha, u64 test, void *tint)
{
    KeThDrawArg d;
    u8 *cur = *pbuf;
    KeDmaFields *prev = (KeDmaFields *)cur;
    KeThBP *o = cp->head;

    d.color = config;
    d.camMtx = screenMatrix;
    d.scale = scale;
    d.alpha1 = alpha;
    d.test1 = test;
    d.texData = tint;
    d.pktPtr = cur + sizeof(KeStripDmaTag);
    while (o != 0) {
        d.bp = o;
        if (KeThBP_MkGifPk(&d) != 0) {
            prev = (KeDmaFields *)cur;
            cur = d.pktPtr;
            ((KeStripDmaTag *)prev)->quad = 0;
            prev->id = DMA_TAG_CNT;
            prev->qwc = ((u32)(cur - (u8 *)prev) >> 4) - 1;
            d.pktPtr += sizeof(KeStripDmaTag);
        }
        o = o->next;
    }
    if (cur != *pbuf) {
        DmaChannel *ch = sceDmaGetChan(2);
        *d.gifTag |= 0x8000;
        prev->id = DMA_TAG_END;
        sceGsSyncPath(0, 0);
        FlushCache(0);
        sceDmaSend(ch, *pbuf);
        *pbuf = cur;
    }
}void KeThCp_Init(Pair *p);
int KeAngleXY(float *v, float *out);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284210);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284220);



/* NAME guess: LCG random step */
void KeRandSeedStep(void) {
    g_KeRandSeed = (g_KeRandSeed * 0x80D + 7) & 0xFFFF;
}

int KeVu0RndI(void) {
    return (int)(particleKeyRandom() * 32768.0f);
}

float KeVu0Sqrt(float x);

int KeVu0ItrsBallLine(BallLine *bl) {
    float a;
    float b;
    float c;
    float d;

    a = bl->displacement.x * bl->displacement.x;
    a += bl->displacement.y * bl->displacement.y;
    a += bl->displacement.z * bl->displacement.z;
    b = bl->displacement.x * bl->origin.x;
    b += bl->displacement.y * bl->origin.y;
    b += bl->displacement.z * bl->origin.z;
    b *= 2.0f;
    c = bl->origin.x * bl->origin.x;
    c += bl->origin.y * bl->origin.y;
    c += bl->origin.z * bl->origin.z;
    c -= bl->radius * bl->radius;
    d = b * b - 4.0f * a * c;
    c = -b;
    b = 2.0f * a;
    if (d < 0.0f) {
        return 0;
    }
    bl->t = (c - KeVu0Sqrt(d)) / b;
    return 1;
}

float KeVu0LowClamp(float x, float y) {
    union {
        u_long128 q;
        float f[4];
    } v;

    v.f[0] = x;
    v.f[1] = y;
    KE_MAX_XY(&v);
    return v.f[0];
}void KeVu0CopyVecXY(Vec4 *dst, const Vec4 *src);
void KeVu0CopyVecXYZ(void *dst, void *src);
void KeVu0ScaleVecXYZ(Vec4 *dst, const Vec4 *src, float scale);
void KeVu0ScaleVecXY(Vec4 *dst, const Vec4 *src, float scale);
void KeVu0AddVecXY(Vec4 *dst, const Vec4 *lhs, const Vec4 *rhs);
void KeVu0SubVecXYZ(Vec4 *dst, const Vec4 *lhs, const Vec4 *rhs);
void KeVu0AddVecXYZ(Vec4 *dst, const Vec4 *lhs, const Vec4 *rhs);
void KeVu0SubVecXY(Vec4 *dst, const Vec4 *lhs, const Vec4 *rhs);
void KeVu0PacAddVecXY(void *dst, const void *pos, const void *offset);
void KeVu0PacVec(void *dst, const void *pos);
void KeVu0NormXY(Vec4 *dst, const Vec4 *src);
int KeVu0RTPersF(Vec4 *dst, const Vec4 *matrix, const Vec4 *src);
void KeVu0PacPers(Vec4 *dst, const Vec4 *src);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284518);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284530);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284548);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284560);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284578);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284590);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002845A8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002845C0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002845D8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284648);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002846B0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002846E0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284760);



float KePowInt(int n, float x)
{
    float r = 1.0f;
    int i;

    for (i = 0; i < n; i++) {
        r *= x;
    }
    return r;
}

float KeVu0Sqrt(float x) {
    union {
        u_long128 q;
        float f[4];
    } v;
    float r;

    v.f[1] = x;
    KE_SQRT_Y(r, &v);
    return r;
}

float KeVu0VecLen(Vec4 *v) {
    union {
        u_long128 q;
        float f[4];
    } o;

    KE_LENGTH_XYZ_TO(&o, v);
    return o.f[0];
}

float KeVu0VecLenXY(Vec4 *v) {
    float r;

    KE_LENGTH_XY(r, v);
    return r;
}

/* NAME guess: length of difference vector (result discarded by this wrapper) */
void KeVu0GetDist(Vec4 *a, Vec4 *b) {
    Vec4 d;

    sceVu0SubVector(&d, a, b);
    KeVu0VecLen(&d);
}

u16 KeIdPoolAlloc(IdPool *pool) {
    u16 head;

    if (pool->head == 0xFFFF) {
        return 0xFFFF;
    }
    head = pool->head;
    pool->head = pool->next[head];
    return head;
}

void KeIdPoolInit(IdPool *pool, u16 *next, u16 count) {
    u16 i;

    pool->next = next;
    pool->head = 0;
    pool->count = count;
    for (i = 1; i < count; i++) {
        *next++ = i;
    }
    *next = 0xFFFF;
}void KeMdl_MkTkClut(u32 startColor, u32 endColor, u32 *colors, float value);
void KeMdl_Draw(ScriptWork *base, s32 shape, ParticleColor16 *rgba, s32 paletteOffset, s32 u, s32 v, u8 options, ParticleModelMatrix *secondMatrix, u16 *colorScale, u32 specular);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002848F0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00284BD0);



/* Builds the GS setup packet of the haze sprite in scratch memory and loads it, with the constants of
 * KeHaze_MkGifPk, into VU0 registers. */
void KeHaze_InitDrawRegs(KeHazeArg *a)
{
    HazeSetup *buf = op_spr_alloc(sizeof(*buf));
    u64 sc;
    u64 ofs;
    s32 x, y;

    buf->setupTag[0] = 0x4000000000000001;
    buf->setupTag[1] = 0xEEEE;
    buf->tex0.data = (a->tex0 & ~(0xFFULL << 26)) | (0xAAULL << 26);
    buf->tex0.reg = GS_REG_TEX0_1;
    if (*(s32 *)&a->offset[3] & 4) { /* DEBT(CAST): read packed flags directly from the fourth VU lane before the TEX0 store. */
        buf->test.data = 0x31001;
    } else {
        buf->test.data = 0x71001;
    }
    buf->test.reg = GS_REG_TEST_1;
    buf->alpha.data = 0x44;
    buf->alpha.reg = GS_REG_ALPHA_1;
    sc = a->scissor;
    buf->clamp.data = 0xA | ((sc & 0x7FF) << 4) | ((((sc >> 16) & 0x7FF) - 1) << 14) | (((sc >> 32) & 0x7FF) << 24)
             | ((((sc >> 48) & 0x7FF) - 1) << 34);
    buf->clamp.reg = GS_REG_CLAMP_1;
    buf->spriteTag[0] = 0x302EC0000000000A;
    buf->spriteTag[1] = 0x412;
    buf->restoreTag[0] = 0x1000000000008001;
    buf->restoreTag[1] = 0xE;
    buf->restoreTest.reg = GS_REG_TEST_1;
    ofs = a->xyoffset;
    {
        KeTestPacket *test = &g_GsEnvTestEntry.test;
        buf->restoreTest.data[0] = test->data[0];
        buf->restoreTest.data[1] = test->data[1];
    }
    y = ((ofs >> 32) & 0xFFFF) - 8;
    x = (ofs & 0xFFFF) - 8;
    buf->origin[0] = x;
    buf->origin[1] = y;
    {
        void *mtx = a->mtx;
        void *tbl = a->tbl;

        KE_HAZE_SETUP(buf, tbl, mtx, a);
    }
    op_spr_free(sizeof(*buf));
}int KeHaze_MkGifPk(KeHazeArg *arg);



typedef struct KeThEv {
    s32 triggerTime;
    ScriptWorkRef source;       /* the path */
    s32 pad0C;
    u16 channels[16];           /* colours and their steps, in 1/128 */
    float length;
    float width;
    float endWidth;             /* share of the width that is left at the last point */
    float inner;
    float narrow;
    float jitter;
    float lerp;
    float speed;
    float baseWeight;
    u16 wobbleDegrees;
    u8 depthMax;
    u8 branchMask;
    u8 blendMode;               /* KE_TH_BLEND_* */
    u8 retractAtEnd;
    u8 keepDirection;           /* do not normalize */
    u8 reversed;
    u8 follow;
} KeThEv;

enum { KE_TH_BLEND_ADD, KE_TH_BLEND_SUBTRACT };

typedef struct KeThWork {
    KeThCp cp;
    u8 pad08[8];
    KeThCfg config;
    u8 pad54[0xC];
    Pool *pool;
    KeThPath *paths;
    float length;
    float speed;
    u16 channels[16];
} KeThWork;

/* The constructors clear the sixteen colour channels as four doublewords. */
typedef struct KeThWorkReset {
    KeThCp cp;
    u8 pad08[8];
    KeThCfg config;
    u8 pad54[0xC];
    Pool *pool;
    KeThPath *paths;
    float length;
    float speed;
    u64 channels[4];
} KeThWorkReset;

void pppKeTh(ScriptWork *base, KeThEv *key, T6_PrEnt *ctx);
void pppKeThDraw(char *base, const KeThEv *key, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00285058);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00285340);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00285808);



void pppKeThCon(ScriptWork *base, T6_PrEnt *ctx)
{
    KeThWorkReset *w = SLOT_WORK(KeThWorkReset, base, ctx, 0);
    KeThCfg *config = &w->config;

    KeThCp_Init((Pair *)&w->cp);
    w->channels[0] = 0;
    w->channels[1] = 0;
    w->channels[2] = 0;
    w->channels[3] = 0;
    w->speed = 0.0f;
    config->width = 0.0f;
    config->lerp = 0.0f;
    config->baseWeight = 0.0f;
}

void pppKeThCon2(ScriptWork *base, T6_PrEnt *ctx)
{
    KeThWorkReset *w = SLOT_WORK(KeThWorkReset, base, ctx, 0);
    KeThCfg *config = &w->config;

    w->channels[0] = 0;
    w->channels[1] = 0;
    w->channels[2] = 0;
    w->channels[3] = 0;
    w->speed = 0.0f;
    config->width = 0.0f;
    config->lerp = 0.0f;
    config->baseWeight = 0.0f;
}void pppKeThDes(void);


typedef struct KeThPathKey {
    int triggerTime;
    float reachRadius;
    float pullRadius;
    float pullWeight;
    ScriptWorkRef source;
} KeThPathKey;

INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002859A8);

void pppKeThPath(ScriptWork *base, KeThPathKey *key, T6_PrEnt *ctx)
{
    KeThPath *w = SLOT_WORK(KeThPath, base, ctx, 0);

    if (base->frameTime == key->triggerTime) {
        w->pullRadius = key->pullRadius;
        w->reachRadius = key->reachRadius;
        w->pullWeight = key->pullWeight;
        w->next = (key->source.classIndex != SCRIPT_CLASS_NONE) ? scriptWorkRef(&key->source) : (void *)&g_KeLensDummy;
        if (w->next == &g_KeLensDummy) {
            w->next = 0;
        }
    }
    if (g_pppUpdatePaused == 0) {
        KeVu0CopyVecXYZ(w, &base->position.vector);
    }
}void pppKeThPathCon(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00285A60);



void pppKeThPathLeaveRadiusCon(ScriptWork *base, T6_PrEnt *ctx)
{
    WkfCw1C *w = SLOT_WORK(WkfCw1C, base, ctx, 0);

    w->fC = 1.0f;
    w->w1C = 0;
}

void pppKeThResCon(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 3);
}

void pppKeThRes8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 8);
}

void pppKeThRes8x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 8);
}

void pppKeThRes8x128Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 128, 8);
}

void pppKeThRes16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 16);
}

void pppKeThRes16x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 16);
}

void pppKeThRes16x64Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 64, 16);
}

void pppKeThRes24Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 24);
}

void pppKeThRes24x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 24);
}

void pppKeThRes32Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 32);
}

void pppKeThRes32x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 32);
}

void pppKeThRes32x32Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 32, 32);
}

void pppKeThRes40Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 40);
}

void pppKeThRes40x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 40);
}

void pppKeThRes48Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 48);
}

void pppKeThRes48x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 48);
}

void pppKeThRes64Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 64);
}

void pppKeThRes64x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 64);
}

void pppKeThRes64x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 64);
}

void pppKeThRes128Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 128);
}

void pppKeThRes128x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 128);
}

void pppKeThRes128x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 128);
}

void pppKeThRes255Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 1, 255);
}

void pppKeThRes255x4Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 4, 255);
}

void pppKeThRes16x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 16);
}

void pppKeThRes16x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 16);
}

void pppKeThRes16x24Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 24, 16);
}

void pppKeThRes24x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 24);
}

void pppKeThRes24x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 24);
}

void pppKeThRes32x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 32);
}

void pppKeThRes32x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 32);
}

void pppKeThRes32x24Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 24, 32);
}

void pppKeThRes40x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 40);
}

void pppKeThRes40x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 40);
}

void pppKeThRes48x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 48);
}

void pppKeThRes48x16Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 16, 48);
}

void pppKeThRes64x8Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThResHd_Init(SLOT_WORK(Pool, base, ctx, 0), 8, 64);
}

void KeThBPTail_Step(ScriptWork *frame, KeThTailKey *key, T6_PrEnt *ctx)
{
    u8 *flag = SLOT_WORK(u8, frame, ctx, 1);
    KeThBP *o;

    if (frame->frameTime == key->frameId) {
        if (key->enable != 0) {
            *flag |= TAIL_EVERY_FRAME;
        } else {
            *flag &= ~TAIL_EVERY_FRAME;
        }
    }
    if (g_pppUpdatePaused != 0) {
        return;
    }
    if (key->tailPosition.classIndex == SCRIPT_CLASS_NONE) {
        return;
    }
    o = *SLOT_WORK(KeThBP *, frame, ctx, 0);
    if (*flag & TAIL_EVERY_FRAME) {
        while (o != 0) {
            if (o->flags & KE_TH_END) {
                T6_PrCls *e = SCRIPT_WORK_CLASS(&key->tailPosition);
                ScriptWork *m;
                if (e != 0) {
                    m = pppCreatePObject(ppvMng, e);
                    if (m == 0) {
                        return;
                    }
                    m->user = frame;
                } else {
                    m = 0;
                }
                KeVu0CopyVecXYZ(SCRIPT_WORK_FIELD(m, &key->tailPosition), o->v[o->tailIdx].pos);
            }
            o = o->next;
        }
    } else {
        while (o != 0) {
            if ((o->flags & KE_TH_END) && !(o->flags & KE_TH_END_SEEN)) {
                T6_PrCls *e = SCRIPT_WORK_CLASS(&key->tailPosition);
                ScriptWork *m;
                if (e != 0) {
                    m = pppCreatePObject(ppvMng, e);
                    if (m == 0) {
                        return;
                    }
                    m->user = frame;
                } else {
                    m = 0;
                }
                KeVu0CopyVecXYZ(SCRIPT_WORK_FIELD(m, &key->tailPosition), o->v[o->tailIdx].pos);
            }
            o = o->next;
        }
    }
}void KeThBPTail_Con(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286120);



void KeThAttr_Step(ScriptWork *frame, KeThAttrKey *delta, T6_PrEnt *ctx)
{
    KeThAttrValues *values;
    KeThWork *trail;
    KeThCfg *config;

    if (g_pppUpdatePaused != 0)
        return;
    trail = SLOT_WORK(KeThWork, frame, ctx, 1);
    config = &trail->config;
    values = &SLOT_WORK(KeThAttrWork, frame, ctx, 0)->delta;
    if (frame->frameTime == delta->frameTime)
    {
        trail->config.depthMax = delta->depthMax;
        values->channels[0] = (u16) (values->channels[0] + delta->channels[0]);
        values->channels[1] = (u16) (values->channels[1] + delta->channels[1]);
        values->values[2] = (float) (values->values[2] + delta->values[2]);
        values->channels[2] = (u16) (values->channels[2] + delta->channels[2]);
        values->values[0] = (float) (values->values[0] + delta->values[0]);
        values->values[1] = (float) (values->values[1] + delta->values[1]);
        values->channels[3] = (u16) (values->channels[3] + delta->channels[3]);
        values->channels[4] = (u16) (values->channels[4] + delta->channels[4]);
        values->channels[5] = (u16) (values->channels[5] + delta->channels[5]);
        values->values[3] = (float) (values->values[3] + delta->values[3]);
        values->channels[6] = (u16) (values->channels[6] + delta->channels[6]);
        values->channels[7] = (u16) (values->channels[7] + delta->channels[7]);
        values->channels[8] = (u16) (values->channels[8] + delta->channels[8]);
        values->channels[9] = (u16) (values->channels[9] + delta->channels[9]);
        values->channels[10] = (u16) (values->channels[10] + delta->channels[10]);
        values->channels[11] = (u16) (values->channels[11] + delta->channels[11]);
        values->channels[12] = (u16) (values->channels[12] + delta->channels[12]);
        values->channels[13] = (u16) (values->channels[13] + delta->channels[13]);
        values->channels[14] = (u16) (values->channels[14] + delta->channels[14]);
        values->channels[15] = (u16) (values->channels[15] + delta->channels[15]);
        if (frame->frameTime == 0)
            return;
    }

    trail->channels[0] = (u16) (trail->channels[0] + values->channels[0]);
    trail->channels[1] = (u16) (trail->channels[1] + values->channels[1]);
    trail->speed = (float) (trail->speed + values->values[2]);
    trail->channels[2] = (u16) (trail->channels[2] + values->channels[2]);
    trail->channels[3] = (u16) (trail->channels[3] + values->channels[3]);
    config->width = (float) (config->width + values->values[0]);
    trail->channels[4] = (u16) (trail->channels[4] + values->channels[4]);
    trail->channels[5] = (u16) (trail->channels[5] + values->channels[5]);
    config->lerp = (float) (config->lerp + values->values[1]);
    trail->channels[6] = (u16) (trail->channels[6] + values->channels[6]);
    config->baseWeight = (float) (config->baseWeight + values->values[3]);
    trail->channels[7] = (u16) (trail->channels[7] + values->channels[7]);
    trail->channels[8] = (u16) (trail->channels[8] + values->channels[8]);
    trail->channels[9] = (u16) (trail->channels[9] + values->channels[9]);
    trail->channels[10] = (u16) (trail->channels[10] + values->channels[10]);
    trail->channels[11] = (u16) (trail->channels[11] + values->channels[11]);
    trail->channels[12] = (u16) (trail->channels[12] + values->channels[12]);
    trail->channels[13] = (u16) (trail->channels[13] + values->channels[13]);
    trail->channels[14] = (u16) (trail->channels[14] + values->channels[14]);
    trail->channels[15] = (u16) (trail->channels[15] + values->channels[15]);
}

void KeThAttr_Con(ScriptWork *base, T6_PrEnt *ctx) {
    KeThAttrWork *w = SLOT_WORK(KeThAttrWork, base, ctx, 0);

    w->reset.valueBits[2] = 0;
    w->reset.valueBits[0] = 0;
    w->reset.valueBits[1] = 0;
    w->reset.valueBits[3] = 0;
    w->reset.channelGroups[0] = 0;
    w->reset.channelGroups[1] = 0;
    w->reset.channelGroups[2] = 0;
    w->reset.channelGroups[3] = 0;
}void KeBornPtPaired_Step(ScriptWork *base, const ParticlePairedPointKey *ev, T6_PrEnt *ctx);
void KeBornPtPaired_Con(ScriptWork *base, T6_PrEnt *ctx);


static inline void spawnPointDirection(ScriptWork *base, const ParticleDirectionKey *ev, const T6_LtPt *point, ScriptWork **out)
{
    T6_PrCls *e = SCRIPT_WORK_CLASS(&ev->position);
    ScriptWork *m;
    char *dir;
    char *at;
    Vec4 v;

    if (e == 0) {
        *out = 0;
    } else {
        m = pppCreatePObject(ppvMng, e);
        *out = m;
        if (m == 0) {
            return;
        }
        m->user = base;
    }
    v.x = point->x;
    v.y = point->y;
    v.z = point->z;
    v.w = 1.0f;
    at = SCRIPT_WORK_FIELD(*out, &ev->position);
    dir = SCRIPT_WORK_FIELD(*out, &ev->direction);
    sceVu0ApplyMatrix(&v, base->matrix, &v);
    KeVu0CopyVecXYZ(at, &v);
    sceVu0SubVector(&v, &v, &base->position.vector);
    sceVu0Normalize(&v, &v);
    sceVu0ScaleVector(&v, &v, ev->scale);
    KeVu0CopyVecXYZ(dir, &v);
}void KeBornPtDir_Spawn(ScriptWork *base, const ParticlePointEvent *event, const T6_LtPt *point, ScriptWork **out);
int KeBornPtDir_Step(ScriptWork *base, const ParticlePointEvent *event, T6_PrEnt *ctx);
void KeBornPtDir_Con(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286448);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286730);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286748);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286870);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286930);



void KeBornPtOri_Spawn(ScriptWork *base, const ParticlePointEvent *event, const T6_LtPt *point, ScriptWork **out)
{
    const ParticleOrientationKey *ev = &event->orientation;
    T6_PrCls *e = SCRIPT_WORK_CLASS(&ev->position);
    ScriptWork *m;
    char *dir;
    char *at;
    Vec4 v;

    if (e == 0) {
        *out = 0;
    } else {
        m = pppCreatePObject(ppvMng, e);
        *out = m;
        if (m == 0) {
            return;
        }
        m->user = base;
    }
    v.x = point->x;
    v.y = point->y;
    v.z = point->z;
    v.w = 1.0f;
    at = SCRIPT_WORK_FIELD(*out, &ev->position);
    dir = SCRIPT_WORK_FIELD(*out, &ev->orientation);
    sceVu0ApplyMatrix(&v, base->matrix, &v);
    KeVu0CopyVecXYZ(at, &v);
    sceVu0SubVector(&v, &v, &base->position.vector);
    sceVu0Normalize(&v, &v);
    KeVu0CopyVecXYZ(dir, &v);
}int KeBornPtOri_Step(ScriptWork *base, const ParticlePointEvent *event, T6_PrEnt *ctx);
void KeBornPtOri_Con(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286A60);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286B20);



void KeBornPtNrm_Spawn(ScriptWork *base, const ParticlePointEvent *event, const T6_LtPt *point, ScriptWork **out)
{
    const ParticleNormalKey *ev = &event->normal;
    T6_PrCls *e = SCRIPT_WORK_CLASS(&ev->position);
    ScriptWork *m;
    char *dir;
    char *at;
    char *norm;
    Vec4 v;

    if (e == 0) {
        *out = 0;
    } else {
        m = pppCreatePObject(ppvMng, e);
        *out = m;
        if (m == 0) {
            return;
        }
        m->user = base;
    }
    v.x = point->x;
    v.y = point->y;
    v.z = point->z;
    v.w = 1.0f;
    at = SCRIPT_WORK_FIELD(*out, &ev->position);
    dir = SCRIPT_WORK_FIELD(*out, &ev->direction);
    norm = SCRIPT_WORK_FIELD(*out, &ev->normal);
    sceVu0ApplyMatrix(&v, base->matrix, &v);
    KeVu0CopyVecXYZ(at, &v);
    sceVu0SubVector(&v, &v, &base->position.vector);
    sceVu0Normalize(&v, &v);
    KeVu0CopyVecXYZ(norm, &v);
    sceVu0ScaleVector(&v, &v, ev->scale);
    KeVu0CopyVecXYZ(dir, &v);
}void KeBornPtNrm_Step(ScriptWork *base, const ParticlePointEvent *event, T6_PrEnt *ctx);
void KeBornPtNrm_Con(ScriptWork *base, T6_PrEnt *ctx);
void KeBornPtDirTimed_Spawn(ScriptWork *base, const ParticlePointEvent *event, const T6_LtPt *point, ScriptWork **out);
void KeBornPtDirTimed_Step(ScriptWork *base, const ParticlePointEvent *event, T6_PrEnt *ctx);
void KeBornPtDirTimed_Con(ScriptWork *base, T6_PrEnt *ctx);


#include "particle_angle.h"

int KeBornPtAtan2(const Vec4 *v, float *out);
void KeBornPtOriTimed_Spawn(ScriptWork *base, const ParticlePointEvent *event, const T6_LtPt *point, ScriptWork **out);


#ifndef FFX_PARTIAL_EE
#include "ffx/yi_image.h"

typedef void (*KeWobbleRotation)(Vec4 *, void *, float);
KeWobbleRotation g_KeThBPWobbleFuncs[3] PAL_DATA("wobble") = {
    (KeWobbleRotation)sceVu0RotMatrixX, (KeWobbleRotation)sceVu0RotMatrixY, (KeWobbleRotation)sceVu0RotMatrixZ
};
#endif

#ifndef FFX_PARTIAL_EE
/* Setup, body and first strip tags. The ST and XYZ2 pair uses register
 * list 0x51. The terminator writes one A+D register. */
KeQw g_KeThGifTagTable[3] PAL_DATA("ke_strip_tags") = {
    { .w = { 1, 0x20000000, 0xEE, 0 } },
    { .w = { 10, 0x20264000, 0x51, 0 } },
    { .w = { 6, 0x2026C000, 0x51, 0 } }
};
u_long128 g_KeThGifEndTag PAL_DATA("ke_end_tag") = U128(000000000000000E, 1000000000000001);

/* The middle two groups of eight colors are exchanged in GS memory.
 * The sequential copy traverses them by deltas, the indexed copy by offset. */
ParticleClutSteps g_KeMdlClutSteps PAL_DATA("ke_clut_steps") = {
    .step = { 1,1,1,1,1,1,1,9,  1,1,1,1,1,1,1,-15,
              1,1,1,1,1,1,1,9,  1,1,1,1,1,1,1,1 }
};
s8 g_KeMdlClutBlockOfs[PARTICLE_CLUT_BLOCK] PAL_DATA("ke_clut_block") = {
    0, 1, 2, 3, 4, 5, 6, 7,           16, 17, 18, 19, 20, 21, 22, 23,
    8, 9, 10, 11, 12, 13, 14, 15,     24, 25, 26, 27, 28, 29, 30, 31
};
#endif

INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286C80);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286FD0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00286FE8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00287110);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002871B0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002871D0);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00287338);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002873D8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_002873F8);
INCLUDE_ASM("build/ee_asm/game/particle/keTrail", func_00287578);
