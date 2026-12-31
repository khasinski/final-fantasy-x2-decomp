/* tu_167 0x19d688-0x19f190: medium; rcdtRsd2 (config/tu_map.tsv) */
/* The data parser of the rc module and the loader for RSD models. The parser reads a data block as binary values or
 * as text tokens; the background loader (rcbgLoad.c, rcbgMain.c) uses its binary mode for the map data. The RSD
 * loader reads the text files of a model: vertices, normals and polygons from the ply file, colors and texture
 * coordinates from the mat or ma2 file. Nothing in the game calls the RSD loader. */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_image.h"

void rcdtParseDelete(RcdtParse *p);
void rcdtParseInit(RcdtParse *cs);
void rcdtParseFini(RcdtParse *p);


void rcdtParseSet(RcdtParse *cs, RcdtChunk *p)
{
    cs->buf = p;
    cs->cur = rcdtChunkGetBegin(p);
}void rcdtParseAddSeparators(RcdtParse *cs, const u8 *chars);
void rcdtParseInitSeparators(RcdtParse *cs);
u8 *rcdtParseGetBegin(RcdtParse *r);
u8 *rcdtChunkHandleGetEnd(RcdtParse *r);
int rcdtParseIsEmpty(RcdtParse *r);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AC7C8);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AC890);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AC8B0);



int rcdtParseIsEnd(RcdtParse *r)
{
    return r->cur >= rcdtChunkHandleGetEnd(r);
}void rcdtParseAdvance(RcdtParse *r, int n);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AC940);



void rcdtParseSeekChar(RcdtParse *r, char c)
{
    r->cur = rcdtParseFindChar(r, c);
}

void rcdtParseNextToken(RcdtParse *r)
{
    r->cur = rcdtParseSkipToken(r);
    r->cur = rcdtParseSkipSeparators(r);
}

void rcdtParseSkipLine(RcdtParse *r)
{
    rcdtParseSeekChar(r, '\n');
    r->cur++;
}void rcdtParseAdvanceLine(RcdtParse *r);
void rcdtParseSkipBracket(RcdtParse *r);
void rcdtParseSetPos(RcdtParse *r, int n);
int rcdtParseGetOffset(RcdtParse *r);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AC9F0);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001ACAC0);



u8 *rcdtParseSkipSeparators(RcdtParse *r)
{
    u8 *p;

    p = r->cur;
    while (r->delim[*p] != 0 && p < rcdtChunkHandleGetEnd(r)) {
        p++;
    }
    return p;
}

u8 *rcdtParseSkipToken(RcdtParse *r)
{
    u8 *p;

    p = r->cur;
    while (r->delim[*p] == 0 && p < rcdtChunkHandleGetEnd(r)) {
        p++;
    }
    return p;
}

u8 *rcdtParseFindChar(RcdtParse *r, char c)
{
    u8 *p;

    p = r->cur;
    while (*p != c && p < rcdtChunkHandleGetEnd(r)) {
        p++;
    }
    return p;
}

int rcdtParseTokenLen(RcdtParse *r)
{
    return rcdtParseSkipToken(r) - r->cur;
}float rcdtParseGetFloat(RcdtParse *r);
float rcdtParsePeekTextFloat(RcdtParse *r);
s64 rcdtParseGetLong(RcdtParse *r);
int rcdtParseGetInt(RcdtParse *r);
int rcdtParsePeekTextInt(RcdtParse *r);
int rcdtParseGetBinInt(RcdtParse *r);
int rcdtParseGetBinShort(RcdtParse *r);
int rcdtParseGetBinByte(RcdtParse *r);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001ACC90);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001ACD80);



int rcdtParseGetText(RcdtParse *r, u8 *buf)
{
    int n;

    n = rcdtParseTokenLenText(r);
    if (n > 0) {
        strncpy(buf, r->cur, n);
        buf[n] = 0;
        rcdtParseNextToken(r);
    }
    return n;
}

int rcdtParseTokenLenText(RcdtParse *r)
{
    int n;

    n = 0;
    if (r->mode == 1) {
        n = rcdtParseSkipToken(r) - r->cur;
    }
    return n;
}void rcdtParseGetBin(RcdtParse *r, void *dst, s32 n);
float rcdtParseGetFloatBE(RcdtParse *r);
s64 rcdtParseGetIntBEAsLong(RcdtParse *r);
u32 rcdtParseGetIntBE(RcdtParse *r);
s32 rcdtParseGetShortBE(RcdtParse *r);
int rcdtParseGetTokenNo(RcdtParse *r, u8 **names);
RcdtChunk *rcdtParseGetChunk(RcdtParse *r);
u8 *rcdtParseGetPos(RcdtParse *r);
void rcdtParseSetMode(RcdtParse *r, int mode);
int rcdtParseGetMode(RcdtParse *r);
void *rcdtRsd2New(void);
void rcdtRsd2Delete(void *p);
void rcdtRsd2Init(RsdData *p);
void rcdtRsd2Fini(RsdData *d);
int rcdtRsdLoad(RsdData *d, char *file);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001ACF40);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AD0C0);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AD1A0);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AD218);
INCLUDE_ASM("build/ee_asm/game/rc/dt/rcdtRsd2", func_001AD228);
INCLUDE_RODATA("build/ee_asm/game/rc/dt/rcdtRsd2/rodata", jtbl_0048ADA0);



void rcdtRsdLoad_LoadPly(RsdData *d, char *file) {
    RcdtChunk *blk;
    RcdtParse *rd;
    Vec4 *v;
    RsdPrim *p;
    int i;
    int j;

    blk = rcdtChunkNew();
    if (rcdtChunkLoadFromFile(blk, file) == 0) {
        if (blk != 0) {
            rcdtChunkDelete(blk);
        }
        rcPrint(g_RcdtErrorFmt, g_RcdtSrcFileName, 180);
        rcPrint(g_RcdtRsdLoadPlyNotFoundMsg);
        return;
    }
    rd = rcdtParseNew();
    rcdtParseSet(rd, blk);
    rcdtParseSetMode(rd, 1);
    while (*rd->cur == '@' || *rd->cur == '#') {
        rcdtParseAdvanceLine(rd);
    }
    d->nvtx = rcdtParseGetInt(rd);
    d->nnrm = rcdtParseGetInt(rd);
    d->nprim = rcdtParseGetInt(rd);
    rcdtParseAdvanceLine(rd);
    v = d->vtx = _rcAlloc(d->nvtx * sizeof(Vec4), g_RcdtSrcFileName, 200);
    for (i = 0; i < d->nvtx; i++) {
        v->x = rcdtParseGetFloat(rd);
        v->y = rcdtParseGetFloat(rd);
        v->z = rcdtParseGetFloat(rd);
        v->w = 1.0f;
        v++;
    }
    rcdtParseAdvanceLine(rd);
    v = d->nrm = _rcAlloc(d->nnrm * sizeof(Vec4), g_RcdtSrcFileName, 214);
    for (i = 0; i < d->nnrm; i++) {
        v->x = rcdtParseGetFloat(rd);
        v->y = rcdtParseGetFloat(rd);
        v->z = rcdtParseGetFloat(rd);
        v->w = 1.0f;
        v++;
    }
    rcdtParseAdvanceLine(rd);
    d->prim = _rcAlloc(d->nprim * sizeof(RsdPrim), g_RcdtSrcFileName, 227);
    memset(d->prim, 0, d->nprim * sizeof(RsdPrim));
    p = d->prim;
    for (i = 0; i < d->nprim; i++) {
        if (rcdtParseGetInt(rd) != 0) {
            p->flags |= 1;
        }
        for (j = 0; j < 4; j++) {
            p->vtx[j] = (u16)rcdtParseGetInt(rd);
        }
        for (j = 0; j < 4; j++) {
            p->nrm[j] = (u16)rcdtParseGetInt(rd);
        }
        p++;
    }
    if (rd != 0) {
        rcdtParseDelete(rd);
    }
    if (blk != 0) {
        rcdtChunkDelete(blk);
    }
}void rcdtRsdLoad_LoadMat(RsdData *d, char *file);
void rcdtRsdLoad_LoadMatRsd(RsdData *d, char *file);
void rcdtRsdLoad_LoadMatRsd2(RsdData *d, char *file);

