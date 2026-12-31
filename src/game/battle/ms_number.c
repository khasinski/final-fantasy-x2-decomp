/* tu_202 0x1d8078-0x1d8c28: low; ~Ms (config/tu_map.tsv) */
/* The numbers over the characters in battle. The damage code (ms_damage_apply.c) registers HP, MP and CTB changes and the
 * Overkill label; each digit is an entry with its own delay, age and color (green for recovery). MsBattleProcess ages
 * the entries every frame, and TODrawBtlWindow has them drawn with the battle windows. The file also projects the
 * cursor and number positions of each character to the screen and draws the Doom countdown. */
#include "common.h"
#include "ffx/battle_core_ext.h"
#include "ffx/battle_ids.h"
#include "ffx/battle_excel.h"
#include "ffx/battle_tables.h"
#include "ffx/battle_number_event.h"
#include "ffx/menu_screens.h"

enum {
    NUMBER_CAPACITY = 128,
    NUMBER_DIGITS_MAX = 9,
    NUMBER_DIGIT_WIDTH = 12,
    NUMBER_DIGIT_HEIGHT = 16,
    NUMBER_LIFETIME = 30,
    NUMBER_FADE_FRAMES = 4,
    NUMBER_X_MARGIN = 36,
    NUMBER_TOP = 34,
    NUMBER_BOTTOM = MENU_SCREEN_H - 24
};

/* The color index also selects how the glyph moves. */
enum { NUMBER_DAMAGE, NUMBER_RECOVERY, NUMBER_OVERKILL };

extern s8 g_BtlNumberLabelKind3[];
extern s8 g_BtlNumberLabelKind4[];
extern s8 g_BtlNumberLabelKind1[];
extern s8 g_BtlNumberLabelKind5[];
typedef struct NumAnimEntry {
    s8 x;
    s8 y;
    u8 alpha;
} NumAnimEntry;

extern NumAnimEntry g_BtlNumberFrames[];
int MsNumberPut(int character, int index, int glyph, int x, int y, int width, int height, int lifetime, int color, int flags);
int TOBtlSetDamageValue(s16 x, s16 y, int val, u8 r, u8 g, u8 b, u8 a);

void MsNumberInit(void);
void MsNumberGetMem(void);
void MsNumberFreeMem(void);


void MsGsPosToScreenPos(int gsX, int gsY, int *screenX, int *screenY)
{
    if (screenX != 0) {
        *screenX = gsX / 16 - MENU_ORIGIN_X;
    }
    if (screenY != 0) {
        *screenY = gsY / 16 - MENU_ORIGIN_Y;
    }
}

#include "vu0.h"

void MsMulMatrix(void *dst, void *a, void *b);
float MsRotTransPers(void *screen, void *matrix, void *vertex, int mode);
int MsGetChrOrgCenterPos(int id, void *pos);
struct Chr;

void MsCalcCursorPos(void);
INCLUDE_ASM("build/ee_asm/game/battle/ms_number", func_001E27C8);



/* Least significant digit first. A negative value selects a label without digits. */
int MsNumberDigits(int v, u8 **out) {
    int n = 0;
    if (v >= 0) {
        do {
            g_BtlNumberDigits[n++] = v % 10;
            v /= 10;
        } while (v != 0 && n < NUMBER_DIGITS_MAX);
    }
    if (out != 0) {
        *out = g_BtlNumberDigits;
    }
    return n;
}void MsNumberCalcProcess(void);
void MsNumberDrawProcess(void);
int MsNumberRegist(int chr, int kind, int value, int pairedValue, int unused, int effectFlags, int displayFlags);
int MsNumberPut(int character, int index, int glyph, int x, int y, int width, int height, int lifetime, int color, int flags);


#ifndef FFX_PARTIAL_EE
/* MsNumberRegist walks a zero-terminated glyph list for each label. */
s8 g_BtlNumberLabelKind3[] PAL_DATA("btl_number_label3") = { 0x3b, 0 };
s8 g_BtlNumberLabelKind4[] PAL_DATA("btl_number_label4") = { 0x3c, 0 };
s8 g_BtlNumberLabelKind1[] PAL_DATA("btl_number_label1") = { 0x3a, 0 };
s8 g_BtlNumberLabelKind5[] PAL_DATA("btl_number_label5") = { 0x3d, 0 };

/* X offset, upward displacement and alpha for successive frames of one
 * glyph. MsNumberDrawProcess applies the fade-out separately. */
NumAnimEntry g_BtlNumberFrames[32] PAL_DATA("btl_number_frames") = {
    { 0,  0,  32 }, { 0,  3,  60 }, { 0,  6,  84 }, { 0,  8, 104 },
    { 0, 10, 120 }, { 0, 11, 128 }, { 0, 12, 128 }, { 0, 11, 128 },
    { 0, 10, 128 }, { 0,  8, 128 }, { 0,  6, 128 }, { 0,  3, 128 },
    { 0,  0, 128 }, { 0,  2, 128 }, { 0,  3, 128 }, { 0,  2, 128 },
    { 0,  0, 128 }, { 0,  1, 128 }, { 0,  0, 128 }, { 0,  0, 128 },
    { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 },
    { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 },
    { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 }, { 0,  0, 128 },
};
#endif
