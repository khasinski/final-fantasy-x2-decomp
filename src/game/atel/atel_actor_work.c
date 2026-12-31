/* tu_070 0x13a5d8-0x13a7e0: low; ~Atel (config/tu_map.tsv) */
/* Four helpers of the event script system. One adds up the bytes that the actors, lines, backgrounds and namespaces
 * of a script binary need, for the event setup and the battle script setup; one returns the position data of an actor
 * by its type. The other two serve the message natives: they limit the start and cancel choices of a window before it
 * opens, and close it. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/menu_queue.h"

#ifdef FFX_TARGET_SEP28
#define ATEL_TRACE(args...) printf(args)
extern const char g_AtelTraceCreateActorBuffer[];
extern const char g_AtelTraceLocalOffset[];
extern const char g_AtelTraceLocalAddress[];
extern const char g_AtelTraceActorCount[];
extern const char g_AtelTraceLineCount[];
extern const char g_AtelTraceEventLineCount[];
extern const char g_AtelTraceControlCount[];
extern const char g_AtelTraceFunctionCount[];
extern const char g_AtelTraceActorBufferSize[];
extern const char g_AtelTraceActorBufferBase[];
#else
#define ATEL_TRACE(args...) ((void)0)
#endif

char *Atel_GetBinHdrExpandName(ScrBlobQ *script);

int AtelGetActorBufferSize(ScrBlobQ *bin);


ActorState *AtelGetPosWorkAdrs(Actor *a) {
    switch (a->hdr->type) {
    case ATEL_ACTOR_COMPACT_LINE:
    case ATEL_ACTOR_COMPACT_BOX:
        return &a->work.compact.position;
    case ATEL_ACTOR_NO_POSITION:
        return 0;
    default:
        return &a->st558;
    }
}

void AtelCloseMesWinWork(int id) {
    AtelMessageWindow *window = AtelGetMesWinWork(id);
    int status = window->status;

    window->initialChoice = -1;
    window->cancelChoice = -1;
    if (status != TO_MSG_IDLE && status != TO_MSG_CLOSING) {
        window->status = TO_MSG_CLOSING;
        TOCloseMessageWindow(id);
    }
}

/* The choice bit gates both checks. Drop input modes with no entries
 * and clamp the two cursor positions to the last available entry. */
int AtelSetUpMesWin(AtelMessageWindow *window, int flags) {
    int digits;
    int choices;

    if (flags & ATEL_MSG_CHOICE) {
        digits = window->options & 0xF;
        choices = window->options >> 8;
        if (digits == 0) {
            window->initialDigit = 0;
            flags &= ~ATEL_MSG_INPUT;
            window->cancelDigit = 0;
        } else {
            if (window->initialDigit >= digits) {
                window->initialDigit = digits - 1;
            }
            if (window->cancelDigit >= digits) {
                window->cancelDigit = digits - 1;
            }
        }
        if (choices == 0) {
            window->initialChoice = 0;
            flags &= ~ATEL_MSG_CHOICE;
            window->cancelChoice = 0;
        } else {
            if (window->initialChoice >= choices) {
                window->initialChoice = choices - 1;
            }
            if (window->cancelChoice >= choices) {
                window->cancelChoice = choices - 1;
            }
        }
    }
    return flags;
}
