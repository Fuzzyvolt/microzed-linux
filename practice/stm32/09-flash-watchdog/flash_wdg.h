/*
 * flash_wdg.h - project 09: settings in the chip's own flash, the reset
 * cause, and the independent watchdog. Do not change this file; write
 * exercise.c.
 *
 * Flash of the STM32H735: one bank, 1 MB, 8 sectors of 128 KB.
 *
 *   0x08000000  sector 0 \
 *       ...                > your program (flash_wdg.ld: 768 KB)
 *   0x080A0000  sector 5 /
 *   0x080C0000  sector 6     SCRATCH: the self-checks erase and write it
 *   0x080E0000  sector 7     STORE: kata 16's settings store (boot counter)
 *
 * ------------------------------------------------------------------------
 * Part 1: what caused the last reset? (no hardware: also runs on the laptop)
 *
 * RCC->RSR keeps one flag per reset source until software clears it. One
 * reset sets SEVERAL flags (RM0468, "Reset source identification"):
 *
 *   reset source             flags set
 *   power-on                 POR + BOR + PIN + D1 + D2 + CPU
 *   NRST pin (RESET button)  PIN + CPU
 *   brown-out                BOR + PIN + CPU
 *   software (NVIC_SystemReset)          SFT  + PIN + CPU
 *   independent watchdog                 IWDG1 + PIN + CPU
 *   window watchdog                      WWDG1 + PIN + CPU
 *   illegal Stop/Standby entry           LPWR + PIN + CPU
 *
 * PIN is set by almost every reset: internal resets also pull the NRST pin
 * low. So test the specific flags first, PIN last. Power-on sets BOR too,
 * so POR comes before BOR.
 *
 * ------------------------------------------------------------------------
 * Part 2: the flash driver (FLASH->CR1, SR1, CCR1, KEYR1 in CMSIS).
 *
 *   unlock:   KEYR1 = 0x45670123, then KEYR1 = 0xCDEF89AB (if CR1.LOCK is set).
 *             A wrong key locks the controller until the next reset.
 *   erase:    CR1: PSIZE = 10 (32-bit), SER = 1, SNB = sector, then START.
 *             Wait, then clear SER and SNB.
 *   program:  CR1: PSIZE = 10, PG = 1. Write the 8 words of ONE 32-byte flash
 *             word, in order, as 32-bit writes. The controller starts when
 *             the 8th arrives. Wait. Next flash word. Then clear PG.
 *   wait:     until SR1.QW (queue wait) is 0; then check the error flags in
 *             SR1 and clear them through CCR1 (write 1 to clear).
 *   lock:     CR1.LOCK = 1 when done.
 *
 * Both functions return 0 on success, -1 on a bad argument, a timeout or an
 * error flag. They refuse sectors 0..5: that's where your program runs.
 *
 * ------------------------------------------------------------------------
 * Part 3: the independent watchdog (IWDG1). It runs from its own 32 kHz
 * oscillator (LSI), counts down, and resets the chip at 0. Software must
 * "kick" it (reload the counter) in time. Once started, only a reset stops it.
 *
 *   KR = 0xCCCC   start (also switches the LSI on)
 *   KR = 0x5555   allow writes to PR and RLR
 *   PR = 3        prescaler /32: 32 000 / 32 = 1000 counts a second
 *   RLR = 999     1000 counts: about 1 s (the LSI is not precise)
 *   wait until SR = 0 (the new values have reached the LSI clock domain)
 *   KR = 0xAAAA   reload the counter: "kick". Also locks PR and RLR again.
 */
#ifndef FLASH_WDG_H
#define FLASH_WDG_H

#include <stdbool.h>
#include <stdint.h>

#ifdef HOST_TEST
/* On the laptop: the RCC_RSR bits, copied from ST's stm32h735xx.h. */
#define RCC_RSR_RMVF       (1uL << 16)
#define RCC_RSR_CPURSTF    (1uL << 17)
#define RCC_RSR_D1RSTF     (1uL << 19)
#define RCC_RSR_D2RSTF     (1uL << 20)
#define RCC_RSR_BORRSTF    (1uL << 21)
#define RCC_RSR_PINRSTF    (1uL << 22)
#define RCC_RSR_PORRSTF    (1uL << 23)
#define RCC_RSR_SFTRSTF    (1uL << 24)
#define RCC_RSR_IWDG1RSTF  (1uL << 26)
#define RCC_RSR_WWDG1RSTF  (1uL << 28)
#define RCC_RSR_LPWRRSTF   (1uL << 30)
#else
#include "board.h"
#endif

/* ---- Part 1 ---- */
typedef enum {
    RESET_UNKNOWN = 0,      /* no flag we know (or only CPURSTF) */
    RESET_POWER_ON,
    RESET_BROWNOUT,
    RESET_PIN,
    RESET_SOFTWARE,
    RESET_IWDG,
    RESET_WWDG,
    RESET_LOW_POWER,
    RESET_CAUSE_COUNT
} reset_cause_t;

reset_cause_t reset_cause_decode(uint32_t rsr);

/* Read RCC->RSR, then clear its flags (RMVF: set it, then clear it again).
 * Return what was read. Without the clear, the flags pile up: after a
 * watchdog reset and then a press on RESET, both IWDG1 and PIN are set. */
uint32_t reset_flags_read_and_clear(void);

/* ---- Part 2 ---- */
#define FLASH_SECTOR_BYTES      0x20000u        /* 128 KB, FLASH_SECTOR_SIZE in CMSIS */
#define FLASH_WORD_BYTES        32u             /* 8 x 32 bits, FLASH_NB_32BITWORD_IN_FLASHWORD */
#define FLASH_SECTOR_ADDR(n)    (0x08000000u + (uint32_t)(n) * FLASH_SECTOR_BYTES)
#define FLASH_FIRST_DATA_SECTOR 6u              /* the driver refuses sectors below this */
#define FLASH_LAST_SECTOR       7u
#define SCRATCH_SECTOR          6u
#define STORE_SECTOR            7u

/* Erase one sector (6 or 7): every byte becomes 0xFF. Takes about a second. */
int flash_erase_sector(uint32_t sector);

/* Program len bytes (whole flash words) at address (32-byte aligned, inside
 * sectors 6..7, each flash word still erased). data may have any alignment. */
int flash_program(uint32_t address, const uint8_t *data, uint32_t len);

/* ---- Part 3 ---- */
#define IWDG_PRESCALER_CODE 3u      /* PR = 3: LSI / 32 */
#define IWDG_RELOAD         999u    /* 1000 counts of 1 ms */

void iwdg_start(void);
void iwdg_kick(void);

#endif /* FLASH_WDG_H */
