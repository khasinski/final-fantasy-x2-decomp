/* tu_369 0x2f8000-0x2fac84: low; libkernl/tty (config/tu_map.tsv) */
#include "common.h"
#include "ffx/ee_intr.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/platform_sound_ext.h"
#define deci2Putchar deci2Putchar_orig
#include "ffx/platform_libc_ext.h"
#undef deci2Putchar
void deci2Putchar(int c);
#include "ffx/platform_cd.h"
#include "ffx/op_sif_ext.h"

/* Every handwritten entry in this unit is a kernel service wrapper. */
#ifdef FFX_PARTIAL_EE
#include "ee_syscalls.h"
#undef INCLUDE_HASM
#define INCLUDE_HASM(unit, name) EE_SERVICE(name, EE_NR_##name)
#endif

void RFU000_FullReset(void);

void ResetEE(void);

void SetGsCrt(void);

void RFU003(void);

void func_002F8000(int a);

void RFU005(void);

void LoadExecPS2(void);

void ExecPS2(void);

void RFU008(void);

void RFU009(void);

void AddSbusIntcHandler(void);

void RemoveSbusIntcHandler(void);

void Interrupt2Iop(void);

void SetVTLBRefillHandler(void);

void SetVCommonHandler(void);

void SetVInterruptHandler(void);

void AddIntcHandler(void);

void AddIntcHandler2(void);

void RemoveIntcHandler(void);

void AddDmacHandler(void);

void AddDmacHandler2(void);

int RemoveDmacHandler(int irq, int id);

int _EnableIntc(int cause);

int _DisableIntc(int cause);

int _EnableDmac(int channel);

int _DisableDmac(int channel);

#ifdef FFX_TARGET_JP
int _SetAlarm(u16 delay, void (*fn)(void), int arg);

int _ReleaseAlarm(int id);

#else
void SetAlarm(int a, void (*fn)(void), int b);

void ReleaseAlarm(void);

#endif

int _iEnableIntc(int cause);

int _iDisableIntc(int cause);

int _iEnableDmac(int channel);

int _iDisableDmac(int channel);

#ifdef FFX_TARGET_JP
int _iSetAlarm(u16 delay, void (*fn)(void), int arg);

int _iReleaseAlarm(int id);

#else
void iSetAlarm(void);

void iReleaseAlarm(void);

#endif

void DeleteThread(s32 tid);

void ExitThread(void);

void ExitDeleteThread(void);

void TerminateThread(s32 tid);

void iTerminateThread(void);

void DisableDispatchThread(void);

void EnableDispatchThread(void);

void ChangeThreadPriority(void);

void iChangeThreadPriority(void);

void RotateThreadReadyQueue(void);

void _iRotateThreadReadyQueue(void);

void ReleaseWaitThread(void);

void iReleaseWaitThread(void);

s32 GetThreadId(void);

s32 ReferThreadStatus(s32 tid, ThreadParam * p);

void iReferThreadStatus(void);

void SleepThread(void);

void WakeupThread(void);

void _iWakeupThread(void);

void CancelWakeupThread(void);

void iCancelWakeupThread(void);

void SuspendThread(void);

void _iSuspendThread(void);

void ResumeThread(void);

void iResumeThread(void);

void JoinThread(void);

void RFU060(void);

void RFU061(void);

void EndOfHeap(void);

void RFU063(void);

s32 CreateSema(SemaParam * p);

s32 DeleteSema(s32 sema);

s32 SignalSema(s32 sema);

s32 iSignalSema(s32 sema);

s32 WaitSema(s32 sema);

void PollSema(void);

void iPollSema(void);

s32 ReferSemaStatus(s32 sema, SemaParam * p);

void iReferSemaStatus(void);

void RFU073(void);

void SetOsdConfigParam(void);

void GetOsdConfigParam(void);

void GetGsHParam(void);

void GetGsVParam(void);

void SetGsHParam(void);

void SetGsVParam(void);

void RFU080_CreateEventFlag(void);

void RFU081_DeleteEventFlag(void);

void RFU082_SetEventFlag(void);

void RFU083_iSetEventFlag(void);

void RFU084_ClearEventFlag(void);

void RFU085_iClearEventFlag(void);

void RFU086_WaitEvnetFlag(void);

void RFU087_PollEvnetFlag(void);

void RFU088_iPollEvnetFlag(void);

void RFU089_ReferEventFlagStatus(void);

void RFU090_iReferEventFlagStatus(void);

void RFU091(void);

void EnableIntcHandler(void);

void iEnableIntcHandler(void);

void DisableIntcHandler(void);

void iDisableIntcHandler(void);

void EnableDmacHandler(void);

void iEnableDmacHandler(void);

void DisableDmacHandler(void);

void iDisableDmacHandler(void);

void KSeg0(void);

void EnableCache(void);

void DisableCache(void);

void GetCop0(void);

void FlushCache(void);

void CpuConfig(void);

void iGetCop0(void);

void iFlushCache(void);

void iCpuConfig(void);

void sceSifStopDma(void);

void SetCPUTimerHandler(void);

void SetCPUTimer(void);

void SetOsdConfigParam2(void);

void GetOsdConfigParam2(void);

void GsGetIMR(void);

void iGsGetIMR(void);

void GsPutIMR(void);

void iGsPutIMR(void);

void SetPgifHandler(void);

void SetVSyncFlag(volatile int *flag, volatile long *value); /* volatile: IRQ completion wait variables */

void RFU116(void);

void _print(void);

void sceSifDmaStat(void);

void isceSifDmaStat(void);

void sceSifSetDChain(void);

void isceSifSetDChain(void);

u32 sceSifGetReg(u32 reg);

void ExecOSD(void);

int Deci2Call(int num, void * args);

void PSMode(void);

void MachineType(void);

void GetMemorySize(void);

void sceResetttyinit(void);


void VSync(void)
{
    volatile u32 *p; /* volatile: INTC_STAT (HW MMIO) pointer */

    p = (volatile u32 *)0x1000F000; /* volatile: INTC_STAT (HW MMIO) */
    *p = 4;
    while (!(*p & 4)) {
    }
    *p = 4;
}

long VSync2(void)
{
    volatile u32 *p; /* volatile: INTC_STAT (HW MMIO) pointer */
    volatile int flag; /* volatile: IRQ completion flag */
    volatile long val; /* volatile: IRQ completion value */

#ifdef FFX_TARGET_JP
    SetVSyncFlag(&flag, &val);
    flag = 0;
#else
    flag = 0;
    SetVSyncFlag(&flag, &val);
#endif
    p = (volatile u32 *)0x1000F000; /* volatile: INTC_STAT (HW MMIO) */
    *p = 4;
    while (!(*p & 4) && flag == 0) {
    }
    *p = 4;
    return val;
}

/* write(): only stdout/stderr */
int write(int fd, const void *buf, int n)
{
    if ((fd == 1 || fd == 2) && (g_SceTtyInitFlag != 0 || (sceTtyInit() != 0 && (g_SceTtyInitFlag = 1) != 0))) {
        return sceTtyWrite(buf, n);
    }
    return -1;
}

/* read(): only stdin, the console is opened on first use */
int read(int fd, void *buf, int n)
{
    if (fd == 0 && (g_SceTtyInitFlag != 0 || (sceTtyInit() != 0 && (g_SceTtyInitFlag = 1) != 0))) {
        return sceTtyRead(buf, n);
    }
    return -1;
}int open(const char *path, int flags, int mode);
int close(int a);
int func_002F8A28(void);
int lseek(int fd, long off, int whence);


extern u32 g_SbrkCurrentPtr;
u32 sbrk(int a);
int isatty(int fd);
int fstat(int fd, V7Stat *st);
int getpid(void);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034AF38);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034AF60);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034AF68);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034AF70);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034AF78);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B028);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B030);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B048);



int kill(int a, int b)
{
    if (a == 1) {
        func_002F8000(b);
    }
    return 0;
}int func_002F8B38(void);
int func_002F8B60(void);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B078);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B0A0);



void _sceSDC(int a, int b)
{
    u32 lo = a, hi = b;
    u32 i, t;

    for (i = 0; (int)i < 0x1000; i += 0x40) {
        SYNC();
        __asm__ volatile("cache 0x10, 0x0(%0)" : : "r"(i) : "memory");
        SYNC();
        __asm__ volatile("mfc0 %0, $28" : "=r"(t));
        t = (t & 0xFFFFF000) + i;
        if (!(t < lo) && !(hi < t)) {
            SYNC();
            __asm__ volatile("cache 0x14, 0x0(%0)" : : "r"(i) : "memory");
            SYNC();
        }
        SYNC();
        __asm__ volatile("cache 0x10, 0x1(%0)" : : "r"(i) : "memory");
        SYNC();
        __asm__ volatile("mfc0 %0, $28" : "=r"(t));
        t = (t & 0xFFFFF000) + i;
        if (!(t < lo) && !(hi < t)) {
            SYNC();
            __asm__ volatile("cache 0x14, 0x1(%0)" : : "r"(i) : "memory");
            SYNC();
        }
        SYNC();
    }
}void SyncDCache(void *start, void *end);
void iSyncDCache(u32 a, u32 b);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B170);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B1F0);



void _sceIDC(int a, int b)
{
    u32 lo = a, hi = b;
    u32 i, t;

    for (i = 0; (int)i < 0x1000; i += 0x40) {
        SYNC();
        __asm__ volatile("cache 0x10, 0x0(%0)" : : "r"(i) : "memory");
        SYNC();
        __asm__ volatile("mfc0 %0, $28" : "=r"(t));
        t = (t & 0xFFFFF000) + i;
        if (!(t < lo) && !(hi < t)) {
            SYNC();
            __asm__ volatile("cache 0x16, 0x0(%0)" : : "r"(i) : "memory");
            SYNC();
        }
        SYNC();
        __asm__ volatile("cache 0x10, 0x1(%0)" : : "r"(i) : "memory");
        SYNC();
        __asm__ volatile("mfc0 %0, $28" : "=r"(t));
        t = (t & 0xFFFFF000) + i;
        if (!(t < lo) && !(hi < t)) {
            SYNC();
            __asm__ volatile("cache 0x16, 0x1(%0)" : : "r"(i) : "memory");
            SYNC();
        }
        SYNC();
    }
}

void InvalidDCache_(u32 a, u32 b) __asm__("InvalidDCache");
void InvalidDCache_(u32 a, u32 b);
void iInvalidDCache(u32 a, u32 b);
int DisableIntc(int cause);
int EnableIntc(int cause);
int DisableDmac(int channel);
int EnableDmac(int channel);


#ifdef FFX_TARGET_JP
/* This kernel revision wraps the alarm services in the same interrupt
 * protocol as the INTC and DMAC calls. */
int SetAlarm_(u16 delay, void (*fn)(void), int arg) __asm__("SetAlarm");
int SetAlarm_(u16 delay, void (*fn)(void), int arg);
int ReleaseAlarm(int id);


#endif

int iEnableIntc(int cause);
int iDisableIntc(int cause);
int iEnableDmac(int channel);
int iDisableDmac(int channel);


#ifdef FFX_TARGET_JP
int iSetAlarm(u16 delay, void (*fn)(void), int arg);
int iReleaseAlarm(int id);

#else
void func_002F9028(void);

void func_002F9038(void);

INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B2B0);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B330);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B348);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B3B0);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B418);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B480);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B4E8);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B508);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B528);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B548);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B568);
INCLUDE_ASM("build/ee_asm/sdk/libkernl/tty", func_0034B578);

int kCopy(u32 *dst, u32 *src, u32 n)
{
    u32 i;

    n >>= 2;
    for (i = 0; i < n; i++) {
        *dst++ = *src++;
    }
    return 0;
}

void GetEntryAddress(void);

#endif

#if defined(__R5900__) && !defined(FFX_PARTIAL_EE)
/* sbrk starts at the linker symbol just beyond resident storage. */
extern char D_7953E8[];
u32 g_SbrkCurrentPtr PAL_DATA("sbrk_cursor") = (u32)D_7953E8;
#endif
