/* tu_157 0x198f10-0x199e00: medium; rcbgScene (config/tu_map.tsv) */
/* One scene of the pre-rendered background: a list of picture layers, a list of objects with their own update and
 * draw functions, and the fixed camera. Called every frame through rcbgMain.c. It draws the layers in order of depth,
 * some only after the 3D scene, and an extra pass, switched on by the map script, draws only the layers not nearer
 * than the player. It also shakes the screen offset, rocks the camera tilt and sets the camera matrices. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
#include "ffx/rc_bg_ext.h"

void rcbgPreProc(void);
void rcbgPreDraw(void);
void rcbgPreDrawLayerChadist(void);
void rcbgPreSetSceneNo(int i);


void rcbgSceneInit(RcbgScene *o) {
    memset(o, 0, 0x120);
    o->flags = 1;
    o->worldScale = 10.0f;
}void rcbgSceneFini(RcbgScene *p);
void rcbgSceneAddObject(RcbgScene *p, RcbgObject *o);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgScene", func_001A8110);



int rcbgSceneCountObjects(RcbgScene *p, int key) {
    int i;
    int n = 0;

    for (i = 0; i < p->nobj; i++) {
        if (p->objs[i]->id == key) {
            n++;
        }
    }
    return n;
}

RcbgObject *rcbgSceneGetObject(RcbgScene *p, int id, int n) {
    int cnt;
    int i;
    RcbgObject *found;

    cnt = 0;
    found = 0;
    for (i = 0; i < p->nobj; i++) {
        if (p->objs[i]->id == id) {
            if (cnt == n) {
                found = p->objs[i];
                break;
            }
            cnt++;
        }
    }
    return found;
}void rcbgSceneDelObject(RcbgScene *p, RcbgObject *o);
void rcbgSceneDelObjects(RcbgScene *p, int id);
void rcbgSceneProc(RcbgScene *p);
void rcbgSceneDrawLayerChadist(RcbgScene *p);
void rcbgSceneDraw(RcbgScene *p);
void rcbgSceneProcLayer(RcbgScene *p);
void rcbgSceneDrawLayer(RcbgScene *p);
void rcbgSceneDrawLayerAfterOt3d(void *pool, void *unused);


extern Blk64 g_RcbgSceneLayerGsRegsInit;
void rcPacketDataSetAdr(sptr *p, sptr v);
void rcbgLayerDraw(RcbgLayer *, int);
void rcbgRestoreReg(void);

enum { LAYER_LATE = 0x40, LAYER_DRAWN = 0x8000 };

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgScene", func_001A8390);

/* Draws the layers from the farthest to the nearest. lateOnly: those with LAYER_LATE, else the others. farOnly: also
 * leaves out the layers in front of the split depth. */
void rcbgSceneDrawLayerSorted(RcbgScene *scene, int lateOnly, int farOnly)
{
    Blk64 tag = g_RcbgSceneLayerGsRegsInit;
    int i;
    int j;
    RcbgLayer *layer;

    if (lateOnly != 0 || farOnly != 0) {
        rcPacketDataSetAdr((sptr *)&scene->packetBase, (sptr)RCBG_PRE()->packetBuffer);
    }
    if (scene->count == 0) {
        return;
    }
    if ((scene->flags & 1) == 0) {
        return;
    }
    if (farOnly != 0 && scene->splitDepth == 0.0f) {
        return;
    }
    ((u64 *)&tag)[0] = 0x60ULL;
    ((u64 *)&tag)[2] = 0x5000FULL;
    ((u64 *)&tag)[4] = 0x8000008080ULL;
    rcbgSetReg((void *)&tag);
    layer = scene->layers;
    for (i = 0; i < scene->count; i++, layer++) {
        layer->flags &= ~LAYER_DRAWN;
    }
    for (i = 0; i < scene->count; i++) {
        int best = -1;
        float bestZ = -1.0f;
        RcbgLayer *layers = scene->layers;

        layer = layers;
        for (j = 0; j < scene->count; j++, layer++) {
            if ((layer->flags & LAYER_DRAWN) == 0 && layer->depth[0] > bestZ) {
                bestZ = layer->depth[0];
                best = j;
            }
        }
        if (best == -1) {
            break;
        }
        {
            int doDraw;
            int mode;

            layer = &layers[best];
            if (farOnly != 0) {
                if (scene->splitDepth > layer->depth[0]) {
                    mode = 0;
                    doDraw = 0;
                } else {
                    doDraw = !(((s32)layer->flags >> 6) & 1);
                    mode = (s32)layer->flags >> 4;
                    mode &= 1;
                }
            } else if (lateOnly != 0) {
                mode = 0;
                doDraw = (s32)layer->flags >> 6;
                doDraw &= 1;
            } else {
                doDraw = !(((s32)layer->flags >> 6) & 1);
                mode = (s32)layer->flags >> 4;
                mode &= 1;
            }
            if (doDraw != 0) {
                rcbgLayerDraw(layer, mode);
            }
            layer->flags |= LAYER_DRAWN;
        }
    }
    rcbgRestoreReg();
    {
        RcbgPre *core = RCBG_PRE();
        s32 diff = (sptr)scene->packetCursor - (sptr)scene->packetBase;
        if (core->packetPeak < diff) {
            core->packetPeak = diff;
        }
    }
}

int rcbgSceneForceChadistStub(void);

void rcbgSceneSetChadist(RcbgScene *p)
{
    float v[4];
    Chr *chr;
    RcbgPre *core;

    if (p->farPassOn != 0 || rcbgSceneForceChadistStub() != 0) {
        chr = Sg_GetPlayer();
        if (chr != 0) {
            Ch_GetPos(chr, &v[0], &v[1], &v[2]);
            v[3] = 1.0f;
            sceVu0ApplyMatrix(v, ms_camera_matrix, v);
            p->splitDepth = (v[2] / v[3]) * 0.1f;
        } else {
            p->splitDepth = 98.0f;
        }
    } else {
        p->splitDepth = 0.0f;
    }
    core = RCBG_PRE();
    core->packetPeak = 0;
}int rcbgSceneForceChadistStub(void);


float rcbgSetProjectionMatrixSub(void *out, int unused, float fov, float *out_f, float ox, float oy);
void rcbgSetClipMatrix(float a, float b, float c, float d, float e);
void rcbgSetViewMatrix(float *out, float *eye, float *tgt, float *up, float ang);

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgScene", func_001A8A38);

void rcbgSceneShakeUpdate(RcbgScene *pool)
{
    float s;
    float f;
    int odd;

    if (pool->shakeMode != 0) {
        odd = pool->shakeMode & 1;
        s = eff_sin_t[(((u32)(int)(pool->shakePhase * 65536.0f / 6.2831855f) + 0x4000) >> 4) & 0xFFF];
        switch ((pool->shakeMode - 1) / 2) {
        case 0:
            break;
        case 1:
            if (pool->shakeFrames > 0) {
                s *= (float)(pool->shakeFrames - pool->shakeFrame) / (float)pool->shakeFrames;
            }
            break;
        }
        if (pool->shakeRandom > 0) {
            f = (float)(pool->shakeAmount + rand() % pool->shakeRandom);
        } else {
            f = (float)pool->shakeAmount;
        }
        if (odd != 0) {
            pool->offsetX = s * f;
        } else {
            pool->offsetY = s * f;
        }
        pool->shakePhase += pool->shakeSpeed;
        pool->shakeFrame++;
        if (pool->shakeFrames > 0 && pool->shakeFrame >= pool->shakeFrames) {
            rcbgSceneShakeStop(pool);
        }
        rcbgSceneSetMatrix(pool);
    }
}void rcbgSceneShakeStop(RcbgScene *pool);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgScene", func_001A8BC8);



void rcbgSceneRollUpdate(RcbgScene *pool)
{
    float s;

    if (pool->rollMode != 0) {
        s = eff_sin_t[((u32)(int)(pool->rollPhase * 65536.0f / 6.2831855f) >> 4) & 0xFFF];
        switch (pool->rollMode) {
        case 1:
            break;
        case 2:
            if (pool->rollFrames > 0) {
                s *= (float)(pool->rollFrames - pool->rollFrame) / (float)pool->rollFrames;
            }
            break;
        }
        pool->roll = s * pool->rollAmount;
        pool->rollPhase += pool->rollSpeed;
        pool->rollFrame++;
        if (pool->rollFrames > 0 && pool->rollFrame >= pool->rollFrames) {
            rcbgSceneRollStop(pool);
        }
        rcbgSceneSetMatrix(pool);
    }
}void rcbgSceneRollStop(RcbgScene *pool);
void rcbgSceneSetPal(RcbgScene *pool);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgScene", func_001A8CE8);



void rcbgSceneSetMatrix(RcbgScene *pool)
{
    float m0[16];
    float m1[16];
    float fov;
    Chr *chr;
    MsScreen *scr = ms_screen;

    if (pool->fov != 0.0f) {
        chr = Sg_GetPlayer();
        if (chr != 0) {
            Ch_SetClipZ(chr, 1000.0f);
        }
        pool->projScaleX = rcbgSetProjectionMatrixSub(m0, 1, pool->fov, &fov, pool->offsetX, pool->offsetY + (float)pool->baseOffsetY);
        pool->projScaleY = pool->projScaleX * (7.0f / 6.0f);
        rcbgSetClipMatrix(512.0f / pool->projScaleX, 416.0f / pool->projScaleY, scr->screenDepth, scr->nearPlane, scr->farPlane);
        rcbgSetViewMatrix(m1, pool->eye, pool->target, pool->up, pool->roll);
        fov += 256.0f;
        MsSetCameraMatrix(fov, 1, m0, m1, pool->target, pool->eye);
    }
}
