/*
 * Project 05 - a HardFault report.
 * Your code goes here. Read hardfault.h and README.md first.
 *
 * Stuck? Hints for each function: practice/visual/hardfault.html, "Your turn".
 */
#include "hardfault.h"

void fault_capture(const uint32_t *frame, fault_info_t *info)
{
    /* TODO: fill *info from the stack frame and the fault registers.
     *       When does BFAR or MMFAR hold a real address? */
    (void)frame;
    (void)info;
}

const char *fault_name(const fault_info_t *info)
{
    /* TODO: the name of the first cause that is set, in the order listed in
     *       hardfault.h. 17 bits: is there something shorter than 17 ifs? */
    (void)info;
    return FAULT_UNKNOWN;
}

void fault_print(const fault_info_t *info)
{
    /* TODO: the report described in hardfault.h (the layout is yours). */
    (void)info;
    uart_puts("\n*** HARD FAULT (write fault_print to see more)\n");
}
