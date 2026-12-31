/* tu_182 0x1b3388-0x1b4100: medium; ~Ms (config/tu_map.tsv) */
/* Two tables of the battle data. The first part looks up the encounter list: area, group and member, for the code in
 * ms_battle.c that picks and starts battles. The second part reads battle positions from the formation table of the
 * scene: places of party, aeons and monsters, their escape places, and the place of the summoner beside each aeon. It
 * also puts the characters in place after an aeon was summoned. */
#include "common.h"
#include "vu0.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_excel.h"
#include "ffx/field_particle.h"
#include "ffx/battle_party_stats.h"
#include "ffx/yi_snd_req.h"

void MsCopyPointsOffset(u8 *src_base, u8 *dst_base, int idx);
void MsAddPoint(float *dst, float *a, float *b);
void MsDivVector(float *v, float s);
float cosf(float x);
float sinf(float x);

void MsBtlListInit(void);
BattleFieldEntry *MsBtlListField(int i);
INCLUDE_ASM("build/ee_asm/game/battle/ms_formation", func_001C3120);
INCLUDE_ASM("build/ee_asm/game/battle/ms_formation", func_001C3168);



BattleEncounterTable *MsBtlListEncount(int id) {
    return (BattleEncounterTable *)(g_MsBtlEncounterFile + MsBtlListField(id)->encounterOffset);
}BattleEncounterGroup *MsBtlListGroup(int a, int n);
INCLUDE_ASM("build/ee_asm/game/battle/ms_formation", func_001C31E0);



int MsBtlListCDpos(int id, int *group, int *member) {
    BattleFieldEntry *field = MsBtlListField(id);
    BattleEncounterTable *enc = MsBtlListEncount(id);
    BattleEncounterGroup *grp;
    int base;
    int i;

    if (*group < 0 || *group >= enc->groupCount) {
        *group = 0;
    }
    base = 0;
    for (i = 0; i < *group; i++) {
        base += MsBtlListGroup(id, i)->memberCount;
    }
    grp = MsBtlListGroup(id, *group);
    if (*member < 0 || *member >= grp->memberCount) {
        *member = 0;
    }
    return field->memberBase + base + *member;
}int MsBtlListFieldNum(int id);
int MsBtlGetPos(int mode, BtlChr *chr, int formation, int type, int idx, float *out);
void MsSelectRandomFormation(int partyCount);
INCLUDE_ASM("build/ee_asm/game/battle/ms_formation", func_001C3348);
INCLUDE_ASM("build/ee_asm/game/battle/ms_formation", func_001C33C8);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_formation/rodata", jtbl_0048B510);



void MsCopyPointsOffset(u8 *src_base, u8 *dst_base, int idx)
{
    BattleFormation *s = (BattleFormation *)src_base;
    BattleFormationFull *d;
    float *in;
    float *out;
    int i;
    int j;
    int n;
    int cnt;

    if (idx >= 0 && idx < s->formationCount) {
        d = (BattleFormationFull *)dst_base;
        s += idx;
        cnt = d->header.formationCount;
        for (i = 0; i < cnt; i++) {
            in = (float *)(src_base + s->partyOffset);
            n = s->partyCount;
            if (d->header.partyCount < n) {
                n = d->header.partyCount;
            }
            out = (float *)(dst_base + d->header.partyOffset);
            for (j = 0; j < n; j++) {
                out[0] = in[0] + d->origin[0];
                out[1] = in[1] + d->origin[1];
                out[2] = in[2] + d->origin[2];
                in += 4;
                out += 4;
            }
            d++;
        }
    }
}void MsSelectRandomFormation3(void);
s8 MsBtlGetFormationCount(void);
void MsPushBtlPosAll(void);
void MsPushBtlPos(BtlChr *chr);
void MsPopBtlPosAll(void);
void MsPopBtlPos(BtlChr *chr);
void MsGetSummonerPos(BtlChr *chr, int id, int mode, float *out);


int MsSetChrDirF(int id, float dir);

void MsSetChrPosAfterSummon(int summoner, int unusedId, int unusedFlag);

