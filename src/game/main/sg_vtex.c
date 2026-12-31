/* Vertex code of the character models, on the EE handwritten VU0 assembly. It expands indexed vertices into packets
 * for VU1, as strips or as single triangles, for the model drawing in ch_packet.c. For skinning it transforms the
 * vertices of one bone and adds them up by weight, called by Apply_Envelope in ch_calc.c; the same for normals is
 * in ch_normals.c. The rest are small helpers, most of them for VU0 and without a caller. */
#include "common.h"
#include "vu0.h"
#include "ffx/vu0_sg.h"
#include "ffx/vu0_dev.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"

void func_001238B0(const u_long128 *src);


__asm__(".align 3");

#if VU0_ASM

#else
u8 *Sg_ExpandVtexNormStrips(u8 *output, const u8 *source);
u8 *Sg_ExpandVtexNormTriples(u8 *output, const u64 *descs, int count);

#endif


typedef struct SgVertexPair {
    u_long128 position;
    u_long128 normal;
    u_long128 reserved;
} SgVertexPair;

INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FA58);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FB5C);

void Sg_CopyIndexedVtexNorm(SgVertexPair *dst, const u16 *indices, int count)
{
    VU0_SG_COPY_INDEXED(dst, indices, count);
}

#if VU0_ASM
void Sg_Vu0TransformU16Vec(u_long128 *out, const s32 *coords);

void Sg_Vu0SetFbrst(int value);

void Sg_Vu0TransformU16Vec(u_long128 *out, const s32 *coords);
void Sg_Vu0SetFbrst(int value);

#endif

int Sg_Vu0GetFbrst(void);
void Sg_Break(void);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FD90);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FDD0);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FDF0);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FDFC);



void Sg_RotTransPersIndexedVtex(u_long128 *dst, const u8 *indices, int count, int stride)
{
    VU0_SG_PERSPECTIVE_INDEXED(dst, indices, count, stride);
}void func_00123CD0(void);


#if VU0_ASM
void Sg_EnvelopeVtexWeight8(const u16 *records, Vec4 *dst, const Vec4 *matrix);

void Sg_EnvelopeVtexWeight16(const u16 *records, Vec4 *dst, const Vec4 *matrix);

void Sg_EnvelopeVtexWeight8(const u16 *records, Vec4 *dst, const Vec4 *matrix);
void Sg_EnvelopeVtexWeight16(const u16 *records, Vec4 *dst, const Vec4 *matrix);

#endif

INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FE60);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_0012FE68);
INCLUDE_ASM("build/ee_asm/game/main/sg_vtex", func_00130054);
