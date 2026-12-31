/* tu_347 0x2d9730-0x2dba00: low; libgraph (config/tu_map.tsv) */
/* Global settings of the program: debug mode, language, video mode and the Asia flag, each with get and set
 * functions, the PC flag, which can only be read here, and a fixed default event mode. Debug mode can be changed only
 * while the PC flag is set. Setting the video mode also sets the cycle mode of the sound driver, and Sg_MainInit
 * picks the display mode from it. The atel, battle, movie, sound and tk modules read these settings. */
#include "common.h"
#include "ffx/op_trail.h"
#include "ffx/platform_sound_ext.h"
#include "ffx/op_sif_ext.h"
#include "ffx/platform_cd.h"
#include "ffx/platform_libc_ext.h"

int TkIsDebug(void)
{
    int ret = 0;

    if (g_FFXPcFlag != 0) {
        ret = ffx_debugmode != 0;
    }
    return ret;
}s8 FFXIsPC(void);
s8 FFXIsDebug(void);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DED8);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DEE8);



void FFXSetDebug(int on)
{
    if (g_FFXPcFlag != 0) {
        if (on) {
            on = 1;
        }
        ffx_debugmode = on;
    }
}

#ifdef FFX_TARGET_JP
int func_002CC1D0(void);

#else
void TkSetLang(int v);
s8 TkGetLang(void);
void FFXSetLang(int v);
int FFXGetLang(void);
void FFXSetVideoMode(int a);
int FFXGetVideoMode(void);


/* The US builds and both demos predate these two accessors. */
#ifndef FFX_NO_ASIA_MODE
u8 FFXGetAsiaMode(void);
void FFXSetAsiaMode(int v);

#endif
int FFXGetDefaultEventMode(void);


#ifndef FFX_PARTIAL_EE
/* TkGetLang and FFXGetVideoMode read these bytes independently. */
volatile u8 g_TkLang PAL_DATA("tk_language") = 6;
volatile u8 g_FFXVideoMode PAL_DATA("ffx_video_mode") = 1;
#endif

INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DF20);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DF30);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DF48);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DF50);
INCLUDE_ASM("build/ee_asm/game/platform/ffx_mode", func_0031DF70);
