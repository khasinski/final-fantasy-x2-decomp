/* tu_163 0x19d040-0x19d3c0: low; ~Yn (config/tu_map.tsv) */
/* Access to special objects of the field and battle background. The main part sets position, angle, matrix and
 * texture speed of the sea particle effect; the special battle scenes in ms_turn.c use it to turn the sea with an
 * enemy. The rest places the two ends of a particle simulation object, starts and ends one special field effect for
 * event scripts, and saves the guide map limit before a battle and restores it after. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/field_particle.h"
sptr Yn_PSimGetHandle_Inner(int index);
int func_0019D068(void);
sptr Yn_PSimGetHandle(int index);
void Yn_PSimSetPos(void *sim, int end, float *pos);
void func_0019D0B0(void);
void func_0019D0B8(void);
YnSeaWork *Yn_SeaGetWork(void);
void Yn_SeaSetAng(float *angles);
float *Yn_SeaGetAng(void);
void Yn_SeaSetPos(float *pos);
float *Yn_SeaGetPos(void);
void Yn_SeaSetMatrix(void *matrix);
void Yn_SeaResetMatrix(void);
Matrix4 *Yn_SeaGetMatrix(void);
void Yn_SeaSetUvSpd(float x, float y);
float *Yn_SeaGetUvSpd(void);


void Yn_SeaWaveOn(void)
{
    YnSeaWork *obj;

    obj = Yn_SeaGetWork();
    if (obj != 0) {
        obj->flags &= ~SEA_NO_WAVES;
    }
}void Yn_SeaWaveOff(void);
void func_0019D2B8(void);
void func_0019D2C0(void);
void func_0019D2C8(void);
void func_0019D2D0(void);
INCLUDE_ASM("build/ee_asm/game/rc/ynSea", func_001AC350);



void Yn_FPm173Start(int a, int b, int c, int unused)
{
    void *p;

    p = Yn_SceneGetObject(0x20008, 0);
    if (p != 0) {
        rcbgFPm173Start(p, a, b, c);
    }
}

void Yn_FPm173End(void)
{
    void *p;

    p = Yn_SceneGetObject(0x20008, 0);
    if (p != 0) {
        rcbgFPm173End(p);
    }
}void Yn_BattleBegin(void);
void Yn_Dummy(void);

