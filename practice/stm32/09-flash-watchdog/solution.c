/*
 * Project 09 - model solution. Compare with your exercise.c when you are done.
 */
#include <string.h>

#include "flash_wdg.h"

/* ---------------- Part 1: the reset cause ---------------- */

reset_cause_t reset_cause_decode(uint32_t rsr)
{
    /* Most specific first. PIN comes with almost every reset, so it's last.
     * Power-on also sets BOR, so POR is tested before BOR. */
    if ((rsr & RCC_RSR_PORRSTF) != 0u) {
        return RESET_POWER_ON;
    }
    if ((rsr & RCC_RSR_BORRSTF) != 0u) {
        return RESET_BROWNOUT;
    }
    if ((rsr & RCC_RSR_IWDG1RSTF) != 0u) {
        return RESET_IWDG;
    }
    if ((rsr & RCC_RSR_WWDG1RSTF) != 0u) {
        return RESET_WWDG;
    }
    if ((rsr & RCC_RSR_LPWRRSTF) != 0u) {
        return RESET_LOW_POWER;
    }
    if ((rsr & RCC_RSR_SFTRSTF) != 0u) {
        return RESET_SOFTWARE;
    }
    if ((rsr & RCC_RSR_PINRSTF) != 0u) {
        return RESET_PIN;
    }
    return RESET_UNKNOWN;
}

#ifndef HOST_TEST   /* the rest touches registers: board only */

uint32_t reset_flags_read_and_clear(void)
{
    uint32_t flags = RCC->RSR;

    RCC->RSR |= RCC_RSR_RMVF;       /* clear all the flags ... */
    RCC->RSR &= ~RCC_RSR_RMVF;      /* ... and let them be set again (RM0468: "set and reset by software") */
    return flags;
}

/* ---------------- Part 2: the flash driver ---------------- */

#define FLASH_KEY1 0x45670123u
#define FLASH_KEY2 0xCDEF89ABu

/* The error flags of SR1. Each has a "clear" bit at the same position in CCR1. */
#define FLASH_ERRORS (FLASH_SR_WRPERR | FLASH_SR_PGSERR | FLASH_SR_STRBERR | FLASH_SR_INCERR \
                      | FLASH_SR_OPERR | FLASH_SR_RDPERR | FLASH_SR_RDSERR | FLASH_SR_SNECCERR \
                      | FLASH_SR_DBECCERR | FLASH_SR_CRCRDERR)

/* Long enough for a sector erase (a few seconds at most). While the bank
 * erases, the CPU can't fetch code from it anyway: it simply stalls. */
#define FLASH_WAIT_LOOPS 200000000u

static void flash_unlock(void)
{
    if ((FLASH->CR1 & FLASH_CR_LOCK) != 0u) {
        FLASH->KEYR1 = FLASH_KEY1;
        FLASH->KEYR1 = FLASH_KEY2;
    }
}

static void flash_lock(void)
{
    FLASH->CR1 |= FLASH_CR_LOCK;
}

/* Wait for the queued operation, then check and clear the error flags. */
static int flash_wait(void)
{
    uint32_t loops = 0;
    uint32_t errors;

    while ((FLASH->SR1 & FLASH_SR_QW) != 0u) {
        loops++;
        if (loops > FLASH_WAIT_LOOPS) {
            return -1;
        }
    }
    errors = FLASH->SR1 & FLASH_ERRORS;
    FLASH->CCR1 = errors | FLASH_CCR_CLR_EOP;
    return errors == 0u ? 0 : -1;
}

int flash_erase_sector(uint32_t sector)
{
    int rc;

    if (sector < FLASH_FIRST_DATA_SECTOR || sector > FLASH_LAST_SECTOR) {
        return -1;
    }
    flash_unlock();
    FLASH->CCR1 = FLASH_ERRORS;                         /* old errors would fail the wait */
    FLASH->CR1 = (FLASH->CR1 & ~(FLASH_CR_PSIZE | FLASH_CR_SNB))
                 | FLASH_CR_PSIZE_1 | FLASH_CR_SER | (sector << FLASH_CR_SNB_Pos);
    FLASH->CR1 |= FLASH_CR_START;
    rc = flash_wait();
    FLASH->CR1 &= ~(FLASH_CR_SER | FLASH_CR_SNB);
    flash_lock();
    /* With the D-cache on, stale copies of the old content could still be
     * read: SCB_InvalidateDCache_by_Addr() here. This track leaves it off. */
    return rc;
}

int flash_program(uint32_t address, const uint8_t *data, uint32_t len)
{
    uint32_t start = FLASH_SECTOR_ADDR(FLASH_FIRST_DATA_SECTOR);
    uint32_t end = FLASH_SECTOR_ADDR(FLASH_LAST_SECTOR + 1u);
    uint32_t done;
    int rc = 0;

    if (len == 0u || address % FLASH_WORD_BYTES != 0u || len % FLASH_WORD_BYTES != 0u
        || address < start || address > end || len > end - address) {
        return -1;
    }
    flash_unlock();
    FLASH->CCR1 = FLASH_ERRORS;
    FLASH->CR1 = (FLASH->CR1 & ~FLASH_CR_PSIZE) | FLASH_CR_PSIZE_1 | FLASH_CR_PG;

    for (done = 0; done < len && rc == 0; done += FLASH_WORD_BYTES) {
        volatile uint32_t *dst = (volatile uint32_t *)(address + done);
        uint32_t i;

        __ISB();
        __DSB();
        for (i = 0; i < FLASH_WORD_BYTES / 4u; i++) {
            uint32_t word;

            memcpy(&word, &data[done + i * 4u], sizeof(word));     /* data may be unaligned */
            dst[i] = word;
        }
        __ISB();
        __DSB();
        rc = flash_wait();
    }

    FLASH->CR1 &= ~FLASH_CR_PG;
    flash_lock();
    return rc;
}

/* ---------------- Part 3: the independent watchdog ---------------- */

#define IWDG_KEY_START  0xCCCCu
#define IWDG_KEY_ACCESS 0x5555u
#define IWDG_KEY_RELOAD 0xAAAAu

void iwdg_start(void)
{
    uint32_t loops = 0;

    IWDG1->KR = IWDG_KEY_START;         /* first: it starts the LSI the updates need */
    IWDG1->KR = IWDG_KEY_ACCESS;
    IWDG1->PR = IWDG_PRESCALER_CODE;
    IWDG1->RLR = IWDG_RELOAD;
    while (IWDG1->SR != 0u && loops < 1000000u) {   /* a few LSI cycles: about 100 us */
        loops++;
    }
    IWDG1->KR = IWDG_KEY_RELOAD;        /* start counting from the new reload value */
}

void iwdg_kick(void)
{
    IWDG1->KR = IWDG_KEY_RELOAD;
}

#endif /* HOST_TEST */
