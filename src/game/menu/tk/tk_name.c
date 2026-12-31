/* tu_258 0x232c88-0x234910: low; ~Tk (config/tu_map.tsv) */
/* Name entry window: a grid of letters, a side list with commands such as delete, default name and finish, and the
 * line with the typed name. It names a character or an aeon and writes the result to the save data; without a target
 * it writes to a text field of the event save data. The key pages depend on the language. It is opened by the name
 * entry screen (tk_name_scene.c) and by the item screen for an aeon. */
#include "common.h"
#include "ffx/battle_ids.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_screens.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/op_pad.h"

/* Early releases also allow page changes while naming a character. */
#ifdef FFX_TARGET_JP
#define NAME_ENTRY_HAS_PAGES() 1
#elif defined(FFX_MSG_EARLY)
#define NAME_ENTRY_HAS_PAGES() (FFXGetLang() == 0)
#else
#define NAME_ENTRY_HAS_PAGES() (TOGetFFXLang() == 0 && MsGetSaveConfigEnglish() == 0 && g_TkMenuNameEntryChrId < 0)
#endif

enum { NAME_ENTRY_JP_COLUMNS = 8, NAME_ENTRY_INTL_COLUMNS = 10, NAME_ENTRY_CELLS = 32 };
#ifdef FFX_TARGET_JP
enum { NAME_ENTRY_COLUMNS = NAME_ENTRY_JP_COLUMNS };
#else
enum { NAME_ENTRY_COLUMNS = NAME_ENTRY_INTL_COLUMNS };
#endif

/* Keyboard messages encode two-byte glyphs with leads 06..2f. The
 * existing-name reader stops one earlier, treating 2f as a single byte. */
enum { NAME_LEAD_FIRST = 6, NAME_LEAD_LAST = 0x2F, NAME_SAVED_LEAD_LAST = 0x2E };

/* Each keyboard row uses three messages of five characters each. */
enum { NAME_KEY_BLOCK = 5, NAME_KEY_BLOCKS = 3, NAME_KEY_COLUMNS = NAME_KEY_BLOCK * NAME_KEY_BLOCKS };

/* Side commands live in Pt16.y. Row numbers coincide with command IDs
 * only on the layout that lists all three pages before Confirm. */
enum { NAME_SIDE_PAGE_0, NAME_SIDE_PAGE_1, NAME_SIDE_PAGE_2, NAME_SIDE_CONFIRM, NAME_SIDE_DELETE, NAME_SIDE_DEFAULT, NAME_SIDE_NONE };
enum { NAME_SINGLE_CONFIRM_ROW = 1, NAME_PAGED_CONFIRM_ROW = 3, NAME_PAGED_DELETE_ROW = 4 };

/* Texts for TOMenuGetNameMes, named after their use here */
enum {
    NAME_TEXT_ASK_CONFIRM = 0x2008, NAME_TEXT_YES = 0x2009, NAME_TEXT_NO = 0x200A,
    NAME_TEXT_HELP = 0x200B, NAME_TEXT_HELP_WORD = 0x200C, /* no character: a word for the event */
    NAME_TEXT_HELP_SUMMON = 0x204E /* an aeon, when the menu was opened for the name */
};

extern U4Id4 g_TkMenuNameEntryNoCharInfoJp;
extern U4Id4 g_TkMenuNameEntryNoCharInfoIntl;

U4Id4 *MenuNameEntry_GetCharInfo(void);
Pt16 *MenuNameEntry_CursorTable(void);
void MenuNameEntry_LoadLayout(void);
void MenuNameEntry_Commit(void);
void MenuNameEntry_ParseName(u8 *text);
void MenuNameEntry_LoadDefaultName(int chr);
void MenuNameEntry_CharWindowInitNop(Task *window);
void MenuNameEntry_CharWindowCtrlNop(Task *window);
void MenuNameEntry_DrawTargetFace(Task *window);
int MenuNameEntry_CharWindowCanClose(Task *window);
Task *MenuNameEntry_OpenCharWindow(int chr);
void MenuNameEntry_SideWindowInitNop(Task *window);
void MenuNameEntry_SideWindowCtrlNop(Task *window);
void MenuNameEntry_DrawSideCursor(Task *unused, int x, int y);


#ifdef FFX_MSG_EARLY
/* The highlighted side command and the active keyboard page shared a slot. */
#define g_TkMenuNameEntryPage g_TkMenuNameEntryLastSide
#else
extern s32 g_TkMenuNameEntryPage;
#endif
extern s32 g_TkMenuNameEntryLastSide;
extern s32 g_TkMenuNameEntrySideFlag;
extern u8 *g_TkMenuNameEntryHelp;


void MenuNameEntry_DrawSideNames(Task *window);
int MenuNameEntry_SideWindowCanClose(Task *window);
int MenuNameEntry_SideSelectionCheck(Task *window, int index, int action);
Task *MenuNameEntry_RegistWindow(void);
void MenuNameEntry_WindowInitNop(Task *window);


/* zero-terminated id lists (three u16 per entry) */
extern u16 g_TkMenuNameEntryKeyPage2[], g_TkMenuNameEntryKeysIntl[], g_TkMenuNameEntryKeysJpEnglish[];
extern u16 *g_TkMenuNameEntryKeyPageTable[];

static inline u16 *MenuNameEntry_GetKeys(void)
{
#ifdef FFX_MSG_EARLY
    if (NAME_ENTRY_HAS_PAGES()) {
        return g_TkMenuNameEntryKeyPageTable[g_TkMenuNameEntryPage];
    }
#else
    if (TOGetFFXLang() == 0) {
        if (MsGetSaveConfigEnglish() == 0) {
            if (g_TkMenuNameEntryChrId < 0) {
                return g_TkMenuNameEntryKeyPageTable[g_TkMenuNameEntryPage];
            }
            return g_TkMenuNameEntryKeyPage2;
        }
        return g_TkMenuNameEntryKeysJpEnglish;
    }
#ifdef FFX_TARGET_INTL
    if (TOGetFFXLang() == 0x11 || TOGetFFXLang() == 0x12) {
        return g_TkMenuNameEntryKeysJpEnglish;
    }
#endif
#endif
    return g_TkMenuNameEntryKeysIntl;
}s32 MenuNameEntry_KeyRowCount(void);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_name", func_002598F8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_name", func_00259938);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_name", func_002599B0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_name", func_002599B8);



int MenuNameEntry_CursorCount(void) {
    Pt16 *entry = MenuNameEntry_CursorTable();
    int count;

    for (count = 0; entry->x != 0; entry++) {
        count++;
    }
    return count;
}

void MenuNameEntry_SetCell(int col, int row) {
    g_TkMenuNameEntryKeyCell = col + row * NAME_KEY_COLUMNS;
}void MenuNameEntry_TypeKey(void);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_name", func_00259AF8);



void MenuNameEntry_DeleteKey(void)
{
    int i = 0;

    do {
        if (g_TkMenuNameEntryChars[i].on == 0) {
            break;
        }
        i++;
    } while (1);
    if (i != 0) {
        i--;
        g_TkMenuNameEntryChars[i].on = 0;
    }
}

/* Steps of the window (MenuNameEntry_WindowCtrl), in order from 0 */
enum {
    NAME_ENTRY_START, NAME_ENTRY_WAIT_READ, NAME_ENTRY_OPEN, NAME_ENTRY_RESTART, NAME_ENTRY_INPUT, NAME_ENTRY_COMMIT,
    NAME_ENTRY_COMMITTED, NAME_ENTRY_ASK, NAME_ENTRY_ANSWER, NAME_ENTRY_CLOSE, NAME_ENTRY_FRAME_OUT, NAME_ENTRY_DONE
};

/* Pad input while the cursor is in the side column (pages, default name, delete, confirm). Returns 1 if the name was
   confirmed or the cursor moved; the caller does not use the result, but the merged tails show that there is one. */
static inline int MenuNameEntry_CtrlSideColumn(s32 *state, u32 rep, u32 trg, int entryCount)
{
    if (trg & OP_PAD_CIRCLE) {
        u16 id = MenuNameEntry_CursorTable()[g_TkMenuNameEntrySideCursor].y;

        switch (id) {
        case NAME_SIDE_PAGE_0:
        case NAME_SIDE_PAGE_1:
        case NAME_SIDE_PAGE_2:
#ifndef FFX_MSG_EARLY
            MenuNameEntry_SetCell(0, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
            g_TkMenuNameEntryInSide = 0;
            PLAY_SE(MENU_SE_CURSOR);
            g_TkMenuNameEntryPage = id;
            g_TkMenuNameEntryLastSide = id;
#else
            if (id != g_TkMenuNameEntryPage) {
                PLAY_SE(MENU_SE_CURSOR);
            }
            g_TkMenuNameEntryPage = id;
#endif
            break;
        case NAME_SIDE_CONFIRM:
#ifndef FFX_MSG_EARLY
            g_TkMenuNameEntryLastSide = id;
#endif
            if (g_TkMenuNameEntryChrId < 0) {
                PLAY_SE(MENU_SE_CURSOR);
                *state = NAME_ENTRY_COMMIT;
            } else if (g_TkMenuNameEntryChars[0].on != 0) {
                PLAY_SE(MENU_SE_CURSOR);
                *state = NAME_ENTRY_ASK;
                return 1;
            } else {
                PLAY_SE(MENU_SE_ERROR);
            }
            break;
        case NAME_SIDE_DEFAULT:
#ifndef FFX_MSG_EARLY
            g_TkMenuNameEntryLastSide = id;
#endif
            PLAY_SE(MENU_SE_CURSOR);
            MenuNameEntry_LoadDefaultName(g_TkMenuNameEntryChrId);
            break;
        case NAME_SIDE_DELETE:
#ifndef FFX_MSG_EARLY
            g_TkMenuNameEntryLastSide = id;
#endif
            if (g_TkMenuNameEntryChars[0].on != 0) {
                PLAY_SE(MENU_SE_CANCEL);
                MenuNameEntry_DeleteKey();
            } else {
                PLAY_SE(MENU_SE_ERROR);
            }
            break;
        case NAME_SIDE_NONE:
            break;
        }
    }
    if (rep & OP_PAD_UP) {
        g_TkMenuNameEntrySideCursor--;
        if (g_TkMenuNameEntrySideCursor < 0) {
            g_TkMenuNameEntrySideCursor = entryCount - 1;
        }
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_DOWN) {
        g_TkMenuNameEntrySideCursor++;
        if (g_TkMenuNameEntrySideCursor >= entryCount) {
            g_TkMenuNameEntrySideCursor = 0;
        }
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_RIGHT) {
#ifndef FFX_MSG_EARLY
        g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
        g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
#endif
        if (g_TkMenuNameEntrySideFlag == 0) {
            MenuNameEntry_SetCell(0, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
        }
        g_TkMenuNameEntryInSide = 0;
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_LEFT) {
#ifndef FFX_MSG_EARLY
        g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
        g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
#endif
        if (g_TkMenuNameEntrySideFlag == 0) {
            MenuNameEntry_SetCell(NAME_KEY_COLUMNS - 1, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
        }
        g_TkMenuNameEntryInSide = 0;
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    }
    return 0;
}void MenuNameEntry_WindowCtrl(Task *window);


extern s32 g_TkMenuNameEntryKeyColWidth;
extern s32 g_TkMenuNameEntryKeyRowHeight;
extern s16 g_TkMenuNameEntryKeyBlockPos0[];
extern s16 g_TkMenuNameEntryKeyBlockPos1[];
extern s16 g_TkMenuNameEntryKeyBlockPos2[];

void MenuNameEntry_DrawKeyCursor(Task *unused, int offsetX, int offsetY);
void MenuNameEntry_DrawTypedName(Task *unused);
void MenuNameEntry_DrawKeys(Task *unused);
void MenuNameEntry_Draw(Task *window);
int MenuNameEntry_WindowCanClose(Task *window);


extern char g_TkMenuNameEntryEmptyName[];
int TkMn2GetMenuMode(void);

Task *TkMenuOpenNameEntryWindow(int mode, int chr);
void MenuNameEntry_SleepWhenDone(void);


#ifndef FFX_PARTIAL_EE
extern u16 g_TkMenuNameEntryKeyPage0[], g_TkMenuNameEntryKeyPage1[];
u16 *g_TkMenuNameEntryKeyPageTable[3] PAL_DATA("key_pages") = {
    g_TkMenuNameEntryKeyPage0, g_TkMenuNameEntryKeyPage1, g_TkMenuNameEntryKeyPage2
};
#endif

#ifndef FFX_PARTIAL_EE
/* Message IDs and maximum input lengths for each of the 18 character slots. */
#define CHARACTER_NAMES { \
    {0x200D, 8}, {0x200D, 8}, {0x200D, 8}, {0x200D, 8}, {0x200D, 8}, {0x200D, 8}, \
    {0x200D, 8}, {0x200D, 8}, {0x200E, 8}, {0x200F, 8}, {0x2010, 8}, {0x2011, 8}, \
    {0x2012, 8}, {0x2013, 8}, {0x2014, 8}, {0x2015, 8}, {0x2016, 8}, {0x2017, 8} \
}
U4Id4 g_TkMenuNameEntryCharInfoJp[BTL_PLAYER_SLOTS] PAL_DATA("names_jp") = CHARACTER_NAMES;
U4Id4 g_TkMenuNameEntryCharInfoIntl[BTL_PLAYER_SLOTS] PAL_DATA("names_intl") = CHARACTER_NAMES;
#undef CHARACTER_NAMES

/* The first zero message ID terminates MenuNameEntry_CursorCount. */
Pt16 g_TkMenuNameEntryCursorTableIntl[5] PAL_DATA("cursor_intl") = {
    {0x2000, NAME_SIDE_PAGE_0}, {0x2003, NAME_SIDE_CONFIRM}, {0x2004, NAME_SIDE_DELETE}, {0x2005, NAME_SIDE_DEFAULT}, {0, 0}
};
Pt16 g_TkMenuNameEntryCursorTableJp[5] PAL_DATA("cursor_jp") = {
    {0x2002, NAME_SIDE_PAGE_2}, {0x2003, NAME_SIDE_CONFIRM}, {0x2004, NAME_SIDE_DELETE}, {0x2005, NAME_SIDE_DEFAULT}, {0, 0}
};
Pt16 g_TkMenuNameEntryCursorTableNoCharJp[6] PAL_DATA("cursor_other_jp") = {
    {0x2000, NAME_SIDE_PAGE_0}, {0x2001, NAME_SIDE_PAGE_1}, {0x2002, NAME_SIDE_PAGE_2},
    {0x2003, NAME_SIDE_CONFIRM}, {0x2004, NAME_SIDE_DELETE}, {0, 0}
};
Pt16 g_TkMenuNameEntryCursorTableNoCharIntl[4] PAL_DATA("cursor_other_intl") = {
    {0x2000, NAME_SIDE_PAGE_0}, {0x2003, NAME_SIDE_CONFIRM}, {0x2004, NAME_SIDE_DELETE}, {0, 0}
};
#endif

#ifndef FFX_PARTIAL_EE
/* MenuNameEntry_GetCharInfo handles names without a character slot. */
U4Id4 g_TkMenuNameEntryNoCharInfoJp PAL_DATA("name_other_jp") = { 0x200d, 8 };
U4Id4 g_TkMenuNameEntryNoCharInfoIntl PAL_DATA("name_other_intl") = { 0x200d, 10 };

/* Each keyboard row uses three message IDs. MenuNameEntry_KeyRowCount
 * scans through the last row to the terminating zero. */
u16 g_TkMenuNameEntryKeyPage1[] PAL_DATA("name_page1") = {
    0x2018, 0x2019, 0x201a,
    0x201b, 0x201c, 0x201d,
    0x201e, 0x201f, 0x2020,
    0x2021, 0x2022, 0x2023,
    0x2024, 0x2025, 0x2026,
    0x2027, 0x2028, 0x2029,
    0
};
u16 g_TkMenuNameEntryKeyPage0[] PAL_DATA("name_page0") = {
    0x202a, 0x202b, 0x202c,
    0x202d, 0x202e, 0x202f,
    0x2030, 0x2031, 0x2032,
    0x2033, 0x2034, 0x2035,
    0x2036, 0x2037, 0x2038,
    0x2039, 0x203a, 0x203b,
    0
};
u16 g_TkMenuNameEntryKeyPage2[] PAL_DATA("name_page2") = {
    0x203c, 0x203d, 0x203e,
    0x203f, 0x2040, 0x2041,
    0x2048, 0x2049, 0x204a,
    0x204b, 0x204c, 0x204d,
    0x2042, 0x2043, 0x2044,
    0x2045, 0x2046, 0x2047,
    0
};
u16 g_TkMenuNameEntryKeysIntl[] PAL_DATA("name_keys_intl") = {
    0x2018, 0x2019, 0x201a,
    0x201b, 0x201c, 0x201d,
    0x201e, 0x201f, 0x2020,
    0x2021, 0x2022, 0x2023,
    0x2024, 0x2025, 0x2026,
    0x2027, 0x2028, 0x2029,
    0x202a, 0x202b, 0x202c,
    0x202d, 0x202e, 0x202f,
    0x2030, 0x2031, 0x2032,
    0x2033, 0x2034, 0x2035,
    0
};
u16 g_TkMenuNameEntryKeysJpEnglish[] PAL_DATA("name_keys_jp_en") = {
    0x2018, 0x2019, 0x201a,
    0x201b, 0x201c, 0x201d,
    0x201e, 0x201f, 0x2020,
    0x2021, 0x2022, 0x2023,
    0x2030, 0x2031, 0x2032,
    0x2033, 0x2034, 0x2035,
    0
};
#endif
