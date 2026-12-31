/* tu_248 0x220f30-0x224430: medium; ~Tk (config/tu_map.tsv) */
/* The result screen after a battle, menu number 17 in the process table of the menu (tkmenuctrl.c). It counts the won
 * AP into the sphere levels of the party, then it shows the won items and equipment and counts up the gil. If the
 * inventory has no room for the new equipment, a last page lets the player swap it with owned pieces. At the end it
 * adds the items, clears the rewards (btlgetdata) and changes back to the field music or fades the music out. */
#include "common.h"
#include "ffx/battle_ids.h"
#include "ffx/menu_sound.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/op_pad.h"
#include "ffx/menu_screens.h"

/* Steps of the result screens, g_TkBtlEndState */
enum {
    BTLEND_START, /* without the fanfare */
    BTLEND_FANFARE, /* default: fanfare if the event asks for it */
    BTLEND_FANFARE_WAIT,
    BTLEND_FANFARE_CD,
    BTLEND_FANFARE_READ,
    BTLEND_FANFARE_STANDBY,
    BTLEND_END,
    BTLEND_END_MUSIC,
    BTLEND_END_FADE,
    BTLEND_AP_OPEN, /* AP into sphere levels */
    BTLEND_AP_SLIDE_IN,
    BTLEND_AP_COUNT_START,
    BTLEND_AP_COUNT,
    BTLEND_AP_COUNT_END,
    BTLEND_AP_WAIT,
    BTLEND_AP_SLIDE_OUT,
    BTLEND_NO_AP, /* nobody got AP: notice in place of the list */
    BTLEND_NO_AP_FADE_IN,
    BTLEND_NO_AP_NOTICE,
    BTLEND_NO_AP_WAIT,
    BTLEND_GIL_OPEN,
    BTLEND_GIL_NOTICE,
    BTLEND_GIL_FADE_IN,
    BTLEND_GIL_COUNT_START,
    BTLEND_GIL_COUNT,
    BTLEND_GIL_COUNT_END,
    BTLEND_GIL_WAIT,
    BTLEND_GIL_FADE_OUT,
    BTLEND_SPOILS_OPEN, /* no room for the equipment: swap page */
    BTLEND_SPOILS_ONLY, /* opened with the swap page */
    BTLEND_SPOILS_FADE_IN,
    BTLEND_SPOILS_START,
    BTLEND_SPOILS_SELECT,
    BTLEND_SPOILS_SCROLL,
    BTLEND_SPOILS_LEGEND, /* notice: a piece that stays behind is one of those of TkBtlEndCheckLegendWeapon */
    BTLEND_SPOILS_LEGEND_WAIT,
    BTLEND_SWAP_START, /* one side is chosen, the cursor is on the other */
    BTLEND_SWAP_SELECT,
    BTLEND_SWAP_SCROLL,
    BTLEND_SWAP_END,
    BTLEND_SWAP_LEGEND, /* as BTLEND_SPOILS_LEGEND */
    BTLEND_SWAP_LEGEND_WAIT,
    BTLEND_CLOSE,
    BTLEND_CLOSE_WAIT
};

/* Rec0E.state: the row of a character. Rows wait different times, so they slide in and out one after the other. */
enum { ENTRY_WAIT_IN, ENTRY_SLIDE_IN, ENTRY_SHOWN, ENTRY_WAIT_OUT, ENTRY_SLIDE_OUT, ENTRY_GONE };

enum { SPHERE_LEVEL_MAX = 99, BTLEND_FANFARE_MUSIC = 0x8A };

/* Item and equipment counts occupy bytes 0 and 2 at BattleRewards+0xd0.
 * The notice ignores the key item flag between them. */
enum { BTLEND_COUNTS_MASK = 0x00FF00FF, BTLEND_EQUIPMENT_SLOTS = 8 };
enum { BTLEND_OWNED, BTLEND_DROPS };
enum { BTLEND_OWNED_ROWS = 6, BTLEND_TOP_Y = 70, BTLEND_PAGE_HEIGHT = BTLEND_OWNED_ROWS * TK_ROW_HEIGHT };
enum { BTLEND_SCROLL_FULL = 4096, BTLEND_SCROLL_STEP = BTLEND_SCROLL_FULL / 5, BTLEND_PAGE_STEP = BTLEND_SCROLL_FULL / 15 };
enum { BTLEND_FADE_STEP = TK_FADE_FULL / 32, BTLEND_NOTICE_STEP = TK_FADE_FULL / 8, BTLEND_SLIDE_STEP = TK_FADE_FULL / 18 };
enum { BTLEND_COUNT_FRAMES = 189, BTLEND_FLASH_FRAMES = 15, BTLEND_MUSIC_FADE = 120 };

/* Message IDs in MsMenuGetBtlEndText, by where they appear. */
enum {
    BTLEND_HELP_AP = 0x4000, BTLEND_CAPTION_AP = 0x4004, BTLEND_CAPTION_DONE = 0x4005,
    BTLEND_HELP_GIL = 0x4006, BTLEND_HELP_SWAP = 0x4009, BTLEND_CAPTION_SWAP = 0x400A,
    BTLEND_TEXT_NO_AP = 0x4013, BTLEND_TEXT_NO_DROPS = 0x4014,
    BTLEND_TEXT_KEEP_ONE = 0x401B, BTLEND_TEXT_KEEP_MANY = 0x401C
};

int TkBtlEndCheckLegendWeapon(void);


void TOSetPair(u8 *previous, u8 *message)
{
    if (previous == 0) {
        g_BtlEndMessagePrev = g_BtlEndMessage;
    } else {
        g_BtlEndMessagePrev = previous;
    }
    g_BtlEndMessage = message;
    if (g_BtlEndMessagePrev == message) {
        g_BtlEndFadeTicker = TK_FADE_FULL;
    } else {
        g_BtlEndFadeTicker = 0;
    }
}void *TkBtlEndGetText(int textId);
void BtlEnd_SetFlag(void);
void TOBtlEndSetFlagMark(int chr, int index);
int BtlEnd_GetSP(int id);
s32 BtlEnd_GetApLeft(s32 id);
void BtlEnd_SetApLeft(s32 id, s32 ap);
int BtlEnd_AddSaveAP(int id, int ap);
int BtlEnd_GetNextAP(int id);
s32 BtlEnd_GetSaveNextAP(int id);
s32 BtlEnd_GetGil(void);
void BtlEnd_AddGil(s32 amount);
u32 BtlEnd_ApStep(int id);
s32 BtlEnd_GetDataGil(void);
void BtlEnd_AddAP(s32 id, s32 amount, s32 index);
int BtlEnd_CountApStep(int id, int index);
int BtlEnd_CountApSteps(void);
int BtlEnd_StepGil(void);
void BtlEnd_SetListState(int state);
int BtlEnd_StepEntry(int index);
void MsExchangeSaveWeapon(void);
SaveEquipment *BtlEnd_SelectedWeapon(void);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023AAB0);



void TOMenuFieldMusic(void)
{
    int cur;

    if (AtelGetKeepPlayStatusNoStopFanfare() == 0) {
        if (AtelGetKeepPlayStatusRecover() != 0) {
            if (AtelGetMusicNumber() >= 0) {
                cur = AtelGetMusicNumber();
                if (cur != SndGetNowPlayMusic()) {
                    SndMusicCrossStart(AtelGetMusicNumber(), BTLEND_MUSIC_FADE);
                }
            } else {
                SndMusicVolumeFadeOut(SndGetNowPlayMusic(), BTLEND_MUSIC_FADE);
            }
        } else {
            AtelRegistMusicNumber(-1);
            SndMusicVolumeFadeOut(SndGetNowPlayMusic(), BTLEND_MUSIC_FADE);
        }
    }
}

extern s16 g_BtlEndFadeMain;
extern s16 g_TkBtlEndFadeMainStep;
extern s16 g_BtlEndFadeGil;
extern s16 g_BtlEndFadeGilSpeed;
extern s16 g_BtlEndFadeSpoils;
extern s16 g_BtlEndFadeSpoilsSpeed;
extern s16 g_BtlEndFadeNotice;
extern s16 g_TkBtlEndFadeNoticeStep;
extern s32 g_BtlEndTextFrames;
extern s32 D_00693318;
extern s32 g_BtlEndEquipOverflow;
extern s32 g_BtlEndSaveWeaponCount;
extern s32 g_BtlEndSpoilWeaponScroll;
extern s32 g_BtlEndSpoilWeaponTarget;
extern s32 g_BtlEndSpoilWeaponSpeed;
extern u8 g_TkBtlEndHasAp;
extern u32 g_BtlGetDataCounts;
extern char g_TkBtlEndSeqScene4[];
extern char g_TkBtlEndSeqScene5[];
extern char g_TkBtlEndSeqScene6[];
void TODebugClearPrintFlag(void);
int AtelGetKeepPlayStatusFanfare(void);
int AtelGetKeepPlayStatusFadeIn(void);
void Sg_FadeIn(int frames);

/* One step of the result screens. A step that goes on at once calls the function again; the compiler makes a jump of it. */
static inline void TkBtlEnd_Step(s32 *state, int step, int pad, int rep, int trg)
{
    u8 *buf;
    int i;
    int allRowsDone;

    switch (step) {
    case BTLEND_START:
        *state = BTLEND_AP_OPEN;
        TkBtlEnd_Step(state, BTLEND_AP_OPEN, pad, rep, trg);
        return;
    case BTLEND_FANFARE:
        if (AtelGetKeepPlayStatusFanfare() != 0) {
            *state = BTLEND_FANFARE_WAIT;
        } else {
            *state = BTLEND_START;
        }
        break;
    case BTLEND_FANFARE_WAIT:
        *state = BTLEND_FANFARE_CD;
        break;
    case BTLEND_FANFARE_CD: {
        SysVt *cd = GetCD();

        if (TkSndReportStatus() == 0 && cd->sync(1) == 0) {
            *state = BTLEND_FANFARE_READ;
        }
        break;
    }
    case BTLEND_FANFARE_READ:
        if (SndGetNowPlayMusic() != BTLEND_FANFARE_MUSIC) {
            SndMusicRead(BTLEND_FANFARE_MUSIC);
            *state = BTLEND_FANFARE_STANDBY;
        } else {
            *state = BTLEND_START;
        }
        break;
    case BTLEND_FANFARE_STANDBY:
        if (SndSyncMusicStandby(0) == 0) {
            SndMusicStart(BTLEND_FANFARE_MUSIC);
            *state = BTLEND_START;
        }
        break;
    case BTLEND_AP_OPEN:
        TOSeqStartScene(1, g_TkBtlEndSeqScene4);
        if (g_TkBtlEndHasAp == 0) {
            TkBtlEnd_Step(state, BTLEND_NO_AP, pad, rep, trg);
            return;
        }
        *state = BTLEND_AP_SLIDE_IN;
        /* fall through */
    case BTLEND_AP_SLIDE_IN:
        allRowsDone = 1;
        for (i = 0; i < g_TkBtlEndListCount; i++) {
            allRowsDone &= BtlEnd_StepEntry(i);
        }
        if (allRowsDone != 0) {
            *state = BTLEND_AP_COUNT_START;
        }
        break;
    case BTLEND_AP_COUNT_START:
        *state = BTLEND_AP_COUNT;
        for (i = 0; i < g_TkBtlEndListCount; i++) {
            if (BtlEnd_GetSP(g_BtlEndListEntries[i].chr) < SPHERE_LEVEL_MAX) {
                SndSepPlaySimple(MENU_SE_REWARD_COUNT);
                break;
            }
        }
        /* fall through */
    case BTLEND_AP_COUNT:
        if (BtlEnd_CountApSteps() == 0) {
            *state = BTLEND_AP_COUNT_END;
        }
        if (rep & OP_PAD_CIRCLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            while (BtlEnd_CountApSteps() != 0) {
            }
            *state = BTLEND_AP_COUNT_END;
        }
        break;
    case BTLEND_AP_COUNT_END:
        SndSepStop(MENU_SE_REWARD_COUNT);
        *state = BTLEND_AP_WAIT;
        break;
    case BTLEND_AP_WAIT:
        if (rep & OP_PAD_CIRCLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            BtlEnd_SetListState(ENTRY_WAIT_OUT);
            *state = BTLEND_AP_SLIDE_OUT;
        }
        break;
    case BTLEND_AP_SLIDE_OUT:
        allRowsDone = 1;
        for (i = 0; i < g_TkBtlEndListCount; i++) {
            int done = BtlEnd_StepEntry(i);
            if (i == g_TkBtlEndListCount - 1) {
                if (done != 0) {
                    g_BtlEndFadeGilSpeed = BTLEND_FADE_STEP;
                }
            }
            allRowsDone &= done;
        }
        if (allRowsDone != 0) {
            *state = BTLEND_GIL_OPEN;
        }
        break;
    case BTLEND_NO_AP:
        *state = BTLEND_NO_AP_FADE_IN;
        break;
    case BTLEND_NO_AP_FADE_IN:
        if (g_BtlEndFadeMain == TK_FADE_FULL) {
            g_TkBtlEndFadeNoticeStep = BTLEND_NOTICE_STEP;
            *state = BTLEND_NO_AP_NOTICE;
        }
        break;
    case BTLEND_NO_AP_NOTICE:
        if (g_BtlEndFadeNotice == TK_FADE_FULL) {
            *state = BTLEND_NO_AP_WAIT;
        }
        break;
    case BTLEND_NO_AP_WAIT:
        if (rep & OP_PAD_CIRCLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            g_TkBtlEndFadeNoticeStep = -BTLEND_NOTICE_STEP;
            g_BtlEndFadeGilSpeed = BTLEND_FADE_STEP;
            *state = BTLEND_GIL_OPEN;
        }
        break;
    case BTLEND_GIL_OPEN:
        *state = BTLEND_GIL_NOTICE;
        g_BtlEndTextFrames = 0;
        TOSetPair(0, TkBtlEndGetText(BTLEND_HELP_GIL));
        break;
    case BTLEND_GIL_NOTICE:
        TOSeqStartScene(1, g_TkBtlEndSeqScene5);
        if (g_BtlEndFadeNotice == 0) {
            g_BtlEndTextFrames++;
            g_BtlEndLegendText = TkBtlEndGetText(BTLEND_TEXT_NO_DROPS);
            D_00693318 = 0x105;
            if (g_BtlEndTextFrames >= 7) {
                if ((g_BtlGetDataCounts & BTLEND_COUNTS_MASK) == 0) {
                    g_TkBtlEndFadeNoticeStep = BTLEND_NOTICE_STEP;
                }
                *state = BTLEND_GIL_FADE_IN;
            }
        }
        break;
    case BTLEND_GIL_FADE_IN:
        if (g_BtlEndFadeGil == TK_FADE_FULL) {
            *state = BTLEND_GIL_COUNT_START;
        }
        break;
    case BTLEND_GIL_COUNT_START:
        if (g_BtlEndGilLeft != 0) {
            SndSepPlaySimple(MENU_SE_REWARD_COUNT);
        }
        *state = BTLEND_GIL_COUNT;
        /* fall through */
    case BTLEND_GIL_COUNT:
        if (BtlEnd_StepGil() == 0) {
            *state = BTLEND_GIL_COUNT_END;
            TkBtlEnd_Step(state, BTLEND_GIL_COUNT_END, pad, rep, trg);
            return;
        }
        if (rep & OP_PAD_CIRCLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            while (BtlEnd_StepGil() != 0) {
            }
            *state = BTLEND_GIL_COUNT_END;
        }
        break;
    case BTLEND_GIL_COUNT_END:
        SndSepStop(MENU_SE_REWARD_COUNT);
        if (g_BtlEndEquipOverflow == 0) {
            g_BtlEndCaptionText = TkBtlEndGetText(BTLEND_CAPTION_DONE);
        }
        *state = BTLEND_GIL_WAIT;
        break;
    case BTLEND_GIL_WAIT:
        if (rep & OP_PAD_CIRCLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            g_TkBtlEndFadeNoticeStep = -BTLEND_NOTICE_STEP;
            g_BtlEndFadeGilSpeed = -BTLEND_FADE_STEP;
            if (g_BtlEndEquipOverflow == 0) {
                *state = BTLEND_GIL_FADE_OUT;
                g_TkBtlEndFadeMainStep = -BTLEND_FADE_STEP;
            } else {
                *state = BTLEND_SPOILS_OPEN;
            }
        }
        break;
    case BTLEND_GIL_FADE_OUT:
        if (g_BtlEndFadeGil == 0) {
            *state = BTLEND_END;
        }
        break;
    case BTLEND_SPOILS_OPEN:
        TOSeqStartScene(1, g_TkBtlEndSeqScene6);
        g_BtlEndFadeSpoilsSpeed = BTLEND_FADE_STEP;
        TOSetPair(0, TkBtlEndGetText(BTLEND_HELP_SWAP));
        *state = BTLEND_SPOILS_FADE_IN;
        break;
    case BTLEND_SPOILS_ONLY:
#ifndef FFX_TARGET_JP
        TOSeqStartScene(1, g_TkBtlEndSeqScene5);
#endif
        TOSeqStartScene(1, g_TkBtlEndSeqScene6);
        g_BtlEndFadeSpoilsSpeed = BTLEND_FADE_STEP;
        TOSetPair(TkBtlEndGetText(BTLEND_HELP_SWAP), TkBtlEndGetText(BTLEND_HELP_SWAP));
        *state = BTLEND_SPOILS_FADE_IN;
        break;
    case BTLEND_SPOILS_FADE_IN:
        if (g_BtlEndFadeSpoils == TK_FADE_FULL) {
            *state = BTLEND_SPOILS_START;
        }
        break;
    case BTLEND_SPOILS_START:
        g_BtlEndCaptionText = TkBtlEndGetText(BTLEND_CAPTION_SWAP);
        *state = BTLEND_SPOILS_SELECT;
        break;
    case BTLEND_SPOILS_SELECT:
        if (trg & OP_PAD_SELECT) {
            if (TkBtlEndCheckLegendWeapon() == 0) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                *state = BTLEND_CLOSE;
                TkBtlEnd_Step(state, BTLEND_CLOSE, pad, rep, trg);
                return;
            }
            SndSepPlaySimple(MENU_SE_ERROR);
            *state = BTLEND_SPOILS_LEGEND;
            TkBtlEnd_Step(state, BTLEND_SPOILS_LEGEND, pad, rep, trg);
            return;
        }
        if (trg & OP_PAD_CIRCLE) {
            if (BtlEnd_SelectedWeapon()->equippedBy != SLOT_EMPTY) {
                SndSepPlaySimple(MENU_SE_ERROR);
            } else {
                SndSepPlaySimple(MENU_SE_CURSOR);
                *state = BTLEND_SWAP_START;
            }
        } else if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_ERROR);
        } else if (rep & OP_PAD_UP) {
            if (g_BtlEndSpoilWeaponSide == BTLEND_OWNED) {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED]--;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] >= 0) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] = 0;
                    if (g_BtlEndSpoilWeaponTop > 0) {
                        g_BtlEndSpoilWeaponTop--;
                        g_BtlEndSpoilWeaponScroll = -BTLEND_SCROLL_FULL;
                        g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop;
                        g_BtlEndSpoilWeaponSpeed = BTLEND_SCROLL_STEP;
                        SndSepPlaySimple(MENU_SE_CURSOR);
                        *state = BTLEND_SPOILS_SCROLL;
                        TkBtlEnd_Step(state, BTLEND_SPOILS_SCROLL, pad, rep, trg);
                        return;
                    }
                }
            } else {
                g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide]--;
                if (g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide] >= 0) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide] = 0;
                }
            }
        } else if (rep & OP_PAD_DOWN) {
            if (g_BtlEndSpoilWeaponSide == BTLEND_OWNED) {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED]++;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] < BTLEND_OWNED_ROWS) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] = BTLEND_OWNED_ROWS - 1;
                    if (g_BtlEndSpoilWeaponTop <= g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS - 1) {
                        g_BtlEndSpoilWeaponTop++;
                        g_BtlEndSpoilWeaponScroll = BTLEND_SCROLL_FULL;
                        g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop;
                        g_BtlEndSpoilWeaponSpeed = BTLEND_SCROLL_STEP;
                        SndSepPlaySimple(MENU_SE_CURSOR);
                        *state = BTLEND_SPOILS_SCROLL;
                        TkBtlEnd_Step(state, BTLEND_SPOILS_SCROLL, pad, rep, trg);
                        return;
                    }
                }
            } else {
                g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide]++;
                if (g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide] < BTLEND_EQUIPMENT_SLOTS) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[g_BtlEndSpoilWeaponSide] = BTLEND_EQUIPMENT_SLOTS - 1;
                }
            }
        } else if (trg & OP_PAD_LEFT) {
            if (g_BtlEndSpoilWeaponSide == BTLEND_DROPS) {
                g_BtlEndSpoilWeaponSide = BTLEND_OWNED;
                SndSepPlaySimple(MENU_SE_CURSOR);
            }
        } else if (trg & OP_PAD_RIGHT) {
            if (g_BtlEndSpoilWeaponSide == BTLEND_OWNED) {
                g_BtlEndSpoilWeaponSide = BTLEND_DROPS;
                SndSepPlaySimple(MENU_SE_CURSOR);
            }
        } else {
            if ((rep & OP_PAD_L2) && pad == OP_PAD_L2 && g_BtlEndSpoilWeaponSide == BTLEND_OWNED) {
                g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop - BTLEND_OWNED_ROWS;
                if (g_BtlEndSpoilWeaponTarget < 0) {
                    g_BtlEndSpoilWeaponTarget = 0;
                }
                if (g_BtlEndSpoilWeaponTarget != g_BtlEndSpoilWeaponTop) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    g_BtlEndSpoilWeaponScroll = -BTLEND_SCROLL_FULL;
                    g_BtlEndSpoilWeaponSpeed = BTLEND_PAGE_STEP;
                    *state = BTLEND_SPOILS_SCROLL;
                    TkBtlEnd_Step(state, BTLEND_SPOILS_SCROLL, pad, rep, trg);
                    return;
                }
            }
            if (rep & OP_PAD_R2) {
                if (pad != OP_PAD_R2) {
                    break;
                }
                if (g_BtlEndSpoilWeaponSide != BTLEND_OWNED) {
                    break;
                }
                g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop + BTLEND_OWNED_ROWS;
                if (g_BtlEndSpoilWeaponTarget >= g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS) {
                    g_BtlEndSpoilWeaponTarget = g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS;
                    if (g_BtlEndSpoilWeaponTarget < 0) {
                        g_BtlEndSpoilWeaponTarget = 0;
                    }
                }
                if (g_BtlEndSpoilWeaponTarget != g_BtlEndSpoilWeaponTop) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    g_BtlEndSpoilWeaponSpeed = BTLEND_PAGE_STEP;
                    g_BtlEndSpoilWeaponScroll = BTLEND_SCROLL_FULL;
                    *state = BTLEND_SPOILS_SCROLL;
                    TkBtlEnd_Step(state, BTLEND_SPOILS_SCROLL, pad, rep, trg);
                    return;
                }
            }
        }
        break;
    case BTLEND_SPOILS_SCROLL:
        if (g_BtlEndSpoilWeaponScroll > 0) {
            g_BtlEndSpoilWeaponScroll -= g_BtlEndSpoilWeaponSpeed;
            if (g_BtlEndSpoilWeaponScroll <= 0) {
                g_BtlEndSpoilWeaponScroll = 0;
                g_BtlEndSpoilWeaponTop = g_BtlEndSpoilWeaponTarget;
                *state = BTLEND_SPOILS_SELECT;
                TkBtlEnd_Step(state, BTLEND_SPOILS_SELECT, pad, rep, trg);
                return;
            }
        } else {
            g_BtlEndSpoilWeaponScroll += g_BtlEndSpoilWeaponSpeed;
            if (g_BtlEndSpoilWeaponScroll >= 0) {
                g_BtlEndSpoilWeaponScroll = 0;
                g_BtlEndSpoilWeaponTop = g_BtlEndSpoilWeaponTarget;
                *state = BTLEND_SPOILS_SELECT;
                TkBtlEnd_Step(state, BTLEND_SPOILS_SELECT, pad, rep, trg);
                return;
            }
        }
        break;
    case BTLEND_SPOILS_LEGEND:
        g_TkBtlEndFadeNoticeStep = BTLEND_NOTICE_STEP;
        *state = BTLEND_SPOILS_LEGEND_WAIT;
        break;
    case BTLEND_SPOILS_LEGEND_WAIT:
        if (trg != 0 && g_BtlEndFadeNotice == TK_FADE_FULL) {
            g_TkBtlEndFadeNoticeStep = -BTLEND_NOTICE_STEP;
            g_BtlEndSpoilWeaponTop = g_BtlEndSpoilWeaponTarget;
            *state = BTLEND_SPOILS_SELECT;
        }
        break;
    case BTLEND_SWAP_START:
        g_BtlEndSwapping = 1;
        *state = BTLEND_SWAP_SELECT;
        /* fall through */
    case BTLEND_SWAP_SELECT:
        /* The first cursor stays on its selection. Input now moves
         * the other column, while g_BtlEndSpoilWeaponSide stays put. */
        if (trg & OP_PAD_SELECT) {
            if (TkBtlEndCheckLegendWeapon() == 0) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                *state = BTLEND_CLOSE;
                TkBtlEnd_Step(state, BTLEND_CLOSE, pad, rep, trg);
                return;
            }
            SndSepPlaySimple(MENU_SE_ERROR);
            *state = BTLEND_SWAP_LEGEND;
            TkBtlEnd_Step(state, BTLEND_SWAP_LEGEND, pad, rep, trg);
            return;
        }
        if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkBtlEnd_Step(state, BTLEND_SWAP_END, pad, rep, trg);
            return;
        }
        if (trg & OP_PAD_CIRCLE) {
            SaveEquipment *weapon = MsGetSaveWeapon(g_BtlEndSaveWeaponList[g_BtlEndSpoilWeaponTop + g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED]], &buf);
            if (weapon->equippedBy == SLOT_EMPTY || !weapon->occupied) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                MsExchangeSaveWeapon();
                TkBtlEnd_Step(state, BTLEND_SWAP_END, pad, rep, trg);
                return;
            }
            SndSepPlaySimple(MENU_SE_ERROR);
        } else if (rep & OP_PAD_UP) {
            if (g_BtlEndSpoilWeaponSide != BTLEND_OWNED) {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED]--;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] >= 0) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] = 0;
                    if (g_BtlEndSpoilWeaponTop > 0) {
                        SndSepPlaySimple(MENU_SE_CURSOR);
                        g_BtlEndSpoilWeaponTop--;
                        g_BtlEndSpoilWeaponScroll = -BTLEND_SCROLL_FULL;
                        g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop;
                        g_BtlEndSpoilWeaponSpeed = BTLEND_SCROLL_STEP;
                        *state = BTLEND_SWAP_SCROLL;
                        TkBtlEnd_Step(state, BTLEND_SWAP_SCROLL, pad, rep, trg);
                        return;
                    }
                }
            } else {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS]--;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS] >= 0) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS] = 0;
                }
            }
        } else if (rep & OP_PAD_DOWN) {
            if (g_BtlEndSpoilWeaponSide != BTLEND_OWNED) {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED]++;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] < BTLEND_OWNED_ROWS) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                } else {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_OWNED] = BTLEND_OWNED_ROWS - 1;
                    if (g_BtlEndSpoilWeaponTop <= g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS - 1) {
                        g_BtlEndSpoilWeaponTop++;
                        g_BtlEndSpoilWeaponScroll = BTLEND_SCROLL_FULL;
                        g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop;
                        g_BtlEndSpoilWeaponSpeed = BTLEND_SCROLL_STEP;
                        SndSepPlaySimple(MENU_SE_CURSOR);
                        *state = BTLEND_SWAP_SCROLL;
                        TkBtlEnd_Step(state, BTLEND_SWAP_SCROLL, pad, rep, trg);
                        return;
                    }
                }
            } else {
                g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS]++;
                if (g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS] >= BTLEND_EQUIPMENT_SLOTS) {
                    g_TkBtlEndSpoilWeaponCursor[BTLEND_DROPS] = BTLEND_EQUIPMENT_SLOTS - 1;
                } else {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                }
            }
        } else {
            if ((rep & OP_PAD_L2) && g_BtlEndSpoilWeaponSide != BTLEND_OWNED) {
                g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop - BTLEND_OWNED_ROWS;
                if (g_BtlEndSpoilWeaponTarget < 0) {
                    g_BtlEndSpoilWeaponTarget = 0;
                }
                if (g_BtlEndSpoilWeaponTarget != g_BtlEndSpoilWeaponTop) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    g_BtlEndSpoilWeaponScroll = -BTLEND_SCROLL_FULL;
                    g_BtlEndSpoilWeaponSpeed = BTLEND_PAGE_STEP;
                    *state = BTLEND_SWAP_SCROLL;
                    TkBtlEnd_Step(state, BTLEND_SWAP_SCROLL, pad, rep, trg);
                    return;
                }
            }
            if ((rep & OP_PAD_R2) && g_BtlEndSpoilWeaponSide != BTLEND_OWNED) {
                g_BtlEndSpoilWeaponTarget = g_BtlEndSpoilWeaponTop + BTLEND_OWNED_ROWS;
                if (g_BtlEndSpoilWeaponTarget >= g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS) {
                    g_BtlEndSpoilWeaponTarget = g_BtlEndSaveWeaponCount - BTLEND_OWNED_ROWS;
                    if (g_BtlEndSpoilWeaponTarget < 0) {
                        g_BtlEndSpoilWeaponTarget = 0;
                    }
                }
                if (g_BtlEndSpoilWeaponTarget != g_BtlEndSpoilWeaponTop) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    g_BtlEndSpoilWeaponSpeed = BTLEND_PAGE_STEP;
                    g_BtlEndSpoilWeaponScroll = BTLEND_SCROLL_FULL;
                    *state = BTLEND_SWAP_SCROLL;
                    TkBtlEnd_Step(state, BTLEND_SWAP_SCROLL, pad, rep, trg);
                    return;
                }
            }
        }
        break;
    case BTLEND_SWAP_SCROLL:
        if (g_BtlEndSpoilWeaponScroll > 0) {
            g_BtlEndSpoilWeaponScroll -= g_BtlEndSpoilWeaponSpeed;
            if (g_BtlEndSpoilWeaponScroll <= 0) {
                g_BtlEndSpoilWeaponScroll = 0;
                g_BtlEndSpoilWeaponTop = g_BtlEndSpoilWeaponTarget;
                *state = BTLEND_SWAP_SELECT;
                TkBtlEnd_Step(state, BTLEND_SWAP_SELECT, pad, rep, trg);
                return;
            }
        } else {
            g_BtlEndSpoilWeaponScroll += g_BtlEndSpoilWeaponSpeed;
            if (g_BtlEndSpoilWeaponScroll >= 0) {
                g_BtlEndSpoilWeaponScroll = 0;
                g_BtlEndSpoilWeaponTop = g_BtlEndSpoilWeaponTarget;
                *state = BTLEND_SWAP_SELECT;
                TkBtlEnd_Step(state, BTLEND_SWAP_SELECT, pad, rep, trg);
                return;
            }
        }
        break;
    case BTLEND_SWAP_END:
        *state = BTLEND_SPOILS_SELECT;
        g_BtlEndSwapping = 0;
        break;
    case BTLEND_SWAP_LEGEND:
        g_TkBtlEndFadeNoticeStep = BTLEND_NOTICE_STEP;
        *state = BTLEND_SWAP_LEGEND_WAIT;
        break;
    case BTLEND_SWAP_LEGEND_WAIT:
        if (trg != 0 && g_BtlEndFadeNotice == TK_FADE_FULL) {
            g_TkBtlEndFadeNoticeStep = -BTLEND_NOTICE_STEP;
            *state = BTLEND_SWAP_SELECT;
        }
        break;
    case BTLEND_CLOSE:
        g_TkBtlEndFadeMainStep = -BTLEND_FADE_STEP;
        g_BtlEndFadeSpoilsSpeed = -BTLEND_FADE_STEP;
        *state = BTLEND_CLOSE_WAIT;
        break;
    case BTLEND_CLOSE_WAIT:
        if (g_BtlEndFadeSpoils == 0) {
            *state = BTLEND_END;
        }
        break;
    case BTLEND_END:
        *state = BTLEND_END_MUSIC;
        /* fall through */
    case BTLEND_END_MUSIC:
        if (AtelCheckMenuOtakaraFlag() == 0) {
            TOMenuFieldMusic();
            *state = BTLEND_END_FADE;
        }
        break;
    case BTLEND_END_FADE:
        if (g_BtlEndFadeMain == 0) {
            g_TkBtlEndFinished = 1;
            if (AtelGetKeepPlayStatusFadeIn() != 0) {
                Sg_FadeIn(0xF);
            }
        }
        break;
    }
}void TkBtlEndCtrl(void);
void TkBtlEndBGRect(void);
void BtlEnd_TakeSpoils(void);


void Math_SemicircleTable(s16 *out, int count, int scale);
int MsGetSaveWeaponAmount(int *out);
extern s32 D_00693344;
extern s32 D_00693348;
extern s32 D_0069334C;
extern s32 D_00693350;
extern s32 D_00693354;
extern s32 D_00693358;
extern s32 D_0069335C;
extern s16 g_TkBtlEndSemicircleTable21[21];
extern s16 g_TkBtlEndSemicircleTable121[121];
extern s16 g_TkBtlEndSemicircleTable44[44];
extern s16 g_TkBtlEndSemicircleTable34[34];

void TkMenuDrawIconSpriteTriple(int x, int y);
void TkMenuDrawBaseMesClutNonEmpty(char *text, int x, int y, int clut);

void BtlEnd_DrawChrSpRow(Rec0E *entry, int x);
void BtlEnd_DrawChrApValues(Rec0E *entry, int slideX);
void TkBtlEndDrawEntry(int index);
void BtlEnd_DrawThreePartBarW480(int barY);
void BtlEnd_DrawCursor(void);


void TOMkpMenuIconWeaponName(int id, int x, int y, int clut);

void BtlEnd_DrawItemPage(s32 slideX);
void BtlEnd_DrawWeaponPage(int slideX);
void BtlEnd_DrawGilPage(int slideX);
void BtlEnd_DrawGilPages(void);
void BtlEnd_DrawWeaponPlate(s32 index, s32 x, s32 y, s32 fixed);
void BtlEnd_DrawSpoilListPage(int slideX);


void TOMkpMenuIconAbilityName(int id, int x, int y, int clut);

void BtlEnd_DrawExchangePage(int slideX);
void BtlEnd_DrawWeaponAbilities(int slideX);
void BtlEnd_DrawSpoilPages(void);
void BtlEnd_DrawCaptionFixed(void);
void BtlEnd_DrawCaption(void);


void TOMkpBaseMesFontL(int font, u8 *text, int x, int y);

void TkBtlEndDrawLegendNotice(void);
void BtlEnd_DrawFrame(void);
void TkBtlEndDraw(void);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023ABA8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B0E8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B2F8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B3D8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B3E0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B428);



int BtlEnd_InParty(int id) {
    int members[3];
    int i;

    MsGetSavePartyMember(&members[0], &members[1], &members[2]);
    for (i = 0; i < 3; i++) {
        if (id == members[i] && id != SLOT_EMPTY) {
            return 1;
        }
    }
    return 0;
}int TkMenuGetPlayerDamegedColor(int id);
int BtlEnd_RowPosPitch20(int row, int count);


int BtlEnd_RowX(int row, int count) {
    return ((308 - count * 44) >> 1) + (row * 44 + 76);
}void BtlEnd_BuildList(void);
void BtlEnd_InitState(int kind);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B5A0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B6A8);



void BtlEnd_InitGilStep(void)
{
    g_BtlEndGilLeft = BtlEnd_GetDataGil();
    g_TkBtlEndGilStep = (g_BtlEndGilLeft / BTLEND_COUNT_FRAMES) | 1;
    if (g_TkBtlEndGilStep % 5 == 0) {
        g_TkBtlEndGilStep += 2;
    }
}void TkBtlEndInit(V5Proc *proc, int kind);
void BtlEnd_DrawSheetCellPlate(int cell, int x, int y);


#ifndef FFX_PARTIAL_EE
V5Proc g_TkMenuBtlEndProcs PAL_DATA("tk_btl_end") = {
    .update = (int (*)())TkBtlEndCtrl,
    .draw = (int (*)())TkBtlEndDraw,
    .onRegister = TkBtlEndInit,
};
#endif

INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B798);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B7A8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B7C8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B7F8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B818);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B838);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B848);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B858);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B878);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B880);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B890);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B8B0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B8D0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B8E0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B8F8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B910);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B920);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B938);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B950);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B960);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B978);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B990);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B9A0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B9B8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B9D0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B9E0);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023B9F8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BA10);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BB20);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BBE8);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BC58);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BD20);
INCLUDE_ASM("build/ee_asm/game/menu/tk/tk_result", func_0023BD68);
