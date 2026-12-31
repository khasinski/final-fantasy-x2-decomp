/* tu_286 0x266a48-0x266f10: low; unk_266A48 (config/tu_map.tsv) */
/* Two unrelated parts. The first is game balance: the growth of eight stats of an aeon, Strength to Luck (half the
 * given value, at least 1; HP and MP are in nkz_balance.c; the summon menu calls these through
 * g_TkMenuSummonGrowStats to calculate material costs), and the shop's selling
 * price of equipment and items (a quarter of the value, at least 1). The second sets up and runs a callback list of
 * the particle system; op_ot_draw runs it after the 3D packets, and the lens flares draw from it. */
#include "common.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
int NkzAeonGainStr(int a, int b);
int NkzAeonGainDef(int a, int b);
int NkzAeonGainMag(int a, int b);
int NkzAeonGainMDef(int a, int b);
int NkzAeonGainAgi(int a, int b);
int NkzAeonGainEva(int a, int b);
int NkzAeonGainAcc(int a, int b);
int NkzAeonGainLuck(int a, int b);
int NkzGetWeaponSellPrice(int a, int b);
int NkzGetItemSellPrice(int a, int b);


void pppCallbackListRun(ObjTable *tbl)
{
    ListNode *n;
    int frame;
    u8 unused[0x20]; /* DEBT(PADDING): the original frame has 32 unused bytes (without them 12 off, all stack offsets) */
    int i;

    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    frame = tbl->frame;
    n = tbl->prev;
    for (i = 0; i < tbl->count; i++) {
        n->callback(n->context, i, frame);
        n = n->prev;
    }
    tbl->frame++;
}void pppCallbackListInit(ObjTable *tbl);
INCLUDE_ASM("build/ee_asm/game/abm/nkz_balance_stats", func_00266F30);



void pppCallbackListAdd(ObjTable *tbl, ListNode *node, ListCallback cb, void *context)
{
    ListNode *next = tbl->next;

    node->callback = cb;
    node->context = context;
    node->prev = (ListNode *)tbl;
    next->prev = node;
    node->next = next;
    tbl->next = node;
    tbl->count++;
}

/* unlink n from the list headed by tbl */
void pppCallbackListRemove(ObjTable *tbl, ListNode *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    tbl->count--;
}
