/* tu_123 0x171ef0-0x174ff8: low; ~yi (config/tu_map.tsv) */
/* The interface of the map renderer to the other modules, all on the one work g_YiRenderWork. It reads the texture
 * and object files of a field or battle map from CD, at once or in the background, and hands their sections to the
 * map, guide map and particle code. The main loop calls it every frame to animate and draw the map. The rest gets and
 * sets fog, colors, matrices, objects and the ripple screen effect for scripts and effects. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/yi_map.h"
#include "ffx/chr_menu_ext.h"
#include "ffx/atel_movie.h"
#include "ffx/assert_funcs.h"
#include "ffx/movie_work.h"
void yiInit(void);
void yiResetObj(void);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00181900);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00181960);



void yiResetTex(void) {
    sceGsSyncPath(0, 0);
    yiRender_resettex(&g_YiRenderWork);
    yiClearLoadedObjTexIds(1);
}

void yiReset(void) {
    yiResetObj();
    yiResetTex();
    Sg_MapSetPtr(0);
}

void *yiLibReadmalloc(char *path)
{
    int fd;
    int size;
    void *buf;

    fd = sceOpen(path, 1);
    if (fd < 0) {
        return 0;
    }
    size = sceLseek(fd, 0, 2);
    sceLseek(fd, 0, 0);
    buf = yiMalloc(size);
    sceRead(fd, buf, size);
    sceClose(fd);
    return buf;
}

int yiLibFilesize(char *path)
{
    int fd;
    int size;

    fd = sceOpen(path, 1);
    if (fd < 0) {
        return 0;
    }
    size = sceLseek(fd, 0, 2);
    sceClose(fd);
    return size;
}void *yiReadFileToWorkBuf(char *path);


extern char g_YiMapTxaPathFmt[];
extern char g_YiMapVpaPathFmt[];
void yiSplitPath(char *path, char *dir, char *name, char *ext);

void yiMapSetup(char *vpa, char *txa);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00181BF8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00181CA8);



void *yiMapGetSection(YiMapHeader *p, int section)
{
    u8 magic[4];
    int i;
    int ofs;

    magic[0] = 'M';
    magic[1] = 'A';
    magic[2] = 'P';
    magic[3] = '1';
    for (i = 0; i < 4; i++) {
        if (p->magic[i] != magic[i]) {
            return 0;
        }
    }
    ofs = p->ofs[section];
    if (ofs == 0) {
        return 0;
    }
    return (u8 *)p + ofs;
}

int yiMapGetSectionSize(YiMapHeader *hdr, int n, int total)
{
    int i;
    int *p;

    if (hdr->ofs[n] == 0) {
        return 0;
    }
    i = n + 1;
    p = hdr->ofs;
    if (i < YI_MAP_SECTIONS) {
        __asm__("" : "+r"(p)); /* DEBT(ORDER): keep the offset table base live across the scan. */
        do {
            if (*(int *)((i << 2) + (u8 *)p) != 0) {
                return p[i] - *(int *)((n << 2) + (u8 *)p);
            }
            i++;
            __asm__("" : "+r"(i)); /* DEBT(ORDER): increment the index before testing the section limit. */
        } while (i < YI_MAP_SECTIONS);
    } else {
        __asm__(""); /* DEBT(ORDER): keep the last-section path using the same table base. */
    }
    return total - *(int *)((n << 2) + (u8 *)p);
}void *yiReadPackedFileToWorkBuf(u32 group, int idx);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00181ED8);



void yiCdQueryFileSize(int group, int file)
{
    CdReadArgs unused; /* DEBT(PADDING): the frame has 0x20 unused bytes, the size of the req in yiCdReadFileAlloc below */
    SysVt *vt = GetCD();

    vt->selectGroup(group);
    vt->fileSize(file);
}

YiMapHeader *yiCdReadFileAlloc(int group, int file)
{
    CdReadArgs req HOST_ONLY(= { 0 }); /* No completion handler consumes the uninitialized caller words. */
    SysVt *vt = GetCD();
    int size;
    void *buf;

    vt->selectGroup(group);
    size = vt->fileSize(file);
    if (size == 0) {
        return 0;
    }
    buf = yiMalloc64(size);
    vt->readFile(file, buf, 0, &req);
    vt->sync(0);
    return buf;
}int yiMapReadMaster(int texGroup, int texFile, int objGroup, int objFile, int unused);
void yiObjReadCallback(CdReadRequest *req);
void yiTexReadCallback(CdReadRequest *req);
int yiObjReadNB(int group, int map, int jumpMapId);
int yiTexReadNB(int group, int map);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182048);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182330);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001825E8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001826B0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001827D8);



int yiFieldTexReadNB(int map) {
    return yiTexReadNB(0x13, map);
}

int yiBattleTexReadNB(int map) {
    return yiTexReadNB(0x1A, map);
}int yiFieldObjReadNB(int map, int jumpMapId);
int yiBattleObjReadNB(int map, int jumpMapId);
int yiFieldMapRead(int map, int unused);
int yiBattleMapRead(int map, int unused);
void yiFieldMapReadNB(int map, int jumpMapId);
void yiBattleMapReadNB(int map, int jumpMapId);
void yiAnimMain(void);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182928);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182968);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001829B8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182A00);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182A48);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182AA0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182AF8);



void yiGui_setfogparam(void) {
    func_202F848(5, 5, 0xA0, 0x60, 0xE, yiGui_setfogparam_proc);
}int yiGetLoadedMapIndex(void);
int yiScreff_entryIfEnabled(void);
int yiScreff_enable(void);
int yiScreff_disable(void);
int yiScreff_setWave(float phaseSpeed, float frequency, float amplitude, int alpha);
int yiScreff_setColor(int r, int g, int b);
void yiScreff_setFadeLine(int a, float height, float y);
void yiScreff_initParam(void);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182B28);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182B40);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182B88);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182BC8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182BF8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182C20);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182C40);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182C78);



void yiDisp(void) {
    yiGetLightInfo();
    yiRender_draw(&g_YiRenderWork, 0);
}void yiDisp2(void);
void yiCallFieldParticle(void);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182CB0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182CC0);



void yiTerm(void) {
    Yn_BgEnd();
    yiRender_term(&g_YiRenderWork);
}void yiSetScreenMatrix(float *screen);
void yiSetCameraMatrix(float *camera);
void yiSetScaleFactor(float *scale);
void yiSetOverrideMatrix(float *screen, float *camera);
void yiGetBackColor(int *color);
void yiSetBackColor(const int *rgba);
void func_00173688(void);
int yiGetMapFlags(void);
int yiGetMapFlags2(void);
void yiSetDrawMask(int mask);
int yiGetDrawMask(void);
void yiSetColorScale(void *scale);
void yiGetColorScale(void *scale);
void yiSetColorOffset(int *color);
void yiGetColorOffsetInt(int *color);
void yiSetColorShift(void *shift);
void yiGetColorShift(void *shift);
void yiGetFogParam(float *x, float *y, float *z);
void yiGetFogColor(int *color);
void yiSetFogParam(float x, float y, float z);
void yiGetFogCoef(void *coef);
void yiSetFogColor(int *rgba);
void yiRenderEnable(int flags);
void yiRenderDisable(int flags);
int yiGetRenderStatus(void);
int yiGetnDObj(void);
int yiGetDObjGroup(u32 i);
int yiCheckDObj(u32 i);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182D30);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182DA8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182E58);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182E88);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00182F60);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183090);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001830C8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001830D0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183100);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183130);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183148);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183160);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183170);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183180);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001831E8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183248);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183258);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183268);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001832C8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183410);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183468);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183478);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001834B0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001834D0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001834F8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183510);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183530);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183570);



int yiDObjToOMD(sptr buffer, int index) {
    return yiPacketConvToOMD(&g_YiRenderWork, (void *)buffer, index);
}

int yiRectToOMD(void *buf, int size, void *aux, int flags, void *matrix, float *min, float *max, int debug)
{
    if (!FFXIsDebug()) {
        debug = 0;
    }
    return yiOmd_BuildInBounds(&g_YiRenderWork, buf, size, aux, flags, matrix, min, max, debug);
}

void yiRectToOMD_old(void *buf, int size, void *aux, int flags, void *matrix, float *min, float *max)
{
    yiOmd_BuildInBounds(&g_YiRenderWork, buf, size, aux, flags, matrix, min, max, FFXIsDebug() != 0);
}

int yiRectToOMD_maketex(struct YiMesh1854D8 *mesh, float *min, float *max, int height, u64 frame, u64 scissor, float scale) {
    return yiPacketConvToOMD_DRAWACC(&g_YiRenderWork, mesh, min, max, height, frame, scissor, scale);
}

int yiRectToOMD_maketex_old(struct YiMesh1854D8 *mesh, float *min, float *max, u64 frame, u64 scissor, float scale) {
    return yiPacketConvToOMD_DRAWACC(&g_YiRenderWork, mesh, min, max, 0x100, frame, scissor, scale);
}

typedef struct YiVec4 {
    float v[4];
} YiVec4;

void sceVu0RotMatrixX(void *d, void *a, float r);
void sceVu0RotMatrixY(void *d, void *a, float r);
void sceVu0RotMatrixZ(void *d, void *a, float r);

void yiSetRotTransDObj(u32 i, YiVec4 *a, YiVec4 *b);
void yiSetRotTransGroup(int id, YiVec4 *a, YiVec4 *b);
void yiAddRotTransDObj(u32 i, float *addRotation, float *addTranslation);
void yiAddRotTransGroup(int group, float *addRotation, float *addTranslation);
int yiGetMatrixDObj(u32 i, Blk64 *out);
int yiGetMatrixGroup(int id, Blk64 *out);
int yiSetMatrixDObj(u32 i, Blk64 *in);
int yiSetMatrixGroup(int id, Blk64 *in);
int yiGetLastGSaddr(void);
void yiGetBattleCenter(float *center);
void yiSetBattleCenter(void *input);
void yiSetCameraMulMatrix(YiMatrix *p);
void yiGetCameraMulMatrix(YiMatrix *p);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001837A8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001838C8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183A30);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183B40);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183BF8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183C88);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183D30);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183DB8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183E60);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183EE0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00183F88);
INCLUDE_RODATA("build/ee_asm/game/yi/yiMap/rodata", jtbl_00489380);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184090);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001840F8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184158);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001841A8);



int yiAttachAnimDObj(int dobj, int anim, int loop) {
    return yiKeyFrame_attachDObj(&g_YiRenderWork, dobj, anim, loop);
}

void yiDisposeAnimDObj(int dobj, int anim) {
    if (anim < 0) {
        EE_PROTO(int (*)(void *, int, int), yiAnimDetachAll)(&g_YiRenderWork, dobj, anim); /* dobj plain call at the end becomes dobj jump */
    } else {
        EE_PROTO(int (*)(void *, int, int), yiAnimDetach)(&g_YiRenderWork, dobj, anim); /* dobj plain call at the end becomes dobj jump */
    }
}u32 yiGetDObjStatus(u32 i);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184278);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001842C0);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184310);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184368);



void yiAttachChrDObj(int dobj, sptr chr, int element) {
    yiKeyFrame_attachChrDObj(&g_YiRenderWork, dobj, chr, element);
}void yiSetMIMeParamDObj(u32 i, float *offset);
void yiTexSwapSetFrame(u32 i, u32 frame);
void yiLoadFieldParticle(char *bin, char *pdt);
void yiLoadFieldParticleNo(int map);
void yiLoadBattleFieldParticleNo(int map);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001843E8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184428);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184488);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184560);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001845C0);



void yiClearLoadedObjTexIds(int which)
{
    switch (which) {
    case 0:
        g_YiLoadedObjGroup = -1;
        g_YiLoadedObjFile = -1;
        g_YiLoadedTexGroup = -1;
        g_YiLoadedTexFile = -1;
        break;
    case 1:
        g_YiLoadedTexGroup = -1;
        g_YiLoadedTexFile = -1;
        break;
    case 2:
        g_YiLoadedObjGroup = -1;
        g_YiLoadedObjFile = -1;
        break;
    }
}void yiSetPreBgPage(int page);
void yiSetIDPage(int page);
void yiGetLightInfo(void);
void yiPushRenderState(void);
void yiPopRenderState(void);


INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_001846A8);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184710);
INCLUDE_ASM("build/ee_asm/game/yi/yiMap", func_00184760);
