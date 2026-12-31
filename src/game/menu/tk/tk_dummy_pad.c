/* tu_267 0x2414f0-0x2416c0: low; ~Tk (config/tu_map.tsv) */
/* Dummy controller of the menu: buttons and analog sticks that event scripts set in place of the real pad, used by
 * the menu tutorials. New values wait in a second slot and become current when TOMenuGetPadStatus (to_menu.c) reads
 * the pad for the frame. */
#include "common.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/particle_tables.h"
void TkMenuSetDummyControlerFlag(int flag);
int TkMenuGetDummyControlerFlag(void);
int TkMenuGetDummyControler(void);
int TkMenuGetDummyControlerR(void);
int TkMenuGetDummyControlerT(void);


int TOMenuGetDummyAnalogControler(int axis) {
    switch (axis) {
    case 2:
        return g_TkMenuDummyAnalogLeft[0];
    case 3:
        return g_TkMenuDummyAnalogLeft[2];
    case 0:
        return g_TkMenuDummyAnalogRight[0];
    case 1:
        return g_TkMenuDummyAnalogRight[2];
    }
    return 0x80;
}void TkMenuSetDummyControlerPending(int pad);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_dummy_pad", func_00237E00);



void TOMenuSetDummyAnalogControler(int axis, u8 value) {
    switch (axis) {
    case 2:
        g_TkMenuDummyAnalogLeft[1] = value;
        break;
    case 3:
        g_TkMenuDummyAnalogLeft[3] = value;
        break;
    case 0:
        g_TkMenuDummyAnalogRight[1] = value;
        break;
    case 1:
        g_TkMenuDummyAnalogRight[3] = value;
        break;
    }
}void TkMenuSndUpdate(void);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_dummy_pad", func_00237E78);



void TkMenuFlushDummyControler(void) {
    g_TkMenuDummyControler[0] = g_TkMenuDummyControler[1];
    g_TkMenuDummyControler[1] = 0;
    g_TkMenuDummyAnalogLeft[0] = g_TkMenuDummyAnalogLeft[1];
    g_TkMenuDummyAnalogLeft[1] = 0x80;
    g_TkMenuDummyAnalogLeft[2] = g_TkMenuDummyAnalogLeft[3];
    g_TkMenuDummyAnalogLeft[3] = 0x80;
    g_TkMenuDummyAnalogRight[0] = g_TkMenuDummyAnalogRight[1];
    g_TkMenuDummyAnalogRight[1] = 0x80;
    g_TkMenuDummyAnalogRight[2] = g_TkMenuDummyAnalogRight[3];
    g_TkMenuDummyAnalogRight[3] = 0x80;
}void TkMenuDraw(void);
void TkMenuInitDummyControler(void);

