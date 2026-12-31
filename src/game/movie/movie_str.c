/* tu_105 0x15c5a8-0x160780: low; movie_str (config/tu_map.tsv) */
/* Plays FMV movies. The play loop, started as a task by moviefunc.c, reads the stream in chunks from disc, hard
 * disk or a file, decodes each picture on the IPU, uploads it to the GS, feeds the sound decoders of movie_audio.c
 * and applies the camera data stored in the stream. Two shorter loops play a movie held in memory and the movie
 * texture of a character. The end of the file manages the 64 slots for character texture animations. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/dma_channel.h"
#include "ffx/yi_map.h"
#include "ffx/chr_menu_ext.h"
#include "ffx/atel_movie.h"
#include "ffx/movie_work.h"
#include "ffx/source_lines.h"

#if defined(FFX_TARGET_JP) || defined(FFX_TARGET_SEP28) || defined(FFX_TARGET_OPM) || defined(FFX_TARGET_EUDEMO) || defined(FFX_TARGET_EUBETA)
#define MOVIE_EARLY
#endif

/* IPU and DMA registers, with the names of the EE User's Manual. All are volatile because they are hardware. */
#define IPU_CMD (*(volatile u32 *)0x10002000)
#define IPU_CTRL (*(volatile u32 *)0x10002010)
#define D3_CHCR (*(volatile u32 *)0x1000B000)
#define D3_MADR (*(volatile u32 *)0x1000B010)
#define D3_QWC (*(volatile u32 *)0x1000B020)
#define D4_CHCR (*(volatile u32 *)0x1000B400)
#define D4_MADR (*(volatile u32 *)0x1000B410)
#define D4_QWC (*(volatile u32 *)0x1000B420)
#define D4_TADR (*(volatile u32 *)0x1000B430)
#define D8_CHCR (*(volatile u32 *)0x1000D000)
#define D8_MADR (*(volatile u32 *)0x1000D010)
#define D8_QWC (*(volatile u32 *)0x1000D020)
#define D8_SADR (*(volatile u32 *)0x1000D080)
#define D9_CHCR (*(volatile u32 *)0x1000D400)
#define D9_MADR (*(volatile u32 *)0x1000D410)
#define D9_QWC (*(volatile u32 *)0x1000D420)
#define D9_SADR (*(volatile u32 *)0x1000D480)
#define D_CTRL (*(volatile u32 *)0x1000E000)
#define D_SQWC (*(volatile u32 *)0x1000E030)
#define D_ENABLEW (*(volatile u32 *)0x1000F590)
/* IPU commands (top four bits) with their options. */
#define IPU_BCLR 0x00000000             /* clear the input */
#define IPU_IDEC 0x10000000             /* decode pictures of intra blocks to pixels */
#define IPU_BDEC 0x20000000             /* decode one macroblock */
#define IPU_BDEC_INTRA 0x08000000
#define IPU_BDEC_RESET_DC 0x04000000
#define IPU_VDEC_MACROBLOCK 0x30000000  /* decode a macroblock address increment */
#define IPU_VDEC_MOTION_CODE 0x38000000
#define IPU_FDEC 0x40000000             /* skip bits of the input */
#define IPU_SETIQ_INTRA 0x50000000      /* load a quantiser matrix */
#define IPU_SETIQ_NON_INTRA 0x58000000
#define IPU_CSC 0x70000000              /* convert macroblocks to pixels */
/* IPU_CTRL bits */
#define IPU_CTRL_RESET 0x40000000
#define IPU_CTRL_I_PICTURE 0x01000000   /* the picture type stays I, also for predicted pictures */
#define IPU_CTRL_INTRA_VLC 0x00200000   /* the MPEG-2 code table for intra blocks */
#define IPU_CTRL_START_CODE 15          /* bit numbers: found a start code, found an error */
#define IPU_CTRL_ERROR 14
#define IPU_CTRL_SCALE_TYPE_SHIFT 22
#define IPU_CTRL_SCAN_SHIFT 20
#define IPU_CTRL_DC_PRECISION_SHIFT 16
/* A shift for these command options. */
#define IPU_OUTPUT16_SHIFT 27
#define IPU_DITHER_SHIFT 26
#define IPU_QUANT_SHIFT 16

#define IPU_MACROBLOCK_ESCAPE 0x23      /* result of IPU_VDEC_MACROBLOCK */
/* A macroblock in memory: 16x16 luma and two 8x8 chroma blocks, as 16-bit or 8-bit values. */
#define MOVIE_REFERENCE_BYTES 0x300
#define MOVIE_PACKED_BYTES 0x180

/* Kinds of macroblock in a predicted picture. Bit 0: with a motion vector. */
enum { MOVIE_MB_MOTION_DIFFERENCE = 1, MOVIE_MB_INTRA = 2, MOVIE_MB_MOTION = 3, MOVIE_MB_END = 4 };

#define IPU_BUSY ((s32)IPU_CTRL < 0)           /* bit 31 */
#define DMA_BUSY(chcr) (((chcr) >> 8) & 1)      /* STR; 3 from the IPU, 4 to the IPU, 8 from the scratchpad, 9 to it */

void MovieStr_SetWork(MovWork *work);


void MovieViewer_Init(MovieStrWork *work, int w, int h, int flag);
void audioInit(MovieStrWork *s);


int MovieStr_InitFileSource(char *dataPath, char *sizePath, MovieStrWork *work, int dispMode);
int MovieStr_InitCdSource(int dataSector, int dataBytes, int sizeSector, int sizeBytes, MovieStrWork *work, int dispMode);
void movie_wait(void);
void MovieViewer_CameraSetup(void);
int MovieRead(int file, int bytes, u8 *dst, int *offset, MovieStrWork *s);
int syncStrPcSelect(int file, int drawing, MovieStrWork *s);
int syncStrCheckPC_HDD(MovieStrWork *s);
int syncStrCheck(MovieStrWork *s);


#ifdef FFX_TARGET_JP
enum { MOVIE_ALLOC_LINE = -1, MOVIE_PLAY_LINE = -42 };
#else
enum { MOVIE_ALLOC_LINE = 0, MOVIE_PLAY_LINE = 0 };
#endif

extern char g_MovieAssertEndBelowWorkStart[];
extern char g_MovieStrSrcFileName[];
extern char g_MovieAssertEndBelowWorkLimit[];

/* The buffers must end below these addresses; in the wide display modes the movie may use more memory. */
#define MOVIE_MEMORY_LAST 0x1EFFFFFU
void MovieViewer_AllocBuffers(void);


#ifndef FFX_TARGET_JP
void MovieViewer_PlayLoopTask(void);

#endif


extern char g_MovieAssertEndAdrsMagic[];
void MovieSetDolbyFromSaveOption(void);
void MovieSetDispMode(int);
void MovieViewer_Start(char *, char *);
void SndSetStraightStreamDigitalMode(int);
int SndReportStandbyStatus(int);
void null_ac3_data_ten(int frames, MovieStrWork *s0);
void MovieViewer_ClutUpload(void);
void rcuiSceneInit(void);
int MovieTakeSizes(int);
void MovieViewer_PictureSetup(void);
void MovieDecoder_runCommand(void);
void MovieViewer_FrameOutWithMessage(void);
void AudioStartOnce(MovieStrWork *s);
void MovieResetCameraMatrix(void);
void MovieEndMessageAndCamera(void);
void mpegstrendsub(MovieStrWork *work, int drawing);

/* DEBT(ALIAS): the first part of PlayLoop must not share its address load with the rest; the second string must keep its own. Without the alias of the work 57 off, without the one of the string 7 */
extern MovieStrWork *g_MoviePlayWork __asm__("g_MovieStrWork");
extern char g_MoviePlayAssertEndAdrsMagic[] __asm__("g_MovieAssertEndAdrsMagic");

/* DEBT(REG): keep the address of the work out of s1/s2 and, in JP, s3. */
#ifdef FFX_TARGET_JP
#define MOVIE_RESERVE_REGS() __asm__("" : : : "$17", "$18", "$19")
#else
#define MOVIE_RESERVE_REGS() __asm__("" : : : "$17", "$18")
#endif

#define MOVIE_VOLUME 0x7F
#define MOVIE_FADE_OUT 9 /* pictures */

void MovieViewer_PlayLoop(void);
void MovieFrameWait(int drawing);


void func_206C630(int fd);
int CdOpenCheck_sub(int a);
void SndSetStraightStreamDigitalMode(int a);
void TkSndUpdate2(void);
int SndReportStandbyStatus(int a);

void mpegstrendsub(MovieStrWork *work, int drawing);



/* The stack trampoline leaves the decoder result in v0. */
extern int runMovieDecoder(void *stack, int size, int (*decode)(void *), void *arg)
    __asm__("SaCallOnStack");
int MovieViewer_IntraDecode(void *arg);
int MovieViewer_PredictedDecode(void *arg);

void MovieViewer_PictureSetup(void);


void TexAnim_LoadImage101(sptr addr, int size);
void loadImage(void *dst, int size);
extern void IpuBuildUploadChain(uptr chain, uptr data, int x0, int y0, int w, int h, int bufferWidth, int tbp, int stepRows, int output16, int output32);
extern void GsGifDmaStartChain(sptr tag);

void MovieViewer_FrameOut(void);


extern char g_MovieDbgFmtEe[];
extern char g_MovieDbgFmtIop[];
extern char g_MovieDbgFmtPcm[];
extern char g_MovieDbgFmtVol[];
extern char g_MovieDbgFmtFrame[];
extern char g_MovieDbgFmtFuka[];

void print_sound_debug_info(void);
void movie_csc(void);


void MovieViewer_FrameOut(void);

void MovieViewer_FrameOutWithMessage(void);


void TexAnim_LoadImage101(sptr addr, int size);
void GsSetFrameRegs(void *dst, sptr src, int size);
void TexAnim_LoadImageRegs(sptr dst, const void *src, int size);
void MovieViewer_BlockStep(int mb, int mvx, int mvy, int type);
void SaMovFillBlackMacroblock(void *p);

static inline int mov_ipu_not_eof(void)
{
    u32 startCode;
    if (((IPU_CTRL >> IPU_CTRL_ERROR) & 1) != 0) {
        return 0;
    }
    startCode = (IPU_CTRL >> IPU_CTRL_START_CODE) & 1;
    return startCode ^ 1;
}int MovieViewer_IntraDecode(void *arg);


void IpuLoadMacroblock(int idx, int mvx, int mvy);
void MovieViewer_BlockStep(int idx, int mvx, int mvy, int type);

/* Decodes one motion code from the IPU input (command VDEC with the motion code table) and returns the result register,
 * whose low 16 bits are the signed code. */
static inline int mov_ipu_motion_code(void)
{
    IPU_CMD = IPU_VDEC_MOTION_CODE;
    while (IPU_BUSY)
        ;
    return IPU_CMD;
}int MovieViewer_PredictedDecode(void *arg);
void MovieViewer_Audio(void);
void MovieViewer_AudioMixHalves(void);




void AudioDeltaDecode(u8 *src, s16 *buf, int len, void *sub, MovieStrWork *s);
void AudioSaDecode(u8 *in, s16 *out, int n, void *sub, MovieStrWork *s);
void alreadyStarted_inc(MovieStrWork *s);
void SndDataSendStraightStream_sub(void *a, void *b, void *c, int d, MovieStrWork *s);
int SqsStraightStreamingDataEnableStatus(void);

void MovieDecoder_runCommand(void);
void IpuLoadMacroblock(int mb, int dx, int dy);


void SaMovPackDecodedToU8(void *p, int offset);
void SaMovClearMacroblock(void *p);
void SaMovAddMotionPrediction(void *p);

void MovieViewer_BlockStep(int mb, int mvx, int mvy, int type);
void MovReorderQuantMatrix(u8 *dst, u8 *src, int alt);
void TexAnim_LoadImage101(sptr addr, int size);
void loadImage(void *dst, int size);
void GsSetFrameRegs(void *dst, sptr src, int size);
void TexAnim_LoadImageRegs(sptr dst, const void *src, int size);
void IpuInitBlockPointers(void);


extern u8 g_MovClutBufA[];
extern u8 g_MovClutBufB[];

void MovieViewer_ClutUpload(void);



extern char g_MovieAssertHddFdValid[];
int MovieCdRead(int a, int size, u8 *buf, MovieStrWork *s);
int func_206C550(char *a, u8 *b, MovieStrWork *s);
int movieOpenCd(MovieStrWork *s);
int func_206C610(char *a, MovieStrWork *s);

void MovieViewer_Start(char *dataPath, char *sizePath);
void MovieViewer_Init(MovieStrWork *work, int w, int h, int dispMode);
void movieHardWareInit(void);
int MovieTakeSizes(int buffer);
void MovieMemReadAndDecodeTask(MovieWork *work);
void MovieMemDecodeTask(MovieWork *work);
void IpuToDmaStartChain(sptr tag);


extern u8 g_MovIntraQuantMatrix[];
extern u8 g_MovNonIntraQuantMatrix[];
void MovieViewer_TiledUpload(uptr chain, uptr data, int blockBytes, int w, int h, int tbp, int psm, int source32);
void GsRefTags(uptr tag_addr, uptr data_addr, int size);
void task_wait(int a);

void MovieMemDecodeLoop(MovieWork *work, MovieHeader *hdr);
void MovieInitIpuAndHardware(void);


#define CHR_MOVIE_TBP 0x3400 /* texture memory of the movie on a character */

void chr_movie_decode_loop(ChrMovieBuf *movie);


void *texanim_malloc_memory_get(int slot) {
    return g_TexAnimSlots[slot].work;
}void texanim_malloc_memory_set(int slot, int offset);
void chr_texanim_memory_move(ChrParamSub *sub, int slot);


extern char g_TexAnimAssertSlotAvail[];
extern char g_TexAnimAssertIdNonNegative[];
extern char g_TexAnimAssertIdBelowMax[];
void chr_texanim_set_old(int i, Chr *b, ChrParamSub *a);
void chr_texanim_set_new(int i, Chr *b, ChrParamSub *a);

int chr_texanim_set(ChrParamSub *sub, Chr *owner);
INCLUDE_ASM("build/ee_asm/game/movie/movie_str", func_0016D4A8);
INCLUDE_ASM("build/ee_asm/game/movie/movie_str", func_0016D508);
INCLUDE_ASM("build/ee_asm/game/movie/movie_str", func_0016D5A0);



void chr_texanim_count(s32 *used, s32 *capacity)
{
    int count = 0;
    TexAnimSlot *slot = g_TexAnimSlots;
    TexAnimSlot *end = slot + 64;

    do {
        if (slot->header != 0) {
            count++;
        }
        slot++;
    } while ((sptr)slot < (sptr)end);
    *used = count;
    *capacity = 64;
}void chr_texanim_del(int slot);
void chr_movie_main(int slot);


#ifndef FFX_PARTIAL_EE
/* 8x8 coefficient weights in row order. MovReorderQuantMatrix applies
 * the selected scan order before the matrices are sent to the IPU. */
u8 g_MovIntraQuantMatrix[64] PAL_DATA("movie_quant_intra") = {
     8, 16, 19, 22, 26, 27, 29, 34,
    16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38,
    22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48,
    26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69,
    27, 29, 35, 38, 46, 56, 69, 83
};
u8 g_MovNonIntraQuantMatrix[64] PAL_DATA("movie_quant_non_intra") = {
    16, 17, 18, 19, 20, 21, 22, 23,
    17, 18, 19, 20, 21, 22, 23, 24,
    18, 19, 20, 21, 22, 23, 24, 25,
    19, 20, 21, 22, 23, 24, 26, 27,
    20, 21, 22, 23, 25, 26, 27, 28,
    21, 22, 23, 24, 26, 27, 28, 30,
    22, 23, 24, 26, 27, 28, 30, 31,
    23, 24, 25, 27, 28, 30, 31, 33
};
u8 g_MovZigzagScanTable[64] PAL_DATA("movie_zigzag") = {
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};
u8 g_MovAlternateScanTable[64] PAL_DATA("movie_alternate_scan") = {
     0,  8, 16, 24,  1,  9,  2, 10,
    17, 25, 32, 40, 48, 56, 57, 49,
    41, 33, 26, 18,  3, 11,  4, 12,
    19, 27, 34, 42, 50, 58, 35, 43,
    51, 59, 20, 28,  5, 13,  6, 14,
    21, 29, 36, 44, 52, 60, 37, 45,
    53, 61, 22, 30,  7, 15, 23, 31,
    38, 46, 54, 62, 39, 47, 55, 63
};
#endif
