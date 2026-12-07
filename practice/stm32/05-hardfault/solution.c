/*
 * Project 05 - model solution.
 */
#include "hardfault.h"

void fault_capture(const uint32_t *frame, fault_info_t *info)
{
    info->r0 = frame[0];
    info->r1 = frame[1];
    info->r2 = frame[2];
    info->r3 = frame[3];
    info->r12 = frame[4];
    info->lr = frame[5];
    info->pc = frame[6];
    info->xpsr = frame[7];
    info->cfsr = SCB->CFSR;
    info->hfsr = SCB->HFSR;
    /* Read the cause first, then the addresses: BFAR and MMFAR can be
     * overwritten by a later fault, so only trust them when marked valid. */
    info->bfar = ((info->cfsr & SCB_CFSR_BFARVALID_Msk) != 0u) ? SCB->BFAR : 0u;
    info->mmfar = ((info->cfsr & SCB_CFSR_MMARVALID_Msk) != 0u) ? SCB->MMFAR : 0u;
}

typedef struct {
    uint32_t mask;
    const char *name;
} cause_t;

static const cause_t k_causes[] = {
    { SCB_CFSR_DIVBYZERO_Msk, FAULT_DIVBYZERO },
    { SCB_CFSR_UNALIGNED_Msk, FAULT_UNALIGNED },
    { SCB_CFSR_NOCP_Msk, FAULT_NOCP },
    { SCB_CFSR_INVPC_Msk, FAULT_INVPC },
    { SCB_CFSR_INVSTATE_Msk, FAULT_INVSTATE },
    { SCB_CFSR_UNDEFINSTR_Msk, FAULT_UNDEFINSTR },
    { SCB_CFSR_PRECISERR_Msk, FAULT_PRECISERR },
    { SCB_CFSR_IMPRECISERR_Msk, FAULT_IMPRECISERR },
    { SCB_CFSR_IBUSERR_Msk, FAULT_IBUSERR },
    { SCB_CFSR_STKERR_Msk, FAULT_STKERR },
    { SCB_CFSR_UNSTKERR_Msk, FAULT_UNSTKERR },
    { SCB_CFSR_LSPERR_Msk, FAULT_LSPERR },
    { SCB_CFSR_DACCVIOL_Msk, FAULT_DACCVIOL },
    { SCB_CFSR_IACCVIOL_Msk, FAULT_IACCVIOL },
    { SCB_CFSR_MSTKERR_Msk, FAULT_MSTKERR },
    { SCB_CFSR_MUNSTKERR_Msk, FAULT_MUNSTKERR },
    { SCB_CFSR_MLSPERR_Msk, FAULT_MLSPERR },
};

const char *fault_name(const fault_info_t *info)
{
    uint32_t i;

    for (i = 0; i < sizeof k_causes / sizeof k_causes[0]; i++) {
        if ((info->cfsr & k_causes[i].mask) != 0u) {
            return k_causes[i].name;
        }
    }
    if ((info->hfsr & SCB_HFSR_VECTTBL_Msk) != 0u) {
        return FAULT_VECTTBL;
    }
    return FAULT_UNKNOWN;
}

static void print_reg(const char *name, uint32_t value)
{
    uart_puts(name);
    uart_put_hex32(value);
    uart_puts("  ");
}

void fault_print(const fault_info_t *info)
{
    uart_puts("\n*** HARD FAULT: ");
    uart_puts(fault_name(info));
    uart_puts("\n  ");
    print_reg("pc   ", info->pc);
    print_reg("lr   ", info->lr);
    print_reg("xpsr ", info->xpsr);
    uart_puts("\n  ");
    print_reg("r0   ", info->r0);
    print_reg("r1   ", info->r1);
    print_reg("r2   ", info->r2);
    print_reg("r3   ", info->r3);
    print_reg("r12  ", info->r12);
    uart_puts("\n  ");
    print_reg("cfsr ", info->cfsr);
    print_reg("hfsr ", info->hfsr);
    uart_puts("\n");
    if ((info->cfsr & SCB_CFSR_BFARVALID_Msk) != 0u) {
        uart_puts("  ");
        print_reg("bfar ", info->bfar);
        uart_puts("\n");
    }
    if ((info->cfsr & SCB_CFSR_MMARVALID_Msk) != 0u) {
        uart_puts("  ");
        print_reg("mmfar ", info->mmfar);
        uart_puts("\n");
    }
    uart_puts("  on the laptop: arm-none-eabi-addr2line -f -e build/solution.elf ");
    uart_put_hex32(info->pc);
    uart_puts("\n");
}
