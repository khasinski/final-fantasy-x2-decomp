/* tu_210 0x1e1f40-0x1e2360: low; ~Ms (config/tu_map.tsv) */
/* Positional sound effects of the battle. Up to 16 playing sounds are kept in a list; the battle main loop calls the
 * update every frame, which sets volume and pan of each sound from its position, runs fade-outs and drops sounds that
 * have ended. The position is the center of the character at the start of the sound; following the character is
 * possible, but no caller uses it. New sounds come mostly from the character sound functions in ms_chr_sound.c. */
#include "common.h"
#include "ffx/battle_menu_ext.h"
#include "ffx/battle_excel.h"
#include "ffx/battle_tables.h"
#include "ffx/battle_party_stats.h"
#include "ffx/battle_number_event.h"
#include "vu0.h"

void MsSEP3Dinit(void);


void MsSEP3DPos(int mode, int a, float *pos)
{
    int kind = mode & 0xFFFFFEFF;

    switch (kind) {
    case 1:
        MsGetChrPos(a, pos);
        break;
    case 2:
        MsGetChrTopPos(a, pos);
        break;
    case 3:
        MsGetChrCenterPos(a, pos);
        break;
    case 4:
        MsGetChrBottomPos(a, pos);
        break;
    }
}Sep3dNode *MsSEP3DFind(int key);


extern s8 g_BtlSep3dOff;

int MsSEP3Dregist(int mode, int id, int key, int flag, float *pos);
int MsSEP3Dprocess(void);
INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7AE8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7B18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7B48);
INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7D18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7E78);



int MsSEP3DfadeOut(u32 a, int val)
{
    int r = 0;
    Sep3dNode *m = MsSEP3DFind(a);

    if (m != 0 && m->fadeFrames == 0) {
        m->fadeFrames = val;
        r = 1;
        m->fadeLeft = val;
    }
    return r;
}int MsSEP3DfadeOutAll(int v);


INCLUDE_ASM("build/ee_asm/game/battle/ms_sep3d", func_001E7F20);
