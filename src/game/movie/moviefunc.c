/* tu_101 0x157798-0x15a560: low; ~movie (config/tu_map.tsv) */
/* Control of movie playback. It starts a movie by number, by file name or from memory, and handles the end, the stop
 * and the release of its work area. One update per frame, called from the main loop, runs the playback task; a second
 * call draws the picture of a movie decoded in memory. The numbered native functions are the movie commands of the
 * event scripts: start, wait, frame number, close and sound mode. */
#include "ffx/source_lines.h"
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/dma_channel.h"
#include "ffx/op_pad.h"
#include "ffx/atel_rumble.h"
#include "ffx/chr_menu_ext.h"
#include "ffx/atel_movie.h"
#include "ffx/chr_atel_ext.h"
#include "ffx/assert_funcs.h"
#include "ffx/yi_map.h"
#include "ffx/cd_hdd_install.h"
#include "ffx/movie_work.h"
u8 *MovieGetBuildDateString(void);
void movie_err(void *expression, void *file, int line);


void *MovieWorkAlloc(void)
{
    return op_spr_alloc(sizeof(MovWork));
}void MovieWorkFree(void);
s8 MovieGetFrameOutFlag(void);
void MovieSetFrameOutFlag(void);
void sa_cd_callback_init(int on);
void MovieSysInit(void);
void func_00157938(void);
void func_00157940(void);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016AFA8);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016AFB0);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016AFC0);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016AFD0);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016AFE0);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016B098);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016B160);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016B1F0);
INCLUDE_ASM("build/ee_asm/game/movie/moviefunc", func_0016B1F8);



void MovieSetDebugUpdate(int on) {
    if (on != 0) {
        g_MovieDebugUpdateMode = 3;
    } else {
        g_MovieDebugUpdateMode = 0;
    }
}

void MovieStopAndRelease(void);
int read_err_disp_check(void);
void func_20700F8(void);
void ChrMovie_MainIfActive(void);
void func_20728C0(void);

void MovieMainUpdate(void);


extern s32 g_MovieDebugDrawNoBlend;
extern s32 g_MovieDebugDrawAlphaFix;
extern s32 g_MovieDebugDrawZoom;
extern s32 g_MovieDebugDrawOfsX;
extern s32 g_MovieDebugDrawOfsY;
extern s32 g_MovieMemFrameTbp;

typedef union {
    u_long128 q;
    struct {
        u64 d0;
        u64 d1;
    } ad;
    struct {
        u32 w0;
        u32 w1;
        u32 w2;
        u32 w3;
    } w;
} MovGifQword;

#define SET_AD(q_elem, d_val, r_val) \
    { \
        (q_elem).ad.d0 = (d_val); \
        (q_elem).ad.d1 = (r_val); \
    }

#define SET_W4(q_elem, a, b, c, d) \
    { \
        (q_elem).w.w0 = (a); \
        (q_elem).w.w1 = (b); \
        (q_elem).w.w2 = (c); \
        (q_elem).w.w3 = (d); \
    }

#define SCE_GS_SET_TEX0_MOV(tbp0, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u64)(tbp0) | ((u64)(tbw) << 14) | ((u64)(psm) << 20) | ((u64)(tw) << 26) | \
     ((u64)(th) << 30) | ((u64)(tcc) << 34) | ((u64)(tfx) << 35) | ((u64)(cbp) << 37) | \
     ((u64)(cpsm) << 51) | ((u64)(csm) << 55) | ((u64)(csa) << 56) | ((u64)(cld) << 61))

#define SET_UV(q_elem, u_val, v_val) \
    { \
        (q_elem).w.w0 = (u_val) << 4; \
        (q_elem).w.w1 = (v_val) << 4; \
        (q_elem).w.w2 = 0x3F800000; \
        (q_elem).w.w3 = 0; \
    }

/* GIF tags of the two packets: a list of GS registers, and a textured sprite of two corners with 3 registers each
 * (ST, RGBAQ, XYZ2). */
#define MOVIE_GIF_REGISTERS(count) (0x1000000000000000UL | (count))
#define MOVIE_GIF_AD 0xE
#define MOVIE_GIF_SPRITE 0x608B400000008001UL
#define MOVIE_GIF_SPRITE_BLENDED 0x60AB400000008001UL
#define MOVIE_GIF_SPRITE_REGISTERS 0x413413

void MovieBuildFramePacketDebug(MovGifQword *p, u32 tbp0, int x, int y, int w, int h, int psm);
void MovieBuildFramePacket(MovGifQword *p, u32 tbp0, int x, int y, int w, int h, int psm);
void MovieDrawMemFrame(void);
void func_00158500(void);
void MovieSetFlags(int bits);
void MovieClearFlags(int bits);
void MovieReleaseTaskAndWork(void);
void MovieEndMessageAndCamera(void);
void MovieResetCameraMatrix(void);
void MovieClearIntPair(int *pair);


void MovieInitIpuAndHardware(void);

void MovieStopMemMovie(void);
int Native_b002_DebugPrint(void);
int Native_b003_MovieGetFrame(void);


#ifndef FFX_TARGET_JP
int Native_b00f_DebugPrint(void);

#endif

int MovieGetFrameNoScaled(void);
int Native_b00c_MovieGetTotalFrames(void);
int MovieGetTotalFrames(void);
int Native_b00d_MovieClearFlagBit16(void);
int Native_b00e_DebugPrint(void);
void Native_b004_MovieClose(void);


extern s8 g_MovieCloseStep;
extern char g_MovieAssertReadyNonZero[];
int syncStrCheck(void *p);
int syncStrCheckPC_HDD(void *p);
void func_206C630(int a);
int sceCdPause(void);
int SndReportStandbyStatus(int a);

int Native_b004_MovieClose_Poll(void);


void mpegstrendsub(void *, int);

void MovieStopAndRelease(void);
int Native_b004_MovieClose_Result(Actor *a, AtelOpState *op, ScriptCtx ctx);
int Native_b005_DebugPrint(Actor *actor, AtelOpState *unused, ScriptCtx *op);
int Native_b006_MovieSetDolby(Actor *a, AtelOpState *op, ScriptCtx *ctx);
void MovieSetDolbyFromSaveOption(void);
s32 Native_b007_DebugPrint(Actor *actor, AtelOpState *unused1, ScriptCtx *ctx);
void Native_b008_DebugPrint(Actor *a, AtelOpState *op, ScriptCtx *ctx);
int Native_b008_DebugPrint_Poll(Actor *a, AtelOpState *op);


/* The task group of a streamed movie and its work are placed at this address. */
#define MOVIE_MEMORY 0x1B00000
#define MOVIE_CD_GROUP 0x15
#define MOVIE_START_32BIT_SHIFT 11 /* bit of the start flags for MovieStrWork.output32 */

extern char g_MovieAssertPictureFlgZero[];
extern u8 g_MovieAssertBuffOrgNull[];
void MovieMemDecodeTask(MovieWork *work);
void MovieStartById(int id, int flags);
int MovieStr_InitFileSource(char *a, char *b, MovieStrWork *e, int f);
#ifdef FFX_TARGET_JP
void MovieViewer_PlayLoop(void);
#define MOVIE_PLAY_TASK MovieViewer_PlayLoop
#else
void MovieViewer_PlayLoopTask(void);
#define MOVIE_PLAY_TASK MovieViewer_PlayLoopTask
#endif

extern char g_MovieAssertCdReadModePc[];

void MovieStartByName(char *sizePath, char *dataPath, int flags);


extern char g_MovieAssertCdModePc[];
extern char g_MovieAssertPtrNotNull[];
extern char g_MovieAssertPtrFirstByteNonZero[];
void MovieStartByName(char *sizePath, char *dataPath, int flags);
void MovieMemReadAndDecodeTask(MovieWork *work);

int Native_b008_MovieStartPath_Result(Actor *a, AtelOpState *op, ScriptCtx *ctx);
void MovieSetDispMode(int mode);
void MovieClearFlagBit16(void);


int yiGetRenderStatus(void);
void yiRenderDisable(int);

void rcuiSceneInit(void);


void MovieGetCdFileInfo(int id, int *group, int *file);

/* Two movies with special treatment. */
#define MOVIE_FIXED_DEPTH 0x20 /* its camera data has no field of view */
#define MOVIE_MAP_LOCK    0x2E /* the map is drawn with the camera of the movie */
int MovieStr_InitCdSource(int a, int b, int c, int d, MovieStrWork *e, int f);

void MovieStartById(int id, int flags);
void Native_b000_MovieStart(Actor *actor, int *args, ScriptCtx *ctx);
int Native_b000_MovieStart_Poll(void);
int Native_b000_MovieStart_Result(int unused, int *args);
void Native_b009_MovieCameraWait(void);
int Native_b009_MovieCameraWait_Poll(void);
int Native_b009_MovieCameraWait_Result(Actor *a, AtelOpState *op, ScriptCtx ctx);
void MovieReleaseStartHold(void);
int MovieCalcMemWorkSize(const MovieHeader *header);
void MovieStartFromMemory(int flags, MovieHeader *header, int bytes, MovieWork *work, SaTaskGroup *group);


/* Movies 0x68-0x78 are files 0x36-0x46 of one group and need no table entry. */
enum { MOVIE_COMPACT_FIRST = 0x68, MOVIE_COMPACT_COUNT = 0x11, MOVIE_COMPACT_FILE = 0x32, MOVIE_COMPACT_GROUP = 0x31 };

void MovieGetCdFileInfo(int id, int *group, int *file);
int Native_b00a_MovieStartPicture_Result(Actor *actor, AtelOpState *unused, ScriptCtx *ctx);
int MovieCheckEndAndRelease(void);
void Native_b00b_MovieDestroyWait(void);
int Native_b00b_MovieDestroyWait_Poll(void);
int Native_b00b_MovieDestroyWait_Result(Actor *a, AtelOpState *op, ScriptCtx ctx);
void Native_b001_MovieWait(int unused, int *finished);
int Native_b001_MovieWait_Poll(int unused, int *finished);
int Native_b001_MovieWait_Result(Actor *a, AtelOpState *op, ScriptCtx ctx);
int MovieIsActive(void);


#if !defined(FFX_PARTIAL_EE) && !defined(FFX_TARGET_JP)
#include "../atel/native_table.h"

AtelOperation g_AtelNativeTableId11[16] PAL_DATA("atel11") = {
    ATEL_WAIT_RESULT(Native_b000_MovieStart),
    ATEL_WAIT_RESULT(Native_b001_MovieWait),
    ATEL_INT(Native_b002_DebugPrint),
    ATEL_INT(Native_b003_MovieGetFrame),
    ATEL_WAIT_RESULT(Native_b004_MovieClose),
    ATEL_INT(Native_b005_DebugPrint),
    ATEL_INT(Native_b006_MovieSetDolby),
    ATEL_INT(Native_b007_DebugPrint),
    { Native_b008_DebugPrint, Native_b008_DebugPrint_Poll, 0, Native_b008_MovieStartPath_Result },
    ATEL_WAIT_RESULT(Native_b009_MovieCameraWait),
    ATEL_INT(Native_b00a_MovieStartPicture_Result),
    ATEL_WAIT_RESULT(Native_b00b_MovieDestroyWait),
    ATEL_INT(Native_b00c_MovieGetTotalFrames),
    ATEL_INT(Native_b00d_MovieClearFlagBit16),
    ATEL_INT(Native_b00e_DebugPrint),
    ATEL_INT(Native_b00f_DebugPrint),
};
#endif

#ifndef FFX_PARTIAL_EE
/* Native_b007_DebugPrint writes two parameters in stack-pop order. */
int g_MovieDolbyFlag PAL_DATA("movie_dolby") = 0;
s32 D_0030D3F4 PAL_DATA("movie_debug_arg1") = 0x7fff;
s32 D_0030D3F8 PAL_DATA("movie_debug_arg0") = 0x7fff;
s32 g_MovieDebugDrawAlphaFix PAL_DATA("movie_debug_alpha") = 90;
s32 g_MovieDebugDrawZoom PAL_DATA("movie_debug_zoom") = 256;

/* MovieGetCdFileInfo reads file and module pairs except for the compact
 * range 0x68..0x78, where the module is always 0x31. */
s8 g_MovieIdCdTable[] PAL_DATA("movie_cd_files") = {
    0x00, 0x15, 0x02, 0x15, 0x04, 0x15, 0x06, 0x15,
    0x08, 0x15, 0x49, 0x31, 0x4b, 0x31, 0x4d, 0x31,
    0x10, 0x15, 0x4f, 0x31, 0x14, 0x15, 0x16, 0x15,
    0x18, 0x15, 0x1a, 0x15, 0x1c, 0x15, 0x1e, 0x15,
    0x20, 0x15, 0x22, 0x15, 0x24, 0x15, 0x57, 0x31,
    0x53, 0x31, 0x2a, 0x15, 0x2c, 0x15, 0x2e, 0x15,
    0x30, 0x15, 0x00, 0x31, 0x02, 0x31, 0x04, 0x31,
    0x06, 0x31, 0x08, 0x31, 0x0a, 0x31, 0x0c, 0x31,
    0x0e, 0x31, 0x10, 0x31, 0x12, 0x31, 0x14, 0x31,
    0x16, 0x31, 0x18, 0x31, 0x1a, 0x31, 0x59, 0x31,
    0x1e, 0x31, 0x20, 0x31, 0x22, 0x31, 0x24, 0x31,
    0x55, 0x31, 0x28, 0x31, 0x51, 0x31, 0x2c, 0x31,
    0x2e, 0x31, 0x30, 0x31, 0x32, 0x31, 0x34, 0x31,
    0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d,
    0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45,
    0x46, 0x47, 0x31
};
#endif
