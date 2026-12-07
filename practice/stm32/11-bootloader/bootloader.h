/*
 * bootloader.h - project 11: a bootloader that checks an app image, then
 * jumps to it. Do not change this file; write exercise.c.
 *
 * Two programs share the chip's 1 MB of flash (8 sectors of 128 KB):
 *
 *   0x08000000 +-----------------------+ sector 0
 *              | bootloader            |  build/exercise.elf, boot/boot.ld
 *   0x08020000 +-----------------------+ sector 1    slot A: sectors 1-3
 *              | header, 24 bytes      |  kata 08's header (fw_image.h)
 *              | 0xFF padding          |
 *   0x08020400 | app vector table      |  the app is linked HERE (app/slot_a.ld)
 *              | app code, .data       |
 *              |  (rest erased: 0xFF)  |
 *   0x08080000 +-----------------------+ sector 4    slot B: sectors 4-6
 *              | the same layout       |  vector table at 0x08080400
 *   0x080E0000 +-----------------------+ sector 7    free (Check yourself 4)
 *   0x08100000 +-----------------------+
 *
 * The image format is kata 08's, unchanged: a 24-byte header, then
 * payload_len bytes of payload. Here the payload is the padding plus the
 * app's .bin. The padding puts the app's vector table 1 KB into the slot,
 * because VTOR needs a table aligned to its size rounded up to a power of
 * two: (16 + 163) words = 716 bytes -> 1024.
 *
 * ------------------------------------------------------------------------
 * Part 1: boot_check_slot(). Is there an app in this slot that is safe to
 * start? The checks, in this order (the first that fails is the answer):
 *
 *   1. the first 4 bytes are all 0xFF                -> BOOT_EMPTY
 *      (erased flash: nothing was ever written here)
 *   2. magic 'M' 'Z' 'F' 'W'                         else BOOT_ERR_MAGIC
 *   3. header_version == FW_HEADER_VERSION           else BOOT_ERR_HEADER_VERSION
 *   4. header_crc                                    else BOOT_ERR_HEADER_CRC
 *      (only now are the other header fields trusted)
 *   5. hw_id == board_hw_id                          else BOOT_ERR_WRONG_HW
 *   6. payload_len fits in the slot, and is long     else BOOT_ERR_LENGTH
 *      enough to hold the first two vector words:
 *        APP_MIN_PAYLOAD <= payload_len <= slot_size - FW_HEADER_SIZE
 *   7. payload_crc over payload_len bytes            else BOOT_ERR_PAYLOAD_CRC
 *   8. the app's first two vector words make sense:  else BOOT_ERR_VECTORS
 *        vectors[0], the initial SP:   APP_RAM_START < sp <= APP_RAM_END
 *        vectors[1], the reset handler: bit 0 set (Thumb), and the
 *          address (bit 0 cleared) inside the image, at or after the
 *          vector table and before the end of the payload
 *
 * The vector table starts at slot_addr + APP_VECTORS_OFFSET. The image
 * ends at slot_addr + FW_HEADER_SIZE + payload_len.
 *
 * 'slot' is where to read the bytes; 'slot_addr' is the flash address the
 * slot has on the chip. On the board they are the same thing:
 *     boot_check_slot((const uint8_t *)SLOT_A_ADDR, SLOT_A_ADDR, ...)
 * The laptop tests pass a buffer that stands in for the flash.
 *
 * ------------------------------------------------------------------------
 * Part 2: boot_jump(vectors). Start the app as if it came out of reset:
 *
 *   bootloader                              app
 *   1. interrupts off (PRIMASK = 1)
 *   2. SysTick off, its pending bit cleared
 *   3. NVIC: every IRQ disabled, none pending
 *   4. caches off, if they were on (here they never are)
 *   5. VTOR = vectors           ----------> from now on, interrupts use
 *                                           the app's handlers
 *   6. CONTROL = 0 (MSP, privileged), interrupts back on: PRIMASK = 0,
 *      as after a reset. Nothing can fire: every source is off.
 *   7. MSP = vectors[0]         ----------> the app's stack
 *   8. branch to vectors[1]     ----------> Reset_Handler: SystemInit,
 *                                           .data, .bss, main()
 *
 * The UART and the LEDs are given back to their reset state by boot/main.c
 * before it calls boot_jump().
 */
#ifndef BOOTLOADER_H
#define BOOTLOADER_H

#include <stdint.h>

#include "fw_image.h"   /* kata 08: FW_HEADER_SIZE, fw_header_t, crc32_ieee() */

#define BOARD_HW_ID         0x0735u         /* this board, in every image header */

#define SLOT_A_ADDR         0x08020000u     /* sectors 1-3 */
#define SLOT_B_ADDR         0x08080000u     /* sectors 4-6 */
#define SLOT_SIZE           0x00060000u     /* 384 KB each */

#define APP_VECTORS_OFFSET  0x400u          /* vector table: 1 KB into the slot */
#define APP_MIN_PAYLOAD     (APP_VECTORS_OFFSET - FW_HEADER_SIZE + 8u)  /* padding + SP + reset */

/* Where an app's stack may be: the 128 KB DTCM RAM. */
#define APP_RAM_START       0x20000000u
#define APP_RAM_END         0x20020000u

typedef enum {
    BOOT_OK = 0,
    BOOT_EMPTY,
    BOOT_ERR_MAGIC,
    BOOT_ERR_HEADER_VERSION,
    BOOT_ERR_HEADER_CRC,
    BOOT_ERR_WRONG_HW,
    BOOT_ERR_LENGTH,
    BOOT_ERR_PAYLOAD_CRC,
    BOOT_ERR_VECTORS
} boot_result_t;

/* Part 1. On BOOT_OK, *header holds the parsed fields (kata 08's struct).
 * On an error *header may be partly filled; don't rely on it. */
boot_result_t boot_check_slot(const uint8_t *slot, uint32_t slot_addr, uint32_t slot_size,
                              uint16_t board_hw_id, fw_header_t *header);

/* Part 2. Never returns once it is written. (The starter version returns,
 * and boot/main.c says so.) Only built for the board. */
void boot_jump(uint32_t vectors);

#endif /* BOOTLOADER_H */
