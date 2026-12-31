/* tu_159 0x19a1a0-0x19a708: medium; rcbgTrxTex (config/tu_map.tsv) */
/* Sends a selected frame of a background picture (RcbgTrx) to GS memory, once after each selection or as part of a
 * layer's packet. Also holds the animated texture RcbgTrxTex: an 8-bit picture and its palette whose frames change
 * together. rcbgLoadBin in rcbgMain.c loads these from the map data, and the field particles choose their frame and
 * GS address through ynFpTex.c. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/dma_channel.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/field_particle.h"
void rcbgTrxSetNo(RcbgTrx *img, int v);
int rcbgTrxGetCnt(RcbgTrx *img);


void rcbgTrxDraw(RcbgObject *item)
{
    RcbgTrx *img = (RcbgTrx *)item;

    if (img->pendingFrame != -1) {
        rcbgTrxSendFrame(img);
        img->pendingFrame = -1;
    }
}

R2Qw *rcbgTrxPacketMake(RcbgTrx *img, R2Qw *p)
{
    p->tag.qwc = 5;
    p->tag.id = 0x1000;
    p->tag.addr = 0;
    p->tag.pad = 0;
    p++;
    p->d.lo = 0x1000000000008004;
    p->d.hi = 0xE;
    p++;
    p->d.lo = img->bitbltbuf;
    p->d.hi = 0x50;
    p++;
    p->d.lo = img->trxpos;
    p->d.hi = 0x51;
    p++;
    p->d.lo = img->trxreg;
    p->d.hi = 0x52;
    p++;
    p->d.lo = 0;
    p->d.hi = 0x53;
    p++;
    p->tag.qwc = img->stride / 16;
    p->tag.id = 0x3000;
    p->tag.addr = (u32)(uptr)rcbgTrxGetEntry(img, img->pendingFrame);
    p->tag.pad = 0;
    return p + 1;
}

void rcbgTrxSendFrame(RcbgTrx *img)
{
    R2Qw *p = g_SgPacketPtr;
    DmaChannel *ch;

    p->tag.qwc = 5;
    p->tag.id = 0x1000;
    p->tag.addr = 0;
    p->tag.pad = 0;
    p++;
    p->d.lo = 0x1000000000008004;
    p->d.hi = 0xE;
    p++;
    p->d.lo = img->bitbltbuf;
    p->d.hi = 0x50;
    p++;
    p->d.lo = img->trxpos;
    p->d.hi = 0x51;
    p++;
    p->d.lo = img->trxreg;
    p->d.hi = 0x52;
    p++;
    p->d.lo = 0;
    p->d.hi = 0x53;
    p++;
    p->tag.qwc = img->stride / 16;
    p->tag.id = 0;
    p->tag.addr = (u32)(uptr)rcbgTrxGetEntry(img, img->pendingFrame);
    p->tag.pad = 0;
    ch = sceDmaGetChan(2);
    FlushCache(0);
    sceDmaSend(ch, g_SgPacketPtr);
    sceDmaSync(ch, 0, 0);
}void *rcbgTrxGetEntry(RcbgTrx *img, int n);
u8 *rcbgTrxGetEntryData(RcbgTrx *o, int n);
void rcbgTrxInitImageTags(RcbgTrx *o);
RcbgTrxTex *rcbgTrxTexNew(void);
void rcbgTrxTexDelete(RcbgTrxTex *p);
void rcbgTrxTexInit(RcbgTrxTex *o);
void rcbgTrxTexFini(RcbgTrxTex *o);
void func_0019A5A8(void);
void rcbgTrxPairSetNo(RcbgTrxTex *o, int v);
int rcbgTrxPairGetCnt(RcbgTrxTex *o);
void rcbgTrxTexSetAddr(RcbgTrxTex *o, V2Tex0 tex);
void rcbgTrxTexDraw(RcbgTrxTex *o);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A9488);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A94A0);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A9540);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A95A8);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A9610);
INCLUDE_ASM("build/ee_asm/game/rc/bg/rcbgTrxTex", func_001A9688);



RcbgTrxTex *rcbgFpTrxTexNew(void) {
    RcbgTrxTex *o = rcbgTrxTexNew();

    o->id = 0x20006;
    return o;
}
