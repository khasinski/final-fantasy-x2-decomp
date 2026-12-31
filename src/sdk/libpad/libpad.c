/* tu_352 0x2ddb48-0x2deef0: low; libpad (config/tu_map.tsv) */
#include "common.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/sif_rpc.h"

/*
 * Adapted from the ICO decompilation (third-party code; notice below).
 *
 * scePadPortOpen (scePadPortOpen) is adapted from the ICO decompilation's
 * sce/libpad/libpad.c: renamed to this project's names and written with this
 * unit's existing types.
 * The notice applies to these parts only; it does not relicense the rest of
 * this file or the repository.
 *
 * Source: https://github.com/nathanialf/ico.git, commit 5ebb9a4bd285ff63dac17ad5689a41c1a8663442,
 * LICENSE sha256 5863dd400e983ed3da8f00cca4ed44da13df942968a806a6d7834d2f7ca3547a
 *
 * MIT License
 *
 * Copyright (c) 2026 the ico decompilation contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/* Padman 3 accepts requests before the port has been opened. */
#ifdef FFX_TARGET_JP
#define PAD_VERSION 3
#define PAD_CLOSED(a, b) 0
#define PAD_DIAGNOSTICS 1
#else
#define PAD_VERSION 4
#define PAD_CLOSED(a, b) (g_PadSlots[a][b].open == 0)
#define PAD_DIAGNOSTICS (g_ScePadDebugFlag != 0)
extern int g_ScePadDebugFlag;
#endif
extern char g_ScePadSifSetDmaErrMsg[];
int sceSifDmaStat(int id);

typedef struct PadOpenReply {
    int result;
    PadBuffer *input;
    void *iopBuffer;
} PadOpenReply;

typedef struct PadRpc {
    int command;
    int port;
    int slot;
    union {
        int words[29];
        PadOpenReply open;
        u8 bytes[6];
        U5Blk12 block;
    } payload;
} PadRpc;
extern PadRpc g_PadRpcBuf;

void _send_to_iop(int port, int slot);


extern s32 g_ScePadInitFlag;
s32 scePadInit2(int mode);
extern char g_ScePadVersionMismatchMsg[];
extern char g_ScePadVersionFmt[];
int scePadGetModVersion(void);

int scePadInit(int mode);
INCLUDE_ASM("build/ee_asm/sdk/libpad/libpad", func_00322810);
INCLUDE_ASM("build/ee_asm/sdk/libpad/libpad", func_00322940);



s32 scePadInit2(int mode) {
    s32 i;
    PadRpc *req;
    int command;
    (void)mode;

    for (i = 0; i < 4; i++) {
        g_PadSlots[0][i].open = 0;
        g_PadSlots[0][i].w18 = 0;
        g_PadSlots[0][i].w14 = 0;
        g_PadSlots[1][i].open = 0;
        g_PadSlots[1][i].w18 = 0;
        g_PadSlots[1][i].w14 = 0;
    }
    req = &g_PadRpcBuf;
    command = 0x10;
#ifdef FFX_TARGET_JP
    __asm__(""); /* DEBT(ORDER): form the request pointer before the initialization command. */
#endif
    req->command = command;
    req->payload.words[1] = 0;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, req, sizeof(PadRpc), req, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return req->payload.words[0];
}

s32 scePadEnd(void) {
    s32 a3;

    g_PadRpcBuf.command = 0xF;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    a3 = g_PadRpcBuf.payload.words[0];
    if (a3 == 1) {
        g_ScePadInitFlag = 0;
    }
    return a3;
}

extern char g_ScePadBufAlignErrFmt[];
extern char g_ScePadAlreadyOpenErrFmt[];
extern PadOutput g_PadOutputs[2][4][2];

s32 scePadPortOpen(s32 port, s32 slot, PadBuffer *buf);
INCLUDE_ASM("build/ee_asm/sdk/libpad/libpad", func_00322BA0);



int scePadPortClose(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    g_PadRpcBuf.command = 0xE;
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.slot = b;
    g_PadRpcBuf.payload.words[1] = 1;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
#ifndef FFX_TARGET_JP
    g_PadSlots[a][b].open = 0;
#endif
    return g_PadRpcBuf.payload.words[0];
}

PadFrame *scePadGetDmaStr(int a, int b)
{
    PadBuffer *v = g_PadSlots[a][b].input;
    int i;

    SyncDCache(v, v + 1);
    i = v->frames[0].frame < v->frames[1].frame;
    return &v->frames[i];
}

int scePadGetFrameCount(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    return scePadGetDmaStr(a, b)->frame;
}

int scePadRead(int a, int b, void *dst)
{
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    h = scePadGetDmaStr(a, b);
    memcpy(dst, h->data, h->length);
    return h->length;
}

int scePadGetState(int a, int b)
{
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 99;
    }
    h = scePadGetDmaStr(a, b);
    if (h->state == 6 && ((u8 *)h)[offsetof(PadFrame, requestState)] == 2) {
        return 5;
    }
    return h->state;
}void scePadStateIntToStr(unsigned int i, char *dst);
INCLUDE_ASM("build/ee_asm/sdk/libpad/libpad", func_00322FE8);



int scePadSetReqState(int a, int b, int c)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    scePadGetDmaStr(a, b)->requestState = c;
    return 1;
}

int scePadGetReqState(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    return scePadGetDmaStr(a, b)->requestState;
}void scePadReqIntToStr(unsigned int i, char *dst);
INCLUDE_ASM("build/ee_asm/sdk/libpad/libpad", func_003230D8);





s32 scePadInfoAct(s32 a, s32 b, s32 c, s32 d)
{
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    h = scePadGetDmaStr(a, b);
    if (h->b72 != 1) {
        return 0;
    }
    if (h->b64 < 2) {
        return 0;
    }
    if (!(c < h->b6A)) {
        return 0;
    }
    if (c == -1) {
        return h->b6A;
    }
    switch (d) {
    case 1:
        return h->f30[c][0];
    case 2:
        return h->f30[c][1];
    case 3:
        return h->f30[c][2];
    case 4:
        return h->f30[c][3];
    }
    return 0;
}

int scePadInfoComb(int a, int b, int c, int d)
{
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    h = scePadGetDmaStr(a, b);
    if (h->b72 != 1) {
        return 0;
    }
    if (h->b64 < 2) {
        return 0;
    }
    if (c == -1) {
        return h->b6B;
    }
    if (!(c < h->b6B)) {
        return 0;
    }
    switch (d) {
    case -1:
        return h->f40[c][0];
    case 0:
        return h->f40[c][1];
    case 1:
        return h->f40[c][2];
    case 2:
        return h->f40[c][3];
    }
    return 0;
}

int scePadInfoMode(int a, int b, int c, int d)
{
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    h = scePadGetDmaStr(a, b);
    if (h->b72 != 1) {
        return 0;
    }
    if (h->requestState == 2) {
        return 0;
    }
    switch (c) {
    case 1:
        if (h->b65 == 0xF3) {
            return 0;
        }
        return h->b65 >> 4;
    case 2:
        if (h->b64 == 1) {
            return 0;
        }
        return h->h50[h->b69];
    case 3:
        if (h->b64 == 1) {
            return 0;
        }
        return h->b69;
    case 4:
        if (h->b64 == 1) {
            return 0;
        }
        if (d == -1) {
            return h->b68;
        }
        if (d < h->b68) {
            return h->h50[d];
        }
        return 0;
    }
    return 0;
}

int scePadSetMainMode(int a, int b, int c, int d)
{
    g_PadRpcBuf.payload.words[0] = c;
    g_PadRpcBuf.payload.words[1] = d;
    g_PadRpcBuf.command = 6;
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.slot = b;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    if (g_PadRpcBuf.payload.words[2] == 1) {
        scePadSetReqState(a, b, 2);
    }
    return g_PadRpcBuf.payload.words[2];
}

int scePadSetActDirect(int a, int b, u8 *src)
{
#ifdef FFX_TARGET_JP
    PadRpc *buf = &g_PadRpcBuf;
    u8 *dst;
    int i;

    buf->command = 7;
    buf->port = a;
    buf->slot = b;
    dst = buf->payload.bytes;
    for (i = 0; i < 6; i++) {
        dst[i] = src[i];
    }
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, buf, sizeof(*buf), buf, sizeof(*buf), 0, 0) < 0) {
        return 0;
    }
    return buf->payload.words[2];
#else
    PadOutput *p;
    u8 *dst;
    int i;

    if ((scePadGetDmaStr(a, b))->b72 != 1) {
        return 0;
    }
    p = g_PadSlots[a][b].output;
    dst = p->data;
    for (i = 0; i < 6; i++) {
        dst[i] = src[i];
    }
    p->length = 6;
    p->command = 1;
    _send_to_iop(a, b);
    return 1;
#endif
}

int scePadSetActAlign(int a, int b, u8 *src)
{
    PadRpc *buf = &g_PadRpcBuf;
    u8 *dst;
    int i;

    buf->command = 8;
    buf->port = a;
    buf->slot = b;
    dst = buf->payload.bytes;
    for (i = 0; i < 6; i++) {
        dst[i] = src[i];
    }
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, buf, sizeof(*buf), buf, sizeof(*buf), 0, 0) < 0) {
        return 0;
    }
    if (buf->payload.words[2] == 1) {
        scePadSetReqState(a, b, 2);
    }
    return buf->payload.words[2];
}

int scePadGetButtonMask(int a, int b)
{
#ifdef FFX_TARGET_JP
    g_PadRpcBuf.command = 9;
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.slot = b;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return g_PadRpcBuf.payload.words[0];
#else
    PadFrame *h;

    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    h = scePadGetDmaStr(a, b);
    if (h->b72 != 1) {
        return 0;
    }
    if (h->b64 < 2) {
        return 0;
    }
    if (h->b66 < 2) {
        return 0;
    }
    return h->status[0] + ((u64)h->status[1] << 8) + ((u64)h->status[2] << 16) + ((u64)h->status[3] << 24);
#endif
}

int scePadSetButtonInfo(int a, int b, int c)
{
    g_PadRpcBuf.payload.words[0] = c;
    g_PadRpcBuf.command = 0xA;
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.slot = b;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    if (g_PadRpcBuf.payload.words[1] == 1) {
        scePadSetReqState(a, b, 2);
    }
    return g_PadRpcBuf.payload.words[1];
}

int scePadInfoPressMode(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    return scePadGetButtonMask(a, b) == 0x3FFFF;
}

int scePadEnterPressMode(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    return scePadSetButtonInfo(a, b, 0xFFF);
}

int scePadExitPressMode(int a, int b)
{
    if (PAD_CLOSED(a, b)) {
        return 0;
    }
    return scePadSetButtonInfo(a, b, 0);
}

int scePadSetVrefParam(int a, int b, U5Blk12 *src)
{
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.command = 0xB;
    g_PadRpcBuf.slot = b;
    g_PadRpcBuf.payload.block = *src;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    if (g_PadRpcBuf.payload.words[4] == 1) {
        scePadSetReqState(a, b, 2);
    }
    return g_PadRpcBuf.payload.words[4];
}

int scePadGetPortMax(void)
{
    g_PadRpcBuf.command = 0xC;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return g_PadRpcBuf.payload.words[0];
}

int scePadGetSlotMax(int a)
{
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.command = 0xD;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return g_PadRpcBuf.payload.words[0];
}

int scePadGetModVersion(void)
{
    g_PadRpcBuf.command = 0x12;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return g_PadRpcBuf.payload.words[0];
}

#ifdef FFX_TARGET_JP
int scePadRpc13(int a, int b);

#else
int scePadSetWarningLevel(int a)
{
    g_PadRpcBuf.port = a;
    g_PadRpcBuf.command = 0x14;
    if (sceSifCallRpc(g_PadRpcClients, 1, 0, &g_PadRpcBuf, sizeof(PadRpc), &g_PadRpcBuf, sizeof(PadRpc), 0, 0) < 0) {
        return 0;
    }
    return g_PadRpcBuf.slot;
}
#endif

#ifndef FFX_PARTIAL_EE
/* String conversions use the state and request numbers as direct indices.
 * Device states with no diagnostic share the library's empty string. */
extern char D_00576B30[], D_00576B18[], D_00576B10[], D_00576B08[], D_00576B00[];
extern char D_00576B50[], D_00576B48[], D_00576B40[];
int g_ScePadDebugFlag PAL_DATA("pad_debug") = 1;
char *g_ScePadStateStrTable[8] PAL_DATA("pad_state_names") = {
    D_00576B30, &g_ScePadEmptyStr, D_00576B18, &g_ScePadEmptyStr,
    &g_ScePadEmptyStr, D_00576B10, D_00576B08, D_00576B00
};
char *g_ScePadReqStrTable[4] PAL_DATA("pad_request_names") = {
    D_00576B50, D_00576B48, D_00576B40, 0
};
#endif
