/* tu_219 0x1f3280-0x1f4818: low; ~TOBtlDrawWeaponAbilityWindow (config/tu_map.tsv) */
/* Text and numbers in the large message font for menus and battle windows. The main routine draws a string with its
 * control codes for color, line break, button icons and inserted words; the other functions are variants with fixed
 * color, transparency, centering or right alignment, either into a given packet or into the current one. The first
 * function draws the ability list of the equipment under the cursor of the battle weapon window. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/message_text.h"
#include "ffx/menu_screens.h"

void TODrawScissorXYWH(int x, int y, int w, int h);
void TOMkpBtlWindowFrame(int x, int y, int w, int h);
void *TOAddPktMenuIcon(void *list, int x, int y, u8 icon);

void TOBtlDrawWeaponAbilityWindow(int id, int x, int y);
void TOMkpMenuWeaponNameIcon(int id, int x, int y, int clut);
void TOMkpMesValue(int value, int x, int y, int clut);
void TOMkpValueFontLClutRight(int value, int x, int y, int clut);
void TOMkpMesValueType(int digits, int value, int x, int y, int clut);
void TOMkpValueFontLClutRightType(int digits, int value, int x, int y, int clut);
void TOMkpEasyMesFontLCenter(u8 *text, int x, int y);
void TOMkpBaseMesFontPlainRight(u8 *text, int x, int y);
void TOMkpBaseMesFontRight(u8 *text, int x, int y, int clut);
int TOMkpBaseMesFontPlain(void *text, int x, int y);
void TOMkpBaseMesFont(void *text, int x, int y, int clut);
void TOMkpBaseMesFontAlpha(void *text, int x, int y, int clut, int alpha);
void TOMkpBaseMesFontRGBA(void *text, int x, int y, int clut, int r, int g, int b, int a);
void TOMkpBaseMesFontL(int id, void *text, int x, int y);
void TOMkpBaseMesFontLClut(int id, void *text, int x, int y, int clut);
void TOMkpBaseMesFontLClutAlpha(int id, void *text, int x, int y, int clut, int alpha);
void TOMkpBaseMesFontLClutRGBA(int id, void *text, int x, int y, int clut, int r, int g, int b, int a);
void TOMkpBaseMesFontLClutTypeRGBA(int id, void *text, int x, int y, int clut, int fontMode, int r, int g, int b, int a);


#ifndef FFX_MSG_EARLY
void TOMkpMesFont1612Grey(void *text, int x, int y, int clut, int inter);

#endif

void *TOAdpValueFontLClutRightRGBA(void *list, int value, int x, int y, int clut, int r, int g, int b, int a);
void *TOAdpValueFontLClutRight(void *list, int value, int x, int y, int clut);
void *TOAddPktMesValueRGBA(void *list, int value, int x, int y, int clut, int r, int g, int b, int a);
void *TOAddPktMesValue(void *list, int value, int x, int y, int clut);
void *TOAddPktMesValueTypeRGBA(void *list, int digits, int value, int x, int y, int clut, int r, int g, int b, int a);
void *TOAddPktMesValueType(void *list, int digits, int value, int x, int y, int clut);
void *TOAdpValueFontLClutRightTypeRGBA(void *list, int digits, int value, int x, int y, int clut, int r, int g, int b, int a);
void *TOAdpValueFontLClutRightType(void *list, int digits, int value, int x, int y, int clut);
void *TOAddPktBaseMesFontPlain(void *list, void *text, int x, int y);


void *TOAddPktBaseMesFont(void *list, void *text, int x, int y, int clut)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, 0, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontAlpha(void *list, void *text, int x, int y, int clut, int alpha)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, 0, 0x80, 0x80, 0x80, alpha);
}

void *TOAddPktBaseMesFontRGBA(void *list, void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, 0, r, g, b, a);
}

void *TOAddPktBaseMesFontL(void *list, int id, void *text, int x, int y)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, 0, 0, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontLClut(void *list, int id, void *text, int x, int y, int clut)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, 0, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontLClutAlpha(void *list, int id, void *text, int x, int y, int clut, int alpha)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, 0, 0x80, 0x80, 0x80, alpha);
}void *TOAddPktBaseMesFontLClutRGBA(void *list, int id, void *text, int x, int y, int clut, int r, int g, int b, int a);
void *TOAddPktBaseMesFontLClutRGBA_copy(void *list, int id, void *text, int x, int y, int clut, int r, int g, int b, int a);


struct TextItem;
void *TOAddPktChangeMacro(int id, u8 *s, struct TextItem *it);

void *TOAddPktBaseMesFontLClutTypeRGBA(void *list, int id, void *text, int x, int y, int clut, int fontMode, int r, int g, int b, int a);


#ifndef FFX_MSG_EARLY
void *TOAddPktMesFont1612Grey(void *list, u8 *text, int x, int y, int clut, int inter);


u8 *TOGetFontInfoInterMode(u8 *s, void *out, int mode);

void *TOAddPktMesFont1612(void *list, u8 *str, int x, int y, int clut, int r, int g, int b, int a, int inter);

#endif
