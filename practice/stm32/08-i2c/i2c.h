/*
 * i2c.h - project 08: an I2C master driver, registers only.
 * Do not change this file; write exercise.c.
 *
 * The board's I2C4 bus already has an audio codec on it (a WM8994, at
 * 7-bit address 0x1A) and the touch-panel controller, so you need no wires:
 *
 *        3V3      3V3
 *         |        |
 *        [R]      [R]          pull-ups: a line is HIGH unless someone pulls it LOW
 *         |        |
 *  PF14 --+--SCL---+-------+-----------+---- CN4 D15 (Arduino header)
 *  PF15 -----SDA---+-------+-----------+---- CN4 D14
 *  (I2C4, AF4)     |       |
 *               WM8994   touch panel
 *               0x1A     0x38 (FT5336) or 0x5D / 0x14 (GT911)
 *
 * Pins and AF: ST's BSP (stm32h735g_discovery_bus.h): I2C4 SCL = PF14,
 * SDA = PF15, both GPIO_AF4_I2C4, open-drain. CN4 D15/D14: ST's example
 * I2C_TwoBoards_ComPolling for this board.
 * Codec address: BSP AUDIO_I2C_ADDRESS 0x34, which is the 8-bit form
 * (0x1A << 1). Its register 0x0000 reads 0x8994 (WM8994_ID in ST's wm8994
 * driver). Register addresses and values are 16 bits, MSB first.
 *
 * ------------------------------------------------------------------------
 * Part 1: logic with no hardware (main.c also tests it; it runs on a laptop)
 *
 * i2c_timingr_100k(kernel_hz): the TIMINGR value for 100 kHz.
 *
 *   31   28 27 24 23   20 19   16 15       8 7        0
 *   [PRESC ][ -- ][SCLDEL][SDADEL][  SCLH   ][  SCLL   ]
 *
 *   All the times count in "prescaled ticks": tPRESC = (PRESC + 1) / kernel_hz.
 *   Use the values of RM0468's example table for 100 kHz, which need a
 *   250 ns tick (4 MHz):
 *     PRESC  = kernel_hz / 4 MHz - 1
 *     SCLL   = 19  (19 + 1) x 250 ns = 5.0 us  SCL low   (spec: >= 4.7 us)
 *     SCLH   = 15  (15 + 1) x 250 ns = 4.0 us  SCL high  (spec: >= 4.0 us)
 *     SDADEL = 2         2 x 250 ns = 500 ns   wait after SCL falls before changing SDA
 *     SCLDEL = 4    (4 + 1) x 250 ns = 1.25 us SDA stable before SCL rises
 *   Return 0 (no valid timing) if kernel_hz is 0, is not a multiple of
 *   4 MHz, or needs PRESC > 15.
 *   Example: 16 MHz -> PRESC 3 -> 0x30420F13 (RM0468's table).
 *
 * i2c_error_from_isr(isr): which error, if any, the ISR value shows.
 *   BERR -> I2C_BUS_ERROR, else ARLO -> I2C_ARB_LOST, else NACKF -> I2C_NACK,
 *   else I2C_OK. Other bits (TXIS, BUSY, ...) are not errors.
 *
 * i2c_addr_reserved(addr7): true for 0x00..0x07 and 0x78..0x7F (the I2C
 *   spec reserves them: general call, CBUS, 10-bit addressing, ...) and
 *   for anything above 0x7F (not a 7-bit address). A scan skips them.
 *
 * ------------------------------------------------------------------------
 * Part 2: the driver (RM0468, "Inter-integrated circuit interface (I2C)")
 *
 * The STM32H7's I2C does the bit timing, START, address, ACK and STOP in
 * hardware. You tell it, in ONE write to CR2, what the next transfer is:
 *
 *   CR2 = (addr7 << 1)                     SADD: the 7-bit address in bits 7..1
 *       | I2C_CR2_RD_WRN (read) or nothing (write)
 *       | (n << I2C_CR2_NBYTES_Pos)        how many bytes, 0..255
 *       | I2C_CR2_AUTOEND or nothing       STOP after n bytes, or stop and wait (TC)
 *       | I2C_CR2_START                    go
 *
 * then feed or empty it byte by byte, watching ISR:
 *   TXIS   send the next byte: write it to TXDR
 *   RXNE   a byte arrived: read it from RXDR
 *   TC     n bytes done, AUTOEND was off: SCL is held low until you write CR2 again
 *   STOPF  a STOP was sent: the transfer is over. Clear it: ICR = I2C_ICR_STOPCF
 *   NACKF  the device answered NACK. The hardware sends a STOP by itself.
 *          Clear it: ICR = I2C_ICR_NACKCF
 *   BERR, ARLO  bus error, arbitration lost (another master, or a glitch)
 *   BUSY   the bus is between a START and a STOP (anyone's)
 *
 * i2c_write_reg:  S addr+W A reg A data A ... data A P
 *     CR2 = SADD | NBYTES(reg_size + len) | AUTOEND | START
 *     each byte (register MSB first, then data): wait TXIS, TXDR = byte
 *     wait STOPF, clear it
 *
 * i2c_read_regs:  S addr+W A reg A Sr addr+R A d0 A d1 ... dn NA P
 *     CR2 = SADD | NBYTES(reg_size) | START             no AUTOEND
 *     each register byte: wait TXIS, TXDR = byte
 *     wait TC                                           sent; SCL held low
 *     CR2 = SADD | RD_WRN | NBYTES(len) | AUTOEND | START    the repeated start (Sr)
 *     each byte: wait RXNE, data[i] = RXDR
 *     wait STOPF, clear it
 *
 * i2c_probe:      S addr+W A/NA P   ("is anybody at this address?")
 *     CR2 = SADD | AUTOEND | START                      NBYTES = 0
 *     wait STOPF: I2C_OK if it came without NACKF, else I2C_NACK
 *
 * Rules for every function:
 *   - Every wait has a timeout: I2C_TIMEOUT_MS, measured with tick_ms().
 *     A wait looks for errors (i2c_error_from_isr) BEFORE the flag it wants:
 *     after a NACK, STOPF comes too, and a probe would call that a success.
 *   - Before START: clear old flags (ICR), and if BUSY is set, wait for it
 *     to clear (with the timeout): I2C_BUSY if it doesn't.
 *   - After an error, leave the peripheral ready for the next call:
 *       NACK:  clear NACKF, wait for STOPF (if it doesn't come, set
 *              CR2 STOP and wait again), clear STOPF
 *       TIMEOUT, BUS_ERROR, ARB_LOST, or a STOP that never came:
 *              reset the peripheral: CR2 = 0, CR1 PE = 0, read until
 *              PE reads 0, PE = 1 (RM0468: "software reset")
 *     then flush TXDR (ISR = I2C_ISR_TXE) and CR2 = 0.
 *   - Bad arguments give I2C_BAD_ARG and touch nothing: addr7 > 0x7F,
 *     reg_size not 1 or 2, read len 0 or > 255, write reg_size + len > 255,
 *     data NULL with len > 0.
 *
 * i2c_bus_recover: a device can hold SDA low forever, if the MCU was reset
 *   (or a transfer was cut off) in the middle of a byte the device was
 *   sending. The I2C peripheral can't make a START then. The fix (I2C spec
 *   UM10204, "Bus clear"; Linux does the same):
 *     1. PF14, PF15 as GPIO open-drain outputs, both released (BSRR high)
 *     2. while SDA (GPIOF->IDR bit 15) reads low, at most 9 times:
 *          SCL low, wait half a bit, SCL high, wait half a bit
 *        (each clock lets the device shift out one more bit; by the 9th it
 *        has finished its byte and releases SDA for the ACK)
 *     3. a STOP: SCL low, SDA low, wait, SCL high, wait, SDA high, wait
 *     4. i2c_init() again (pins back to I2C, peripheral reset)
 *   Returns I2C_OK if SDA reads high at the end of step 3, else I2C_BUS_STUCK.
 *   Half a bit at 100 kHz is 5 us: cycles_wait(I2C_HALF_BIT_CYCLES)
 *   (cycles.h; main.c calls cycles_init() first).
 */
#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

#define I2C_SCL_PIN         14u         /* PF14 = I2C4_SCL */
#define I2C_SDA_PIN         15u         /* PF15 = I2C4_SDA */
#define I2C_AF              4u          /* AF4 = I2C4 on both pins */
#define I2C_KERNEL_HZ       64000000u   /* I2C4's kernel clock: PCLK4 (D3CCIPR I2C4SEL = 00) */
#define I2C_TIMEOUT_MS      10u         /* per wait; a whole byte takes 0.09 ms at 100 kHz */
#define I2C_HALF_BIT_CYCLES (SYSCLK_HZ / 200000u)   /* 5 us, for i2c_bus_recover */

typedef enum {
    I2C_OK = 0,
    I2C_NACK,           /* no ACK: nobody at that address, or the device refused a byte */
    I2C_TIMEOUT,        /* a flag never came */
    I2C_BUS_ERROR,      /* BERR: a START or STOP in the wrong place */
    I2C_ARB_LOST,       /* ARLO: SDA was low when we released it high */
    I2C_BUSY,           /* the bus stayed busy before our START */
    I2C_BAD_ARG,        /* see the rules above */
    I2C_BUS_STUCK       /* i2c_bus_recover: SDA still low after 9 clocks */
} i2c_status_t;

/* ---- part 1: no hardware ---- */
uint32_t i2c_timingr_100k(uint32_t kernel_hz);
i2c_status_t i2c_error_from_isr(uint32_t isr);
bool i2c_addr_reserved(uint32_t addr7);

/* ---- part 2: the driver ---- */
void i2c_init(void);        /* clocks, pins, kernel clock, reset, TIMINGR, PE = 1 */
i2c_status_t i2c_probe(uint8_t addr7);
i2c_status_t i2c_write_reg(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           const uint8_t *data, uint32_t len);
i2c_status_t i2c_read_regs(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           uint8_t *data, uint32_t len);
/* Probe every address that isn't reserved, in order; store the ones that
 * answer in found[], at most max of them. Returns how many answered. */
uint32_t i2c_scan(uint8_t *found, uint32_t max);
i2c_status_t i2c_bus_recover(void);

#endif /* I2C_H */
