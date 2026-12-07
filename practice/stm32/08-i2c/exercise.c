/*
 * Project 08 - an I2C master driver for I2C4, registers only.
 * Your code goes here. Read i2c.h and README.md first.
 */
#include <stddef.h>

#include "cycles.h"
#include "i2c.h"

/* ---------------- part 1: no hardware ---------------- */

uint32_t i2c_timingr_100k(uint32_t kernel_hz)
{
    /* TODO:
     *   0 if kernel_hz is 0 or not a multiple of 4 000 000
     *   presc = kernel_hz / 4 000 000 - 1;  0 if presc > 15
     *   return the five fields, each shifted to its place (I2C_TIMINGR_PRESC_Pos, ...):
     *     PRESC = presc, SCLDEL = 4, SDADEL = 2, SCLH = 15, SCLL = 19
     */
    (void)kernel_hz;
    return 0;
}

i2c_status_t i2c_error_from_isr(uint32_t isr)
{
    /* TODO: BERR -> I2C_BUS_ERROR, else ARLO -> I2C_ARB_LOST,
     *       else NACKF -> I2C_NACK, else I2C_OK */
    (void)isr;
    return I2C_OK;
}

bool i2c_addr_reserved(uint32_t addr7)
{
    /* TODO: true below 0x08 and above 0x77 */
    (void)addr7;
    return false;
}

/* ---------------- part 2: the driver ---------------- */

void i2c_init(void)
{
    /* TODO:
     *   RCC->AHB4ENR GPIOFEN, RCC->APB4ENR I2C4EN, read back
     *   RCC->APB4RSTR: set I2C4RST, then clear it (every I2C4 register to reset)
     *   RCC->D3CCIPR: I2C4SEL = 00, PCLK4. Clear the two bits.
     *   PF14, PF15:
     *     BSRR: both high first (released)
     *     OTYPER: open-drain (1)
     *     OSPEEDR: low speed (00) is plenty for 100 kHz
     *     PUPDR: pull-up (01), a backup for the board's resistors
     *     AFR[1]: AF4, 4 bits per pin at (pin - 8) * 4
     *     MODER: alternate function (10). Clear, then set (kata 05).
     *   I2C4->CR1 = 0 (TIMINGR can be written only while PE = 0)
     *   I2C4->TIMINGR = i2c_timingr_100k(I2C_KERNEL_HZ)
     *   I2C4->CR1 = I2C_CR1_PE
     */
}

/* Wait until `flag` is set in I2C4->ISR. */
static i2c_status_t wait_flag(uint32_t flag)
{
    /* TODO:
     *   start = tick_ms()
     *   forever:
     *     isr = I2C4->ISR
     *     error = i2c_error_from_isr(isr): if not OK, return it   (errors FIRST)
     *     if isr has flag: return I2C_OK
     *     if tick_ms() - start > I2C_TIMEOUT_MS: return I2C_TIMEOUT
     */
    (void)flag;
    return I2C_TIMEOUT;
}

/* Before each START. */
static i2c_status_t begin(void)
{
    /* TODO:
     *   ICR = NACKCF | STOPCF | BERRCF | ARLOCF      (old flags away)
     *   while ISR has BUSY: after I2C_TIMEOUT_MS, return I2C_BUSY
     *   return I2C_OK
     */
    return I2C_OK;
}

/* After each transfer, OK or not: leave the peripheral ready. Returns status. */
static i2c_status_t finish(i2c_status_t status)
{
    /* TODO:
     *   NACK:  ICR = NACKCF; wait_flag(STOPF); if that fails, CR2 |= STOP and
     *          wait again; if that fails too, do the reset below. ICR = STOPCF.
     *   TIMEOUT, BUS_ERROR, ARB_LOST (anything but OK and NACK): reset:
     *          CR2 = 0; CR1 &= ~PE; while CR1 still reads PE: wait; CR1 |= PE
     *   always: ISR = I2C_ISR_TXE (flush TXDR); CR2 = 0
     */
    return status;
}

i2c_status_t i2c_probe(uint8_t addr7)
{
    i2c_status_t status;

    /* TODO:
     *   addr7 > 0x7F: I2C_BAD_ARG
     *   begin(); if not OK, return it
     *   CR2 = (addr7 << 1) | AUTOEND | START          (NBYTES = 0: address only)
     *   wait STOPF; if OK, clear it (ICR = STOPCF)
     *   return finish(status)
     */
    (void)addr7;
    status = begin();
    if (status == I2C_OK) {
        status = wait_flag(I2C_ISR_STOPF);
    }
    return finish(status);
}

i2c_status_t i2c_write_reg(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           const uint8_t *data, uint32_t len)
{
    /* TODO:
     *   bad arguments: I2C_BAD_ARG (rules in i2c.h)
     *   begin()
     *   CR2 = (addr7 << 1) | ((reg_size + len) << I2C_CR2_NBYTES_Pos) | AUTOEND | START
     *   register bytes, MSB first (only the low byte if reg_size is 1), then
     *   data[0..len-1]: each one: wait TXIS, then TXDR = byte
     *   wait STOPF, clear it
     *   return finish(status)        (on every path after begin(), errors too)
     */
    (void)addr7;
    (void)reg;
    (void)reg_size;
    (void)data;
    (void)len;
    return I2C_TIMEOUT;
}

i2c_status_t i2c_read_regs(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           uint8_t *data, uint32_t len)
{
    /* TODO:
     *   bad arguments: I2C_BAD_ARG
     *   begin()
     *   write phase: CR2 = SADD | NBYTES(reg_size) | START          (NO AUTOEND)
     *                register bytes via TXIS, then wait TC
     *   read phase:  CR2 = SADD | RD_WRN | NBYTES(len) | AUTOEND | START   (repeated START)
     *                each byte: wait RXNE, data[i] = (uint8_t)RXDR
     *   wait STOPF, clear it
     *   return finish(status)
     */
    (void)addr7;
    (void)reg;
    (void)reg_size;
    (void)data;
    (void)len;
    return I2C_TIMEOUT;
}

uint32_t i2c_scan(uint8_t *found, uint32_t max)
{
    /* TODO: for addr 0..0x7F: skip reserved ones; if i2c_probe(addr) is OK,
     *       store it in found[count] (only while count < max), count++.
     *       Return count. */
    (void)found;
    (void)max;
    return 0;
}

i2c_status_t i2c_bus_recover(void)
{
    /* TODO (the steps are in i2c.h):
     *   1. RCC GPIOFEN on; PF14, PF15: BSRR high, OTYPER open-drain, MODER 01 (output)
     *   2. while SDA (GPIOF->IDR bit 15) is low, at most 9 times:
     *        SCL low, cycles_wait(I2C_HALF_BIT_CYCLES), SCL high, cycles_wait(...)
     *   3. STOP: SCL low, wait, SDA low, wait, SCL high, wait, SDA high, wait
     *      released = SDA reads high
     *   4. i2c_init()
     *   return released ? I2C_OK : I2C_BUS_STUCK
     */
    return I2C_BUS_STUCK;
}
