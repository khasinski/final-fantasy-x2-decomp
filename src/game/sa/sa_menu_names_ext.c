/* tu_118 0x170398-0x1709e0: low; unk_170398 (config/tu_map.tsv) */
/* Functions that the help menu and the hard disk menu (both sa_menu.c) call through tables. Most are the last
 * getters for ability names of a monster record, continued from sa_menu_names.c. One returns the size in sectors of one
 * of the 50 file groups of the disc that can be installed on the hard disk. The others change data: a byte or bit of
 * the event flags in the save, the flag that lets such a group be read from the hard disk, and paying gil. */
#include "common.h"
#include "ffx/yi_map.h"
#include "ffx/chr_menu_ext.h"
#include "ffx/atel_movie.h"
#include "ffx/tex_anim.h"

char *KernelMonsterLuluWeaponAbility3(int i);
char *KernelMonsterLuluWeaponAbility4(int i);
char *KernelMonsterLuluWeaponAbility5(int i);
char *KernelMonsterLuluWeaponAbility6(int i);
char *KernelMonsterLuluWeaponAbility7(int i);
char *KernelMonsterLuluArmorAbility0(int i);
char *KernelMonsterLuluArmorAbility1(int i);
char *KernelMonsterLuluArmorAbility2(int i);
char *KernelMonsterLuluArmorAbility3(int i);
char *KernelMonsterLuluArmorAbility4(int i);
char *KernelMonsterLuluArmorAbility5(int i);
char *KernelMonsterLuluArmorAbility6(int i);
char *KernelMonsterLuluArmorAbility7(int i);
char *KernelMonsterRikkuWeaponAbility0(int i);
char *KernelMonsterRikkuWeaponAbility1(int i);
char *KernelMonsterRikkuWeaponAbility2(int i);
char *KernelMonsterRikkuWeaponAbility3(int i);
char *KernelMonsterRikkuWeaponAbility4(int i);
char *KernelMonsterRikkuWeaponAbility5(int i);
char *KernelMonsterRikkuWeaponAbility6(int i);
char *KernelMonsterRikkuWeaponAbility7(int i);
char *KernelMonsterRikkuArmorAbility0(int i);
char *KernelMonsterRikkuArmorAbility1(int i);
char *KernelMonsterRikkuArmorAbility2(int i);
char *KernelMonsterRikkuArmorAbility3(int i);
char *KernelMonsterRikkuArmorAbility4(int i);
char *KernelMonsterRikkuArmorAbility5(int i);
char *KernelMonsterRikkuArmorAbility6(int i);
char *KernelMonsterRikkuArmorAbility7(int i);
s64 Thunk_hdd_head_sectors(s32 i);


void KernelSetEventByte(int index, int value) {
    ((u8 *)MsGetSaveEventFlag())[index] = value;
}

void KernelSetEventBit(int bit, int on) {
    u8 *byte = (u8 *)MsGetSaveEventFlag() + bit / 8;
    int mask = 1 << (bit & 7);

    *byte &= ~mask;
    if (on != 0) {
        *byte |= mask;
    }
}void Thunk_SetTableEntry(int index, int value);
void Thunk_MsPayGIL(int cost);

