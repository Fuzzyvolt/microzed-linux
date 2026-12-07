/*
 * Project 05 - a HardFault report.
 * Your code goes here. Read hardfault.h and README.md first.
 */
#include "hardfault.h"

void fault_capture(const uint32_t *frame, fault_info_t *info)
{
    /* TODO:
     *   r0..xpsr from frame[0..7] (the order is in hardfault.h)
     *   cfsr = SCB->CFSR, hfsr = SCB->HFSR
     *   bfar = SCB->BFAR only if cfsr has SCB_CFSR_BFARVALID_Msk, else 0
     *   mmfar = SCB->MMFAR only if cfsr has SCB_CFSR_MMARVALID_Msk, else 0
     */
    (void)frame;
    (void)info;
}

const char *fault_name(const fault_info_t *info)
{
    /* TODO: the first CFSR bit set, in the order of the list in
     * hardfault.h; then HFSR VECTTBL; then FAULT_UNKNOWN.
     * Tip: a table of { mask, name } pairs and a loop is shorter than 17 ifs. */
    (void)info;
    return FAULT_UNKNOWN;
}

void fault_print(const fault_info_t *info)
{
    /* TODO: the report described in hardfault.h, with uart_puts and
     * uart_put_hex32. Use build/exercise.elf in the addr2line line. */
    (void)info;
    uart_puts("\n*** HARD FAULT (write fault_print to see more)\n");
}
