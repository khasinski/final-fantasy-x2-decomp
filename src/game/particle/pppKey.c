/* tu_290 0x26ac38-0x26b218: low; unk_26AC38 (config/tu_map.tsv) */
/* A key changes either the value itself or its rate. Integration applies the
 * new rate on the frame of the key and keeps adding it until the next change.
 * The B and Float4Key2 callbacks have distinct entries with the same math. */
#include "common.h"
#include "ffx/particle_key.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"

enum { VALUE_SLOT, RATE_SLOT };

static inline void addFloatKey(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        float *value = SLOT_WORK(float, base, ctx, VALUE_SLOT);
        VU0_ADD_XYZW_VF10(value, value, key->delta);
    }
}

static inline void integrateFloatKey(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    float *value = SLOT_WORK(float, base, ctx, VALUE_SLOT);
    float *rate = SLOT_WORK(float, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            VU0_ADD_XYZW_VF10(rate, rate, key->delta);
        }
        VU0_ADD_XYZW_VF10(value, value, rate);
    }
}void pppFloat4KeyAdd(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4KeyClear(ScriptWork *base, T6_PrEnt *ctx);
void pppFloat4KeyIntegrate(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx);
void pppFloat4KeyIntegrateB(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx);


void pppInt4KeyAdd(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        s32 *value = SLOT_WORK(s32, base, ctx, VALUE_SLOT);
        mmi_add_s32x4(value, value, key->delta);
    }
}void pppInt4KeyClear(ScriptWork *base, T6_PrEnt *ctx);


static inline void integrateIntKey(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    s32 *value = SLOT_WORK(s32, base, ctx, VALUE_SLOT);
    s32 *rate = SLOT_WORK(s32, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            mmi_add_s32x4(rate, rate, key->delta);
        }
        mmi_add_s32x4(value, value, rate);
    }
}void pppInt4KeyIntegrate(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx);
void pppInt4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx);
void pppInt4KeyIntegrateB(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx);
void pppInt4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx);
void pppFloat4Key2Add(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4Key2Clear(ScriptWork *base, T6_PrEnt *ctx);
void pppFloat4Key2Integrate(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4Key2ClearRate(ScriptWork *base, T6_PrEnt *ctx);
void pppFloat4Key2IntegrateB(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx);
void pppFloat4Key2ClearRateB(ScriptWork *base, T6_PrEnt *ctx);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C228);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C240);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C2A8);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C2C0);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C328);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C340);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C388);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C3A0);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C408);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C420);
INCLUDE_ASM("build/ee_asm/game/particle/pppKey", func_0026C488);



void pppShort4KeyAdd(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        s16 *value = SLOT_WORK(s16, base, ctx, VALUE_SLOT);
        mmi_add_s16x4(value, value, key->delta);
    }
}void pppShort4KeyClear(ScriptWork *base, T6_PrEnt *ctx);


static inline void integrateShortKey(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    s16 *value = SLOT_WORK(s16, base, ctx, VALUE_SLOT);
    s16 *rate = SLOT_WORK(s16, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            mmi_add_s16x4(rate, rate, key->delta);
        }
        mmi_add_s16x4(value, value, rate);
    }
}void pppShort4KeyIntegrate(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx);
void pppShort4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx);
void pppShort4KeyIntegrateB(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx);
void pppShort4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx);

