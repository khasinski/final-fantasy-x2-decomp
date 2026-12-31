/* tu_030 0x11ba20-0x11d598: medium; mem (config/tu_map.tsv) */
/* The memory manager of the game: user_malloc, user_free and their variants. Heap 0 is the normal heap; heap 1 exists
 * only in debug mode. A 16-byte header before each block holds its owner, the address of the caller and its links,
 * and check functions test these headers. Blocks can be moved to close gaps: the character code (chr.c) and the cache
 * (cache.c) use this, and an allocation that finds no space triggers it before it stops the game. */
#include "common.h"
#include "vu0.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_fx_slot.h"
#include "ffx/menu_to_ext.h"
#include "ffx/chr_gs_packet.h"

char *Sg_GetFuncName(uptr a);

void Sg_MemSetRtAddr(s32 returnAddress);

/* Debug units keep a table of block names. Entry 0 means that a block has no name. */
#define MEM_DEBUG_NAMES 0x05FB0000
#define MEM_DEBUG_NAME_TABLE ((char (*)[MEM_NAME_LEN])MEM_DEBUG_NAMES)
enum { MEM_NAME_COUNT = 0x800, MEM_NAME_LEN = 0x20 };

/* The name functions mask the whole word that holds sum, name_idx and sub_kind. */
#define MEM_NAME_WORD(blk) (*(u32 *)&(blk)->sum)
#define MEM_NAME_BITS ((MEM_NAME_COUNT - 1) << 16)
#define MEM_NAME_OFFSET(word) (((word) >> 11) & ((MEM_NAME_COUNT - 1) * MEM_NAME_LEN))

#ifdef FFX_TARGET_OPM
void Sg_AssertMsg(int flag, const char *expr, const char *file, int line, char *fmt, int pc, ...);
extern char g_SgMemHeapRangeFmt[], g_SgMemAlignErrorFmt[], g_SgMemOverflowTitle[];
extern char g_SgMemBlockLowFmt[], g_SgMemBlockHighFmt[], g_SgMemNextLowFmt[], g_SgMemNextHighFmt[];
extern char g_SgMemPrevLowFmt[], g_SgMemPrevHighFmt[], g_SgMemPtrLowFmt[], g_SgMemPtrHighFmt[];
extern char g_SgMemSeparator[], g_SgMemErrorFmt[], g_SgMemBlockFmt[], g_SgMemNullBlockFmt[];
extern char g_SgMemManagerErrorFmt[], g_SgMemChecksumMsg[], g_SgMemErrorEnd[];
extern char g_SgMemManagerError2Fmt[], g_SgMemChecksumMsg2[], g_SgMemErrorEnd2[];
extern char g_SgMemManagerNextFmt[], g_SgMemNextBrokenFmt[];
extern char g_SgMemFreeExpr[], g_SgMemNotPrevExpr[], g_SgMemNotNextExpr[], g_SgMemDistinctExpr[];
extern char g_SgMemAbovePrevExpr[], g_SgMemBelowNextExpr[], g_SgMemInOrderExpr[];
extern char g_SgMemInUseExpr[], g_SgMemValidExpr[], g_SgMemMovedExpr[];
extern char g_SgMemDumpPtrFmt[], g_SgMemDumpBlank[], g_SgMemDumpSizeFmt[], *g_SgMemOwnerNames[];
extern char g_SgMemDumpFree[], g_SgMemDumpEnd[], g_SgMemDumpFuncFmt[], g_SgMemDumpNameFmt[];
extern char g_SgMemDumpNewline[], g_SgMemDumpHeader[], g_SgMemDumpFooter[];

/* The OPM diagnostics read the two byte flags as signed char. */
#define SG_MEM_CHECK (*(s8 *)&g_SgMemCheck)
#define SG_MEM_FAST (*(s8 *)&g_SgMemFast)
#define SG_MEM_TRACE DebugPrintf

#else
#define SG_MEM_TRACE(args...) ((void)0)
#define SG_MEM_ASSERT(test, expr, line) ((void)0)
#endif

void Sg_MemClearStrAll(void)
{
    s32 i;
    u8 *p;

    if (ffx_debugmode) {
        p = (u8 *)MEM_DEBUG_NAME_TABLE[MEM_NAME_COUNT - 1];
        for (i = MEM_NAME_COUNT - 1; i >= 0; i--) {
            *p = 0;
            p -= MEM_NAME_LEN;
        }
    }
}

void Sg_MemClearStr(void *p) {
    MemBlk *hdr = (MemBlk *)p - 1;
    u32 word;

    if ((ffx_debugmode != 0) && (p != 0)) {
        word = MEM_NAME_WORD(hdr);
        if (word & MEM_NAME_BITS) {
            ((u8 *)MEM_DEBUG_NAME_TABLE)[MEM_NAME_OFFSET(word)] = 0;
            MEM_NAME_WORD(hdr) &= ~MEM_NAME_BITS;
        }
    }
}char *Sg_MemGetStr(void *p);


extern char g_SgMemLineNumFmt[];
extern char g_SgMemNameLineFmt[];
extern char g_SgMemLineStrFmt[];
extern char g_SgMemNotEnoughFmt[];
extern char g_SgMemDebugPrefix[];

INCLUDE_ASM("build/ee_asm/game/main/mem", func_00124FA0);

void Sg_MemSetStr(void *p, u8 *name, s32 line)
{
    char buf[0x30];
    char linebuf[0x10];
    MemBlk *hdr = (MemBlk *)p - 1;
    u8 *rname = name;
    s32 idx = 0;
    int i; /* separator behind the file name, then the slot */
    char (*table)[MEM_NAME_LEN] = MEM_DEBUG_NAME_TABLE;

    if (ffx_debugmode == 0 || p == 0) {
        return;
    }
    if (rname != 0) {
        i = ' ';
        if (line >= 1) {
            i = ':';
        }
        if (line > 0) {
            sprintf(linebuf, g_SgMemLineNumFmt, line);
        } else {
            linebuf[0] = 0;
        }
        if (rname != 0) {
            int off = strlen(rname) + strlen(linebuf) - 0x1E;

            if (off < 0) {
                off = 0;
            }
            sprintf(buf, g_SgMemNameLineFmt, rname + off, i, linebuf);
            if (off != 0) {
                buf[0] = '*';
            }
        } else {
            sprintf(buf, g_SgMemLineStrFmt, linebuf);
        }
        if ((MEM_NAME_WORD(hdr) & MEM_NAME_BITS) != 0) {
            memset((void *)(MEM_NAME_OFFSET(MEM_NAME_WORD(hdr)) | (uptr)table), 0, MEM_NAME_LEN);
            strncpy(table[hdr->name_idx], buf, MEM_NAME_LEN - 1);
            table[hdr->name_idx][MEM_NAME_LEN - 1] = 0;
            idx = (MEM_NAME_WORD(hdr) >> 16) & (MEM_NAME_COUNT - 1);
        } else {
            i = 1;
            do {
                if (table[i][0] == 0) {
                    memset(table[i], 0, MEM_NAME_LEN);
                    idx = i;
                    strncpy(table[i], buf, MEM_NAME_LEN - 1);
                    table[i][MEM_NAME_LEN - 1] = 0;
                    break;
                }
                i++;
            } while (i < MEM_NAME_COUNT);
        }
    }
    hdr->name_idx = idx;
}

void Sg_MemSetCurrentAddr(void *p)
{
    s32 ra_save;
    MemBlk *hdr = (MemBlk *)p - 1;

    if (p != 0) {
        MIPS_STORE_RA_T7(&ra_save);
        Sg_MemSetRtAddr(ra_save);
        hdr->pc = g_SgMemRtAddr;
    }
}void Sg_MemSetCheck(u8 on);
void Sg_MemSetFast(int on);
void Sg_MemInit(int id, uptr start, uptr end);
void Sg_MemSetup(void);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125258);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125268);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125278);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125378);



int Sg_MemGetSize(u8 *p)
{
    if (p == 0) {
        return 0;
    }
    return (u8 *)((MemBlk *)p - 1)->end - p;
}

void Sg_MemFill(MemBlk *b, u32 value)
{
    int n = ((uptr)b->end - (uptr)b - sizeof(MemBlk)) >> 4;
    u32 *q = (u32 *)(b + 1);

    while (n-- != 0) {
        q[3] = value;
        q[2] = value;
        q[1] = value;
        q[0] = value;
        q += 4;
    }
}void Sg_MemSetErrorIgnore(s32 on);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125470);



void Ch_MemRelinkBack(SgMemHeap *h)
{
    MemBlk *b = h->first;

    while (b->kind != MEM_KIND_END) {
        while (b->kind == MEM_KIND_FREE && b->end->kind == MEM_KIND_FREE) {
            b->end = b->end->end;
        }
        b->end->next = b;
        b = b->end;
    }
    h->needsRelink = 0;
}void Sg_MemRelinkHeap0(void);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125500);



void Sg_MemSetRtAddr(s32 returnAddress)
{
    g_SgMemRtAddr = ((returnAddress - 8) >> 2) & 0x7FFFFF;
}int Sg_MemCheckMCB(MemBlk *b);
int Sg_MemCheckPtr(u8 *p);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125530);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125670);



void _Sg_MemCheckMCBerr(MemBlk *b)
{
    int v = Sg_MemCheckMCB(b);

    if (v) {
        yiAssert(0, g_SgMemCheckMcbAssertName, g_SgMemMcbBrokenFmt, v);
    }
}void Sg_MemErrMCB(MemBlk *blk, char *msg, int line);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125728);



u16 Sg_MemGetSum(MemBlk *b)
{
    int n = ((uptr)b->end - (uptr)b - sizeof(MemBlk)) >> 1;
    u16 *q = (u16 *)(b + 1);
    u16 sum = 0;

    while (n--) {
        sum += *q++;
    }
    return sum;
}void Sg_MemCheckHeap(struct SgMemHeap *h, void *file, s32 line);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125810);



void Sg_MemCheck(s32 heap_id, void *file, s32 line)
{
    Sg_MemCheckHeap(&g_SgMemHeaps[heap_id], file, line);
}

#ifdef FFX_TARGET_OPM
void Sg_MemPrintBlock(MemBlk *blk, char *label);

#else
void Sg_MemPrintBlock(void);

#endif

void Sg_MemSetAlign(int align);
void *Sg_MemGet(s32 from_tail, s32 heap_id, s32 kind, s32 size, void *name);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125A58);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125AA8);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00125AF0);



void *Sg_MemRealloc(s32 heap_id, s32 owner, void *payload, s32 size) {
    MemBlk *end;
    u32 aligned_sz;
    u32 cur_sz;
    MemBlk *hdr;
    void *new_ptr;

    if (payload == 0) {
        return Sg_MemGet(0, heap_id, MEM_KIND_ANY, size, 0);
    }
    hdr = (MemBlk *)payload - 1;
    size += 0xF;
    aligned_sz = size & 0xFFFFFFF0;
    _Sg_MemCheckMCBerr(hdr);
    end = hdr->end;
    cur_sz = (u8 *)end - (u8 *)hdr - MEM_HEADER;
    if (cur_sz == aligned_sz) {
        return payload;
    }
    if (aligned_sz < cur_sz) {
        Sg_MemCreateFree(hdr->heap_id, (MemBlk *)((u8 *)hdr + (aligned_sz + MEM_HEADER)), hdr, end);
        return payload;
    }
    new_ptr = Sg_MemGet(0, heap_id, hdr->kind, (s32)aligned_sz, 0);
    memcpy(new_ptr, payload, (s32)cur_sz);
    Sg_MemFree(payload, hdr->kind);
    return new_ptr;
}

void Sg_MemSetSumCheck(u8 *p, int on)
{
    MemBlk *b = (MemBlk *)p - 1;
    u32 bit = (on & 1) << 26;

    b->chk = on;
    if (on) {
        b->sum = Sg_MemGetSum(b);
    }
}

void Sg_MemSetFree(MemBlk *b)
{
    SgMemHeap *h = &g_SgMemHeaps[b->heap_id];

    b->kind = MEM_KIND_FREE;
    b->pc = 0;
    b->chk = 0;
    b->top = 0;
    b->sub_kind = 0;
    b->name_idx = 0;
    b->sum = 0;
    if ((uptr)b < (uptr)h->free_min) {
        h->free_min = b;
    }
    h->needsRelink = 1;
}MemBlk *Sg_MemMergeFree(MemBlk *b);
void Sg_MemCreateFree(int heap_id, MemBlk *b, MemBlk *prev, MemBlk *next);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_001260C8);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_001261C0);



s32 Sg_MemIsFree(void *p)
{
    MemBlk *h = (MemBlk *)p - 1;

    if (p == 0) {
        return 0;
    }
    return h->kind == MEM_KIND_FREE;
}void Sg_MemFree(void *p, s32 kind);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_001263E8);



void Sg_MemDumpFile(s32 *p, s32 path)
{
    if (ffx_debugmode != 0) {
        Sg_PcWrite(p, (sptr)((MemBlk *)p - 1)->end - (sptr)p, path);
    }
}void Sg_MemDumpMCB(MemBlk *h, s32 idx);
void _Sg_MemDump(void *heap);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00126550);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_001266C0);



int Sg_MemDump(int heap)
{
    switch (heap) {
    case 1:
        _Sg_MemDump(&g_SgMemHeaps[1]);
        break;
    case 2:
        _Sg_MemDump(&g_SgMemHeaps[2]);
        break;
    default:
        _Sg_MemDump(&g_SgMemHeaps[0]);
        break;
    }
    Cache_Dump(g_SgMemCacheDumpTitle);
    NO_RESULT;
}

/* Free block behind this one with room for it, searched from the end of the heap. */
void *Sg_MemCache_SerchFree(void *mem)
{
    MemBlk *blk = (MemBlk *)mem - 1;
    MemBlk *p = g_SgMemHeap0Last;

    while (p != blk) {
        if (p->kind == MEM_KIND_FREE) {
            u32 room = (u32)((u8 *)p->end - (u8 *)p) - MEM_HEADER;
            u32 size = (u32)((u8 *)blk->end - (u8 *)blk) - MEM_HEADER;

            if (size < room) {
                return p + 1;
            }
        }
        p = p->next;
    }
    return 0;
}

/* Move a block to the end of the free block that follows it. */
void *Sg_MemCache_SlideNextFree(void *mem)
{
    MemBlk *hdr = (MemBlk *)mem - 1;
    MemBlk *room = hdr->end;
    MemBlk *after;
    MemBlk *dst;
    MemBlk *prev;
    s32 n;

    if (room->kind != MEM_KIND_FREE) {
        return mem;
    }
    after = room->end;
    n = (u8 *)room - (u8 *)hdr;
    dst = (MemBlk *)((u8 *)after - (n - MEM_HEADER) - MEM_HEADER);
    memmove(dst, hdr, n);
    dst->end = after;
    dst->next = hdr;
    hdr->end = dst;
    after->next = dst;
    prev = hdr->next;
    if (prev->kind == MEM_KIND_FREE) {
        prev->end = hdr->end;
    } else {
        Sg_MemSetFree(hdr);
    }
    return dst + 1;
}

/* Move a block to the end of a free block. The rest of that block stays free. */
void *Sg_MemCache_MoveToFree(void *dst, void *payload)
{
    MemBlk *room = (MemBlk *)dst - 1;
    MemBlk *old = (MemBlk *)payload - 1;
    s32 size = (u8 *)old->end - (u8 *)old;

    /* dst goes from the payload of the free block to the header of the moved one. */
    dst = (u8 *)dst + ((u8 *)room->end - (u8 *)room - size - MEM_HEADER);
    memmove(dst, old, size);
    Sg_MemSetFree(old);
    ((MemBlk *)dst)->end = room->end;
    room->end->next = dst;
    room->end = dst;
    ((MemBlk *)dst)->next = room;
    return (MemBlk *)dst + 1;
}

void Sg_MemSetMoveHeapStartAddr(void *p)
{
    if (p != 0) {
        g_SgMemMoveCur = (MemBlk *)p - 1;
    } else {
        g_SgMemMoveCur = g_SgMemMoveHeapStart;
    }
}s32 Sg_MemMoveWork(void **ptr, s32 *moved_bytes);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00126998);



void Sg_MemSetType(void *payload, int subKind)
{
    MemBlk *h = (MemBlk *)payload - 1;

    h->sub_kind = subKind;
}

void Sg_MemSetHeapTag(void *p, s32 owner)
{
    MemBlk *h = (MemBlk *)p - 1;

    h->kind = MEM_OWNER_KIND(owner);
}

/* Entries of the table that Sg_MemUsage fills. No code calls it. */
enum {
    MEM_USAGE_OTHER, MEM_USAGE_YANA, MEM_USAGE_EFFECT, MEM_USAGE_ISHI,
    MEM_USAGE_CHR_WORK, MEM_USAGE_CHR_FILE, MEM_USAGE_MOTION, MEM_USAGE_FREE,
    MEM_USAGE_CACHED, MEM_USAGE_COUNT
};

void *Sg_MemUsage(s32 *bytes);
INCLUDE_ASM("build/ee_asm/game/main/mem", func_00126C08);
INCLUDE_RODATA("build/ee_asm/game/main/mem/rodata", jtbl_00484DB0);
INCLUDE_RODATA("build/ee_asm/game/main/mem/rodata", jtbl_00484DF0);



s32 Sg_MemGetMaxFree(s32 mode)
{
    MemBlk *h = g_SgMemMoveHeapStart;
    u32 max = 0;

    if (mode == 1) {
        Sg_MemRelinkHeap0();
    } else if (mode == 2) {
        while (Ch_MemMove_Over()) {
        }
        while (!Cache_OverFlow()) {
        }
    }

    while (h != 0) {
        if (h->kind == MEM_KIND_FREE) {
            u32 free = (uptr)h->end - (uptr)h - sizeof(*h);

            if (max < free) {
                max = free;
            }
        }
        h = h->end;
    }
    return max;
}void func_0011D228(void);


void Sg_MemSetStr(void *h, u8 *s, s32 v);

INCLUDE_ASM("build/ee_asm/game/main/mem", func_00126E20);

void *user_aligned_malloc(s32 size, u32 align, s32 owner, u8 *name, s32 line)
{
    s32 ra_save;
    u32 mask = align - 1;
    s32 kind;
    void *p;
    u32 rem;

    MIPS_STORE_RA_T7(&ra_save);
    Sg_MemSetRtAddr(ra_save);
    kind = MEM_OWNER_KIND(owner);
    p = Sg_MemGet(0, 0, kind, size, (char *)name);
    rem = (uptr)p & mask;
    if (rem != 0) {
        u32 pad = mask - rem - 0xF;
        void *tmp;

        printf(g_SgAlignedMallocDebugFmt, size, p, mask, rem, pad);
        Sg_MemFree(p, kind);
        tmp = Sg_MemGet(0, 0, kind, pad, 0);
        EE_PROTO(void (*)(void), Sg_MemDump)(HOST_ONLY(0)); /* no argument in the original */
        p = Sg_MemGet(0, 0, kind, size, (char *)name);
        Sg_MemFree(tmp, kind);
        printf(g_SgAlignedMallocResultFmt, p);
        printf(g_SgAlignedMallocNewlineStr);
    }
    Sg_MemSetStr(p, name, line);
    return p;
}

void *user_malloc(int size, int owner, const char *name, int line)
{
    char buf[0x400];
    s32 ra_save;
    void *p;

    MIPS_STORE_RA_T7(&ra_save);
    EE_PROTO(int (*)(s32), Sg_MemSetRtAddr)(ra_save); /* implicit-int cross-TU call in original file */
    sprintf(buf, g_SgMallocFileLineFmt, name != 0 ? (char *)name : g_SgMallocNoNameStr, line);
    p = Sg_MemGet(0, 0, MEM_OWNER_KIND(owner), size, buf);
    Sg_MemSetStr(p, (u8 *)name, line);
    return p;
}

void *user_mallocD(s32 size, s32 owner, u8 *name, s32 line)
{
    s32 ra_save;
    void *p;

    if (!ffx_debugmode) {
        return 0;
    }
    MIPS_STORE_RA_T7(&ra_save);
    Sg_MemSetRtAddr(ra_save);
    p = Sg_MemGet(0, 1, MEM_OWNER_KIND(owner), size, 0);
    Sg_MemSetStr(p, name, line);
    return p;
}

void *user_mallocTail(s32 size, s32 owner, u8 *name, s32 line)
{
    char buf[0x400];
    s32 ra_save;
    void *p;

    MIPS_STORE_RA_T7(&ra_save);
    EE_PROTO(int (*)(s32), Sg_MemSetRtAddr)(ra_save); /* implicit-int cross-TU call in original file */
    sprintf(buf, g_SgMallocFileLineFmt, name != 0 ? (char *)name : g_SgMallocNoNameStr, line);
    p = Sg_MemGet(1, 0, MEM_OWNER_KIND(owner), size, buf);
    Sg_MemSetStr(p, name, line);
    return p;
}

void *user_realloc(void *payload, s32 size, s32 owner)
{
    return Sg_MemRealloc(0, owner, payload, size);
}void user_free(void *payload, s32 owner);


#ifndef FFX_PARTIAL_EE
s32 g_SgMemErrorIgnore PAL_DATA("sg_mem_ignore") = 0;

/* The OPM heap dump indexes these labels by block kind. PAL retains the
 * table even though the detailed block diagnostics were compiled out. */
extern char D_00569B50[], D_00569B48[], D_00569B40[], D_00569B38[], D_00569B30[];
extern char D_00569B28[], D_00569B20[], D_00569B18[], D_00569B10[], D_00569B08[];
extern char D_00569B00[], D_00569AF8[], D_00569AF0[], D_00569AE8[], D_00569AE0[];
char *g_SgMemOwnerNames[16] PAL_DATA("sg_mem_owners") = {
    D_00569B50, D_00569B48, D_00569B40, D_00569B38,
    D_00569B30, D_00569B28, D_00569B20, D_00569B18,
    D_00569B10, D_00569B08, D_00569B00, D_00569AF8,
    D_00569AF0, D_00569AE8, D_00569AE0, D_00569AE0
};
#endif
