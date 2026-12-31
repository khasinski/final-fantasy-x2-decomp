/* tu_287 0x266f10-0x268680: low; ~ppp (config/tu_map.tsv) */
/* Core of the ppp particle system. It turns the offsets of a loaded particle file into pointers, starts a part of it
 * in a manager slot, creates and deletes the particle objects, and each frame runs the property callbacks of every
 * live object and advances its key events and time. The field particles (pppField.c), the op effect scripts
 * (op_effect_run.c), the abmap effects (abmap_2d.c) and rcefMain.c all run their parts through it. */
#include "common.h"
#include "ffx/particle_step.h"
#include "vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"

void pppCopyPropOpsAndMatrixPtrs(void)
{
    PtrTab3 tab = g_pppPropOpsAndMatrixPtrs; /* unused local copy of the table */
}void pppEffectInitStub(void);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00266FD0);



void dump_pobj(R6Link *n) {
    printf(g_pppDumpPobjMsg);
    for (; n != 0; n = n->next) {
        printf(g_pppDumpPobjAddrFmt, n);
    }
}

void *pppMemAlloc(HHead *heap, HHead *sub, int size)
{
    void *p = pppAlloc(heap, size);

    g_pppMemAllocFailed = 0;
    if (p == 0) {
        if (sub->first == 0 || (p = pppAlloc(sub, size)) == 0) {
            printf(g_pppMemAllocErrFmt, size);
            g_pppMemAllocFailed = 1;
            return 0;
        }
    }
    return p;
}

void pppMemFree(HHead *heap, HHead *sub, void *p)
{
    HBlk *blk = p;

    if (p != 0) {
        if (blk <= heap->last) {
            EE_PROTO(int (*)(HHead *, void *), pppFree)(heap, p); /* a plain call at the end becomes a jump */
        } else {
            EE_PROTO(int (*)(HHead *, void *), pppFree)(sub, p); /* a plain call at the end becomes a jump */
        }
    }
}void pppPartCallOnStart(T6_ColMgr *grp);
void pppPartCallBeforeStep(T6_ColMgr *grp);
void pppPartCallAfterStep(T6_ColMgr *grp);


/* Unlike work slots, the event table offset is measured from the object start. */
static inline PropertyEvent **scriptEvents(ScriptWork *object, T6_PrDef *def)
{
    return (PropertyEvent **)((u8 *)object + def->eventTableOffset); /* DEBT(CAST): class-specific offset to the event pointer table */
}

static inline PropertyEvent *currentEvent(ScriptWork *object, T6_PrDef *def, T6_PrEnt *property, int index)
{
    PropertyEvent **cursor = scriptEvents(object, def) + index;
    PropertyEvent *event = *cursor;
    PropertyEvent *next = (PropertyEvent *)((u8 *)event + property->eventSize);

    if (next->frameTime == object->frameTime) {
        event = next;
        *cursor = event;
    }
    return event;
}void pppPObjectCon2(ScriptWork *o);
void pppPObjectCon(ScriptWork *o);


/* Keeps the objects of a class together; a new class goes before the first object whose priority is not lower. */
static inline void linkObject(T6_ColMgr *m, T6_PrCls *cls, T6_PrDef *def, ScriptWork *o)
{
    ScriptWork **pp;
    ScriptWork *cur = m->list;

    if (cur == 0) {
        cls->first = o;
        m->list = o;
        o->next = 0;
        return;
    }
    if (cls->first != 0) {
        o->next = cls->first->next;
        cls->first->next = o;
        return;
    }
    pp = &m->list;
    while (cur != 0) {
        if (cur->cls->def->prio >= def->prio) {
            cls->first = o;
            *pp = o;
            o->next = cur;
            return;
        }
        pp = &cur->next;
        cur = cur->next;
    }
    cls->first = o;
    *pp = o;
    o->next = 0;
}INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267100);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267170);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_002671E0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267250);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267300);



ScriptWork *pppCreatePObject(T6_ColMgr *m, T6_PrCls *cls)
{
    T6_PrDef *def = cls->def;
    ScriptWork *o;

    o = pppMemAlloc(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, def->eventTableOffset + def->n * sizeof(PropertyEvent *));
    if (o == 0) {
        return 0;
    }
    o->frameTime = 0;
    o->pts = 0;
    o->normals = 0;
    o->cls = cls;
    linkObject(m, cls, def, o);
    cls->count++;
    pppPObjectCon(o);
    return o;
}

void pppDeletePObject(ScriptWork *o)
{
    T6_PrCls *cls = o->cls;
    T6_PrDef *def = cls->def;
    T6_PrEnt *e;
    int i;

    for (i = 0; i < def->n; i++) {
        e = &def->ent[i];
        if (e->ops != 0 && DISC_PTR(T6_PrOps, e->ops)->onDelete != 0) {
            DISC_PTR(T6_PrOps, e->ops)->onDelete(o, e);
        }
    }
    if (--cls->count == 0) {
        cls->first = 0;
    } else if (cls->first == o) {
        cls->first = o->next;
    }
    pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, o);
}

void _pppAllFreePObject(Slot80 *s)
{
    ScriptWork *o;
    ScriptWork *next;

    for (o = s->list; o != 0; o = next) {
        next = o->next;
        pppDeletePObject(o);
    }
    s->list = 0;
    if (s->classes != 0) {
        pppMemFree(&g_PppCurrentHeapMgr->main, &g_PppCurrentHeapMgr->sub, s->classes);
        s->classes = 0;
    }
    g_pppSlotCallbackTable = 0;
}

void pppSetMatrix(Slot80 *slot)
{
    ParticleModelMatrix *matrix = g_pppWorldMatrix;
    Vec4 *y;
    Vec4 *z;

    pppGetRotMatrixXYZ(matrix, slot->pose.angles);
    VU0_SCALE_XYZ_BITS_INPLACE(matrix, slot->pose.scale[0]);

    y = &matrix->basis[1];
    VU0_SCALE_XYZ_BITS_INPLACE(y, slot->pose.scale[1]);

    z = &matrix->basis[2];
    VU0_SCALE_XYZ_BITS_INPLACE(z, slot->pose.scale[2]);

    matrix->x = slot->pose.position.x;
    matrix->y = slot->pose.position.y;
    matrix->z = slot->pose.position.z;
}

typedef union PdtCallback {
    s32 count;
    u32 index;
    DISC_WORD(T6_PrOps) ops;
} PdtCallback;

typedef union PdtClass {
    s32 count;
    u32 offset;
    DISC_WORD(T6_PrDef) def;
} PdtClass;

void _pppStartPart(T6_ColMgr *mng, s32 step, PppPdt *part, s32 runNow);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_002676E8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267738);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267878);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_002678D8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_002678E8);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267938);



void _pppInitPdt(PppPdt *pdt, T6_PrOps *ops)
{
    u8 *base = (u8 *)pdt;
    T6_PrDef *node = &pdt->first;
    PdtCallback *callbacks = (PdtCallback *)(base + pdt->callbackOffset);
    PdtClass *classes = (PdtClass *)(base + pdt->classOffset);
    s32 callbackCount = (callbacks++)->count;
    s32 classCount = (classes++)->count;
    s32 i, j;

    if (node->next == 0) {
        return;
    }

    for (;;) {
        T6_PrDef *next;
        DISC_STORE(node->next, DISC_ADDR(node->next) + base);
        for (i = 0; i < node->n; i++) {
            T6_PrEnt *item = &node->ent[i];
            DISC_STORE(item->initialEvent, DISC_ADDR(item->initialEvent) + base);
            DISC_STORE(item->ops, &ops[DISC_ADDR(item->ops)]);
            DISC_STORE(item->slot, DISC_ADDR(item->slot) + base);
        }
        next = DISC_PTR(T6_PrDef, node->next);
        if (next->next == 0) {
            break;
        }
        node = next;
    }
    node->next = 0;

    for (j = 0; j < callbackCount; j++) {
        DISC_STORE(callbacks[j].ops, &ops[callbacks[j].index]);
    }
    for (j = 0; j < classCount; j++) {
        DISC_STORE(classes[j].def, classes[j].offset + (uptr)base);
    }
}void _pppInitData(HeapCfg *file, T6_PrOps *ops);
void pppInitEnv(HeapMgr *m, HeapCfg *cfg, void *buf, int size);
void pppSMatrix(void);


extern s32 g_pppAdvancePropertyCount;
extern char g_pppProgNullErrMsg[];

/* The FP runner aborts immediately if a callback exhausts both heaps. */
static inline void advanceProperties(T6_ColMgr *m, int fp)
{
    int i;
    int j;
    u32 mask;
    ScriptWork *obj;
    ScriptWork **prev;

    for (i = 0; i < m->count; i++) {
        T6_PrCls *cls = &m->classes[i];
        T6_PrDef *def;

        if (fp && m->classes == 0) {
            continue;
        }
        if (cls == 0) {
            continue;
        }
        def = cls->def;
        if (def == 0) {
            continue;
        }
        g_pppAdvancePropertyCount += cls->count;
        if (cls->count == 0) {
            continue;
        }
        for (j = 0; j < def->n; j++) {
            T6_PrEnt *pr = &def->ent[j];
            T6_PrOps *ops = DISC_PTR(T6_PrOps, pr->ops);
            PropertyFrameCb onFrame;
            PropertyFrameCb afterFrame;
            ScriptWork *cur;
            int cnt;

            if (ops != 0) {
                if (ops->runClass != 0) {
                    ops->runClass(cls, def, pr, j);
                } else {
                    onFrame = ops->onFrame;
                    afterFrame = ops->afterFrame;
                    cur = cls->first;
                    if (onFrame != 0) {
                        if (afterFrame == 0) {
                            cnt = cls->count;
                            do {
                                PropertyEvent *p = currentEvent(cur, def, pr, j);
                                ScriptWork *next;
                                next = cur->next;
                                onFrame(cur, p, pr);
                                if (fp && g_pppMemAllocFailed != 0) {
                                    return;
                                }
                                cur = next;
                            } while (--cnt != 0);
                        } else {
                            cnt = cls->count;
                            do {
                                PropertyEvent *p = currentEvent(cur, def, pr, j);
                                ScriptWork *next;
                                next = cur->next;
                                onFrame(cur, p, pr);
                                if (fp && g_pppMemAllocFailed != 0) {
                                    return;
                                }
                                if (!def->skipAfterFrame) {
                                    afterFrame(cur, p, pr);
                                }
                                if (fp && g_pppMemAllocFailed != 0) {
                                    return;
                                }
                                cur = next;
                            } while (--cnt != 0);
                        }
                    } else if (afterFrame != 0) {
                        if (!def->skipAfterFrame) {
                            cnt = cls->count;
                            do {
                                PropertyEvent *p = currentEvent(cur, def, pr, j);
                                afterFrame(cur, p, pr);
                                if (fp && g_pppMemAllocFailed != 0) {
                                    return;
                                }
                                cur = cur->next;
                            } while (--cnt != 0);
                        }
                    }
                }
            } else {
                printf(g_pppProgNullErrMsg);
            }
        }
        if (g_pppUpdatePaused == 0) {
            ScriptWork *cur = cls->first;
            int cnt = cls->count;

            do {
                cur->frameTime += 0x1000;
                cur = cur->next;
            } while (--cnt != 0);
        }
    }
    if (g_pppUpdatePaused != 0) {
        return;
    }
    mask = 0;
    prev = &m->list;
    {
        ScriptWork *next;
        for (obj = m->list; obj != 0; obj = next) {
            T6_PrDef *def = obj->cls->def;
            next = obj->next;

            if (m->stopMode == PPP_STOP_NONE && obj->frameTime >= def->loopEnd) {
                obj->frameTime = def->loopStart;
                pppPObjectCon2(obj);
            } else {
                u32 lim = def->endTime;
                mask |= lim;
                if ((u32)obj->frameTime >= lim) {
                    *prev = next;
                    pppDeletePObject(obj);
                    continue;
                }
            }
            prev = &obj->next;
        }
    }
    if (m->stopMode != PPP_STOP_NONE && mask == 0x70000000) {
        obj = m->list;
        while (obj != 0) {
            ScriptWork *del = obj;
            obj = obj->next;
            pppDeletePObject(del);
        }
        m->list = 0;
    }
}void pppRunPartStd(T6_ColMgr *m);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267C00);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267DF0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267E58);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00267E60);



void pppBornPObjects(T6_ColMgr *m)
{
    T6_PrCls *e;
    int i;

    for (i = 0; i < m->count; i++) {
        e = &m->classes[i];
        if (m->classes == 0 || e == 0) {
            continue;
        }
        if (m->currentTime < e->spawnTime) {
            continue;
        }
        e->spawnTime = 0x7FFFFFFF;
        if (pppCreatePObject(m, e) == 0) {
            break;
        }
    }
}

static inline int advanceManagerTime(T6_ColMgr *m)
{
    if (g_pppUpdatePaused != 0) {
        return 0;
    }
    m->previousTime = m->currentTime;
    m->currentTime += m->step;
    if (m->looping != 0) {
        if (m->stopMode != PPP_STOP_NONE) {
            return m->list == 0;
        }
        if (m->currentTime > 0x6FFFFFFF) {
            m->currentTime = 0x70000000;
            m->previousTime = 0x70000000 - m->step;
        }
        return 0;
    }
    return m->currentTime >= m->duration;
}int _pppRunPart(Slot80 *m, int flags);
void pppRunPartFpObjects(T6_ColMgr *m);
int _pppRunPartFp(void *a, int flags);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_002683D0);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00268538);
INCLUDE_ASM("build/ee_asm/game/particle/eiProg/pppMain", func_00268A50);



void pppCallObjectCallbacks(Slot80 *owner, PartCallback *tbl, void *context)
{
    ScriptWork *n = owner->list;
    ScriptWork *next;

    while (n != 0) {
        PartCallback fn = tbl[n->cls->callbackIndex];

        next = n->next;
        if (fn != 0) {
            fn(n, context);
        }
        n = next;
    }
}
