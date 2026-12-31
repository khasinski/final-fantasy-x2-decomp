/* tu_187 0x1b89d8-0x1ba7d0: low; ~Ms (config/tu_map.tsv) */
/* Fills the battle records of all characters when a battle is loaded. Party members and aeons get their values from
 * the save data, monsters from their monster file. For each of them it also builds the lists of commands, and for the
 * party the lists of weapons and armor. Other functions read and set the known and disabled commands of a character.
 * The record lookup by id for the data tables is here too; battle and menu code use it. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_excel.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/battle_party_stats.h"
#include "ffx/yi_snd_req.h"
#include "ffx/battle_fx_ext.h"
#include "ffx/battle_misc_ext.h"
#include "ffx/battle_ids.h"

enum {
    MODEL_AL_BHED_RIKKU = 0x29,
    MODEL_MONSTER_BASE = 0x1000,
    PRIMARY_WEAPON_BASE = 0x5000,
    SECONDARY_WEAPON_BASE = 0x5100,
    MOTION_GROUND = 1,
    MOTION_SWIM = 3,
    MOTION_NORMAL_SPEED = 0x100,
    PARTY_ACTIVE_SLOTS = 3,
    /* Both copy loops compare signed counters on EE. */
    PARTY_RESERVE_SLOTS = (int)sizeof(g_MsPartyReserveList),
    SAVED_NAME_BYTES = (int)sizeof(SaveCharacterName),
    SPECIAL_NO_ZANMATO = 1 << 9
};

enum {
    COMMAND_KNOWN = 1,
    COMMAND_DISABLED = 2,
    COMMAND_ROWS = 320,
    COMMAND_PERSONAL_WORDS = 6,
    COMMAND_SHARED_WORDS = 16,
    COMMAND_WINDOW_SLOTS = 20,
    COMMAND_SIDE_SLOTS = 8,
    MENU_SUBMENU = 8,
    MENU_WEAPON = 7,
    MENU_ARMOR = 15
};

float MsGetChrBetweenDist(int a, int b) {
    float va[4];
    float vb[4];
    float ra, rb;

    MsGetChrPos(a, va);
    ra = MsGetChrWidth(a);
    MsGetChrPos(b, vb);
    rb = MsGetChrWidth(b);
    return MsPointLen2D(va, vb) - ra - rb;
}void *MsGetExcelData(int id, ExcelTable *table, u8 **stringsOut);
int MsGetExcelDataNum(ExcelTable *table, int i);
void MsBtlInitItemMem(void);
void MsBtlGetItemMem(void);
void MsBtlFreeItemMem(void);
int MsGetChrID(BtlChr *actor);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CA7C0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CA8B0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CA8D0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CA9C0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CA9F8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAA78);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAB18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAB48);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAB58);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CABA0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CABD8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAC48);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAC90);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CACE0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAE40);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAFA8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CAFF8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CB080);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CB0E0);



/* clamp(val, lo, hi) */
int MsCheckRange(int val, int lo, int hi) {
    if (val < lo) {
        val = lo;
    }
    if (val > hi) {
        val = hi;
    }
    return val;
}void MsCheckStatus(void);


extern PlayerCommandData g_MsPlayerCommandData;
void MsSetRamChrParam(int id);
int MsSetChrImageDamageAttack(void *c);
void MsBuildGearList(int id);

void MsSetRamChrData(void);
void MsSetRamMonData(void);
int MsGetChrCommandFlag(int id, int command);
void MsSetRamChrCommand(int id, int command, int known);
void MsSetRamChrCommandUse(int id, int command, int disabled);
int MsChrUnableToAct(int id);


int MsGetSaveItemNum(int);

int MsGetCommandUse(int id, int cmd);
void MsSetCommandUse(int id, int cmd, int on);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CB298);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CB2E0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CB418);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBBC8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBC18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBCA8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBD38);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBDC8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBE20);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_chr_init/rodata", jtbl_0048B630);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_init", func_001CBFF0);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_chr_init/rodata", jtbl_0048B660);



int MsCheckIdBit(s16 *bits, int n) {
    int mask;
    n &= TABLE_ROW_MASK;
    mask = 1 << (n & 15);
    if (bits[n / 16] & mask) {
        return -1;
    }
    return 0;
}void MsClearStatus(s32 id, s32 dead);
void MsClearDamageSlots(BtlChr *p);
void MsSetRamChr(int unused, int id);


u8 *MsGetBattleList(int mode, int *out);

void MsSetRamChrAbility(int id, BtlChr *chr);
void MsBuildGearList(int id);


#ifndef FFX_PARTIAL_EE
/* MsGetChrID maps the first eight party slots and ten summon slots
 * to their base character models before any event-specific override. */
int g_MsChrModelIds[BTL_PLAYER_SLOTS] PAL_DATA("ms_chr_models") = {
    1, 2, 3, 4, 5, 6, 7, 8,
    0x3001, 0x3002, 0x3003, 0x3004, 0x3006,
    0x3007, 0x3008, 0x3009, 0x300a, 0x300b,
};

/* MsBtlGetItemMem allocates the 31 window records on the heap. */
BtlPlyWin *btl_ply_win PAL_DATA("ms_player_windows") = 0;
#endif
