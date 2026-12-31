/* tu_022 0x115e70-0x116cb8: low; ~Sg (config/tu_map.tsv) */
/* Field control of the player character. Sg_ControlMain reads the pad once per main loop, and in debug mode lets it
 * change how many game steps run per picture. Sg_ControlPlayer, called for each step, turns the left stick or the
 * direction buttons into a speed and a direction relative to the camera for the character set with Sg_SetPlayer. The
 * small setters give scripts control over speed, fixed direction and diving. */
#include "common.h"
#include "vu0.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/globals.h"

void Sg_SetPlayer(Chr *v)
{
    g_SgPlayerChr = v;
    g_SgPlayerInputUp = 0;
    g_SgPlayerInputDown = 0;
    g_SgPlayerInputRight = 0;
    g_SgPlayerInputLeft = 0;
}Chr *Sg_GetPlayer(void);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D300);



int Sg_GetPlayerPos(float *out)
{
    float x, y, z;

    if (g_SgPlayerChr == 0) {
        return 1;
    }
    Ch_GetPos(g_SgPlayerChr, &x, &y, &z);
    out[0] = x;
    out[1] = y;
    out[2] = z;
    return 0;
}void func_00115F10(void);
s32 func_00115F28(void);
void Sg_SetPlayerCameraFollowBit0(int v);
s32 Sg_GetPlayerCameraFollowBit0(void);
void Sg_SetPlayerCameraFollowBit1(int v);
s32 Sg_GetPlayerCameraFollowBit1(void);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D370);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D388);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D398);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D3C0);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D3D0);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D3F8);



void func_00115FB0(void)
{
    D_003038E8 = (D_003038E8 + 1) & 1;
    if (ffx_debugmode) {
        if (D_003038E8) {
            func_2031678(0);
        } else {
            func_2031678(1);
        }
    }
}s8 Sg_GetLRButtonMode(void);
int Sg_SetLRButtonMode(s32 v);
void Sg_SetExecSpecialSpeed(s8 v);
s8 Sg_GetExecFrames(void);
void Sg_SetExecFrames(s32 v);
s8 Sg_GetExecStep(void);
s32 Sg_GetCurExecFrames(void);
s32 Sg_GetIgnoreID(void);


extern u8 g_SgPadLeftStickX;
extern u8 g_SgPadLeftStickY;
extern s32 g_SgPadHeldPrev;

void Sg_ControlMain(void);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D450);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D460);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D470);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D480);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D490);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D4B8);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D4C8);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D510);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D520);



void Sg_PlayerSetSpeed(s32 a, float v)
{
    switch (a) {
    case 1:
        g_SgPlayerSpeed1 = v;
        break;
    case 2:
        g_SgPlayerSpeed2 = v;
        break;
    case 0x12:
        g_SgPlayerSpeed12 = v;
        break;
    case 0x13:
        g_SgPlayerSpeed13 = v;
        break;
    }
}

extern s8 g_SgPlayerDirFixEnable;
extern float g_SgPlayerDirFixAngle;

#ifdef FFX_TARGET_OPM
extern char g_SgPlayerAngleExpr[], g_SgPlayerCommonHeader[], g_SgPlayerAngleFmt[];
void Sg_AssertMsg(int flag, const char *expr, const char *file, int line, char *fmt, int pc, ...);
#endif

static inline float player_direction_radians(float degrees)
{
    float radians = degrees * 3.141592f / 180.0f;

#ifdef FFX_TARGET_OPM
    if (!(radians < 62.83184f && radians > -62.83184f)) {
        int ra;

        MIPS_STORE_RA_T7(&ra);
        Sg_AssertMsg(2, g_SgPlayerAngleExpr, g_SgPlayerCommonHeader, 119, g_SgPlayerAngleFmt, ra, radians);
        return radians;
    }
#endif
    while (radians > 3.141592f) {
        radians -= 3.141592f * 2.0f;
    }
    while (radians < -3.141592f) {
        radians += 3.141592f * 2.0f;
    }
    return radians;
}void Sg_PlayerSetDirFix(int enabled, float degrees);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D748);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D7C0);



void Sg_CameraYawStore(void)
{
    g_SgPlayerCameraYaw = Sg_CameraGetYaw();
    g_SgPlayerDirOffset = 0;
}void Sg_PlayerSetDiving(int v);
void Sg_PlayerSetControlAngle(float degrees);
void Sg_PlayerInitAll(void);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D890);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D8A0);
INCLUDE_ASM("build/ee_asm/game/main/sg_player", func_0011D968);



void Sg_PlayerInitDefault(void)
{
    Sg_PlayerInitAll();
    Sg_PlayerSetSpeed(1, 16.0f);
    Sg_PlayerSetSpeed(2, 34.0f);
    Sg_PlayerSetSpeed(0x12, 20.0f);
}

extern s32 g_SgPlayerPadDir;
extern s32 g_SgPlayerPadDirPrev;
extern float g_SgPlayerStickDirPrev;
extern s32 g_SgPlayerStickRawX;
extern s32 g_SgPlayerStickRawY;

float sqrtf(float);
double atan2(double y, double x);

void Sg_ControlPlayer(void);


#ifndef FFX_PARTIAL_EE
/* Initial input state. func_00115F10 toggles the first word independently. */
s32 D_003038E0 PAL_DATA("sg_toggle") = 1;
s8 g_SgPlayerCameraFollowFlags PAL_DATA("sg_camera_follow") = 3;
s8 g_SgExecFrames PAL_DATA("sg_exec_frames") = 1;
#endif
