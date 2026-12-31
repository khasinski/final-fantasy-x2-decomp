/* tu_161 0x19bad8-0x19cfe0: low; ~Yn (config/tu_map.tsv) */
/* Entry points of the rcbg background module for the rest of the game; without its main work they do nothing. The
 * main loop in sg_main.c calls them to update and draw the scene. Event script commands in yi/ use them for the
 * layers (show, size, scale, alpha, frame animation) and for scrolling, tilting or shaking the whole picture. The
 * last part controls the guide map in the same way. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/battle_fx_ext.h"

void Yn_BgInit(void);
void Yn_BgEnd(void);


void Yn_PreBgSetData(void *data)
{
    if (g_pMainWork != 0) {
        if (data != 0) {
            rcbgLoadBin(data);
            rcbgPreSetSceneNo(0);
        }
    }
}void Yn_FieldProc(void);
void Yn_DrawScene(void);
void Yn_SetChadist(void);
void Yn_SetChadistEnable(int on);
void Yn_PreBgChangeStage(int stage);
int func_0019BBF0(void);
void func_0019BBF8(void);
void func_0019BC00(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AABD8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AABF8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAC18);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAC38);



int Yn_MapPartCount(void)
{
    RcbgScene *scene;
    int n;

    n = 0;
    if (g_pMainWork != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            n = scene->count;
        }
    }
    return n;
}void Yn_PreBgLayerDispOn(int idx);
void Yn_PreBgLayerDispOff(int idx);
void Yn_MapPartSetOffset(int idx, int x, int y);
int Yn_MapPartGetOffsetX(int idx);
int Yn_MapPartGetOffsetY(int idx);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AACD0);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAD40);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AADA8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAE20);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAE88);



void Yn_MapPartSetDepth(int idx, float depth)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->depth[0] = depth;
    }
}float Yn_MapPartGetDepth(int idx);
void Yn_MapPartSetUv(int idx, int u, int v);
int Yn_MapPartGetU(int idx);
int Yn_MapPartGetV(int idx);
void Yn_MapPartSetSize(int idx, int width, int height);
int Yn_MapPartGetWidth(int idx);
int Yn_MapPartGetHeight(int idx);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAF58);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AAFB8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB030);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB098);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB100);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB178);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB1E0);



void Yn_MapPartSetAlpha(int idx, int alpha)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->alpha = alpha;
    }
}

int Yn_MapPartGetAlpha(int idx)
{
    RcbgLayer *layer;
    int ret;
    int count;

    count = Yn_MapPartCount();
    ret = 0;
    if (idx < count) {
        layer = RCBG_SCENE()->layers + idx;
        ret = layer->alpha;
    }
    return ret;
}int Yn_MapPartAnimeGetCount(int idx);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB318);



void Yn_MapPartAnimeSetFrame(int idx, int frame)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->anim.cur = frame;
    }
}void Yn_MapPartAnimeFlag0On(int idx);
void Yn_MapPartAnimeFlag0Off(int idx);
void Yn_MapPartAnimeOn(int idx);
void Yn_MapPartAnimeOff(int idx);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB3E8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB450);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB4C0);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB528);



void Yn_MapPartAnimeSetMode(int idx, u32 mode)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->anim.flags = (layer->anim.flags & 0xFFFFF0FF) | mode;
    }
}

void Yn_PreBgSetScrOffset(float x, float y) {
    RcbgScene *scene;

    if (g_pMainWork != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            scene->offsetX = x;
            scene->offsetY = y;
            rcbgSceneSetMatrix(scene);
        }
    }
}float Yn_PreBgGetScrOffsetX(void);
float Yn_PreBgGetScrOffsetY(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB658);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB690);



void Yn_SceneShakeStart(int mode, float speed, int frames, int amount, int random)
{
    RcbgScene *scene;

    if (g_pMainWork != 0) {
        scene = RCBG_SCENE();
        scene->shakeMode = mode;
        scene->shakeSpeed = speed;
        scene->shakeFrames = frames;
        scene->shakeAmount = amount;
        scene->shakeRandom = random;
        scene->shakePhase = 0;
        scene->shakeFrame = 0;
    }
}void Yn_SceneShakeStop(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB710);



void Yn_PreBgSetScrBank(float roll)
{
    RcbgScene *scene;

    if (g_pMainWork != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            scene->roll = roll;
            rcbgSceneSetMatrix(scene);
        }
    }
}float Yn_PreBgGetScrBank(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB778);



void Yn_SceneRollStart(int mode, float speed, int frames, float amount)
{
    RcbgScene *scene;

    if (g_pMainWork != 0) {
        scene = RCBG_SCENE();
        scene->rollMode = mode;
        scene->rollSpeed = speed;
        scene->rollFrames = frames;
        scene->rollAmount = amount;
        scene->rollPhase = 0;
        scene->rollFrame = 0;
    }
}void Yn_SceneRollStop(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001AB7F0);



void YnMapChain_setBit0(void)
{
    RcbgScene *scene;

    if (g_pMainWork != 0) {
        scene = g_pMainWork->core ? g_pMainWork->core->pool : 0;
        if (scene != 0) {
            scene->flags |= 1;
        }
    }
}

void YnMapChain_clearBit0(void)
{
    RcbgScene *scene;

    if (g_pMainWork != 0)
    {
                scene = RCBG_SCENE();
        if (scene != 0)
        {
            scene->flags &= ~1U;
        }
    }
}

void Yn_MapPartAnimeSetRate(int idx, int val)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->anim.speed = val;
    }
}

void Yn_MapPartAnimeSetLastFrame(int idx)
{
    RcbgLayer *layer;
    R2Anim *sub;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        sub = &layer->anim;
        sub->cur = (u16)sub->n - 1;
    }
}

void Yn_MapPartSetScale(int idx, float x, float y)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        if (x != 0) {
            layer->scaleX = x;
        }
        if (y != 0) {
            layer->scaleY = y;
        }
        layer->scaleFrame = 0;
        layer->scaleFrames = 0;
    }
}

void Yn_MapPartScaleTo(int idx, float x, float y, int frames)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        if (x != 0) {
            layer->scaleToX = x;
            layer->scaleFromX = layer->scaleX;
        } else {
            layer->scaleFromX = layer->scaleToX = layer->scaleX;
        }
        if (y != 0) {
            layer->scaleToY = y;
            layer->scaleFromY = layer->scaleY;
        } else {
            layer->scaleFromY = layer->scaleToY = layer->scaleY;
        }
        layer->scaleFrames = frames;
        layer->scaleFrame = 0;
    }
}float Yn_MapPartGetScaleX(int idx);
float Yn_MapPartGetScaleY(int idx);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABAF0);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABB50);



void Yn_MapPartSetPos(int idx, float x, float y)
{
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        layer = RCBG_SCENE()->layers + idx;
        layer->centerX = x;
        layer->centerY = y;
        layer->moveFrame = 0;
        layer->moveFrames = 0;
    }
}

void Yn_MapPartMoveTo(int idx, float x, float y, int frames)
{
    RcbgScene *scene;
    RcbgLayer *layer;

    if (idx < Yn_MapPartCount()) {
        scene = RCBG_SCENE();
        layer = scene->layers + idx;
        layer->moveFromX = layer->centerX;
        layer->moveToX = x;
        layer->moveFromY = layer->centerY;
        layer->moveToY = y;
        layer->moveFrames = frames;
        layer->moveFrame = 0;
    }
}float Yn_MapPartGetPosX(int idx);
float Yn_MapPartGetPosY(int idx);
void Yn_GuideMapSetupStub(void);
void Yn_GuideMapRemoveStub(void);
void Yn_GuideMapProc(void);
void Yn_GuideMapProcEx(int a);
void Yn_GuideMapSetData(void *data);
void Yn_GuideMapSetMode(int mode);
void Yn_GuideMapSetSize(int size);
void Yn_GuideMapSetPos(int x, int y);
void Yn_GuideMapSetFlag3(int on);
void Yn_GuideMapSetDispProg(int on);
void Yn_GuideMapSetFlags(int flags);
void Yn_GuideMapClearFlags(int flags);
void Yn_GuideMapSetLimit(float height);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABCD0);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABD30);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABD90);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABD98);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABE00);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABE08);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABE38);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABE68);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABEC8);
INCLUDE_ASM("build/ee_asm/game/rc/ynBg", func_001ABF58);



float Yn_GuideMapGetLimit(void)
{
    float ret;

    ret = 0;
    if (g_pMainWork != 0 && g_pMainWork->guide != 0) {
        ret = rcbgGuideGetLimit(g_pMainWork->guide);
    }
    return ret;
}

void Yn_GuideMapSetMapNo(s32 mapNo) {
    RcbgScene *scene;

    if ((g_pMainWork != 0) && (g_pMainWork->guide != 0)) {
        scene = RCBG_SCENE();
        if ((scene != 0) && (mapNo >= 0) && (mapNo < scene->numItems)) {
            scene->curItem = (s16) mapNo;
            rcbgGuideSetModelFromIdMap(g_pMainWork->guide, scene->items[mapNo]);
        }
    }
}

int Yn_GuideMapGetMapNo(void)
{
    RcbgScene *scene;
    int n;

    n = -1;
    if (g_pMainWork != 0 && g_pMainWork->guide != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            n = scene->curItem;
        }
    }
    return n;
}void Yn_FpSetData(void *data);

