/* tu_150 0x1944c0-0x194f80: medium; rcbgMain (config/tu_map.tsv) */
/* Main file of the map background module (rcbg). It creates and frees the main work with the guide map, runs and
 * draws the current scene each frame, and reads the chunks of the background data into scenes, layers, models and
 * textures. It also adds the field particle object of the current map and lets other code add, find and delete scene
 * objects. The Yn_ functions in ynBg.c start it, load the data and run it each frame. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/battle_fx_ext.h"

/* Keep these indices in the order of g_rcbgChunkTags. */
enum RcbgChunkId {
    RCBG_YNDT, RCBG_YNPR, RCBG_YNSC, RCBG_YNTX, RCBG_YNTM,
    RCBG_YNSM, RCBG_YNST, RCBG_YNSP, RCBG_YNTT, RCBG_YNSE,
    RCBG_YNFT, RCBG_YNGM, RCBG_YNED
};

void rcbgTrxTexLoad(RcbgTrxTex *o, RcdtParse *r);
void rcbgInit(void);
void rcbgFini(void);
void rcbgProc(void);
void rcbgDraw(void);
void rcbgDrawLayerChadist(void);


void Yn_BattleCaptureNum(void) {
    int battleNum;

    if (g_pMainWork->battleNum == 0) {
        battleNum = MsBattleGetNum();
        if (battleNum != 0) {
            g_pMainWork->battleNum = battleNum;
            g_pMainWork->fpAdded = 0;
        }
    }
}

void rcbgPreAddFpObjects(void) {
    if (g_pMainWork == 0 || g_pMainWork->core == 0) {
        rcbgPreDummyInit();
    }
    if (FFXIsDebug() && FFXIsPC() && g_pMainWork->fpAdded == 0) {
        rcbgFpSaveSub();
    }
    rcbgPreAddFp(rcbgPreGetMapNo());
    g_pMainWork->fpAdded = 1;
}int rcbgPreGetMapNo(void);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgMain", func_001A39A8);



void rcbgPreAddFp(int mapNo) {
    switch (mapNo) {
    case 565:
    case 566:
        rcbgPreAddObject(rcbgFPm565New());
        break;
    case 97:
        rcbgPreAddObject(rcbgFPm097New());
        break;
    case 173:
        rcbgPreAddObject(rcbgFPm173New());
        break;
    }
}void rcbgPreAddObject(void *object);


extern int rcbgSceneCountObjects(RcbgScene *scene, int id);

int Yn_SceneCountObjects(int id);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgMain", func_001A3A80);



void *Yn_SceneGetObject(int id, int index) {
    RcbgPre *core;
    void *object;
    RcbgScene *scene;

    core = RCBG_PRE();
    object = 0;
    if (core != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            object = rcbgSceneGetObject(scene, id, index);
        }
    }
    return object;
}RcbgObject *Yn_SceneFindObject(int id, int index);
void rcbgDelObject(void *object);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgMain", func_001A3BB0);



void rcbgDelObjects(int id) {
    RcbgPre *core;
    RcbgScene *scene;

    core = RCBG_PRE();
    if (core != 0) {
        scene = RCBG_SCENE();
        if (scene != 0) {
            rcbgSceneDelObjects(RCBG_SCENE(), id);
        }
    }
}void rcbgLoadBin(YnChunk *chunk);
char *rcbgChunkTag(int id);
int rcbgChkId(char *tag);


#ifndef FFX_PARTIAL_EE
/* rcbgChkId returns the index of the first matching four-character tag.
 * The strings themselves belong to the background loader's .rodata. */
extern char g_RcbgTagYNDT[], g_RcbgTagYNPR[], g_RcbgTagYNSC[], g_RcbgTagYNTX[];
extern char g_RcbgTagYNTM[], g_RcbgTagYNSM[], g_RcbgTagYNST[], g_RcbgTagYNSP[];
extern char g_RcbgTagYNTT[], g_RcbgTagYNSE[], g_RcbgTagYNFT[], g_RcbgTagYNGM[], g_RcbgTagYNED[];

char *g_rcbgChunkTags[] PAL_DATA("rcbg_chunk_tags") = {
    g_RcbgTagYNDT, g_RcbgTagYNPR, g_RcbgTagYNSC, g_RcbgTagYNTX,
    g_RcbgTagYNTM, g_RcbgTagYNSM, g_RcbgTagYNST, g_RcbgTagYNSP,
    g_RcbgTagYNTT, g_RcbgTagYNSE, g_RcbgTagYNFT, g_RcbgTagYNGM, g_RcbgTagYNED,
    0,
};
#endif

INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgMain", func_001A3D20);
INCLUDE_RODATA("build/ee_asm/game/rc/bg/rcbgMain/rodata", jtbl_0048A9C0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgMain", func_001A3FA8);
