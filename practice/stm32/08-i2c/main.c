/*
 * Project 08 - self-checks on the board's I2C4 bus, then a small menu to
 * look at the bus with a scope. Given: do not change.
 *
 * The devices (sources in i2c.h and README.md):
 *   WM8994 audio codec, 0x1A: 16-bit registers, MSB first. R0 = 0x8994.
 *   Touch controller: FT5336 at 0x38 (register 0xA8 = 0x51), or a GT911
 *   at 0x5D or 0x14 on newer boards. Only reported, not checked.
 */
#include <stddef.h>

#include "cycles.h"
#include "hwcheck.h"
#include "i2c.h"

#define WM8994_ADDR         0x1Au
#define WM8994_REG_ID       0x0000u     /* "software reset" register: reads the device ID */
#define WM8994_ID           0x8994u
#define WM8994_REG_IN1L     0x0018u     /* R24, left line input 1&2 volume; nothing is powered, so harmless */
#define WM8994_IN1L_RESET   0x008Bu     /* its reset value: muted, volume 0x0B */

#define FT5336_ADDR         0x38u
#define FT5336_REG_CHIP_ID  0xA8u
#define FT5336_CHIP_ID      0x51u
#define GT911_ADDR          0x5Du
#define GT911_ADDR_ALT      0x14u

#define MAX_FOUND           16u

static uint8_t g_found[MAX_FOUND];
static uint32_t g_found_count;

/* ---------------- helpers ---------------- */

static const char *status_name(i2c_status_t s)
{
    switch (s) {
    case I2C_OK:        return "OK";
    case I2C_NACK:      return "NACK";
    case I2C_TIMEOUT:   return "TIMEOUT";
    case I2C_BUS_ERROR: return "BUS_ERROR";
    case I2C_ARB_LOST:  return "ARB_LOST";
    case I2C_BUSY:      return "BUSY";
    case I2C_BAD_ARG:   return "BAD_ARG";
    case I2C_BUS_STUCK: return "BUS_STUCK";
    default:            return "(not an i2c_status_t)";
    }
}

static void check_status(const char *what, i2c_status_t expected, i2c_status_t actual)
{
    if (expected == actual) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected ");
        uart_puts(status_name(expected));
        uart_puts(", got ");
        uart_puts(status_name(actual));
        uart_puts("\n");
    }
}

static void info(const char *text)
{
    uart_puts("  info  ");
    uart_puts(text);
}

static void put_hex8(uint32_t value)
{
    static const char hex[] = "0123456789abcdef";

    uart_putc(hex[(value >> 4) & 0xFu]);
    uart_putc(hex[value & 0xFu]);
}

static uint32_t us_since(uint32_t start_cycles)
{
    return (uint32_t)(cycles_now() - start_cycles) / (SYSCLK_HZ / 1000000u);
}

static i2c_status_t wm8994_read(uint16_t reg, uint16_t *value)
{
    uint8_t buf[2] = { 0, 0 };
    i2c_status_t status = i2c_read_regs(WM8994_ADDR, reg, 2u, buf, 2u);

    *value = (uint16_t)(((uint32_t)buf[0] << 8) | buf[1]);     /* MSB first */
    return status;
}

static i2c_status_t wm8994_write(uint16_t reg, uint16_t value)
{
    uint8_t buf[2] = { (uint8_t)(value >> 8), (uint8_t)value };

    return i2c_write_reg(WM8994_ADDR, reg, 2u, buf, 2u);
}

static bool lines_high(void)
{
    uint32_t both = (1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN);

    return (GPIOF->IDR & both) == both;
}

static uint32_t pin_mode(uint32_t pin)
{
    return (GPIOF->MODER >> (pin * 2u)) & 3u;
}

static void check_codec_answers(const char *what)
{
    uint16_t id = 0;
    i2c_status_t status = wm8994_read(WM8994_REG_ID, &id);

    if (status == I2C_OK && id == WM8994_ID) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts(status_name(status));
        uart_puts(", ID ");
        uart_put_hex32(id);
        uart_puts("\n");
    }
}

/* ---------------- part 1: no hardware ---------------- */

static void check_logic(void)
{
    hw_section("part 1: TIMINGR, errors, reserved addresses (no hardware)");
    hw_check_u32("i2c_timingr_100k(16 MHz) = RM0468's table value", 0x30420F13u, i2c_timingr_100k(16000000u));
    hw_check_u32("i2c_timingr_100k(64 MHz), this board", 0xF0420F13u, i2c_timingr_100k(64000000u));
    hw_check_u32("i2c_timingr_100k(4 MHz): PRESC 0", 0x00420F13u, i2c_timingr_100k(4000000u));
    hw_check_u32("i2c_timingr_100k(48 MHz)", 0xB0420F13u, i2c_timingr_100k(48000000u));
    hw_check_u32("100 MHz needs PRESC 24 > 15: 0", 0u, i2c_timingr_100k(100000000u));
    hw_check_u32("10 MHz is not a multiple of 4 MHz: 0", 0u, i2c_timingr_100k(10000000u));
    hw_check_u32("0 Hz: 0", 0u, i2c_timingr_100k(0u));

    check_status("ISR = 0: OK", I2C_OK, i2c_error_from_isr(0u));
    check_status("NACKF: NACK", I2C_NACK, i2c_error_from_isr(I2C_ISR_NACKF));
    check_status("BERR: BUS_ERROR", I2C_BUS_ERROR, i2c_error_from_isr(I2C_ISR_BERR));
    check_status("ARLO: ARB_LOST", I2C_ARB_LOST, i2c_error_from_isr(I2C_ISR_ARLO));
    check_status("NACKF + BERR: BUS_ERROR comes first", I2C_BUS_ERROR,
                 i2c_error_from_isr(I2C_ISR_NACKF | I2C_ISR_BERR));
    check_status("NACKF + ARLO: ARB_LOST comes first", I2C_ARB_LOST,
                 i2c_error_from_isr(I2C_ISR_NACKF | I2C_ISR_ARLO));
    check_status("TXE + TXIS + STOPF + BUSY are not errors", I2C_OK,
                 i2c_error_from_isr(I2C_ISR_TXE | I2C_ISR_TXIS | I2C_ISR_STOPF | I2C_ISR_BUSY));

    hw_check_true("0x00 (general call) is reserved", i2c_addr_reserved(0x00u));
    hw_check_true("0x07 is reserved", i2c_addr_reserved(0x07u));
    hw_check_true("0x08 is not", !i2c_addr_reserved(0x08u));
    hw_check_true("0x77 is not", !i2c_addr_reserved(0x77u));
    hw_check_true("0x78 (10-bit addressing) is reserved", i2c_addr_reserved(0x78u));
    hw_check_true("0x7F is reserved", i2c_addr_reserved(0x7Fu));
    hw_check_true("0x80 is not a 7-bit address: reserved", i2c_addr_reserved(0x80u));
}

/* ---------------- init ---------------- */

static void check_init(void)
{
    uint32_t afr;

    hw_section("i2c_init: registers and lines");
    i2c_init();
    hw_check_dec("RCC D3CCIPR I2C4SEL = 0 (PCLK4)", 0u,
                 (RCC->D3CCIPR & RCC_D3CCIPR_I2C4SEL) >> RCC_D3CCIPR_I2C4SEL_Pos);
    hw_check_dec("PF14 (SCL) MODER = 2 (alternate function)", 2u, pin_mode(I2C_SCL_PIN));
    hw_check_dec("PF15 (SDA) MODER = 2 (alternate function)", 2u, pin_mode(I2C_SDA_PIN));
    hw_check_true("PF14 and PF15 are open-drain (OTYPER)",
                  (GPIOF->OTYPER & ((1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN)))
                  == ((1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN)));
    afr = GPIOF->AFR[1];
    hw_check_dec("PF14 AF = 4", I2C_AF, (afr >> ((I2C_SCL_PIN - 8u) * 4u)) & 0xFu);
    hw_check_dec("PF15 AF = 4", I2C_AF, (afr >> ((I2C_SDA_PIN - 8u) * 4u)) & 0xFu);
    hw_check_u32("I2C4->TIMINGR", 0xF0420F13u, I2C4->TIMINGR);
    hw_check_true("I2C4->CR1 PE is set", (I2C4->CR1 & I2C_CR1_PE) != 0u);
    hw_check_true("ISR BUSY is clear (the bus is idle)", (I2C4->ISR & I2C_ISR_BUSY) == 0u);
    hw_check_true("SCL and SDA read high (pull-ups work, nobody holds the bus)", lines_high());
}

/* ---------------- the codec ---------------- */

static void check_codec(void)
{
    uint8_t buf[4] = { 0, 0, 0, 0 };
    uint16_t id = 0;
    uint16_t value = 0;
    uint32_t i;
    uint32_t ok = 0;
    uint32_t start;
    uint32_t us;

    hw_section("the WM8994 codec at 0x1A");
    check_status("i2c_probe(0x1A): somebody ACKs", I2C_OK, i2c_probe(WM8994_ADDR));

    start = cycles_now();
    check_status("read register 0x0000 (2 bytes)", I2C_OK, wm8994_read(WM8994_REG_ID, &id));
    us = us_since(start);
    hw_check_u32("... it is the ID, 0x8994", WM8994_ID, id);
    hw_check_range("... 54 SCL clocks took 450..800 us (SCL about 100 kHz)", 450u, 800u, us);
    if (us > 0u) {
        info("measured: ");
        uart_put_u32(us);
        uart_puts(" us, so SCL is about ");
        uart_put_u32(54000u / us);
        uart_puts(" kHz (start, repeated start and stop add a little)\n");
    }

    for (i = 0; i < 50u; i++) {
        if (wm8994_read(WM8994_REG_ID, &id) == I2C_OK && id == WM8994_ID) {
            ok++;
        }
    }
    hw_check_dec("50 reads in a row: all OK and all 0x8994", 50u, ok);

    check_status("4 bytes from 0x0000 (two registers in one read)", I2C_OK,
                 i2c_read_regs(WM8994_ADDR, WM8994_REG_ID, 2u, buf, 4u));
    hw_check_u32("... MSB first: byte 0 = 0x89", 0x89u, buf[0]);
    hw_check_u32("... byte 1 = 0x94", 0x94u, buf[1]);

    check_status("write register 0x0018 = 0x0085", I2C_OK, wm8994_write(WM8994_REG_IN1L, 0x0085u));
    check_status("... read it back", I2C_OK, wm8994_read(WM8994_REG_IN1L, &value));
    hw_check_u32("... low byte (mute, volume) = 0x85", 0x85u, value & 0xFFu);
    check_status("write the reset value 0x008B back", I2C_OK, wm8994_write(WM8994_REG_IN1L, WM8994_IN1L_RESET));
    check_status("... read it back", I2C_OK, wm8994_read(WM8994_REG_IN1L, &value));
    hw_check_u32("... low byte = 0x8B", 0x8Bu, value & 0xFFu);
}

/* ---------------- scan ---------------- */

static bool was_found(uint32_t addr)
{
    uint32_t i;

    for (i = 0; i < g_found_count && i < MAX_FOUND; i++) {
        if (g_found[i] == addr) {
            return true;
        }
    }
    return false;
}

/* Like Linux's i2cdetect: "--" nobody, the address if somebody ACKed, blank if reserved. */
static void print_grid(void)
{
    uint32_t row;
    uint32_t col;

    uart_puts("       0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\n");
    for (row = 0; row < 0x80u; row += 16u) {
        uart_puts("  ");
        put_hex8(row);
        uart_puts(":");
        for (col = 0; col < 16u; col++) {
            uint32_t addr = row + col;

            if (i2c_addr_reserved(addr)) {
                uart_puts("   ");
            } else if (was_found(addr)) {
                uart_puts(" ");
                put_hex8(addr);
            } else {
                uart_puts(" --");
            }
        }
        uart_puts("\n");
    }
}

static void print_touch_info(void)
{
    uint8_t chip_id = 0;

    if (was_found(FT5336_ADDR)) {
        info("0x38: touch controller (FT5336 family), chip ID register: ");
        if (i2c_read_regs(FT5336_ADDR, FT5336_REG_CHIP_ID, 1u, &chip_id, 1u) == I2C_OK) {
            uart_puts("0x");
            put_hex8(chip_id);
            uart_puts(chip_id == FT5336_CHIP_ID ? " (FT5336)\n" : " (another FocalTech chip)\n");
        } else {
            uart_puts("read failed\n");
        }
    } else if (was_found(GT911_ADDR) || was_found(GT911_ADDR_ALT)) {
        info("0x5d or 0x14: touch controller (GT911, on newer boards)\n");
    } else {
        info("no touch controller seen (fine: only the codec is checked)\n");
    }
}

static void check_scan(void)
{
    uint8_t again[MAX_FOUND];
    uint32_t count_again;
    uint32_t start;
    uint32_t ms;
    uint32_t i;
    bool same;

    hw_section("scan: who is on the bus?");
    start = tick_ms();
    g_found_count = i2c_scan(g_found, MAX_FOUND);
    ms = (uint32_t)(tick_ms() - start);
    print_grid();
    hw_check_true("the codec (0x1a) is in the scan", was_found(WM8994_ADDR));
    hw_check_range("112 probes took less than 100 ms (no address hung)", 0u, 100u, ms);
    print_touch_info();

    count_again = i2c_scan(again, MAX_FOUND);
    same = (count_again == g_found_count);
    for (i = 0; same && i < g_found_count && i < MAX_FOUND; i++) {
        same = (again[i] == g_found[i]);
    }
    hw_check_true("a second scan finds the same addresses", same);
}

/* ---------------- NACK and bad arguments ---------------- */

static uint8_t empty_address(void)
{
    uint32_t addr;

    for (addr = 0x40u; addr <= 0x77u; addr++) {
        if (!was_found(addr)) {
            return (uint8_t)addr;
        }
    }
    return 0x77u;
}

static void check_nack(void)
{
    uint8_t buf[2] = { 0, 0 };
    uint8_t nobody = empty_address();
    uint32_t start;
    uint32_t nacks = 0;
    uint32_t i;

    hw_section("errors: an address with nobody there, bad arguments");
    info("nobody answered at 0x");
    put_hex8(nobody);
    uart_puts(" in the scan: using it\n");

    start = cycles_now();
    check_status("i2c_read_regs there returns NACK", I2C_NACK, i2c_read_regs(nobody, 0x00u, 1u, buf, 2u));
    hw_check_range("... in under 1000 us (no waiting for a timeout)", 0u, 999u, us_since(start));
    check_status("i2c_write_reg there returns NACK", I2C_NACK, i2c_write_reg(nobody, 0x00u, 1u, buf, 1u));
    check_status("i2c_probe there returns NACK", I2C_NACK, i2c_probe(nobody));
    hw_check_u32("after the NACK: NACKF, STOPF and BUSY are clear", 0u,
                 I2C4->ISR & (I2C_ISR_NACKF | I2C_ISR_STOPF | I2C_ISR_BUSY));
    hw_check_u32("... and CR2 is 0 (no START or STOP left pending)", 0u, I2C4->CR2);
    check_codec_answers("then the codec answers at once");

    for (i = 0; i < 100u; i++) {
        if (i2c_probe(nobody) == I2C_NACK) {
            nacks++;
        }
    }
    hw_check_dec("100 probes of nobody: 100 NACKs", 100u, nacks);
    check_codec_answers("then the codec still answers");

    check_status("read of 0 bytes: BAD_ARG", I2C_BAD_ARG, i2c_read_regs(WM8994_ADDR, 0u, 2u, buf, 0u));
    check_status("read of 256 bytes: BAD_ARG", I2C_BAD_ARG, i2c_read_regs(WM8994_ADDR, 0u, 2u, buf, 256u));
    check_status("register size 3: BAD_ARG", I2C_BAD_ARG, i2c_read_regs(WM8994_ADDR, 0u, 3u, buf, 2u));
    check_status("address 0x80: BAD_ARG", I2C_BAD_ARG, i2c_probe(0x80u));
    check_status("write 2 + 254 bytes (> 255): BAD_ARG", I2C_BAD_ARG,
                 i2c_write_reg(WM8994_ADDR, 0u, 2u, buf, 254u));
    check_status("write data NULL with len 2: BAD_ARG", I2C_BAD_ARG,
                 i2c_write_reg(WM8994_ADDR, 0u, 2u, NULL, 2u));
}

/* ---------------- timeouts ---------------- */

static void check_timeout(void)
{
    uint16_t id = 0;
    uint32_t start;
    i2c_status_t status;

    hw_section("timeouts: a flag that never comes");
    info("switching the I2C off behind the driver's back (CR1 PE = 0): TXIS can't come\n");
    I2C4->CR1 &= ~I2C_CR1_PE;
    start = tick_ms();
    status = wm8994_read(WM8994_REG_ID, &id);
    check_status("the read returns TIMEOUT", I2C_TIMEOUT, status);
    hw_check_range("... after 10 to 32 ms (I2C_TIMEOUT_MS, not forever)",
                   I2C_TIMEOUT_MS, 3u * I2C_TIMEOUT_MS + 2u, (uint32_t)(tick_ms() - start));
    hw_check_true("after a TIMEOUT the driver reset the peripheral: PE is on", (I2C4->CR1 & I2C_CR1_PE) != 0u);
    check_codec_answers("then the codec answers");
}

/* ---------------- bus recovery ---------------- */

/*
 * Bit-banging, to cut a read off in the middle of a byte. The pins become
 * GPIO open-drain outputs: BSRR "set" releases a line (the pull-up makes it
 * high), "reset" pulls it low.
 */
static void bb_delay(void)
{
    cycles_wait(I2C_HALF_BIT_CYCLES);
}

static void bb_line(uint32_t pin, bool high)
{
    GPIOF->BSRR = high ? (1uL << pin) : (1uL << (pin + 16u));
}

static bool bb_write_byte(uint8_t byte)
{
    uint32_t bit;
    bool ack;

    for (bit = 0; bit < 8u; bit++) {
        bb_line(I2C_SDA_PIN, (byte & (0x80u >> bit)) != 0u);
        bb_delay();
        bb_line(I2C_SCL_PIN, true);
        bb_delay();
        bb_line(I2C_SCL_PIN, false);
    }
    bb_line(I2C_SDA_PIN, true);             /* release SDA: the device answers */
    bb_delay();
    bb_line(I2C_SCL_PIN, true);
    bb_delay();
    ack = (GPIOF->IDR & (1uL << I2C_SDA_PIN)) == 0u;
    bb_line(I2C_SCL_PIN, false);
    return ack;
}

/*
 * S 0x34 A 0x00 A 0x00 A Sr 0x35 A, then ONE clock of the data byte 0x89
 * (1000 1001), and stop with SCL low. The codec now drives bit 6, a 0, and
 * waits for a clock that never comes: SDA is stuck low. This is what a
 * reset of the MCU in the middle of a read does.
 */
static bool make_sda_stuck(void)
{
    const uint32_t two_bits = (3uL << (I2C_SCL_PIN * 2u)) | (3uL << (I2C_SDA_PIN * 2u));
    bool acks;

    GPIOF->BSRR = (1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN);
    GPIOF->MODER = (GPIOF->MODER & ~two_bits) | (1uL << (I2C_SCL_PIN * 2u)) | (1uL << (I2C_SDA_PIN * 2u));
    bb_delay();

    bb_line(I2C_SDA_PIN, false);            /* START */
    bb_delay();
    bb_line(I2C_SCL_PIN, false);
    acks = bb_write_byte((uint8_t)(WM8994_ADDR << 1));
    acks = acks && bb_write_byte(0x00u);
    acks = acks && bb_write_byte(0x00u);

    bb_line(I2C_SDA_PIN, true);             /* repeated START */
    bb_delay();
    bb_line(I2C_SCL_PIN, true);
    bb_delay();
    bb_line(I2C_SDA_PIN, false);
    bb_delay();
    bb_line(I2C_SCL_PIN, false);
    acks = acks && bb_write_byte((uint8_t)((WM8994_ADDR << 1) | 1u));

    bb_delay();                             /* data bit 7 (a 1), then stop clocking */
    bb_line(I2C_SCL_PIN, true);
    bb_delay();
    bb_line(I2C_SCL_PIN, false);
    bb_delay();

    return acks && (GPIOF->IDR & (1uL << I2C_SDA_PIN)) == 0u;
}

static void check_recovery(void)
{
    uint16_t id = 0;
    uint32_t start;
    i2c_status_t status;

    hw_section("bus recovery: the codec holds SDA low");
    hw_check_true("set-up: a read cut off after 1 bit, SDA is stuck low", make_sda_stuck());
    check_status("i2c_bus_recover returns OK", I2C_OK, i2c_bus_recover());
    hw_check_true("... SCL and SDA are high again", lines_high());
    hw_check_true("... the pins are back on the I2C (AF mode)",
                  pin_mode(I2C_SCL_PIN) == 2u && pin_mode(I2C_SDA_PIN) == 2u);
    check_codec_answers("... and the codec answers");

    hw_check_true("set-up again: SDA stuck low", make_sda_stuck());
    i2c_init();
    start = tick_ms();
    status = wm8994_read(WM8994_REG_ID, &id);
    hw_check_range("a read with SDA stuck comes back within 32 ms (no hang)",
                   0u, 3u * I2C_TIMEOUT_MS + 2u, (uint32_t)(tick_ms() - start));
    info("it returned ");
    uart_puts(status_name(status));
    uart_puts(" (the hardware tries a START; what it sees depends on when)\n");
    check_status("i2c_bus_recover returns OK", I2C_OK, i2c_bus_recover());
    check_codec_answers("... and the codec answers");
}

/* ---------------- demo: something to look at with a scope ---------------- */

static void demo_read_once(void)
{
    uint16_t id = 0;
    i2c_status_t status = wm8994_read(WM8994_REG_ID, &id);

    uart_puts("  read 0x0000: ");
    uart_puts(status_name(status));
    uart_puts(", ");
    uart_put_hex32(id);
    uart_puts("\n");
}

static void demo(void)
{
    bool looping = false;
    uint32_t next_ms = tick_ms();
    uint8_t nobody = empty_address();

    uart_puts("\nKeys (for the scope or logic analyser, see README.md):\n"
              "  i  read the codec ID once (one burst: trigger on it)\n"
              "  n  probe an empty address (see a NACK)\n"
              "  s  scan the bus again\n"
              "  l  loop: read the ID every 10 ms; l again stops\n");
    for (;;) {
        int c = uart_try_getc();

        if (c == 'i') {
            demo_read_once();
        } else if (c == 'n') {
            uart_puts("  probe 0x");
            put_hex8(nobody);
            uart_puts(": ");
            uart_puts(status_name(i2c_probe(nobody)));
            uart_puts("\n");
        } else if (c == 's') {
            g_found_count = i2c_scan(g_found, MAX_FOUND);
            print_grid();
        } else if (c == 'l') {
            looping = !looping;
            uart_puts(looping ? "  looping\n" : "  stopped\n");
        }
        if (looping && (int32_t)(tick_ms() - next_ms) >= 0) {
            uint16_t id = 0;

            next_ms = tick_ms() + 10u;
            if (wm8994_read(WM8994_REG_ID, &id) != I2C_OK || id != WM8994_ID) {
                uart_puts("  loop: read failed\n");
            }
        }
    }
}

int main(void)
{
    uart_init();
    led_init();
    tick_init();
    cycles_init();
    uart_puts("\n\n######## Project 08 - I2C master on I2C4 (WM8994 codec at 0x1A)\n");

    check_logic();
    check_init();
    check_codec();
    check_scan();
    check_nack();
    check_timeout();
    check_recovery();
    hw_summary();

    led_set(LED_RED, g_hw_checks_failed != 0);
    led_set(LED_GREEN, g_hw_checks_failed == 0);
    demo();
}
