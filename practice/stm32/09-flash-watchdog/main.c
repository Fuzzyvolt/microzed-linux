/*
 * Project 09 - self-checks, the boot report, and the watchdog demo.
 * Given: do not change.
 *
 * Every boot:
 *   1. read RCC->RSR, decode the reset cause (part 1)
 *   2. erase and write the scratch sector 6 with your flash driver (part 2)
 *   3. load kata 16's settings store from sector 7, add 1 to the boot
 *      counter, store this boot's reset cause, save, load again
 *   4. start the watchdog (part 3), then kick it every 100 ms
 * Press w (or the USER button) to stop kicking: the IWDG resets the board,
 * and the next boot checks that the reset cause says so.
 */
#include <string.h>

#include "cycles.h"
#include "flash_wdg.h"
#include "hwcheck.h"
#include "settings_store.h"
#include "reset_checks.h"

#define ALL_RESET_FLAGS (RCC_RSR_CPURSTF | RCC_RSR_D1RSTF | RCC_RSR_D2RSTF | RCC_RSR_BORRSTF \
                         | RCC_RSR_PINRSTF | RCC_RSR_PORRSTF | RCC_RSR_SFTRSTF | RCC_RSR_IWDG1RSTF \
                         | RCC_RSR_WWDG1RSTF | RCC_RSR_LPWRRSTF)

#define FLASH_ERROR_FLAGS (FLASH_SR_WRPERR | FLASH_SR_PGSERR | FLASH_SR_STRBERR | FLASH_SR_INCERR \
                           | FLASH_SR_OPERR | FLASH_SR_RDPERR | FLASH_SR_RDSERR | FLASH_SR_SNECCERR \
                           | FLASH_SR_DBECCERR | FLASH_SR_CRCRDERR)

/* Set just before the watchdog test stops kicking. In .noinit (flash_wdg.ld),
 * so it is still there after the reset, but not after a power cut. */
#define WDG_TEST_MAGIC 0x57444754u      /* "WDGT" */
__attribute__((section(".noinit"))) static volatile uint32_t g_wdg_test;

/* ---------------- kata 16's store over your flash driver ---------------- */

/* The store counts its own sectors from 0; ours is the chip's sector 7. */
static int store_erase(void *ctx, uint32_t sector)
{
    (void)ctx;
    return flash_erase_sector(STORE_SECTOR + sector);
}

static int store_program(void *ctx, uint32_t sector, uint32_t offset, const uint8_t *data, uint32_t len)
{
    (void)ctx;
    return flash_program(FLASH_SECTOR_ADDR(STORE_SECTOR + sector) + offset, data, len);
}

/* Flash is memory-mapped: reading is a plain copy. */
static int store_read(void *ctx, uint32_t sector, uint32_t offset, uint8_t *data, uint32_t len)
{
    (void)ctx;
    memcpy(data, (const void *)(FLASH_SECTOR_ADDR(STORE_SECTOR + sector) + offset), len);
    return 0;
}

/* One sector: the simple setup. Kata 16's README says what that costs. */
static const flash_ops_t g_store_ops = {
    NULL, FLASH_SECTOR_BYTES, 1u, store_erase, store_program, store_read,
};

static settings_store_t g_store;

/* ---------------- helpers ---------------- */

static uint32_t count_not_ff(const uint8_t *p, uint32_t len)
{
    uint32_t n = 0;
    uint32_t i;

    for (i = 0; i < len; i++) {
        if (p[i] != 0xFFu) {
            n++;
        }
    }
    return n;
}

static uint32_t count_differences(const uint8_t *a, const uint8_t *b, uint32_t len)
{
    uint32_t n = 0;
    uint32_t i;

    for (i = 0; i < len; i++) {
        if (a[i] != b[i]) {
            n++;
        }
    }
    return n;
}

static void info(const char *text, uint32_t value, const char *unit)
{
    uart_puts("  info  ");
    uart_puts(text);
    uart_put_u32(value);
    uart_puts(unit);
    uart_puts("\n");
}

/* ---------------- part 1 on the chip ---------------- */

static reset_cause_t check_reset_flags(uint32_t raw)
{
    uint32_t flags;
    reset_cause_t cause;

    hw_section("part 1: this boot's reset flags");
    flags = reset_flags_read_and_clear();
    uart_puts("  info  RCC->RSR was ");
    uart_put_hex32(raw);
    uart_puts("\n");
    hw_check_u32("reset_flags_read_and_clear returns RCC->RSR", raw, flags);
    hw_check_u32("afterwards the flags are cleared", 0, RCC->RSR & ALL_RESET_FLAGS);
    hw_check_u32("and RMVF is back to 0", 0, RCC->RSR & RCC_RSR_RMVF);

    cause = reset_cause_decode(flags);
    uart_puts("  info  this boot's reset cause: ");
    uart_puts(reset_cause_name(cause));
    uart_puts("\n");

    if (g_wdg_test == WDG_TEST_MAGIC) {
        hw_section("the watchdog test of the last run");
        hw_check_true("RCC->RSR has IWDG1RSTF", (raw & RCC_RSR_IWDG1RSTF) != 0u);
        hw_check_true("reset_cause_decode says RESET_IWDG", cause == RESET_IWDG);
    }
    g_wdg_test = 0;
    return cause;
}

/* ---------------- part 2: the driver, on the scratch sector ---------------- */

static void check_flash_driver(void)
{
    const uint8_t *scratch = (const uint8_t *)FLASH_SECTOR_ADDR(SCRATCH_SECTOR);
    uint32_t base = FLASH_SECTOR_ADDR(SCRATCH_SECTOR);
    uint8_t buf[1u + 3u * FLASH_WORD_BYTES];
    uint32_t start;
    uint32_t i;
    int rc;

    for (i = 0; i < sizeof(buf); i++) {
        buf[i] = (uint8_t)(i * 7u + 1u);
    }

    hw_section("part 2: your flash driver, on the scratch sector 6 (0x080C0000)");
    hw_check_true("FLASH->CR1 is locked before", (FLASH->CR1 & FLASH_CR_LOCK) != 0u);

    start = cycles_now();
    rc = flash_erase_sector(SCRATCH_SECTOR);
    info("erasing 128 KB took ", (cycles_now() - start) / (SYSCLK_HZ / 1000u), " ms");
    hw_check_true("flash_erase_sector(6) returns 0", rc == 0);
    hw_check_dec("bytes of sector 6 that are not 0xFF after the erase", 0,
                 count_not_ff(scratch, FLASH_SECTOR_BYTES));
    hw_check_true("locked again after the erase", (FLASH->CR1 & FLASH_CR_LOCK) != 0u);
    hw_check_u32("SER and SNB cleared after the erase", 0, FLASH->CR1 & (FLASH_CR_SER | FLASH_CR_SNB));

    /* &buf[1] is not 4-byte aligned on purpose. */
    start = cycles_now();
    rc = flash_program(base, &buf[1], FLASH_WORD_BYTES);
    info("programming one flash word took ", (cycles_now() - start) / (SYSCLK_HZ / 1000000u), " us");
    hw_check_true("program 32 bytes at 0x080C0000 (data not aligned) returns 0", rc == 0);
    hw_check_dec("bytes that differ from the data", 0, count_differences(scratch, &buf[1], FLASH_WORD_BYTES));

    rc = flash_program(base + 2u * FLASH_WORD_BYTES, buf, 2u * FLASH_WORD_BYTES);
    hw_check_true("program 64 bytes (2 flash words) at 0x080C0040 returns 0", rc == 0);
    hw_check_dec("bytes that differ from the data", 0,
                 count_differences(&scratch[2u * FLASH_WORD_BYTES], buf, 2u * FLASH_WORD_BYTES));
    hw_check_dec("the flash word in between (0x080C0020) is still erased", 0,
                 count_not_ff(&scratch[FLASH_WORD_BYTES], FLASH_WORD_BYTES));

    hw_check_true("refused: an address not on a 32-byte boundary",
                  flash_program(base + 0x110u, buf, FLASH_WORD_BYTES) == -1);
    hw_check_true("refused: 20 bytes, not a whole flash word", flash_program(base + 0x100u, buf, 20u) == -1);
    hw_check_true("refused: 0 bytes", flash_program(base + 0x100u, buf, 0u) == -1);
    hw_check_dec("refused calls wrote nothing (0x080C0100..13F still erased)", 0,
                 count_not_ff(&scratch[0x100], 2u * FLASH_WORD_BYTES));

    hw_check_true("locked after programming", (FLASH->CR1 & FLASH_CR_LOCK) != 0u);
    hw_check_u32("PG cleared after programming", 0, FLASH->CR1 & FLASH_CR_PG);
    hw_check_u32("no error flags left in FLASH->SR1", 0, FLASH->SR1 & FLASH_ERROR_FLAGS);
}

/* ---------------- part 2: kata 16's store on sector 7 ---------------- */

static void check_store(reset_cause_t cause)
{
    settings_store_t again;
    settings_t s;
    ss_result_t rc;
    uint32_t slots = FLASH_SECTOR_BYTES / SS_SLOT_SIZE;

    hw_section("part 2: kata 16's settings store, on sector 7 (0x080E0000)");
    rc = ss_load(&g_store, &g_store_ops);
    uart_puts(rc == SS_OK ? "  info  ss_load: found a record\n"
                          : (rc == SS_DEFAULTS ? "  info  ss_load: no record yet, the defaults\n"
                                               : "  info  ss_load: flash error\n"));
    info("boots counted before this one: ", g_store.current.boot_count, "");
    uart_puts("  info  reset cause of the boot before: ");
    uart_puts(reset_cause_name((reset_cause_t)g_store.current.last_reset_cause));
    uart_puts("\n");
    hw_check_true("ss_load: no flash error", rc != SS_ERR_FLASH);

    s = g_store.current;
    s.boot_count++;
    s.last_reset_cause = (uint8_t)cause;
    rc = ss_save(&g_store, &s);
    hw_check_true("ss_save (with your flash_program) returns SS_OK", rc == SS_OK);
    info("saved as record number (seq) ", g_store.seq, "");
    info("slots used in sector 7: ", g_store.next_slot, "");
    info("slots before the next erase: ", slots - g_store.next_slot, "");

    (void)ss_load(&again, &g_store_ops);
    hw_check_dec("load again: boot_count", s.boot_count, again.current.boot_count);
    hw_check_dec("load again: last_reset_cause", (uint32_t)cause, again.current.last_reset_cause);
}

/* ---------------- part 3 ---------------- */

static void check_watchdog(void)
{
    uint32_t loops = 0;
    uint32_t start;
    uint32_t last_kick;

    hw_section("part 3: the independent watchdog");
    iwdg_start();
    while (IWDG1->SR != 0u && loops < 1000000u) {
        loops++;
    }
    hw_check_true("the LSI oscillator runs (starting the IWDG switched it on)",
                  (RCC->CSR & RCC_CSR_LSIRDY) != 0u);
    hw_check_dec("IWDG1->PR = 3 (LSI / 32)", IWDG_PRESCALER_CODE, IWDG1->PR & IWDG_PR_PR);
    hw_check_dec("IWDG1->RLR = 999 (1000 counts)", IWDG_RELOAD, IWDG1->RLR & IWDG_RLR_RL);

    uart_puts("  info  kicking every 100 ms for 2 s. If the board restarts now, iwdg_kick() doesn't work.\n");
    start = tick_ms();
    last_kick = start;
    while ((uint32_t)(tick_ms() - start) < 2000u) {
        if ((uint32_t)(tick_ms() - last_kick) >= 100u) {
            last_kick = tick_ms();
            iwdg_kick();
        }
    }
    hw_pass("still running after 2 s with kicks (the timeout is about 1 s)");
}

/* ---------------- the demo ---------------- */

static void run_demo(void)
{
    uint32_t last_kick = tick_ms();
    uint32_t last_print = 0;
    uint32_t stopped_at = 0;
    bool stopped = false;

    uart_puts("\nRunning, the watchdog is kicked every 100 ms. Keys in picocom:\n"
              "  w (or the USER button)  stop kicking: the IWDG resets the board in about 1 s\n"
              "  r                       software reset (NVIC_SystemReset), to compare\n");
    for (;;) {
        int c = uart_try_getc();
        uint32_t now = tick_ms();

        if (!stopped && (uint32_t)(now - last_kick) >= 100u) {
            last_kick = now;
            iwdg_kick();
            led_toggle(LED_GREEN);
        }
        if (!stopped && (c == 'w' || button_raw())) {
            stopped = true;
            stopped_at = now;
            last_print = now;
            g_wdg_test = WDG_TEST_MAGIC;
            uart_puts("\nNo more kicks. ms since the last one:");
        }
        if (stopped && (uint32_t)(now - last_print) >= 100u) {
            last_print = now;
            uart_puts(" ");
            uart_put_u32(now - stopped_at);
        }
        if (c == 'r') {
            uart_puts("\nNVIC_SystemReset()\n");
            tick_wait_ms(5);            /* let the UART finish */
            NVIC_SystemReset();
        }
    }
}

int main(void)
{
    uint32_t raw = RCC->RSR;            /* before anything else */
    reset_cause_t cause;

    uart_init();
    led_init();
    tick_init();
    cycles_init();
    button_init();
    uart_puts("\n\n######## Project 09 - flash, the reset cause, the watchdog\n");

    check_reset_decoding();
    cause = check_reset_flags(raw);

    /* Erasing sector 6 at every boot is fine when a person presses RESET.
     * In a reset loop (a watchdog that is never kicked) it would wear the
     * sector out in hours, so skip it after a watchdog or software reset. */
    if ((raw & (RCC_RSR_IWDG1RSTF | RCC_RSR_WWDG1RSTF | RCC_RSR_SFTRSTF)) == 0u) {
        check_flash_driver();
    } else {
        uart_puts("\n  info  part 2's scratch-sector checks skipped after a watchdog or software\n"
                  "        reset (no erase in a reset loop). Press RESET to run them.\n");
    }
    check_store(cause);
    check_watchdog();
    hw_summary();
    led_set(LED_RED, g_hw_checks_failed != 0);

    run_demo();
}
