/*
 * hardfault.h - project 05: what to do when the CPU crashes.
 * Do not change this file; write exercise.c.
 *
 * When the Cortex-M7 can't go on (an undefined instruction, a divide by
 * zero, a bad address...), it takes an exception like an interrupt: it
 * pushes 8 registers on the stack and jumps to HardFault_Handler.
 *
 *   SP after the fault ──> frame[0]  r0
 *                          frame[1]  r1
 *                          frame[2]  r2
 *                          frame[3]  r3
 *                          frame[4]  r12
 *                          frame[5]  lr     who called the crashing function
 *                          frame[6]  pc     THE INSTRUCTION THAT CRASHED
 *                          frame[7]  xpsr   bit 24 = T (Thumb state)
 *
 * The handler in faults.c (given) finds that frame and calls your
 * fault_capture(). The reason is in two System Control Block registers:
 *
 *   SCB->CFSR  Configurable Fault Status: one bit per cause (list below)
 *   SCB->HFSR  HardFault Status: FORCED = a smaller fault became a HardFault,
 *              VECTTBL = the vector table couldn't be read
 *   SCB->BFAR  the bad address of a BusFault, only if CFSR has BFARVALID
 *   SCB->MMFAR the bad address of a MemManage fault, only if MMARVALID
 *
 * Bit masks: SCB_CFSR_DIVBYZERO_Msk etc. (core_cm7.h). Reference: PM0253,
 * "Configurable fault status register" and "HardFault status register".
 */
#ifndef HARDFAULT_H
#define HARDFAULT_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;    /* frame[0..7] */
    uint32_t cfsr;      /* SCB->CFSR */
    uint32_t hfsr;      /* SCB->HFSR */
    uint32_t bfar;      /* SCB->BFAR if CFSR has BFARVALID, else 0 */
    uint32_t mmfar;     /* SCB->MMFAR if CFSR has MMARVALID, else 0 */
} fault_info_t;

/* Fill *info from the stack frame and the SCB registers. Called inside the
 * HardFault handler: no printing, nothing slow. */
void fault_capture(const uint32_t *frame, fault_info_t *info);

/*
 * One line naming the cause. Check the CFSR bits in THIS order and return
 * the name of the first one set (several can be set at once):
 *
 *   DIVBYZERO    FAULT_DIVBYZERO        PRECISERR    FAULT_PRECISERR
 *   UNALIGNED    FAULT_UNALIGNED        IMPRECISERR  FAULT_IMPRECISERR
 *   NOCP         FAULT_NOCP             IBUSERR      FAULT_IBUSERR
 *   INVPC        FAULT_INVPC            STKERR       FAULT_STKERR
 *   INVSTATE     FAULT_INVSTATE         UNSTKERR     FAULT_UNSTKERR
 *   UNDEFINSTR   FAULT_UNDEFINSTR       LSPERR       FAULT_LSPERR
 *                                       DACCVIOL     FAULT_DACCVIOL
 *                                       IACCVIOL     FAULT_IACCVIOL
 *                                       MSTKERR      FAULT_MSTKERR
 *                                       MUNSTKERR    FAULT_MUNSTKERR
 *                                       MLSPERR      FAULT_MLSPERR
 *
 * If none is set: FAULT_VECTTBL if HFSR has VECTTBL, else FAULT_UNKNOWN.
 * (BFARVALID and MMARVALID are not causes: they only say an address is valid.)
 */
const char *fault_name(const fault_info_t *info);

/*
 * Print the report on the UART, for example:
 *
 *   *** HARD FAULT: UsageFault: undefined instruction
 *     pc   0x08000412  lr   0x080005A3  xpsr 0x01000000
 *     r0   0xC0DE0001  r1   0x00000000  r2   0x00000000  r3   0x00000000  r12  0x00000000
 *     cfsr 0x00010000  hfsr 0x40000000
 *     bfar 0x...       (only if BFARVALID)
 *     mmfar 0x...      (only if MMARVALID)
 *     on the laptop: arm-none-eabi-addr2line -f -e build/exercise.elf 0x08000412
 *
 * The layout is yours: the checks don't read it. The pc and the addr2line
 * line are the parts you'll use most.
 */
void fault_print(const fault_info_t *info);

#define FAULT_DIVBYZERO   "UsageFault: divide by zero"
#define FAULT_UNALIGNED   "UsageFault: unaligned access"
#define FAULT_NOCP        "UsageFault: coprocessor (FPU) not enabled"
#define FAULT_INVPC       "UsageFault: bad EXC_RETURN"
#define FAULT_INVSTATE    "UsageFault: invalid state (jump to an even address?)"
#define FAULT_UNDEFINSTR  "UsageFault: undefined instruction"
#define FAULT_PRECISERR   "BusFault: data access (precise)"
#define FAULT_IMPRECISERR "BusFault: data access (imprecise, pc is AFTER the culprit)"
#define FAULT_IBUSERR     "BusFault: instruction fetch"
#define FAULT_STKERR      "BusFault: pushing the exception frame"
#define FAULT_UNSTKERR    "BusFault: popping the exception frame"
#define FAULT_LSPERR      "BusFault: FPU lazy state save"
#define FAULT_DACCVIOL    "MemManage: data access not allowed"
#define FAULT_IACCVIOL    "MemManage: instruction fetch not allowed"
#define FAULT_MSTKERR     "MemManage: pushing the exception frame"
#define FAULT_MUNSTKERR   "MemManage: popping the exception frame"
#define FAULT_MLSPERR     "MemManage: FPU lazy state save"
#define FAULT_VECTTBL     "HardFault: vector table read"
#define FAULT_UNKNOWN     "unknown"

/* ---- faults.c, given ---- */
extern fault_info_t g_fault;            /* the last fault captured */

void fault_traps_init(void);            /* trap divide by zero (CCR.DIV_0_TRP) */

/* Run trigger(marker). If it faults, the handler captures the fault into
 * g_fault and comes back here instead of stopping: returns true. */
bool fault_try(void (*trigger)(uint32_t), uint32_t marker);

/* Code that crashes, on purpose. */
void trigger_undefined(uint32_t marker);    /* udf #0 */
void trigger_bad_call(uint32_t marker);     /* calls a NULL function pointer */
void trigger_divide(uint32_t marker);       /* marker / 0 */
void trigger_unaligned(uint32_t marker);    /* 32-bit read from an odd address */

#endif /* HARDFAULT_H */
