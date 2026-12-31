#ifndef FFX2_ATEL_H
#define FFX2_ATEL_H

#include "common.h"

/* Core ATEL types ported from FFX (verified against SLES_518.15). */

typedef struct Chr Chr;

typedef struct ActorState {
    float x, y, z;
    u8 pad0C[0x34];
} ActorState;

typedef struct ActorHeader {
    /* 0x00 */ u8 type;
    u8 pad01[3];
} ActorHeader;

enum {
    ATEL_EVENT_CTRL = 0
};

enum {
    ATEL_OVERLAY_MENU = 3,
    ATEL_OVERLAY_MENU_DONE = 6
};

enum {
    ATEL_BIND_CHARACTER = 1
};

enum {
    ATEL_ACTOR_NO_POSITION = 4,
    ATEL_ACTOR_COMPACT_LINE = 5,
    ATEL_ACTOR_COMPACT_BOX = 6
};

typedef struct Actor {
    /* 0x000 */ ActorHeader *hdr;
    /* 0x004 */ u8 pad004[0x2F];
    /* 0x033 */ u8 eventLinkFlags;
    /* 0x034 */ u8 pad034[0x68];
    /* 0x09C */ Chr *character;
    /* 0x0A0 */ u8 pad0A0[0x8];
    /* 0x0A8 */ u16 bindingId;
    /* 0x0AA */ u8 bindingType;
    /* 0x0AB */ u8 pad0AB[0x1D9];
    union {
        struct {
            /* 0x284 */ ActorState position;
        } compact;
        u8 pad284[0x2D4];
    } work;
    /* 0x558 */ ActorState st558;
    /* 0x598 */ u8 pad598[0x590];
    struct {
        union {
            struct {
                /* 0xB28 */ s32 elementIds[4];
            } parts;
        } bindings;
        /* 0xB38 */ u16 modelIds[4];
    } attachments;
    /* 0xB40 */ u8 padB40[0x14];
    /* 0xB54 */ u16 attachmentMask;
} Actor;

typedef struct SaveData {
    /* 0x00 */ u8 pad00[0x0E];
    struct {
        /* 0x0E */ u16 area;
    } location;
    union {
        /* 0x10 */ u8 bytes[4];
    } control10;
    /* 0x14 */ u8 pad14[0xC0];
    /* 0xD4 */ u16 areaOverride;
    /* 0xD6 */ u8 hasAreaOverride;
} SaveData;

typedef struct ScrBlobQ {
    /* 0x00 */ u8 pad00[0x1E];
    /* 0x1E */ u16 saveArea;
    /* 0x20 */ u8 pad20[0x8];
    union {
        /* 0x28 */ u32 dictionaryOffset;
    } data28;
} ScrBlobQ;

/* Script-side message window settings. */
enum {
    TO_MSG_IDLE = 0,
    TO_MSG_OPENING = 1,
    TO_MSG_OPEN = 2,
    TO_MSG_CLOSING = 3
};

enum {
    ATEL_MSG_CHOICE = 0x2,
    ATEL_MSG_INPUT = 0x40
};

typedef struct AtelMessageWindow {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ char *message;
    /* 0x0C */ char *alternateMessage;
    /* 0x10 */ union { u32 w; u8 c[4]; } col;
    /* 0x14 */ u16 status;
    /* 0x16 */ u16 options;
    /* 0x18 */ int messageType;
    /* 0x1C */ u8 alignment;
    /* 0x1D */ u8 flags;
    /* 0x1E */ s8 initialChoice;
    /* 0x1F */ s8 cancelChoice;
    /* 0x20 */ s8 mode;
    /* 0x21 */ s8 requiredChoices;
    /* 0x22 */ u8 initialDigit;
    /* 0x23 */ u8 cancelDigit;
    /* 0x24 */ int initialValue;
    /* 0x28 */ int extraTypeFlags;
} AtelMessageWindow;

typedef struct AtelTextEntry {
    u16 offset;
    u16 options;
    u16 secondaryOffset;
    u16 h06;
} AtelTextEntry;

/* Opcode 0x40 replaces the saved byte until the breakpoint is cleared. */
typedef struct AtelBreakpoint {
    /* 0x00 */ int key;
    /* 0x04 */ int subkey;
    /* 0x08 */ char *address;
    /* 0x0C */ u8 pad0C[2];
    /* 0x0E */ u8 savedOpcode;
    /* 0x0F */ u8 resume;
} AtelBreakpoint;

typedef struct EvGameState {
    /* 0x00 */ u8 pad00[0x0A];
    /* 0x0A */ u16 controlledActorId;
    /* 0x0C */ u8 pad0C[0x28];
    /* 0x34 */ AtelTextEntry *messages;
    /* 0x38 */ AtelTextEntry *alternateMessages;
    /* 0x3C */ u8 pad3C[0x0C];
    /* 0x48 */ ScrBlobQ *script;
    /* 0x4C */ u8 pad4C[0x18];
    /* 0x64 */ AtelBreakpoint breakpoints[4];
} EvGameState;

enum {
    ATEL_SOUND_SLOTS = 16,
    ATEL_SOUND_SEGMENT = 1,
    ATEL_SOUND_ACTOR = 2,
    ATEL_SOUND_LISTEN_AT_ACTOR = 4,
    ATEL_SOUND_DISTANCE_XZ = 0x8000
};

typedef struct Snd3dParam {
    u16 flags;
    u8 farVolume, nearVolume;
    float panScale;
    float volumeNear, volumeFar;
    float panNear, panFar;
} Snd3dParam;

typedef struct Snd3dWork {
    s32 sep;
    Snd3dParam *param;
    union {
        u16 actorId;
        struct {
            float start[3];
            float end[3];
        } pos;
    } source;
    u8 pan, volume;
    u8 pad22[2];
} Snd3dWork;

/* Callback queues: two queues with room for 15 named steps + 1 null sentinel each. */
enum {
    ATEL_QUEUE_COUNT = 2,
    ATEL_QUEUE_CAPACITY = 15,
    ATEL_QUEUE_SLOTS = ATEL_QUEUE_CAPACITY + 1,
    ATEL_CALLBACK_NAME_BYTES = 8
};

typedef int (*AtelQueueCallback)(int *state);

typedef struct AtelCallbackEntry {
    /* 0x00 */ AtelQueueCallback fn;
    /* 0x04 */ int state;
    /* 0x08 */ char name[ATEL_CALLBACK_NAME_BYTES];
} AtelCallbackEntry;

typedef struct AtelCallbackQueue {
    AtelCallbackEntry entries[ATEL_QUEUE_SLOTS];
} AtelCallbackQueue;

/* Known FFX-2 ATEL globals (SLES_518.15). */
extern AtelCallbackQueue D_004B7A88[ATEL_QUEUE_COUNT]; /* g_AtelCallbackQueues */
extern u_long128 D_004B7C90;                           /* g_AtelSndZeroVec */
extern float D_004B7CA0[16];                           /* g_AtelSndActorCameraMatrix */
extern float D_004B7CE0[16];                           /* g_AtelSndCameraMatrix */
extern int D_004B7D20;                                 /* g_AtelSndVu0MatrixKind */
extern float D_004B7D24;                               /* g_AtelSnd3dVolumeTotalRatio */
extern float D_004B7D28;                               /* g_AtelSnd3dVolumeDiffRatio */
extern Snd3dWork D_004B7D30[ATEL_SOUND_SLOTS];         /* g_AtelSnd3dWork */
extern EvGameState *D_004B8F18;                        /* g_AtelCurCtrlWork */
extern char D_00485A00[];                              /* g_AtelCallbackQueDefaultName */
extern char D_00485A08[];                              /* g_AtelCallbackQueNoneName */
extern char D_0035E610[];                              /* g_AtelEmptyMessage */

/* Known FFX-2 ATEL / libc / SDK functions (SLES_518.15). */
char *func_00342400(char *dst, const char *src, u32 n); /* strncpy */
char *func_00341F1C(char *dst, const char *src);        /* strcpy */
SaveData *func_001309F0(void);                          /* TkGetSaveEventAddress */
void func_00145DD0(int v);                              /* AtelSetMenuExecStatus */
int func_001474F0(void);                                /* AtelGetSaveConfigHiragana */
EvGameState *func_001476D0(void);                       /* AtelGetCurCtrlWork */
void func_001476F8(EvGameState *ctrl);                  /* AtelSetCurrentCtrl */
EvGameState *func_00147708(int id);                     /* AtelChangeCurrentCtrl */
ActorState *func_001477F0(Actor *a);                    /* AtelGetPosWorkAdrs */
AtelMessageWindow *func_00147CC0(int id);               /* AtelGetMesWinWork */
int func_00147D30(void);                                /* AtelGetCurrentActorTotal */
Actor *func_00147D68(int id);                           /* AtelGetBasicWork */
Chr *func_00148468(Actor *a);                           /* AtelGetCharHandle */
int func_00148470(Actor *a, int slot);                  /* AtelGetElemHandle */
void func_00148480(Actor *a, int slot, int handle);     /* AtelSetElemHandle */
char *func_00149DE8(Actor *work, int off);              /* AtelGetCodeAddress */
int func_00150040(int id);                              /* AtelGetActorType */
void func_00150538(int id, float *x, float *y, float *z); /* Atel_GetEventActorPos */
void func_001505F8(int id, float *x, float *y, float *z); /* Atel_GetEventActorRot */
void func_00151F28(int bank);                           /* Atel_ResetMsgWindowBank */
int func_00156320(int id);                              /* AtelGetEventActorType */
void func_001586A8(int status);                         /* AtelSetOverlayStatus */
void func_0015B1A8(int bit, int on);                    /* TkSetVibrateMaskBit */
void func_001ABEC8(int on);                             /* Yn_GuideMapSetDispProg */
void func_001B9148(float *mat);                         /* MsCopyCameraMatrix */
void func_00206AA0(void);                               /* MsEventEffectFree */
void func_0021EAC8(int id);                             /* TOCloseMessageWindow */
u16 *func_00225BE8(int language);                       /* MacroDic_SaveDicSection */
void func_00237EE8(void);                               /* TkMenuInitDummyControler */
float func_00317BB8(float x0, float z0, float x1, float z1); /* Math_Atan2XZ */
float func_00319180(void *p0, void *p1, void *p2);      /* Math_SegmentNearestT */
void func_0031B498(int sep, int pan, int vol);          /* SndSepPlay */
void func_0031B500(int sep, int vol);                   /* SndSepVolumeDirect */
void func_0031B5C0(int sep, int pan);                   /* SndSepPanDirect */
void func_00321C10(float *dst, float *src);             /* sceVu0InversMatrix */
void func_00321D88(float *dst, float *src);             /* sceVu0CopyMatrix */

#endif /* FFX2_ATEL_H */
