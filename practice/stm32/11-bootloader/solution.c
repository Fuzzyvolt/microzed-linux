/*
 * Project 11 - check an app image, then jump to it. Model solution.
 */
#include "bootloader.h"

/* ------------------------------------------------------------------------
 * Part 1: the image check. Kata 08's order, for an image sitting in flash.
 */

/* Field offsets in the header (fw_image.h). */
#define OFFSET_HEADER_VERSION 4u
#define OFFSET_HW_ID          6u
#define OFFSET_FW_VERSION     8u
#define OFFSET_PAYLOAD_LEN    12u
#define OFFSET_PAYLOAD_CRC    16u
#define OFFSET_HEADER_CRC     20u

static uint16_t read_u16_le(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[1] << 8) | (uint16_t)p[0]);
}

static uint32_t read_u32_le(const uint8_t *p)
{
    return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[0];
}

boot_result_t boot_check_slot(const uint8_t *slot, uint32_t slot_addr, uint32_t slot_size,
                              uint16_t board_hw_id, fw_header_t *header)
{
    const uint8_t *vectors = slot + APP_VECTORS_OFFSET;
    uint32_t vectors_addr = slot_addr + APP_VECTORS_OFFSET;
    uint32_t image_end;
    uint32_t sp;
    uint32_t reset;
    uint32_t reset_addr;

    /* 1. Erased flash reads as 0xFF. */
    if (read_u32_le(slot) == 0xFFFFFFFFu) {
        return BOOT_EMPTY;
    }

    /* 2. */
    if (slot[0] != 'M' || slot[1] != 'Z' || slot[2] != 'F' || slot[3] != 'W') {
        return BOOT_ERR_MAGIC;
    }

    /* 3. */
    header->header_version = read_u16_le(&slot[OFFSET_HEADER_VERSION]);
    header->hw_id = read_u16_le(&slot[OFFSET_HW_ID]);
    header->fw_version = read_u32_le(&slot[OFFSET_FW_VERSION]);
    header->payload_len = read_u32_le(&slot[OFFSET_PAYLOAD_LEN]);
    header->payload_crc = read_u32_le(&slot[OFFSET_PAYLOAD_CRC]);
    header->header_crc = read_u32_le(&slot[OFFSET_HEADER_CRC]);
    if (header->header_version != FW_HEADER_VERSION) {
        return BOOT_ERR_HEADER_VERSION;
    }

    /* 4. Until this passes, hw_id and payload_len could be anything. */
    if (crc32_ieee(slot, FW_HEADER_CRC_LEN) != header->header_crc) {
        return BOOT_ERR_HEADER_CRC;
    }

    /* 5. */
    if (header->hw_id != board_hw_id) {
        return BOOT_ERR_WRONG_HW;
    }

    /* 6. Before the CRC reads payload_len bytes: they must all be in the
     *    slot. slot_size - FW_HEADER_SIZE can't wrap (a slot is much bigger
     *    than a header); FW_HEADER_SIZE + payload_len can, for 0xFFFFFFF0. */
    if (header->payload_len < APP_MIN_PAYLOAD || header->payload_len > slot_size - FW_HEADER_SIZE) {
        return BOOT_ERR_LENGTH;
    }

    /* 7. */
    if (crc32_ieee(slot + FW_HEADER_SIZE, header->payload_len) != header->payload_crc) {
        return BOOT_ERR_PAYLOAD_CRC;
    }

    /* 8. The CPU will load these two words blindly: check them first.
     *    An image linked for the other slot fails here. */
    image_end = slot_addr + FW_HEADER_SIZE + header->payload_len;   /* fits: step 6 */
    sp = read_u32_le(&vectors[0]);
    reset = read_u32_le(&vectors[4]);
    reset_addr = reset & ~1u;
    if (sp <= APP_RAM_START || sp > APP_RAM_END) {
        return BOOT_ERR_VECTORS;
    }
    if ((reset & 1u) == 0u || reset_addr < vectors_addr || reset_addr >= image_end) {
        return BOOT_ERR_VECTORS;
    }

    return BOOT_OK;
}

/* ------------------------------------------------------------------------
 * Part 2: the jump. Only for the board: the laptop tests build Part 1 alone.
 */
#ifndef HOST_TEST

#include "stm32h7xx.h"

void boot_jump(uint32_t vectors)
{
    const volatile uint32_t *table = (const volatile uint32_t *)(uintptr_t)vectors;
    uint32_t app_sp = table[0];
    uint32_t app_reset = table[1];     /* the CONTENT of word 1: odd, Thumb */
    uint32_t i;

    /* 1. Nothing may interrupt us halfway through. */
    __disable_irq();

    /* 2. SysTick: stop it, and drop a tick that is already waiting.
     *    Left running, it would fire into the app before the app is ready. */
    SysTick->CTRL = 0u;
    SysTick->VAL = 0u;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    /* 3. Every NVIC interrupt off, nothing pending. This bootloader enables
     *    none, but a real one does (a UART for updates, a timer...). */
    for (i = 0; i < sizeof(NVIC->ICER) / sizeof(NVIC->ICER[0]); i++) {
        NVIC->ICER[i] = 0xFFFFFFFFu;
        NVIC->ICPR[i] = 0xFFFFFFFFu;
    }
    __DSB();
    __ISB();

    /* 4. This track never turns the caches on. If it did: the D-cache
     *    could hold data the app expects in RAM. Clean it, turn both off. */
    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0u) {
        SCB_DisableDCache();
    }
    if ((SCB->CCR & SCB_CCR_IC_Msk) != 0u) {
        SCB_DisableICache();
    }

    /* 5. From here on, an exception uses the app's table. */
    SCB->VTOR = vectors;
    __DSB();
    __ISB();

    /* 6. As after a reset: MSP in use, privileged, no FPU context;
     *    interrupts allowed. Every source is off, so nothing fires yet. */
    __set_CONTROL(0u);
    __ISB();
    __enable_irq();

    /* 7 and 8 together, in assembly. After MSP changes, the compiler may
     * still want to read a local from the OLD stack; in two instructions
     * there is no room for that. "bx" needs bit 0 set: the vector table
     * already holds the address with bit 0 set, so use it as it is. */
    __asm volatile(
        "msr msp, %0\n"
        "bx  %1\n"
        :
        : "r"(app_sp), "r"(app_reset)
        : "memory");

    __builtin_unreachable();
}

#endif /* HOST_TEST */
