/* tu_185 0x1b63b8-0x1b72f0: low; ~Ms (config/tu_map.tsv) */
/* Size, position and direction of a battle character by its id. It returns height and width, the points at the feet,
 * centre and top of the model (with a shift for flying or underwater characters), and sets position, gravity,
 * direction and the turn towards a target. It also answers whether a character is dead, poisoned, petrified or a
 * zombie, and projects the place of the enemy overdrive bar for to_btl_target.c. */
#include "common.h"
#include "vu0.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_excel.h"
#include "ffx/field_particle.h"
float MsGetChrHeight(int id);
float MsGetChrWidth(int id);
float MsGetChrCamWidth(int id);
float MsGetChrCamHeight(int id);
int MsGetChrStatDeath(int id);
int MsGetChrStatPoison(int arg);
s8 MsGetChrStatStone(int id);
int MsGetChrStatZombie(int arg);
int MsGetChrStatWeak(int arg);
void MsGetTransChrPos(BtlChr *c, float *out);
void MsGetChrPosFromBtlChr(BtlChr *c, float *v);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C7E88);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C7F08);



int MsGetChrPos(int id, float *pos) {
    if (MsBtlChrNumCheck((u8)id)) {
        MsGetChrPosFromBtlChr(MsGetChr((u8)id), pos);
    }
    return 0;
}int MsGetChrTopPos(int a, float *v);
int MsGetChrCenterPos(int a, float *v);
int MsGetChrBottomPos(int id, float *pos);
int MsGetChrOrgCenterPos(int id, float *pos);
float MsGetChrTargetDir(int id, float a);
int MsGetChrScale(int arg, float *out);
int MsSetChrPos(int arg, float *v);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8010);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C80C0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8160);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8200);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C82D0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8380);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C83F0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8468);



int MsSetChrPos2D(u8 id, float *v) {
    if (MsBtlChrNumCheck(id) != 0) {
        Chr *c = MsGetChr(id)->chr;
        if (c != 0) {
            Ch_SetPos(c, v[0], v[2]);
            return -1;
        }
    }
    return 0;
}int MsSetChrPosReset(int id, float *v);
INCLUDE_ASM("build/ee_asm/game/battle/ms_chr_pos", func_001C8548);



void MsSetBindToElem(int aArg, int b, int c) {
    u8 a = aArg;
    Chr *s1;
    Chr *s0;
    float v[4];
    if (MsBtlChrNumCheck(a) != 0) {
        s1 = MsGetChrHandle(a);
        if (s1 != 0) {
            if (b >= 0) {
                s0 = MsGetChrHandle((u8)b);
                if (s0 != 0) {
                    Ch_BindToElem(s1, s0, c);
                    Ch_OptposGet(s0, c, v);
                    MsSetChrPos(a, v);
                }
            } else {
                Ch_BindToElem(s1, 0, c);
            }
        }
    }
}int MsSetChrGravity(int id, int v);
int MsGetChrDir(int arg, float *out);
float MsGetChrBtlDir(int arg);
int MsSetChrRot(int arg, float v);
int MsSetChrDirF(int arg, float v);
int MsGetChrMotionLevel(int arg);
int MsSetChrMotionLevel(int arg, int v);


void *MsGetScreenMatrix(void);
void MsMulMatrix(void *dst, void *a, void *b);
float MsRotTransPers(void *dst, void *mat, void *src, int flag);
float MsGetChrGround(int id);

int MsGetChrLimitBarFlag(int id);
int MsSetChrDirTarget(int id, int a, int b, int c, int d, int e);
void MsSetChrDirLeave(u8 id);

