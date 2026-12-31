/* tu_329 0x2b4630-0x2b4ff8: low; ~op (config/tu_map.tsv) */
/* Access to OEF2 files, the resources of the effects: tables of scripts, textures, palettes, models, shapes, sounds
 * and particle data. It turns the offsets of a loaded file into addresses, finds an entry by table and number, and
 * replaces one (not a texture, palette or sound). It also changes the texture addresses in all models and shapes of a
 * file, for monsters with their own GS memory. Used by the effect scripts, the Sphere Grid and many overlays. */
#include "common.h"
#include "ffx/op_debug.h"
#include "ffx/disc_ptr.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/oef2.h"

void *op_shape_entry_link(HeapCfg *resource, int index);

extern char g_OpOef2SetAlignErrMsg[];
void func_002EA328(s32 status) __attribute__((noreturn));

void op_oef2_set(void *file, void *relocation);
void op_oef2_set2(void *file);
void op_oef2_set2_16(char *file);



/* Entry number index of a table, 0 if it is empty. A sound counts as empty until its offset is an address. */
void *op_oef2_a_get(Oef2Hdr *base, int kind, int index)
{
    u32 entry = index & 0xFF;
    register u32 off __asm__("$2"); /* DEBT(REG): one variable for the limit and for the table offset, in $2 */

    switch (kind) {
    case OEF2_TABLE_TEXTURES: {
        Oef2Texture *p = (Oef2Texture *)OEF2_TABLE_AT(base, OEF2_TABLE_TEXTURES) + entry;
        if (p->size != 0) {
            return p;
        }
        return 0;
    }
    case OEF2_TABLE_CLUTS: {
        Oef2Clut *p = (Oef2Clut *)OEF2_TABLE_AT(base, OEF2_TABLE_CLUTS) + entry;
        if (p->size16 != 0) {
            return p;
        }
        return 0;
    }
    case OEF2_TABLE_SOUNDS: {
        Oef2SoundCue *p;
        off = 0xFFFFF;
        p = (Oef2SoundCue *)OEF2_TABLE_AT(base, OEF2_TABLE_SOUNDS) + entry;
        if (p->data.offset <= (s32)off) {
            p = 0;
        }
        return p;
    }
    default: {
        off = kind << 2;
        off = *(u32 *)((u8 *)base + off);
        return DISC_PTR(void, ((u32 *)(off + (uptr)base))[entry]);
    }
    }
}

/* Data of the first used texture or palette */
u8 *op_oef2_category_a_get(Oef2Hdr *base, int kind)
{
    int i;

    switch (kind) {
    case OEF2_TABLE_TEXTURES: {
        Oef2Texture *p = (Oef2Texture *)OEF2_TABLE_AT(base, OEF2_TABLE_TEXTURES);
        for (i = 0; i < base->cnt[OEF2_TABLE_TEXTURES]; i++, p++) {
            if (p->size != 0) {
                return DISC_PTR(u8, p->data);
            }
        }
        break;
    }
    case OEF2_TABLE_CLUTS: {
        Oef2Clut *p = (Oef2Clut *)OEF2_TABLE_AT(base, OEF2_TABLE_CLUTS);
        for (i = 0; i < base->cnt[OEF2_TABLE_CLUTS]; i++, p++) {
            if (p->size16 != 0) {
                return DISC_PTR(u8, p->data);
            }
        }
        break;
    }
    case OEF2_TABLE_SOUNDS:
        break;
    }
    return 0;
}

void *op_oef2_obj_a_get(Oef2Hdr *resource, int table, int index)
{
    s32 *offsets = op_oef2_a_get(resource, OEF2_TABLE_SCRIPTS, table);

    return oef2ObjectAt(offsets, index);
}INCLUDE_ASM("build/ee_asm/game/op/op_oef2", func_002CEB40);



/* Replaces an entry of a table of pointers; returns 0 if there is none.
 * DEBT(CAST): Byte offsets preserve the EE address calculation order for counts and pointer slots. */
s32 op_oef2_a_set(Oef2Hdr *hdr, s32 kind, s32 index, void *value)
{
    u8 *address;
    s32 count;

    switch (kind) {
    case OEF2_TABLE_TEXTURES:
        return 0;
    case OEF2_TABLE_CLUTS:
        return 0;
    case OEF2_TABLE_SOUNDS:
        return 0;
    }
    address = (u8 *)hdr + kind * sizeof(hdr->cnt[0]);
    count = *(s16 *)(address + offsetof(Oef2Hdr, cnt));
    if (count == 0) {
        return 0;
    }
    count = (count + 3) & 0xFC;
    if (index >= count) {
        return 0;
    }
    address = (u8 *)hdr + kind * sizeof(hdr->off[0]);
    address = (u8 *)(uptr)*(u32 *)address;
    address += (uptr)hdr;
    address += index * sizeof(u32);
    *(u32 *)address = DISC_ADDR(value);
    return 1;
}

/* Replaces one texture address and one palette address in all models and shapes of a file, also in those of its particles. */
void op_oef2_tex0_remap(Oef2Hdr *base, u16 oldTexture, u16 oldClut, u16 newTexture, u16 newClut)
{
    int i;
    int j;
    HeapCfg *particle;
    void *object;

    if (base == 0) {
        return;
    }
    for (i = 0; i < base->cnt[OEF2_TABLE_PARTICLES]; i++) {
        particle = op_oef2_a_get(base, OEF2_TABLE_PARTICLES, i);
        if (particle != 0) {
            for (j = 0; j < particle->resourceCount; j++) {
                object = op_oef2_entry_link(particle, j);
                if (object != 0) {
                    op_md_tex0_remap(object, oldTexture, oldClut, newTexture, newClut);
                }
            }
            for (j = 0; j < particle->animationCount; j++) {
                object = op_shape_entry_link(particle, j);
                if (object != 0) {
                    op_shape_tex0_remap(object, oldTexture, oldClut, newTexture, newClut);
                }
            }
        }
    }
    for (i = 0; i < base->cnt[OEF2_TABLE_MODELS]; i++) {
        u8 *model = op_oef2_a_get(base, OEF2_TABLE_MODELS, i);
        if (model != 0) {
            if (*(s8 *)model == 0x46) { /* first byte of a ShapeAnimation, else an OmdH */
                op_shape_tex0_remap(model, oldTexture, oldClut, newTexture, newClut);
            } else {
                op_md_tex0_remap(model, oldTexture, oldClut, newTexture, newClut);
            }
        }
    }
}

/* Corrects all addresses of a file that has been moved in memory after op_oef2_set. */
void op_oef2_address_change(Oef2Hdr *oldBase, Oef2Hdr *newBase)
{
    Oef2Hdr *relocation = (Oef2Hdr *)((u8 *)newBase + newBase->off[OEF2_RELOCATION]);
    s32 diff = DISC_ADDR(newBase) - DISC_ADDR(oldBase);
    s32 i;
    u32 *entries;
    Oef2Texture *texture;
    Oef2Clut *clut;

    if (relocation->cnt[0] == 0) {
        return;
    }
    if (relocation->cnt[OEF2_TABLE_SCRIPTS] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_SCRIPTS);
        for (i = 0; i < relocation->cnt[OEF2_TABLE_SCRIPTS]; i++, entries++) {
            if (*entries != 0) {
                *entries += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_TEXTURES] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_TEXTURES);
        texture = (Oef2Texture *)entries;
        for (i = 0; i < relocation->cnt[OEF2_TABLE_TEXTURES]; i++, texture++) {
            if (*entries++ != 0) {
                texture->data += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_CLUTS] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_CLUTS);
        clut = (Oef2Clut *)entries;
        for (i = 0; i < relocation->cnt[OEF2_TABLE_CLUTS]; i++, clut++) {
            if (*entries++ != 0) {
                clut->data += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_MODELS] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_MODELS);
        for (i = 0; i < relocation->cnt[OEF2_TABLE_MODELS]; i++, entries++) {
            if (*entries != 0) {
                *entries += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_VIBRATIONS] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_VIBRATIONS);
        for (i = 0; i < relocation->cnt[OEF2_TABLE_VIBRATIONS]; i++, entries++) {
            if (*entries != 0) {
                *entries += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_SOUNDS] != 0) {
        Oef2SoundCue *cue;
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_SOUNDS);
        cue = (Oef2SoundCue *)entries;
        for (i = 0; i < relocation->cnt[OEF2_TABLE_SOUNDS]; i++, entries++, cue++) {
            if (*entries != 0) {
                if (cue->type == OEF2_CUE_SEP) {
                    s32 bankRef = cue->bankRef.encoded;
                    cue->data.address += diff;
                    if (bankRef > 0) {
                        cue->bankRef.encoded = bankRef + diff;
                    }
                } else {
                    cue->data.address += diff;
                }
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_PARTICLES] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_PARTICLES);
        for (i = 0; i < relocation->cnt[OEF2_TABLE_PARTICLES]; i++, entries++) {
            if (*entries != 0) {
                *entries += diff;
            }
        }
    }
    if (relocation->cnt[OEF2_TABLE_DATA] != 0) {
        entries = (u32 *)OEF2_TABLE_AT(newBase, OEF2_TABLE_DATA);
        for (i = 0; i < relocation->cnt[OEF2_TABLE_DATA]; i++, entries++) {
            if (*entries != 0) {
                *entries += diff;
            }
        }
    }
}
