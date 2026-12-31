/* tu_146 0x18fce0-0x190e38: medium; rcPacket (config/tu_map.tsv) */
/* Small GS packets of the rc module. The packet helpers open, close and send a DMA packet; rcefMain.c uses them
 * for its color overlay. The rcPacket shapes write a rectangle, circle, line or 3D point strip into an open packet
 * for the debug display in rcbgDebug.c. The rcPrim shapes (box, triangle, cross, line and more) are sent at once and
 * draw the marks of the minimap in rcbgGuide.c. */
#include "common.h"
#include "ffx/dma_channel.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
void rcPacketDataInit(R2Pkt *b);
void rcPacketDataSetAdr(sptr *p, sptr v);
void rcPacketDataFree(void **p);
void rcPacketDataAlloc(void **p, int size);
void rcPacketDataOpen(R2Pkt *a, R2Pkt *b);
void rcPacketDataOpenAdr(R2Pkt *b, void *p);
void rcPacketDataClose(R2Pkt *a, R2Pkt *b);


int rcPacketDataCloseAdr(R2Pkt *b)
{
    u32 qwc;

    b->cur->d.lo = 0x1000000000008000UL;
    b->cur->d.hi = 0;
    b->cur++;
    qwc = (((uptr)b->cur - (uptr)b->base) >> 4) - 1;
    b->base->q = 0;
    b->base->w[0] = qwc | 0x70000000;
    return qwc;
}

void rcPacketDataDraw(R2Pkt *b) {
    DmaChannel *p = sceDmaGetChan(2);

    FlushCache(0);
    sceDmaSend(p, b->base);
    sceDmaSync(p, 0, 0);
}void rcPacketRect(R2Pkt *pkt, float *col, float cx, float cy, float w, float h);
void rcPacketCircle(R2Pkt *pkt, float *col, float cx, float cy, float r);
void rcPacketLine(R2Pkt *pkt, float *col, float x0, float y0, float x1, float y1);


extern void sceVu0DivVectorXYZ(float *, float *, float);
extern int sceVu0ClipScreen(float *);

void rcbgGuidePackPoints(R2Pkt *pkt, float *verts, int n, float *col, float *mat);
void rcPrimDraw2D(int prim, float *verts, int n, float *col);
void rcPrimBox(float cx, float cy, float w, float h, float *a);
void rcPrimBoxLine(float *a, float cx, float cy, float w, float h);


typedef struct RcAng3 {
    int a[3];
} RcAng3;
extern RcAng3 g_RcPrimTriAngles;

void rcPrimTri(float *a, float cx, float cy, float r, float rot);
void rcPrimTriLine(float *a, float cx, float cy, float r, float rot);


typedef struct {
    int a[4];
} RcAng4;

extern RcAng4 g_RcPrimQuadFillAngles;
extern RcAng4 g_RcPrimQuadLineAngles;

void rcPrimDiamond(float cx, float cy, float r, float rot, float *color);
void rcPrimDiamondLine(float cx, float cy, float r, float rot, float *color);
void rcPrimCircle(float *a, float cx, float cy, float r);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019EF68);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F0C0);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F208);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F318);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F4F0);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F670);
INCLUDE_ASM("build/ee_asm/game/rc/rcPacket", func_0019F780);



void rcPrimCircleLine(float *color, float cx, float cy, float r) {
    float v[17][4];
    unsigned int ang = 0;
    float *p = &v[0][0];
    int i;

    for (i = 0; i < 17; i++) {
        p[0] = cx + eff_sin_t[(ang >> 4) & 0xFFF] * r;
        p[1] = cy + eff_sin_t[((ang + 0x4000) >> 4) & 0xFFF] * r * (7.0f / 6.0f);
        p[2] = 256.0f;
        ang += 0x1000;
        p += 4;
    }
    rcPrimDraw2D(0x42, &v[0][0], 0x11, color);
}

void rcPrimBatu(float *a, float cx, float cy, float r)
{
    float v[16];
    float hw = r * 0.5f;
    float x_in = hw * (2.0f / 3.0f);
    float y_out = hw * (7.0f / 6.0f);
    float y_in = x_in * (7.0f / 6.0f);

    v[0] = cx - hw;
    v[1] = cy - y_in;
    v[2] = 256.0f;
    v[4] = cx - x_in;
    v[5] = cy - y_out;
    v[6] = 256.0f;
    v[8] = cx + x_in;
    v[9] = cy + y_out;
    v[10] = 256.0f;
    v[12] = cx + hw;
    v[13] = cy + y_in;
    v[14] = 256.0f;
    rcPrimDraw2D(0x44, v, 4, a);
    v[0] = cx + x_in;
    v[1] = cy - y_out;
    v[2] = 256.0f;
    v[4] = cx + hw;
    v[5] = cy - y_in;
    v[6] = 256.0f;
    v[8] = cx - hw;
    v[9] = cy + y_in;
    v[10] = 256.0f;
    v[12] = cx - x_in;
    v[13] = cy + y_out;
    v[14] = 256.0f;
    rcPrimDraw2D(0x44, v, 4, a);
}

void rcPrimLine(float x0, float y0, float x1, float y1, float *a) {
    float v[8];

    v[0] = x0;
    v[1] = y0;
    v[2] = 256.0f;
    v[3] = 0;
    v[4] = x1;
    v[5] = y1;
    v[6] = 256.0f;
    v[7] = 0;
    rcPrimDraw2D(0x41, v, 2, a);
}
