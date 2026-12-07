/*
 * Project 11 - check an app image, then jump to it.
 * Your code goes here. Read bootloader.h and README.md first.
 */
#include "bootloader.h"

/* ------------------------------------------------------------------------
 * Part 1: the image check. Test it on the laptop first: make test
 */

boot_result_t boot_check_slot(const uint8_t *slot, uint32_t slot_addr, uint32_t slot_size,
                              uint16_t board_hw_id, fw_header_t *header)
{
    /* TODO: checks 1 to 8 from bootloader.h, in that order.
     *   - Steps 2 to 5 and 7 are kata 08's fw_check_image(). Reuse your
     *     read_u16_le / read_u32_le from there (the fields are little-endian).
     *   - Step 6: payload_len must fit in the slot BEFORE the CRC reads
     *     that many bytes. Compare it with slot_size - FW_HEADER_SIZE.
     *   - Step 8: the vector table is at slot + APP_VECTORS_OFFSET (bytes)
     *     and at slot_addr + APP_VECTORS_OFFSET (address on the chip).
     */
    (void)slot;
    (void)slot_addr;
    (void)slot_size;
    (void)board_hw_id;
    (void)header;
    return BOOT_ERR_MAGIC;
}

/* ------------------------------------------------------------------------
 * Part 2: the jump. Only for the board: the laptop tests build Part 1 alone.
 */
#ifndef HOST_TEST

#include "stm32h7xx.h"

void boot_jump(uint32_t vectors)
{
    /* TODO: steps 1 to 8 from bootloader.h. You need:
     *   __disable_irq(), __enable_irq()          PRIMASK
     *   SysTick->CTRL, SysTick->VAL              stop the tick
     *   SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk       drop a pending tick
     *   NVIC->ICER[i], NVIC->ICPR[i]             disable / un-pend 32 IRQs each
     *   SCB->VTOR, then __DSB(); __ISB();
     *   __set_CONTROL(0u)
     *   the two words at 'vectors': read them BEFORE you touch MSP
     *   __set_MSP(sp), then call the reset handler through a function pointer:
     *       void (*app_reset)(void) = (void (*)(void))(uintptr_t)word1;
     *   (or both in two lines of inline assembly: "msr msp, ..." "bx ...")
     */
    (void)vectors;
}

#endif /* HOST_TEST */
