/* tu_109 0x165eb8-0x1691c8: medium; hddcopy (config/tu_map.tsv) */
/* Installs the game's disc files on the PS2 hard disk. A background thread creates the partition, copies each file
 * from the DVD with a compare after every write, and writes the browser icon data. libmscd.c uses the other parts:
 * mounting, the check of an existing install, and reads from the installed files. Also here: the two pictures the
 * menu (sa_menu.c) draws while installing, and a test that compares the installed files with the DVD. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/dma_channel.h"
#include "ffx/yi_map.h"
#include "ffx/atel_movie.h"
#include "ffx/assert_funcs.h"
#include "ffx/cd_hdd_install.h"
#include "ffx/movie_work.h"
#include "ffx/chr_atel_ext.h"
#include "ffx/chr_menu_ext.h"
#include "ffx/globals.h"
#include "vu0.h"
#include "ffx/source_lines.h"

extern s8 g_CdBGRequest; /* DEBT(TYPE): the HDD functions read this flag without volatile, the header has it volatile. */
int hdd_ReadModuleFiles(void);

extern s8 g_CdFatLoadedFromHdd;
extern u8 *g_HddCopyBuf0;
extern int g_HddFreeSpaceError;
extern u8 *g_HddProgressPicData;
extern s8 g_HddDvdReadCmd;
extern int g_HddCopyLsn;
extern int g_HddCopySectors;
extern int g_HddInstallSavedHddMode;
typedef struct HddVerifyEnt {
    s8 complete, failed, readError, mismatch, sizeMismatch;
    u8 pad[3];
    s32 readErrorLba, mismatchLba;
} HddVerifyEnt;

extern HddVerifyEnt *g_HddVerifyResults;
extern s8 *g_HddVerifyMarks;
extern int g_HddVerifyMarkLine;
extern s32 g_CdReadFuncsMode;
extern char g_HddProductPassPathFmt[];
extern char g_HddFileCheckInMsg[];
extern char g_HddFileCheckOutMsg[];
extern s32 *g_HddModuleSectorCounts; /* size in sectors of every module file */
extern s32 g_HddWallNextProgress;
extern s32 g_HddWallFrameIndex;
extern int g_HddProgressFrame;
s32 sceIoctl2(s32 fd, s32 command, void *arg, u32 argBytes, s32 buffer, u32 bufferBytes);
int hdd_ins_check(HddInstallEntry *out);
void hdd_HelpPicture(int a, int b);
void hdd_WallFrame(int a, int b);
void HddKabe_FramePacket(u32 *pkt, int x, int y, int w, int h);
void hdd_DrawBarSprite(void);
void hdd_DrawWallSprite(void);

#ifdef FFX_HDD_NO_TRACE
#define TkyiAssert(msg) ((void)0)
void TkyiAssert(const char *msg);

#endif

int get_hdd_err(void);
void set_hdd_err(s8 v);


void hdd_head_reset(void) {
    int i;

    for (i = 0; i < 51; i++) {
        g_HddHeads[i].lba = 0;
        g_HddHeads[i].size = 0;
        g_HddHeads[i].rmode = 1;
    }
}

void hdd_rmode_set(int i, int v) {
    HddHead *r = &g_HddHeads[i];

    r->rmode = v;
}

int hdd_rmode_get(int i) {
    HddHead *r = &g_HddHeads[i];

    return r->rmode;
}

s64 hdd_head_sectors(s32 module) {
    s64 m1 = -1;
    s64 v = g_HddHeads[module].size;
    s64 v2 = v + 0x7FF;
    if (m1 < v) {
        v2 = v;
    }
    return (v2 << 21) >> 32;
}

int hdd_head_init(void)
{
    int i;
    u8 *discOnly = TkGetFFXCofingAdrs()->discOnlyGroups;
    HddHead *r = g_HddHeads;

    for (i = 0; i < 50; i++, r++) {
        int bit = discOnly[i / 8] & (1 << (i & 7));
        hdd_rmode_set(i, bit == 0);
        r->size = (s64)g_HddModuleSectorCounts[i] << 11;
        g_CdSys.selectGroup(i);
        r->lba = (u32)g_CdSys.fileSector(0);
    }
    g_HddHeadCount = 50;
    return 0;
}void Thunk_hdd_ReadModuleFiles(void);
void hdd_IopInitHookStub(void);
void hdd_set_pass_names_x(void);
void hdd_set_pass_names(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001761E0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001761E8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001761F0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001762D8);



char *get_hdd_name(int a) {
    sprintf(g_HddNameBuf, g_HddModuleFilePathFmt, a);
    return g_HddNameBuf;
}

int hdd_module_file_sector_rel(int i, int offset)
{
    return cd_module_file_sector(i, offset) - (int)g_HddHeads[i].lba;
}void hdd_ModeToString(int v);
void hdd_StatModeToString(u16 *p);
void hdd_PathModeToString(u8 *path);


#ifdef FFX_HDD_NO_TRACE
/* Early installers use the original Japanese partition name even on demo discs. */
extern char g_HddProductCodeSlps25050[];
#define HDD_PRODUCT_CODE g_HddProductCodeSlps25050
#define HDD_SUBPARTITION_MB 256
#else
#define HDD_PRODUCT_CODE GetSaveProductCode()
#define HDD_SUBPARTITION_MB 128
#endif

int hdd_mount_flg_get(void);
int hdd_mount_dev(void);
int hdd_unmount_dev(void);
int hd_file_read(u32 sector, u8 *buf, int size, int i);
int hd_file_read_th(u32 sector, u8 *buf, int size, int i);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001763C8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001764A0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176530);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176590);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001765A0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176690);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176730);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176930);



void hd_file_read_ex_th_main(char *path, u8 *buf, int size, s64 offset)
{
    int i = 0;

    g_HddReadReqPath[0] = path[0];
    while (path[i] != 0) {
        i++;
        g_HddReadReqPath[i] = path[i];
    }
    g_HddReadReqBuf = buf;
    g_HddReadReqSize = size;
    g_HddReadReqOffset = offset;
    while (g_CdBGRequest != 0) {
        task_wait(1);
    }
    g_CdBGRequest = 3;
    TkSignalSemaBGThread();
    while (g_CdBGRequest != 0) {
        task_wait(1);
    }
}void hd_file_read_th_main(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176B98);



int hd_file_read_no_wait(int unused, char *buf, int size, int i, int fd)
{
    if (g_HddHeads[i].size == 0) {
        return 0;
    }
    sceRead(fd, buf, size);
    return 0;
}int movie_hdd_file_open(int i, u64 sector);


typedef struct {
    char name[0x80];
    s32 is_dir;
} DirListEnt;

extern char g_HddCopySrcFileName[];
extern char g_HddPathJoinSlashFmt[];
extern char g_HddPathJoinFmt[];

int hdd_WalkInstallDir(char *path, int *cnt, HddInstallEntry *out);


extern char g_HddInsCheckInMsg[];
extern char g_HddShowPartitionInMsg[];
extern char g_HddExDirPath[];
extern char g_HddShowPartitionOutMsg[];
extern char g_HddExFilePathFmt2[];
extern char g_HddInsCheckOutMsg[];

int hdd_ins_check(HddInstallEntry *out);
int hdd_format_check(void);


extern char g_HddFormatPartitionFmt[];
extern char g_HddPfsDeviceName[];
extern char g_HddSubPartitionSize[];
int sceSync(const char *path, int arg);

#if defined(FFX_TARGET_USA) || defined(FFX_TARGET_OCT26)
/* The US installer records a stage number and the last result for diagnostics. */
extern s32 g_HddInstallStage;
extern s32 g_HddInstallResult;
#define HDD_INSTALL_TRACE(stage, result) (g_HddInstallStage = (stage), g_HddInstallResult = (result))
#else
#define HDD_INSTALL_TRACE(stage, result) ((void)(result))
#endif

#if defined(FFX_HDD_NO_TRACE) || defined(FFX_TARGET_USA) || defined(FFX_TARGET_OCT26)
#define HDD_ICON_PATCH_SIZE 20
#define HDD_ICON_PATCH g_HddResourcePatch20
#else
#define HDD_ICON_PATCH_SIZE 31
#define HDD_ICON_PATCH g_HddResourcePatch31
int hdd_init_sub(void);


#ifndef FFX_HDD_NO_TRACE
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176D08);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00176E10);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001770E8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00177350);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001773C0);

char *GetSaveProductCode(void)
{
    switch (FFXGetLang()) {
    case 1:
        return g_SaveProductCodeUS;
    case 2:
        return g_SaveProductCodeSces50492;
    case 3:
        return g_SaveProductCodeSces50491;
    case 4:
        return g_SaveProductCodeSces50493;
    case 5:
        return g_SaveProductCodeSces50494;
    case 6:
        return g_SaveProductCodeSces50490;
    case 0:
    default:
        return g_SaveProductCodeSlps25088;
    }
}
#endif

void hdd_DvdReadThreadMain(void)
{
    SysVt *ops = &g_CdSys;

    while (1) {
        while (g_HddDvdReadCmd == 0) {
            task_wait(1);
        }
        switch (g_HddDvdReadCmd) {
        case 1:
            ops->readSectors(g_HddCopyLsn, g_HddCopyBuf0, g_HddCopySectors, 0, 0);
            while (g_CdSys.sync(1) != 0) {
                task_wait(1);
            }
            break;
        case 2:
            ops->readSectors(ops->groupSectorOf(1, 1), g_HddCopyBuf0, 0x800, 0, 0);
            while (g_CdSys.sync(1) != 0) {
                task_wait(1);
            }
            break;
        }
        g_HddDvdReadCmd = 0;
        TkSignalSemaBGThread();
    }
}

extern u8 *g_HddCopyBuf1;
extern void *dvd_hdd_copy_system_cnf_buff;

int hdd_CopyDvdFiles(void);
int hdd_InstalledMb(int unused);
int hdd_InstalledMb2(int unused);
int hdd_CountDirMode0BySize(char *path, int mode);


#ifdef FFX_HDD_NO_TRACE
void hdd_ListPartitionSizes(char *dev);

#endif

int hdd_SumDirSizes(char *path);


#ifdef FFX_HDD_NO_TRACE
int hdd_FreeSpaceOk(char *dev, int need);

#else
int hdd_FreeSpaceOk(char *dev, u32 need);

#endif

void hdd_ins_size_check(void);
void hdd_install_init(int unused);
int hdd_install_error_get(void);
void hdd_install_end(void);
int hdd_InstallError(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00177960);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00177E98);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00177F20);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00177FA8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178048);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001780D8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178160);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001782C8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001783B0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001783C0);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001783F0);



int hdd_InstallPercent(void)
{
    int pct;

    if (g_HddInstallTotal == 0) {
        return 0;
    }
    pct = __divdi3(g_HddInstallDone * 100, g_HddInstallTotal);
    if (pct >= 100) {
        pct = 100;
    }
    return pct;
}void hdd_format_sub(void);
int hdd_VerifyFiles(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178460);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001784B8);



int get_hdd_inst_info(void) {
    if (g_HddErr != 0) {
        return 2;
    }
    return g_HddInstallInfo;
}int hdd_install_check(HddInstallEntry *a);


typedef struct {
    u8 b[HDD_ICON_PATCH_SIZE];
} HddIconPatch;

typedef struct {
    char magic[12];
    s32 unk0C;
    struct {
        s32 off;
        s32 sz;
    } ent[3];
    s32 off28;
    s32 sz2C;
    u8 pad30[0x1D0];
} HddMetaHdr;

extern char g_HddIconMagic[];
extern char g_HddIconSysText[];
extern HddIconPatch HDD_ICON_PATCH;
extern void *g_HddResourceData;
int sceLseek(int, int, int);

/* Replace the title in the browser icon text starting at byte 14. */
static inline void hdd_PatchIconText(u8 *text, const HddIconPatch *patch)
{
    *(HddIconPatch *)(text + 0xE) = *patch;
}int HddResourceWrite(int fd);
void hdd_thread_main(void);


extern void hdd_DvdReadThreadMain(void);
extern void hdd_thread_main(void);

void hdd_inst_start_sub(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178658);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001787D8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178AF8);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178D08);



int hdd_InstallResult(void) {
    int v = g_HddInstallState;

    if (v == 2) {
        return 1;
    }
    if (v == -1) {
        return 2;
    }
    return v == -2 ? 3 : 0;
}

void hdd_HelpPicture(int idx, int tbp)
{
    u8 buf[0x60];
    u8 *pal;
    u8 *src;
    int y;
    int x;

    pal = g_HddProgressPicData + (idx << 10);
    src = g_HddProgressPicData + (idx * 0x24C1 + 0x10400);
    memset(g_HelpPictureBuf, 0, 0x4000);
    for (y = 0; y < 0x61; y++) {
        for (x = 0; x < 0x61; x++) {
            g_HelpPictureBuf[(y << 7) + x] = *src++;
        }
    }
    sceGsSetDefLoadImage(buf, tbp, 1, SCE_GS_PSMCT32, 0, 0, 0x10, 0x10);
    FlushCache(0);
    sceGsExecLoadImage(buf, pal);
    sceGsSyncPath(0, 0);
    sceGsSetDefLoadImage(buf, tbp + 4, 2, SCE_GS_PSMT8, 0, 0, 0x80, 0x80);
    FlushCache(0);
    sceGsExecLoadImage(buf, g_HelpPictureBuf);
    sceGsSyncPath(0, 0);
}

extern s16 g_HddWallFrameW[];
extern s16 g_HddWallFrameH[];
extern u8 *g_HddWallPicData;

void hdd_WallFrame(int idx, int tbp);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_00178F80);



void hdd_DrawProgress(void)
{
    int pct;

    if (g_HddInstallTotal == 0) {
        pct = 0;
    } else {
        pct = __divdi3(g_HddInstallDone << 6, g_HddInstallTotal);
    }
    if (pct != g_HddProgressFrame) {
        g_HddProgressFrame = pct;
        hdd_HelpPicture(pct, g_HddMenuTexVramBase);
    }
    hdd_DrawBarSprite();
}void hdd_kabe_disp(void);
INCLUDE_ASM("build/ee_asm/game/hddcopy", func_001791E8);



/* The US builds display the test results. Other builds retain the
 * status loop even though the calls to the debug font are gone. */
void hdd_VerifyDispThreadMain(void)
{
    int cnt = g_HddHeadCount;

    for (;;) {
        u32 *pkt;
        DmaChannel *ch;
        int i;
#ifdef FFX_MSG_US
        int x, y;
#endif

        if (g_HddVerifyResults == 0) {
            return;
        }
        pkt = Sg_PacketGetPtr();
        ch = sceDmaGetChan(2);
        HddKabe_FramePacket(pkt, 0, 0, 0x200, 0x1A0);
        FlushCache(0);
        sceDmaSend(ch, pkt);
        sceGsSyncPath(0, 0);
#ifdef FFX_MSG_US
        y = 40;
        x = 0;
        for (i = 0; i < cnt; i++) {
            if (g_HddVerifyResults[i].complete != 0) {
                TODapsSetPos(x + 16, y);
                TODapsPrintf("ffx%d", i);
                TODapsSetPos(x + 86, y);
                if (g_HddVerifyResults[i].readError == 0 && g_HddVerifyResults[i].mismatch == 0) {
                    TODapsPrintf("ok");
                } else {
                    int off = 0;

                    TODapsPrintf("ng");
                    if (g_HddVerifyResults[i].readError) {
                        TODapsSetPos(x + 116, y);
                        TODapsPrintf("r");
                        off += 16;
                    }
                    if (g_HddVerifyResults[i].mismatch) {
                        TODapsSetPos(x + 116 + off, y);
                        TODapsPrintf("c");
                        off += 16;
                    }
                    if (g_HddVerifyResults[i].sizeMismatch) {
                        TODapsSetPos(x + 116 + off, y);
                        TODapsPrintf("s");
                    }
                }
                y += 16;
                if (y >= 272) {
                    x = 256;
                    y = 40;
                }
            }
        }
#else
        /* DEBT(FAKE): retain the status read after debug printing was removed. */
        i = 0;
        if (cnt > 0) {
            do {
                register s8 *p __asm__("$2"); /* DEBT(REG): load the completion byte through v0 */
                register int dummy __asm__("$4"); /* DEBT(REG): retain the signed status load in a0 */
                register u32 off __asm__("$3"); /* DEBT(REG): compute the verification record offset in v1 */
                __asm__(""); /* DEBT(ORDER): reload the shared verification table for each file */
                p = &g_HddVerifyResults->complete;
                off = i * (int)sizeof(HddVerifyEnt);
                p = (s8 *)(off + (uptr)p);
                dummy = *p;
                __asm__("" : : "r"(dummy)); /* DEBT(ORDER): retain the status read even though its result is discarded */
            } while (++i < cnt);
            __asm__(""); /* DEBT(ORDER): keep the message check after the status loop */
        }
#endif
        if (*g_HddVerifyMarks != 0) {
            for (i = 0; i <= g_HddVerifyMarkLine; i++) {
#ifdef FFX_MSG_US
                TODapsSetPos(16, 400 + 16 * i - g_HddVerifyMarkLine * 16);
                TODapsPrintf((char *)g_HddVerifyMarks + i * 42);
#endif
            }
        }
        task_wait(1);
    }
}int hdd_ReadModuleFiles(void);


#ifndef FFX_PARTIAL_EE
char g_HddSubPartitionSize[] PAL_DATA("hdd_sub_size") = "128M";
s8 g_HddPassNameF[8] PAL_DATA("hdd_pass_f") = "ffxpassf";
s8 g_HddPassNameR[8] PAL_DATA("hdd_pass_r") = "ffxpassr";

/* HddResourceWrite replaces the 31 stars at byte 14 with this UTF-8 title.
 * The Roman numeral X occupies three bytes in the file. */
HddIconPatch g_HddResourcePatch31 PAL_DATA("hdd_title") = {
    "FINAL FANTASY \xe2\x85\xa9 INTERNATIONAL"
};
char g_HddIconSysText[] PAL_DATA("hdd_icon_text") =
    "PS2X\n"
    "title0 = *******************************\n"
    "title1 = \n"
    "bgcola = 64\n"
    "bgcol0 = 0, 0, 128\n"
    "bgcol1 = 0, 0, 128\n"
    "bgcol2 = 0, 0, 32\n"
    "bgcol3 = 0, 0, 32\n"
    "lightdir0 = 0.5,0.5,0.5\n"
    "lightdir1 = 0.0,-0.4,-0.1\n"
    "lightdir2 = -0.5,-0.5,0.5\n"
    "lightcolamb = 64, 64, 64\n"
    "lightcol0   =  61,  61,  3\n"
    "lightcol1   =  64,  42,  25\n"
    "lightcol2   =  18,  18,  48\n"
    "uninstallmes0 = \n"
    "uninstallmes1 = \n"
    "uninstallmes2 = \n";

/* hdd_WallFrame uses the width and height of each preceding animation frame. */
s16 g_HddWallFrameW[5] PAL_DATA("hdd_frame_w") = { 434, 434, 434, 434, 434 };
s16 g_HddWallFrameH[5] PAL_DATA("hdd_frame_h") = { 416, 416, 416, 416, 416 };
#endif
