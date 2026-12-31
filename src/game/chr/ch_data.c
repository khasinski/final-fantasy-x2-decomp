/* tu_019 0x1132b8-0x113938: low; ~Ch (config/tu_map.tsv) */
/* Reads character data files through the CD library. At start it loads seven tables that list the ids of each kind of
 * character, and later finds the file of an id in them. It queues reads of character data and motion groups and
 * records them in the character cache, where a callback marks them as ready. Motion groups of the current event are
 * handed to the motion list in ch_seq.c when they arrive. */
#include "common.h"
#include "ffx/chr_cmd.h"
#define Ch_RomReadEventMGRP _hide_Ch_RomReadEventMGRP
#include "ffx/atel_chr_cmd.h"
#undef Ch_RomReadEventMGRP
#include "ffx/atel_actor_table.h"
#include "ffx/chr_gs_packet.h"
#include "ffx/chr_motion_names.h"

extern void *g_ChTableByKind[];
extern char g_ChrRomReadSrcFileName[];
extern u8 g_ChrRomTableMemLabel[];
extern char g_ChrEventMgrpMemLabelFmt[];
extern s16 g_ChrRomModuleByKind[];
extern s8 g_ChrRomFileCountByMask[];

void Ch_RomDataReadInit(void);


extern int (*g_CdSetModuleFunc)(int);

int Ch_RomGetNum(int id);
void Ch_RomReadChrCB(CdReadRequest *req);
INCLUDE_ASM("build/ee_asm/game/chr/ch_data", func_0011FA80);
INCLUDE_ASM("build/ee_asm/game/chr/ch_data", func_0011FB48);



s32 Ch_ReadSync(int unused)
{
    return g_CdReadSyncFunc();
}

#ifdef FFX_TARGET_OPM
extern char g_ChrRomReadFmt[];
#define CH_ROM_TRACE(index, mem) DebugPrintf(g_ChrRomReadFmt, g_CdSys.fileName.pc(index), mem)
#else
#define CH_ROM_TRACE(index, mem) ((void)0)
#endif

extern char g_ChrDataMemLabelFmt[];
extern char g_ChrMgrpMemLabelFmt[];
void *user_mallocTail(int size, int owner, const char *file, int line);
char *ch_create_name(int id);
char *ch_create_chrname(int id);

s32 Ch_DataRead(s32 id);
INCLUDE_ASM("build/ee_asm/game/chr/ch_data", func_0011FB80);



s32 Ch_DataReadSync(s32 h)
{
    s32 value0;

    value0 = Cache_CheckYet(1, h);
    if (value0 == 2)
    {
        yiAssert(0, g_ChrDataReadSyncAssertName, g_ChrDataReadSyncErrFmt, ch_create_name(h));
    }
    return value0;
}s32 Ch_MgrpRead(int id, int grp);
void Ch_RomReadEventMGRPcb(CdReadRequest *req);
INCLUDE_ASM("build/ee_asm/game/chr/ch_data", func_0011FD90);
INCLUDE_ASM("build/ee_asm/game/chr/ch_data", func_0011FF40);



s32 Ch_RomReadEventMGRPsync(s32 a)
{
    return g_CdChannelStateFunc(0xC, a);
}void *Ch_RomReadEventMGRP(int file, int x);


#ifndef FFX_PARTIAL_EE
/* Ch_RomGetNum selects the CD module by the high nibble of the ID.
 * File counts include the character and one file per enabled motion group. */
s16 g_ChrRomModuleByKind[8] PAL_DATA("chr_rom_modules") = {
    0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0
};
s8 g_ChrRomFileCountByMask[16] PAL_DATA("chr_rom_file_counts") = {
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5
};
#endif
