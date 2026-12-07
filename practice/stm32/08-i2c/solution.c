/*
 * Project 08 - model solution. Compare with your exercise.c after you finish.
 */
#include <stddef.h>

#include "cycles.h"
#include "i2c.h"

/* ---------------- part 1: no hardware ---------------- */

uint32_t i2c_timingr_100k(uint32_t kernel_hz)
{
    const uint32_t tick_hz = 4000000u;      /* 250 ns per prescaled tick */
    uint32_t presc;

    if (kernel_hz == 0u || kernel_hz % tick_hz != 0u) {
        return 0;
    }
    presc = kernel_hz / tick_hz - 1u;
    if (presc > 15u) {
        return 0;
    }
    return (presc << I2C_TIMINGR_PRESC_Pos)
         | (4uL << I2C_TIMINGR_SCLDEL_Pos)
         | (2uL << I2C_TIMINGR_SDADEL_Pos)
         | (15uL << I2C_TIMINGR_SCLH_Pos)
         | (19uL << I2C_TIMINGR_SCLL_Pos);
}

i2c_status_t i2c_error_from_isr(uint32_t isr)
{
    if ((isr & I2C_ISR_BERR) != 0u) {
        return I2C_BUS_ERROR;
    }
    if ((isr & I2C_ISR_ARLO) != 0u) {
        return I2C_ARB_LOST;
    }
    if ((isr & I2C_ISR_NACKF) != 0u) {
        return I2C_NACK;
    }
    return I2C_OK;
}

bool i2c_addr_reserved(uint32_t addr7)
{
    return addr7 < 0x08u || addr7 > 0x77u;
}

/* ---------------- part 2: the driver ---------------- */

void i2c_init(void)
{
    const uint32_t pins = (1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN);
    const uint32_t two_bits = (3uL << (I2C_SCL_PIN * 2u)) | (3uL << (I2C_SDA_PIN * 2u));
    const uint32_t af_bits = (0xFuL << ((I2C_SCL_PIN - 8u) * 4u)) | (0xFuL << ((I2C_SDA_PIN - 8u) * 4u));

    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOFEN;
    RCC->APB4ENR |= RCC_APB4ENR_I2C4EN;
    (void)RCC->APB4ENR;

    /* A clean start: every I2C4 register back to its reset value. */
    RCC->APB4RSTR |= RCC_APB4RSTR_I2C4RST;
    RCC->APB4RSTR &= ~RCC_APB4RSTR_I2C4RST;

    /* Kernel clock: 00 = PCLK4 (64 MHz here). It's the reset value, but a
     * program that ran before (or a debugger) may have changed it. */
    RCC->D3CCIPR &= ~RCC_D3CCIPR_I2C4SEL;

    /* Pins: released (high) first, open-drain, low speed, pull-up (a backup
     * for the board's resistors, as ST's BSP does), then AF4. */
    GPIOF->BSRR = pins;
    GPIOF->OTYPER |= pins;
    GPIOF->OSPEEDR &= ~two_bits;
    GPIOF->PUPDR = (GPIOF->PUPDR & ~two_bits)
                 | (1uL << (I2C_SCL_PIN * 2u)) | (1uL << (I2C_SDA_PIN * 2u));
    GPIOF->AFR[1] = (GPIOF->AFR[1] & ~af_bits)
                  | (I2C_AF << ((I2C_SCL_PIN - 8u) * 4u)) | (I2C_AF << ((I2C_SDA_PIN - 8u) * 4u));
    GPIOF->MODER = (GPIOF->MODER & ~two_bits)
                 | (2uL << (I2C_SCL_PIN * 2u)) | (2uL << (I2C_SDA_PIN * 2u));

    /* TIMINGR may be written only while PE = 0. Analog filter on (ANFOFF = 0),
     * digital filter off (DNF = 0): the reset values. */
    I2C4->CR1 = 0;
    I2C4->TIMINGR = i2c_timingr_100k(I2C_KERNEL_HZ);
    I2C4->CR1 = I2C_CR1_PE;
}

/* Wait until a flag in ISR is set, an error shows up, or the time is up. */
static i2c_status_t wait_flag(uint32_t flag)
{
    uint32_t start = tick_ms();

    for (;;) {
        uint32_t isr = I2C4->ISR;
        i2c_status_t error = i2c_error_from_isr(isr);

        /* Errors first: after a NACK, STOPF comes too, and a probe that
         * only looked at STOPF would call that a success. */
        if (error != I2C_OK) {
            return error;
        }
        if ((isr & flag) != 0u) {
            return I2C_OK;
        }
        if ((uint32_t)(tick_ms() - start) > I2C_TIMEOUT_MS) {
            return I2C_TIMEOUT;
        }
    }
}

/* PE off and on: the state machine and every ISR flag back to idle (the
 * configuration registers keep their values). */
static void peripheral_reset(void)
{
    I2C4->CR2 = 0;
    I2C4->CR1 &= ~I2C_CR1_PE;
    while ((I2C4->CR1 & I2C_CR1_PE) != 0u) {
    }
    I2C4->CR1 |= I2C_CR1_PE;
}

/* After a transfer: leave the peripheral ready for the next one. */
static i2c_status_t finish(i2c_status_t status)
{
    bool reset = (status != I2C_OK && status != I2C_NACK);

    if (status == I2C_NACK) {
        /* The hardware sends a STOP after a NACK by itself. */
        I2C4->ICR = I2C_ICR_NACKCF;
        if (wait_flag(I2C_ISR_STOPF) != I2C_OK) {
            I2C4->CR2 |= I2C_CR2_STOP;
            if (wait_flag(I2C_ISR_STOPF) != I2C_OK) {
                reset = true;
            }
        }
        I2C4->ICR = I2C_ICR_STOPCF;
    }
    if (reset) {
        peripheral_reset();
    }
    I2C4->ISR = I2C_ISR_TXE;        /* flush TXDR: a byte left there would go out next time */
    I2C4->CR2 = 0;
    return status;
}

/* Before a START: old flags cleared, the bus free. */
static i2c_status_t begin(void)
{
    uint32_t start = tick_ms();

    I2C4->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF;
    while ((I2C4->ISR & I2C_ISR_BUSY) != 0u) {
        if ((uint32_t)(tick_ms() - start) > I2C_TIMEOUT_MS) {
            return I2C_BUSY;
        }
    }
    return I2C_OK;
}

static uint32_t cr2_for(uint8_t addr7, uint32_t nbytes)
{
    return ((uint32_t)addr7 << 1) | (nbytes << I2C_CR2_NBYTES_Pos);
}

/* Send the register address, MSB first. */
static i2c_status_t send_reg(uint16_t reg, uint32_t reg_size)
{
    i2c_status_t status = I2C_OK;

    if (reg_size == 2u) {
        status = wait_flag(I2C_ISR_TXIS);
        if (status == I2C_OK) {
            I2C4->TXDR = (uint8_t)(reg >> 8);
        }
    }
    if (status == I2C_OK) {
        status = wait_flag(I2C_ISR_TXIS);
    }
    if (status == I2C_OK) {
        I2C4->TXDR = (uint8_t)reg;
    }
    return status;
}

static i2c_status_t end_with_stop(i2c_status_t status)
{
    if (status == I2C_OK) {
        status = wait_flag(I2C_ISR_STOPF);
    }
    if (status == I2C_OK) {
        I2C4->ICR = I2C_ICR_STOPCF;
    }
    return finish(status);
}

i2c_status_t i2c_probe(uint8_t addr7)
{
    i2c_status_t status;

    if (addr7 > 0x7Fu) {
        return I2C_BAD_ARG;
    }
    status = begin();
    if (status != I2C_OK) {
        return status;
    }
    I2C4->CR2 = cr2_for(addr7, 0) | I2C_CR2_AUTOEND | I2C_CR2_START;
    return end_with_stop(I2C_OK);
}

i2c_status_t i2c_write_reg(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           const uint8_t *data, uint32_t len)
{
    i2c_status_t status;
    uint32_t i;

    if (addr7 > 0x7Fu || (reg_size != 1u && reg_size != 2u) || len > 255u - reg_size
        || (data == NULL && len > 0u)) {
        return I2C_BAD_ARG;
    }
    status = begin();
    if (status != I2C_OK) {
        return status;
    }
    I2C4->CR2 = cr2_for(addr7, reg_size + len) | I2C_CR2_AUTOEND | I2C_CR2_START;
    status = send_reg(reg, reg_size);
    for (i = 0; i < len && status == I2C_OK; i++) {
        status = wait_flag(I2C_ISR_TXIS);
        if (status == I2C_OK) {
            I2C4->TXDR = data[i];
        }
    }
    return end_with_stop(status);
}

i2c_status_t i2c_read_regs(uint8_t addr7, uint16_t reg, uint32_t reg_size,
                           uint8_t *data, uint32_t len)
{
    i2c_status_t status;
    uint32_t i;

    if (addr7 > 0x7Fu || (reg_size != 1u && reg_size != 2u) || len == 0u || len > 255u
        || data == NULL) {
        return I2C_BAD_ARG;
    }
    status = begin();
    if (status != I2C_OK) {
        return status;
    }

    /* Write phase: the register address, no STOP after it (no AUTOEND). */
    I2C4->CR2 = cr2_for(addr7, reg_size) | I2C_CR2_START;
    status = send_reg(reg, reg_size);
    if (status == I2C_OK) {
        status = wait_flag(I2C_ISR_TC);
    }

    /* Read phase: a repeated START, then len bytes, then STOP. */
    if (status == I2C_OK) {
        I2C4->CR2 = cr2_for(addr7, len) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND | I2C_CR2_START;
    }
    for (i = 0; i < len && status == I2C_OK; i++) {
        status = wait_flag(I2C_ISR_RXNE);
        if (status == I2C_OK) {
            data[i] = (uint8_t)I2C4->RXDR;
        }
    }
    return end_with_stop(status);
}

uint32_t i2c_scan(uint8_t *found, uint32_t max)
{
    uint32_t count = 0;
    uint32_t addr;

    for (addr = 0; addr <= 0x7Fu; addr++) {
        if (!i2c_addr_reserved(addr) && i2c_probe((uint8_t)addr) == I2C_OK) {
            if (count < max) {
                found[count] = (uint8_t)addr;
            }
            count++;
        }
    }
    return count;
}

/* ---------------- bus recovery ---------------- */

static void line_set(uint32_t pin, bool high)
{
    GPIOF->BSRR = high ? (1uL << pin) : (1uL << (pin + 16u));
}

static bool sda_high(void)
{
    return (GPIOF->IDR & (1uL << I2C_SDA_PIN)) != 0u;
}

i2c_status_t i2c_bus_recover(void)
{
    const uint32_t two_bits = (3uL << (I2C_SCL_PIN * 2u)) | (3uL << (I2C_SDA_PIN * 2u));
    uint32_t clocks = 0;
    bool released;

    /* 1. GPIO open-drain outputs, released. (OTYPER is open-drain from i2c_init;
     *    set it again in case i2c_init never ran.) */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOFEN;
    (void)RCC->AHB4ENR;
    GPIOF->BSRR = (1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN);
    GPIOF->OTYPER |= (1uL << I2C_SCL_PIN) | (1uL << I2C_SDA_PIN);
    GPIOF->MODER = (GPIOF->MODER & ~two_bits)
                 | (1uL << (I2C_SCL_PIN * 2u)) | (1uL << (I2C_SDA_PIN * 2u));
    cycles_wait(I2C_HALF_BIT_CYCLES);

    /* 2. Clock until the device lets go of SDA. */
    while (!sda_high() && clocks < 9u) {
        line_set(I2C_SCL_PIN, false);
        cycles_wait(I2C_HALF_BIT_CYCLES);
        line_set(I2C_SCL_PIN, true);
        cycles_wait(I2C_HALF_BIT_CYCLES);
        clocks++;
    }

    /* 3. STOP: SDA goes low -> high while SCL is high. */
    line_set(I2C_SCL_PIN, false);
    cycles_wait(I2C_HALF_BIT_CYCLES);
    line_set(I2C_SDA_PIN, false);
    cycles_wait(I2C_HALF_BIT_CYCLES);
    line_set(I2C_SCL_PIN, true);
    cycles_wait(I2C_HALF_BIT_CYCLES);
    line_set(I2C_SDA_PIN, true);
    cycles_wait(I2C_HALF_BIT_CYCLES);
    released = sda_high();

    /* 4. Back to I2C. */
    i2c_init();
    return released ? I2C_OK : I2C_BUS_STUCK;
}
