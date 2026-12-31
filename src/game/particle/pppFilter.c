/* tu_304 0x27ed88-0x27f2e8: low; unk_27ED88 (config/tu_map.tsv) */
/* Two parts. The filter callback draws one textured rectangle over the whole picture, with a color, a blend mode and
 * a texture that scrolls and wraps; the packet is sent by the final draw callbacks, after the rest of the effects.
 * The second part, KeBornPtBurst, picks points of a vertex group in order or at random and calls a birth function for
 * each; the point emitters in keTrail.c and pppMaterial.c use it. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "vu0.h"
#include "ffx/menu_to_ext.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"

void pppDrawFilterScrollInit(U4WrapKey *key, U4WrapPos *w);
void pppDrawFilterCon(ScriptWork *base, T6_PrEnt *ctx);
void pppDrawFilterCon2(void);
void pppDrawFilterDes(void);


void pppDrawFilterDraw(ScriptWork *base, U4WrapKey *k, T6_PrEnt *ctx)
{
    U4WrapPos *w = SLOT_WORK(U4WrapPos, base, ctx, 1);

    if (w->key == 0) {
        pppDrawFilterScrollInit(k, w);
    }
    pppDrawFilterScrollStep(base, k, ctx);
    pppDrawFilterPacket(base, k, ctx);
}

void pppDrawFilterScrollStep(ScriptWork *base, U4WrapKey *k, T6_PrEnt *ctx)
{
    U4WrapPos *p = SLOT_WORK(U4WrapPos, base, ctx, 1);
    u32 w;
    u32 h;

    p->x += k->dx;
    p->y += k->dy;
    w = k->w << 8;
    h = k->h << 8;
    if (p->x < 0) {
        p->x += w;
    }
    if ((u32)p->x >= w) {
        p->x -= w;
    }
    if (p->y < 0) {
        p->y += h;
    }
    if ((u32)p->y >= h) {
        p->y -= h;
    }
}

typedef union {
    u_long128 q;
    unsigned long d[2];
    u32 w[4];
} QW27EED0;
typedef struct {
    QW27EED0 *base;
    QW27EED0 *ptr;
    s32 size;
} PrcPacket27EED0;

extern void prcPacketDataClose(PrcPacket27EED0 *);
extern void rcCalcTex0Prm(int w, int h, int *tw, int *th, int *tbw);

void pppDrawFilterPacket(void *base, U4WrapKey *k, T6_PrEnt *ctx);
void pppDrawFilterPacketFinalDraw(void *packet, void *unused);
INCLUDE_ASM("build/ee_asm/game/particle/pppFilter", func_00280C68);
INCLUDE_ASM("build/ee_asm/game/particle/pppFilter", func_00280F10);



int KeBornPtBurst(ScriptWork *base, const ParticlePointEvent *event, ParticlePointCallback cb, u16 *nextPoint, int groupIndex, int randomOrder, int burstCount)
{
    ScriptWork *out;
    T6_LtGrp *grp;
    T6_LtPt *pts;
    u8 rand_mode = randomOrder;
    u8 count = burstCount;
    int idx;

    pts = base->pts;
    grp = &g_PppCurrentHeapMgr->grp[(s16)groupIndex];
    if (pts == 0) {
        pts = DISC_PTR(T6_LtPt, g_PppCurrentHeapMgr->res[grp->res].pts);
    }
    if (rand_mode != 0) {
        idx = KeVu0RndI() % grp->n;
    } else {
        idx = *nextPoint;
    }
    while (count != 0) {
        cb(base, event, &pts[DISC_PTR(u16, grp->idx)[idx]], &out);
        if (out == 0) {
            return 0;
        }
        if (rand_mode != 0) {
            idx = KeVu0RndI() % grp->n;
        } else {
            idx++;
            if (idx >= grp->n) {
                idx = 0;
            }
        }
        count--;
    }
    *nextPoint = idx;
    return 1;
}
