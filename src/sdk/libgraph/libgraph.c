/* tu_347 0x2d98a8-0x2dba00: low; libgraph; split at 0x2d98a8: library split: 0x2D9730-0x2D98A8 is FFX platform glue (FFXIsPC, FFXGetLang, FFXSetVideoMode: Switch-port names), 0x2D98A8 is sceGsResetGraph (libgraph); tu_map's low boundary 0x2D9730 put both in one TU (config/tu_map.tsv) */
#include "common.h"
#include "ffx/gs_image.h"
#include "ffx/dma_channel.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/platform_sound_ext.h"
#include "ffx/op_sif_ext.h"
#include "ffx/platform_cd.h"
#include "ffx/platform_libc_ext.h"

unsigned long GsPutIMR(unsigned long mask);
int DisableIntc(int irq);
void RemoveIntcHandler(int irq, int id);
void SetGsCrt(int interlace, int omode, int ffmode);

void sceGsResetGraph(int mode, int interlace, int omode, int ffmode)
{
    GsVideoMode *gp;

    mode = (s16)mode;
    interlace = (s16)interlace;
    omode = (s16)omode;
    ffmode = (s16)ffmode;
    switch (mode) {
    case 0:
        gp = &sceGsGetGParam()->fields;
        *(volatile unsigned long *)0x12001000 = 0x200; /* volatile: GS CSR (HW MMIO) */
        gp->interlace = interlace;
        gp->omode = omode;
        gp->version = (s16)((*(volatile unsigned long *)0x12001000 >> 16) & 0xFF); /* volatile: GS CSR (HW MMIO) */
        GsPutIMR(0xFF00);
        gp->ffmode = (ffmode != 0);
        if (gp->vimode != 0) {
            DisableIntc(2);
            RemoveIntcHandler(2, gp->vblank_id);
            gp->vimode = 0;
            gp->vblank_id = 0;
        }
        SetGsCrt(interlace & 1, omode & 0xFF, ffmode & 1);
        break;
    case 1:
        *(volatile unsigned long *)0x12001000 = 0x100; /* volatile: GS CSR (HW MMIO) */
        break;
#ifndef FFX_TARGET_JP
    case 5:
        gp = &sceGsGetGParam()->fields;
        gp->ffmode = (ffmode != 0);
        gp->interlace = interlace;
        gp->omode = omode;
        gp->version = (s16)((*(volatile unsigned long *)0x12001000 >> 16) & 0xFF); /* volatile: GS CSR (HW MMIO) */
        SetGsCrt(interlace & 1, omode & 0xFF, ffmode & 1);
        break;
#endif
    }
}GsGParam *sceGsGetGParam(void);


extern u_long128 _lg_g_SceGsResetPathVif1Packet[2] __asm__("g_SceGsResetPathVif1Packet");

void sceGsResetPath(void);


/*
 * Adapted from the ICO decompilation (third-party code; notice below).
 *
 * sceGsSetDefDispEnv (sceGsSetDefDispEnv) and the view type GsDispEnvWords declared
 * with it are adapted from the ICO decompilation's sce/libgraph/graph003.c and
 * sce/libgraph/libgraph.h: renamed to this project's names, using this unit's
 * GsGParam view and data declarations, and with the two interlaced dy terms
 * written as plain statements instead of statement expressions.
 * The notice applies to these parts; it does not relicense the rest of this
 * file or the repository.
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
/* DEBT(TYPE): the 64-bit values go through a typedef of long long, as in the source. With plain long long,
 * or with s64 (a typedef of long), this compiler groups the OR chains differently and the arms grow by four or
 * eight instructions. */
typedef long long GsLong;

/* PMODE, SMODE2, DISPFB, DISPLAY and BGCOLOR, one 64-bit word each: GsDispEnv below, with DISPFB as a plain word. */
typedef struct GsDispEnvWords {
    GsLong pmode;
    GsLong smode2;
    GsLong dispfb;
    GsLong display;
    GsLong bgcolor;
} GsDispEnvWords;

INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031E1E0);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031E1F0);

extern char g_SceGsDefDispEnvModeErrFmt[]; /* "sceGsDefDispEnv:Not support displaymode for %d!!\n" */

void sceGsSetDefDispEnv(SgDispEnv *env, s16 psm, s16 w, s16 h, s16 dx, s16 dy)
{
    GsVideoMode *gp = &sceGsGetGParam()->fields;

    GsDispEnvWords *disp = (GsDispEnvWords *)env;
    disp->pmode = 0x66;
    if (gp->interlace != 0) {
        if (gp->ffmode != 0) {
            disp->smode2 = 3;
        } else {
            disp->smode2 = 1;
        }
    } else {
        disp->smode2 = 2;
    }
    disp->dispfb = ((GsLong)(psm & 0xF) << 15) | ((GsLong)(((w + 0x3F) >> 6) & 0x3F) << 9);

    if (gp->omode == 2) {
        if (gp->interlace == 1) {
            int e;
            GsLong ddy;
            int q;
            GsLong magh;
            GsLong ddx;
            GsLong dw;
            GsLong display;

            e = dy + 0x32;
            /* DEBT(ORDER): the empty asm stands in for unknown original text (presumably a plain
             * `(dy + 0x32) & 0xFFF`). It places this arm's divide-by-zero trap ahead of the shift, as in the
             * original; without it six words differ. */
            __asm__("" : "+r"(e));
            ddy = (GsLong)(e & 0xFFF) << 12;
            q = (w + 0x9FF) / w;
            magh = (GsLong)(q - 1) << 23;
            ddx = ((GsLong)(dx * q) + 0x27C) & 0xFFF;
            dw = (GsLong)(q * w - 1) << 32;

            if (gp->ffmode) {
                display = magh | dw | (ddx | (GsLong)(h * 2 - 1) << 44) | ddy;
            } else {
                display = magh | dw | (ddx | (GsLong)(h - 1) << 44) | ddy;
            }
            disp->display = display;
        } else {
            int q = (w + 0x9FF) / w;
            GsLong dh = (GsLong)(h - 1) << 44;

            disp->display = (GsLong)(q - 1) << 23 | (GsLong)(q * w - 1) << 32 |
                            ((((GsLong)(dx * q) + 0x27C) & 0xFFF) | dh) |
                            (GsLong)((dy + 0x19) & 0xFFF) << 12;
        }
    } else if (gp->omode == 3) {
        if (gp->interlace == 1) {
            int e;
            GsLong ddy;
            int q;
            GsLong magh;
            GsLong ddx;
            GsLong dw;
            GsLong display;

            e = dy + 0x48;
            /* DEBT(ORDER): as in the omode 2 arm (presumably a plain `(dy + 0x48) & 0xFFF`). */
            __asm__("" : "+r"(e));
            ddy = (GsLong)(e & 0xFFF) << 12;
            q = (w + 0x9FF) / w;
            magh = (GsLong)(q - 1) << 23;
            ddx = ((GsLong)(dx * q) + 0x290) & 0xFFF;
            dw = (GsLong)(q * w - 1) << 32;

            if (gp->ffmode) {
                display = magh | dw | (ddx | (GsLong)(h * 2 - 1) << 44) | ddy;
            } else {
                display = magh | dw | (ddx | (GsLong)(h - 1) << 44) | ddy;
            }
            disp->display = display;
        } else {
            int q = (w + 0x9FF) / w;
            GsLong dh = (GsLong)(h - 1) << 44;

            disp->display = (GsLong)(q - 1) << 23 | (GsLong)(q * w - 1) << 32 |
                            ((((GsLong)(dx * q) + 0x290) & 0xFFF) | dh) |
                            (GsLong)((dy + 0x24) & 0xFFF) << 12;
        }
    } else {
        printf(g_SceGsDefDispEnvModeErrFmt, gp->omode);
    }
    disp->bgcolor = 0;
}

void sceGsPutDispEnv(SgDispEnv *env) {
    if (sceGsGetGParam()->fields.version == 1) {
        *(volatile unsigned long *)0x12000000 = env->pmode; /* volatile: GS PMODE (HW MMIO) */
        *(volatile unsigned long *)0x12000070 = env->dispfb.value; /* volatile: GS DISPFB1 (HW MMIO) */
        *(volatile unsigned long *)0x12000080 = env->display; /* volatile: GS DISPLAY1 (HW MMIO) */
        *(volatile unsigned long *)0x120000C0 = env->bgcolor; /* volatile: GS EXTDATA (HW MMIO) */
    } else {
        *(volatile unsigned long *)0x12000000 = env->pmode; /* volatile: GS PMODE (HW MMIO) */
        *(volatile unsigned long *)0x12000020 = env->smode2.value; /* volatile: GS SMODE2 (HW MMIO) */
        *(volatile unsigned long *)0x12000090 = env->dispfb.value; /* volatile: GS DISPFB2 (HW MMIO) */
        *(volatile unsigned long *)0x120000A0 = env->display; /* volatile: GS DISPLAY2 (HW MMIO) */
        *(volatile unsigned long *)0x120000E0 = env->bgcolor; /* volatile: GS BGCOLOR (HW MMIO) */
    }
}

s16 sceGszbufaddr(s16 format, s16 width, s16 height) {
    GsGParam *state = sceGsGetGParam();
    int columns = (width + 63) / 64;
    int rows;
    if (format & 2) rows = (height + 63) / 64;
    else rows = (height + 31) / 32;
    if ((state->packed[0] & 0x0000ffff0000ffffUL) == 1) return columns * rows;
    return columns * rows * 2;
}

int sceGsSetDefDrawEnv(SgDrawEnv *p, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm)
{
    p->ad.frame.reg = 0x4C;
    p->ad.frame.data = ((unsigned long)(((w + 63) >> 6) & 0x3F) << 16) | ((unsigned long)(psm & 0xF) << 24);
    p->ad.zbuf.reg = 0x4E;
    if (ztest == 0) {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long)(zpsm & 0xF) << 24) | (1UL << 32);
    } else {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long)(zpsm & 0xF) << 24);
    }
    p->ad.xyoffset.reg = 0x18;
    p->ad.xyoffset.data = ((0x800UL - (s16)(w >> 1)) << 4) | ((0x800UL - (s16)(h >> 1)) << 36);
    p->ad.scissor.reg = 0x40;
    p->ad.scissor.data = ((unsigned long)(w - 1) << 16) | ((unsigned long)(s16)(h - 1) << 48);
    p->ad.prmodecont.reg = 0x1A;
    p->ad.prmodecont.data |= 1;
    p->ad.colclamp.reg = 0x46;
    p->ad.colclamp.data |= 1;
    p->ad.dthe.reg = 0x45;
    if (psm & 2) {
        p->ad.dthe.data |= 1;
    } else {
        p->ad.dthe.data &= ~1UL;
    }
    p->ad.test.reg = 0x47;
    if (ztest != 0) {
        p->ad.test.data = ((unsigned long)(ztest & 3) << 17) | 0x10000;
    } else {
        p->ad.test.data = 0x30000;
    }
    SYNC();
    return 8;
}

int sceGsSetDefClear(unsigned long *p, s16 test, s16 x, s16 y, s16 width, s16 height, u8 r, u8 g, u8 b, u8 a, u32 z) {
    unsigned long color = r | ((unsigned long)g << 8) | ((unsigned long)b << 16) | ((unsigned long)a << 24) | 0x3f80000000000000UL;
    unsigned long start = (x * 16) | ((unsigned long)(y * 16) << 16) | ((unsigned long)z << 32);
    unsigned long end = ((x + width) * 16) | ((unsigned long)((y + height) * 16) << 16) | ((unsigned long)z << 32);
    p[1]=0x47;
    p[0]=0x30000;
    p[2]=6;
    p[3]=0;
    p[5]=1;
    p[4]=color;
    p[6]=start;
    p[7]=5;
    p[9]=5;
    p[8]=end;
    p[11]=0x47;
    if (test) {
        p[10] = ((unsigned long)(test & 3) << 17) | 0x10000;
    } else {
        p[10] = 0x30000;
    }
    /* Publish the completed packet before the DMA consumer reads it. */
    SYNC();
    return 6;
}

extern char g_SceGsPutDrawEnvDmaTimeoutMsg[];

int sceGsPutDrawEnv(void *packet)
{
    unsigned int timeout = 0;

    while (GIF_CHCR & 0x100) {
        if (timeout++ > 0x1000000U) {
            printf(g_SceGsPutDrawEnvDmaTimeoutMsg);
            return -1;
        }
    }
    DMA_GIF_QWC = (int)(*(unsigned long *)packet & 0x7fff) + 1;
    if (((unsigned int)packet & 0x70000000) == 0x70000000) {
        DMA_GIF_MADR = ((unsigned int)packet & 0xfffffff) | 0x80000000;
    } else {
        DMA_GIF_MADR = (unsigned int)packet & 0xfffffff;
    }
    GIF_CHCR = 0x101;
    return 0;
}

void sceGsSetDefDBuff(SgDBuff *db, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm, s16 clear)
{
    GsGParam *gp = sceGsGetGParam();
    s16 fbp;

    sceGsSetDefDispEnv(&db->disp[0], psm, w, h, 0, 0);
    sceGsSetDefDispEnv(&db->disp[1], psm, w, h, 0, 0);
    sceGsSetDefDrawEnv(&db->page[0].draw, psm, w, h, ztest, zpsm);
    sceGsSetDefDrawEnv(&db->page[1].draw, psm, w, h, ztest, zpsm);
    if (clear) {
        s16 x = 0x800 - (w >> 1);
        s16 y = 0x800 - (h >> 1);
        sceGsSetDefClear(db->page[0].clear, ztest, x, y, w, h, 0, 0, 0, 0, 0);
        sceGsSetDefClear(db->page[1].clear, ztest, x, y, w, h, 0, 0, 0, 0, 0);
    }
    *(u_long128 *)&db->page[0].tag = 0;
    *(u_long128 *)&db->page[1].tag = 0;
    db->page[0].tag.NLOOP = clear ? 14 : 8;
    db->page[0].tag.EOP = 1;
    db->page[0].tag.NREG = 1;
    db->page[0].tag.REGS0 = 0xE;
    db->page[1].tag.NLOOP = clear ? 14 : 8;
    db->page[1].tag.EOP = 1;
    db->page[1].tag.NREG = 1;
    db->page[1].tag.REGS0 = 0xE;
    fbp = sceGszbufaddr(psm, w, h);
    if ((gp->packed[0] & 0x0000ffff0000ffffUL) == 0x0000000100000001UL || gp->fields.interlace == 0) {
        s16 half = fbp >> 1;
        db->disp[1].dispfb.bits.FBP = half;
        db->page[0].draw.bits.frame.FBP = fbp >> 1;
    }
}int sceGsSwapDBuff(SgDBuff *base, int side);


void VSync(void);
long VSync2(void);

INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031ECC0);

int sceGsSyncV(int mode)
{
    GsGParam *state = sceGsGetGParam();

    if (state->fields.vimode == 0) {
        VSync();
        if (state->fields.interlace == 1) {
            return (int)((*(volatile unsigned long *)0x12001000 >> 13) & 1); /* volatile: GS CSR (HW MMIO) */
        }
    } else {
        long bit = (VSync2() >> 13) & 1;
        if (state->fields.interlace == 1) {
            return (int)bit;
        }
    }
    return 1;
}

extern char g_SceGsSyncPathDma1TimeoutMsg[]; /* timeout messages and register dump formats */
extern char g_SceGsSyncPathDma2TimeoutMsg[];
extern char g_SceGsSyncPathVif1TimeoutMsg[];
extern char g_SceGsSyncPathVu1TimeoutMsg[];
extern char g_SceGsSyncPathGifTimeoutMsg[];
extern char g_SceGsSyncPathD1ChcrFmt[];
extern char g_SceGsSyncPathD1TadrFmt[];
extern char g_SceGsSyncPathD1MadrFmt[];
extern char g_SceGsSyncPathD1QwcFmt[];
extern char g_SceGsSyncPathD2ChcrFmt[];
extern char g_SceGsSyncPathD2TadrFmt[];
extern char g_SceGsSyncPathD2MadrFmt[];
extern char g_SceGsSyncPathD2QwcFmt[];
extern char g_SceGsSyncPathVif1StatFmt[];
extern char g_SceGsSyncPathGifStatFmt[];

#define GS_REG(a) (*(volatile u32 *)(a)) /* volatile: GS privileged HW MMIO register */

/* Report a PATH1/2/3 transfer that does not finish, with the DMA, VIF1 and GIF registers. */
static inline int gs_sync_path_timeout(char *msg)
{
    printf(msg);
    printf(g_SceGsSyncPathD1ChcrFmt, GS_REG(0x10009000));
    printf(g_SceGsSyncPathD1TadrFmt, GS_REG(0x10009030));
    printf(g_SceGsSyncPathD1MadrFmt, GS_REG(0x10009010));
    printf(g_SceGsSyncPathD1QwcFmt, GS_REG(0x10009020));
    printf(g_SceGsSyncPathD2ChcrFmt, GS_REG(0x1000A000));
    printf(g_SceGsSyncPathD2TadrFmt, GS_REG(0x1000A030));
    printf(g_SceGsSyncPathD2MadrFmt, GS_REG(0x1000A010));
    printf(g_SceGsSyncPathD2QwcFmt, GS_REG(0x1000A020));
    printf(g_SceGsSyncPathVif1StatFmt, GS_REG(0x10003C00));
    printf(g_SceGsSyncPathGifStatFmt, GS_REG(0x10003020));
    return -1;
}

/* sceGsSyncPath: wait for (mode 0) or report (mode != 0) the PATH1/2/3 transfers */
int sceGsSyncPath(int mode, int timeout)
{
    u32 cnt = 0;
    u32 st;
    int ret;

    if (mode == 0) {
        while (GS_REG(0x10009000) & 0x100) {
            if (cnt++ > 0x1000000) {
                return gs_sync_path_timeout(g_SceGsSyncPathDma1TimeoutMsg);
            }
        }
        while (GS_REG(0x1000A000) & 0x100) {
            if (cnt++ > 0x1000000) {
                return gs_sync_path_timeout(g_SceGsSyncPathDma2TimeoutMsg);
            }
        }
        while (GS_REG(0x10003C00) & 0x1F000003) {
            if (cnt++ > 0x1000000) {
                return gs_sync_path_timeout(g_SceGsSyncPathVif1TimeoutMsg);
            }
        }
        __asm__ volatile("cfc2.ni %0, $vi29" : "=r"(st));
        while (st & 0x100) {
            if (cnt++ > 0x1000000) {
                return gs_sync_path_timeout(g_SceGsSyncPathVu1TimeoutMsg);
            }
            __asm__ volatile("cfc2.ni %0, $vi29" : "=r"(st));
        }
        while (GS_REG(0x10003020) & 0xC00) {
            if (cnt++ > 0x1000000) {
                return gs_sync_path_timeout(g_SceGsSyncPathGifTimeoutMsg);
            }
        }
        return 0;
    }
    ret = 0;
    if (GS_REG(0x10009000) & 0x100) {
        ret |= 1;
    }
    if (GS_REG(0x1000A000) & 0x100) {
        ret |= 2;
    }
    if (GS_REG(0x10003C00) & 0x1F000003) {
        ret |= 4;
    }
    __asm__ volatile("cfc2.ni %0, $vi29" : "=r"(st));
    if (st & 0x100) {
        ret |= 8;
    }
    if (GS_REG(0x10003020) & 0xC00) {
        ret |= 0x10;
    }
    return ret;
}
extern char g_SceGsSetDefLoadImageTooBigMsg[];


int sceGsSetDefLoadImage(void *image, s16 dbp, s16 dbw, s16 dpsm, s16 x, s16 y, s16 w, s16 h)
{
    GsLoadImage *p = image;
    int qwc = 0;

    switch (dpsm) {
    case 0x00:
    case 0x30:
        qwc = (w * h) >> 2;
        break;
    case 0x01:
    case 0x31:
        qwc = (w * h * 3) >> 4;
        break;
    case 0x02:
    case 0x0A:
    case 0x32:
    case 0x3A:
        qwc = (w * h) >> 3;
        break;
    case 0x13:
    case 0x1B:
        qwc = (w * h) >> 4;
        break;
    case 0x14:
    case 0x24:
    case 0x2C:
        qwc = (w * h) >> 5;
        break;
    default:
        break;
    }
    if (qwc > 0x7FFF) {
        printf(g_SceGsSetDefLoadImageTooBigMsg);
        return 0;
    }
    *(u_long128 *)&p->giftag1 = 0;
    p->giftag1.NLOOP = 4;
    p->giftag1.NREG = 1;
    p->giftag1.REGS0 = 0xE;
    p->bitbltbuf = ((unsigned long)dbp << 32) | ((unsigned long)dbw << 48) | ((unsigned long)dpsm << 56);
    p->bitbltbufaddr = 0x50;
    p->trxpos = ((unsigned long)x << 32) | ((unsigned long)y << 48);
    p->trxposaddr = 0x51;
    p->trxreg = ((unsigned long)w) | ((unsigned long)h << 32);
    p->trxregaddr = 0x52;
    p->trxdir = 0;
    p->trxdiraddr = 0x53;
    *(u_long128 *)&p->giftag2 = 0;
    p->giftag2.NLOOP = qwc;
    p->giftag2.EOP = 1;
    p->giftag2.FLG = 2;
    SYNC();
    return 6;
}


int sceGsSetDefStoreImage(GsStoreImage *p, s16 sbp, s16 sbw, s16 spsm, s16 x, s16 y, s16 w, s16 h)
{
    *(u_long128 *)&p->gif.giftag = 0;
    p->vifcode[0] = 0;
    p->vifcode[1] = 0x06008000;
    p->vifcode[2] = 0x13000000;
    p->vifcode[3] = 0x50000006;
    p->gif.giftag.NLOOP = 5;
    p->gif.giftag.EOP = 1;
    p->gif.giftag.NREG = 1;
    p->gif.giftag.REGS0 = 0xE;
    p->gif.bitbltbuf.value = ((unsigned long)sbp) | ((unsigned long)sbw << 16) | ((unsigned long)spsm << 24);
    p->gif.bitbltbufaddr = 0x50;
    p->gif.trxpos = ((unsigned long)x) | ((unsigned long)y << 16);
    p->gif.trxposaddr = 0x51;
    p->gif.trxreg.value = ((unsigned long)w) | ((unsigned long)h << 32);
    p->gif.trxregaddr = 0x52;
    p->gif.finish = 0;
    p->gif.finishaddr = 0x61;
    p->gif.trxdir = 1;
    p->gif.trxdiraddr = 0x53;
    SYNC();
    return 7;
}

extern char g_SceGsExecLoadImageDmaTimeoutMsg[];

int sceGsExecLoadImage(void *packet, void *src)
{
    unsigned int timeout = 0;

    while (*(volatile unsigned int *)0x1000A000 & 0x100) { /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
        if (timeout++ > 0x1000000U) {
            printf(g_SceGsExecLoadImageDmaTimeoutMsg);
            return -1;
        }
    }
    *(volatile unsigned int *)0x1000A020 = 6; /* volatile: DMA D2_QWC (GIF) (HW MMIO) */
    if (((unsigned int)packet & 0x70000000) == 0x70000000) {
        *(volatile unsigned int *)0x1000A010 = ((unsigned int)packet & 0xfffffff) | 0x80000000; /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
    } else {
        *(volatile unsigned int *)0x1000A010 = (unsigned int)packet & 0xfffffff; /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
    }
    *(volatile unsigned int *)0x1000A000 = 0x101; /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
    while (*(volatile unsigned int *)0x1000A000 & 0x100) { /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
        if (timeout++ > 0x1000000U) {
            printf(g_SceGsExecLoadImageDmaTimeoutMsg);
            return -1;
        }
    }
    *(volatile unsigned int *)0x1000A020 = (int)(*((unsigned long *)packet + 10) & 0x7fff); /* volatile: DMA D2_QWC (GIF) (HW MMIO) */
    if (((unsigned int)src & 0x70000000) == 0x70000000) {
        *(volatile unsigned int *)0x1000A010 = ((unsigned int)src & 0xfffffff) | 0x80000000; /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
    } else {
        *(volatile unsigned int *)0x1000A010 = (unsigned int)src & 0xfffffff; /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
    }
    *(volatile unsigned int *)0x1000A000 = 0x101; /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
    return 0;
}

extern char g_SceGsStoreImageDma1ErrMsg[];
extern char g_SceGsExecStoreImageGsTimeoutMsg[];
extern char g_SceGsStoreImageDma1FromGsErrMsg[];
extern char g_SceGsStoreImageVif1DataErrMsg[];
extern u_long128 g_SceGsStoreImagePath3Unmask;
unsigned long GsGetIMR(void);
unsigned long _libgraph_GsPutIMR(unsigned long mask) __asm__("GsPutIMR");

int sceGsExecStoreImage(GsStoreImage *sp, void *destination);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031F578);
INCLUDE_RODATA("build/ee_asm/sdk/libgraph/libgraph/rodata", jtbl_004954F0);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FC08);



int sceGsSetDefDrawEnv2(SgDrawEnv *p, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm)
{
    p->ad.frame.reg = 0x4D;
    p->ad.frame.data = ((unsigned long)((w >> 6) & 0x3F) << 16) | ((unsigned long)(psm & 0xF) << 24);
    p->ad.zbuf.reg = 0x4F;
    if (ztest == 0) {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long)(zpsm & 0xF) << 24) | (1UL << 32);
    } else {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long)(zpsm & 0xF) << 24);
    }
    p->ad.xyoffset.reg = 0x19;
    p->ad.xyoffset.data = ((0x800UL - (s16)(w >> 1)) << 4) | ((0x800UL - (s16)(h >> 1)) << 36);
    p->ad.scissor.reg = 0x41;
    p->ad.scissor.data = ((unsigned long)(w - 1) << 16) | ((unsigned long)(s16)(h - 1) << 48);
    p->ad.prmodecont.reg = 0x1A;
    p->ad.prmodecont.data |= 1;
    p->ad.colclamp.reg = 0x46;
    p->ad.colclamp.data |= 1;
    p->ad.dthe.reg = 0x45;
    if (psm & 2) {
        p->ad.dthe.data |= 1;
    } else {
        p->ad.dthe.data &= ~1UL;
    }
    p->ad.test.reg = 0x48;
    if (ztest != 0) {
        p->ad.test.data = ((unsigned long)(ztest & 3) << 17) | 0x10000;
    } else {
        p->ad.test.data = 0x30000;
    }
    SYNC();
    return 8;
}int sceGsSwapDBuffDc(SgDBuffDc *base, int side);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FE28);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FE88);



void memclr(u8 *p, int n)
{
    while (n-- != 0) {
        *p++ = 0;
    }
}DmaChannel *sceDmaGetChan(int id);
int sceDmaReset(int mode);
int func_002DB7E0(int v);


typedef struct DmaEnv {
    u8 sts;
    u8 std;
    u8 mfd;
    u8 rcycle;
    u16 express;
    u16 notify;
    u16 sqwc;
    u16 tqwc;
    void *rbadr;
    u32 rbsiz;
} DmaEnv;

extern u8 g_SceDmaStsTable[];
extern u8 g_SceDmaStdTable[];
extern u8 g_SceDmaMfdTable[];

int sceDmaPutEnv(void *arg);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FEE0);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FF08);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FFE8);
INCLUDE_ASM("build/ee_asm/sdk/libgraph/libgraph", func_0031FFF8);



R7Blk20 *sceDmaGetEnv(R7Blk20 *d)
{
    *d = g_SceDmaEnv;
    return d;
}

#ifndef FFX_PARTIAL_EE
/* sceGsGetGParam exposes the current video mode before the first reset. */
GsGParam g_SceGsGParam PAL_DATA("gs_params") = {
    .fields = { .interlace = 1, .omode = 2, .ffmode = 1, .version = 3 }
};

/* sceGsResetPath streams the two command quadwords to the VIF1 FIFO.
 * StoreImage also sends a single MSKPATH3 command on completion. */
u_long128 _lg_g_SceGsResetPathVif1Packet[2] PAL_DATA("gs_reset_path") = {
    U128(0500000000000000, 2000000001000404),
    U128(0400000002000000, 0300000006000000)
};
u_long128 g_SceGsStoreImagePath3Unmask PAL_DATA("gs_unmask") =
    U128(0000000000000000, 0000000006000000);

/* Register bases in EE DMA channel order. These are MMIO addresses. */
enum {
    DMA_VIF0, DMA_VIF1, DMA_GIF, DMA_FROM_IPU, DMA_TO_IPU,
    DMA_SIF0, DMA_SIF1, DMA_SIF2, DMA_FROM_SPR, DMA_TO_SPR
};
DmaChannel *g_SceDmaChannelTable[10] PAL_DATA("dma_channel_regs") = {
    [DMA_VIF0] = (DmaChannel *)0x10008000, [DMA_VIF1] = (DmaChannel *)0x10009000,
    [DMA_GIF] = (DmaChannel *)0x1000A000,
    [DMA_FROM_IPU] = (DmaChannel *)0x1000B000, [DMA_TO_IPU] = (DmaChannel *)0x1000B400,
    [DMA_SIF0] = (DmaChannel *)0x1000C000, [DMA_SIF1] = (DmaChannel *)0x1000C400,
    [DMA_SIF2] = (DmaChannel *)0x1000C800,
    [DMA_FROM_SPR] = (DmaChannel *)0x1000D000, [DMA_TO_SPR] = (DmaChannel *)0x1000D400
};
int g_SceDmaChannelEnableTable[10] PAL_DATA("dma_channel_enable") = {
    [DMA_VIF0] = 1, [DMA_VIF1] = 1, [DMA_GIF] = 1, [DMA_FROM_IPU] = 1,
    [DMA_TO_IPU] = 1, [DMA_FROM_SPR] = 1, [DMA_TO_SPR] = 1
};
/* sceDmaPutEnv translates channel numbers to the three D_CTRL fields. */
u8 g_SceDmaStsTable[10] PAL_DATA("dma_sts") = { [DMA_SIF0] = 1, [DMA_FROM_SPR] = 2, [DMA_FROM_IPU] = 3 };
u8 g_SceDmaStdTable[10] PAL_DATA("dma_std") = { [DMA_VIF1] = 1, [DMA_GIF] = 2, [DMA_SIF1] = 3 };
u8 g_SceDmaMfdTable[10] PAL_DATA("dma_mfd") = { [DMA_VIF1] = 2, [DMA_GIF] = 3 };
#endif
