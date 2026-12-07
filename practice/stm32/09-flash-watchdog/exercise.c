/*
 * Project 09 - flash, the reset cause, the watchdog. Your code goes here.
 * Read flash_wdg.h (the sequences) and README.md first.
 */
#include <string.h>

#include "flash_wdg.h"

/* ---------------- Part 1: the reset cause ---------------- */

reset_cause_t reset_cause_decode(uint32_t rsr)
{
    /* TODO: one if per cause, the most specific flag first (table in
     * flash_wdg.h). Which flag is set by almost every reset? Test it last.
     * Which two flags does a power-on set? Test the right one first.
     * Flags: RCC_RSR_PORRSTF, _BORRSTF, _PINRSTF, _SFTRSTF, _IWDG1RSTF,
     * _WWDG1RSTF, _LPWRRSTF. No flag you know: RESET_UNKNOWN. */
    (void)rsr;
    return RESET_UNKNOWN;
}

#ifndef HOST_TEST   /* the rest touches registers: board only */

uint32_t reset_flags_read_and_clear(void)
{
    /* TODO: read RCC->RSR. Then set RCC_RSR_RMVF (clears the flags) and
     * clear it again. Return what you read first. */
    return 0;
}

/* ---------------- Part 2: the flash driver ---------------- */

#define FLASH_KEY1 0x45670123u
#define FLASH_KEY2 0xCDEF89ABu

/* The error flags of SR1. Each has a "clear" bit at the same position in CCR1. */
#define FLASH_ERRORS (FLASH_SR_WRPERR | FLASH_SR_PGSERR | FLASH_SR_STRBERR | FLASH_SR_INCERR \
                      | FLASH_SR_OPERR | FLASH_SR_RDPERR | FLASH_SR_RDSERR | FLASH_SR_SNECCERR \
                      | FLASH_SR_DBECCERR | FLASH_SR_CRCRDERR)

/* Long enough for a sector erase (a few seconds at most). */
#define FLASH_WAIT_LOOPS 200000000u

static void flash_unlock(void)
{
    /* TODO: only if CR1 has FLASH_CR_LOCK: the two keys into KEYR1, in order */
}

static void flash_lock(void)
{
    /* TODO: set FLASH_CR_LOCK in CR1 */
}

/* Wait for the queued operation, then check and clear the error flags. */
static int flash_wait(void)
{
    /* TODO:
     *   while SR1 has FLASH_SR_QW: count loops, give up (-1) after FLASH_WAIT_LOOPS
     *   errors = SR1 & FLASH_ERRORS
     *   clear them (and EOP): CCR1 = errors | FLASH_CCR_CLR_EOP
     *   return 0 if there were none, else -1
     */
    return -1;
}

int flash_erase_sector(uint32_t sector)
{
    /* Given: never erase the sectors your program runs from. */
    if (sector < FLASH_FIRST_DATA_SECTOR || sector > FLASH_LAST_SECTOR) {
        return -1;
    }

    /* TODO:
     *   unlock; clear old errors: CCR1 = FLASH_ERRORS
     *   CR1: clear PSIZE and SNB, then set FLASH_CR_PSIZE_1 (32-bit),
     *        FLASH_CR_SER and the sector number at FLASH_CR_SNB_Pos
     *   then CR1 |= FLASH_CR_START
     *   rc = flash_wait()
     *   clear SER and SNB; lock; return rc
     */
    (void)flash_unlock;     /* remove these three lines once you use them */
    (void)flash_lock;
    (void)flash_wait;
    return -1;
}

int flash_program(uint32_t address, const uint8_t *data, uint32_t len)
{
    /* Given: the checks. Whole flash words, inside sectors 6..7 only. */
    uint32_t start = FLASH_SECTOR_ADDR(FLASH_FIRST_DATA_SECTOR);
    uint32_t end = FLASH_SECTOR_ADDR(FLASH_LAST_SECTOR + 1u);

    if (len == 0u || address % FLASH_WORD_BYTES != 0u || len % FLASH_WORD_BYTES != 0u
        || address < start || address > end || len > end - address) {
        return -1;
    }

    /* TODO:
     *   unlock; CCR1 = FLASH_ERRORS
     *   CR1: clear PSIZE, set FLASH_CR_PSIZE_1 and FLASH_CR_PG
     *   for each 32-byte flash word (done = 0, 32, 64 ... < len):
     *       dst = (volatile uint32_t *)(address + done)
     *       __ISB(); __DSB();
     *       8 times: memcpy 4 bytes of data into a uint32_t, write it to dst[i]
     *                (not *(uint32_t *)&data[...]: data may be unaligned)
     *       __ISB(); __DSB();
     *       rc = flash_wait(); stop on an error
     *   clear PG; lock; return rc
     */
    (void)data;
    return -1;
}

/* ---------------- Part 3: the independent watchdog ---------------- */

#define IWDG_KEY_START  0xCCCCu
#define IWDG_KEY_ACCESS 0x5555u
#define IWDG_KEY_RELOAD 0xAAAAu

void iwdg_start(void)
{
    /* TODO, in this order (flash_wdg.h, part 3):
     *   KR = start; KR = access; PR = IWDG_PRESCALER_CODE; RLR = IWDG_RELOAD
     *   wait until IWDG1->SR == 0 (give up after 1 000 000 loops)
     *   KR = reload
     * The registers are IWDG1->KR, ->PR, ->RLR, ->SR.
     */
}

void iwdg_kick(void)
{
    /* TODO: one write to KR */
}

#endif /* HOST_TEST */
