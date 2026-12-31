/* tu_278 0x254a38-0x255a08: low; read_debug (config/tu_map.tsv) */
/* File access for the development (PC) mode of the CD module: files are opened by name with sceOpen instead of by
 * disc sector. It installs itself in the function table of libmscd.c, loads the file index and file name tables for
 * the language, and turns a file number into a name. Its read loop serves the read queue: first from files installed
 * on the hard disk, then through the CD and HDD reader or from the named file. */
#include "ffx/source_lines.h"
#include "common.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/tex_anim.h"

#ifndef NULL
#define NULL ((void *)0)
#endif


void read_chgname_init(void)
{
    int i;

    if (g_ReadChgNameInited == 0) {
        g_ReadChgNameInited = 1;
        for (i = 0; i < 16; i++) {
            g_ReadChgNamePatterns[i] = 0;
            g_ReadChgNameReplacements[i] = 0;
        }
    }
}

extern char g_ReadChgNameAssertTblNotFull[];
s32 set_read_chgname(char *pattern, char *replacement) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (g_ReadChgNamePatterns[i] == 0) {
            break;
        }
    }
    if (i == 16) {
        movie_err(g_ReadChgNameAssertTblNotFull, g_ReadDebugSrcFileName, 0x50 + READ_DEBUG_LINE);
    }
    g_ReadChgNamePatterns[i] = pattern;
    g_ReadChgNameReplacements[i] = replacement;
    return i;
}

void clear_read_chgname(int i)
{
    g_ReadChgNamePatterns[i] = 0;
    g_ReadChgNameReplacements[i] = 0;
}s32 *PcGetFileNameTable(void);


extern char g_PcFileNameBuf[];
extern char *Sg_GetUserName2(void);

char *PcFileName(int idx);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265818);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265838);



char *CDfileName_PC(int a)
{
    SysVt *vt = GetCD();

    return PcFileName(vt->groupBase + a);
}char *pc_module_file_name(int i, int a);


/* libmscd / sce file I/O */
int CDfileSize_CD(int i);
int Cd_GetHddInstallSize(int type, int id);
void *user_mallocD(s32 size, s32 owner, u8 *name, s32 line);
extern s32 g_CdModuleId;

INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265B48);

s32 CDfileSize_PC(s32 id) {
    SysVt *cd = GetCD();
    s32 size = Cd_GetHddInstallSize(g_CdModuleId, id);
    s32 idx;
    char *name;
    s32 fd;

    if (size != 0) {
        return size;
    }
    if (g_HddMode != 0) {
        size = CDfileSize_CD(id);
    } else {
        idx = cd->groupBase + id;
        if (PcGetFileNameTable() != 0) {
            name = PcFileName(idx);
            if (name != 0) {
                fd = sceOpen(name, 1);
                if (fd < 0) {
                    return 0;
                }
                size = sceLseek(fd, 0, 2);
                size = ((size + 0xF) / 16) * 0x10;
                sceClose(fd);
            }
        }
    }
    return size;
}int pc_module_file_sector_rel(int a);
void HddRead_Check(int fd, const char *name);
void *pc_ReadWholeFile(const char *name, s32 *size_out);
void *pc_ReadWholeFileDebugMem(const char *name, s32 *size_out);



typedef struct {
    u8 pad00[0xC];
    s32 offset;
    s32 size;
    u8 pad14[0x10];
    char name[1];
} PcFileEntry;

extern char g_SaHddExFilePath[];
extern char g_SaHddExFilePathFmt[];

extern u8 *get_read_buffer(void);
extern void cd_channel_clear(int);
extern PcFileEntry *hdd_install_find(int, int);
extern int Sa_CdRead_task(int, int, void *, void *, int);

static inline void set_reading(SysVt *cd, int reading, int index)
{
    cd->request_index = index;
    cd->reading = reading;
}void sa_HddExFileRead(void);
void PcFileTblSet(const char *name);
void pc_fat_index_filename_set(void);
u8 *pc_module_sizetbl_set(void);
s32 *pc_sizetbl_set(void);
int CDfileReadSector_PC(int sector, u8 *dst, int size, CdCompletion callback, const CdReadArgs *args);
int PcQueueModuleReadStub(int group, int index);
int PcQueueSectorStub(int sector);
void PcReadFunc_set(void);


#ifndef FFX_PARTIAL_EE
/* The debug loader rewrites the language directory in each writable path
 * at BATTLE_LANG_OFFSET or CDIDX_LANG_OFFSET before opening the file. */
#define BATTLE_FILES "host:/ffx/proj/battle/jp/cddata/"
#define CDIDX_FILES "host:/ffx/proj/prog/cdidx/jp/"
char g_BtlFatIndexFileName[] PAL_DATA("btl_fat_path") = BATTLE_FILES "cdrom.mdg";
char g_BtlGroupOffsetsFileName[] PAL_DATA("btl_offsets_path") = BATTLE_FILES "cdrom.fid";
char g_BtlFileNamesFileName[] PAL_DATA("btl_names_path") = BATTLE_FILES "cdrom.fnd";
char g_CdIdxFatFileName[] PAL_DATA("cdidx_fat_path") = CDIDX_FILES "cdrom.mdg";
char g_CdIdxGroupOffsetsFileName[] PAL_DATA("cdidx_offsets_path") = CDIDX_FILES "cdrom.fid";
char g_CdIdxSizeTblFileName[] PAL_DATA("cdidx_sizes_path") = CDIDX_FILES "sizetbl.bin";
char g_CdIdxModuleSizeFileName[] PAL_DATA("cdidx_modules_path") = CDIDX_FILES "modulesize.bin";
#undef CDIDX_FILES
#undef BATTLE_FILES
#endif

INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265C60);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265C88);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265D00);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265DE0);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00265F18);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266470);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266580);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_002665D8);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_002666E0);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266720);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266760);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266780);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266788);
INCLUDE_ASM("build/ee_asm/game/sqs/read_debug", func_00266790);
