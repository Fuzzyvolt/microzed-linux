/*
 * Project 08 - an I2C master driver for I2C4, registers only.
 * Your code goes here. Read i2c.h and README.md first.
 *
 * Stuck? Hints for each function: practice/visual/i2c.html, "Your turn".
 */
#include <stddef.h>

#include "cycles.h"
#include "i2c.h"

/* ---------------- part 1: no hardware ---------------- */

uint32_t i2c_timingr_100k(uint32_t kernel_hz)
{
    /* TODO: part 1 of i2c.h: the five fields for a 250 ns tick, 0 if
     *       kernel_hz has no valid prescaler. */
    (void)kernel_hz;
    return 0;
}

i2c_status_t i2c_error_from_isr(uint32_t isr)
{
    /* TODO: which error does this ISR value show? Order in i2c.h. */
    (void)isr;
    return I2C_OK;
}

bool i2c_addr_reserved(uint32_t addr7)
{
    /* TODO: true for addresses a scan must skip. */
    (void)addr7;
    return false;
}

/* ---------------- part 2: the driver ---------------- */

void i2c_init(void)
{
    /* TODO: I2C4 ready at 100 kHz, from any earlier state:
     *         - GPIOF and I2C4 clocked, I2C4 reset, its kernel clock = PCLK4
     *         - PF14, PF15: AF4, open-drain, pull-up, released (high)
     *         - TIMINGR set, then the peripheral enabled
     *       Other pins' settings stay as they are. */
}

/* Wait until `flag` is set in I2C4->ISR. */
static i2c_status_t wait_flag(uint32_t flag)
{
    /* TODO: wait for flag, at most I2C_TIMEOUT_MS. Return early on an error.
     *       After a NACK both NACKF and STOPF are set: which do you check first? */
    (void)flag;
    return I2C_TIMEOUT;
}

/* Before each START. */
static i2c_status_t begin(void)
{
    /* TODO: old flags cleared and the bus free, or I2C_BUSY. */
    return I2C_OK;
}

/* After each transfer, OK or not: leave the peripheral ready. Returns status. */
static i2c_status_t finish(i2c_status_t status)
{
    /* TODO: whatever happened, the next transfer must be able to start.
     *       The cleanup for each kind of error is in i2c.h, "After an error".
     *       Return the status you were given. */
    return status;
}

i2c_status_t i2c_probe(uint8_t addr7)
{
    i2c_status_t status;

    /* TODO: is anybody at addr7? Check the argument first. The START is
     *       missing below: which bits does CR2 need for a transfer of 0 bytes? */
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
    /* TODO: one transfer: register bytes (MSB first), then the data, then STOP.
     *       Every path after begin() ends in finish(). */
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
    /* TODO: two phases with a repeated START between them: write the register
     *       number, then read len bytes. What must not happen between the two? */
    (void)addr7;
    (void)reg;
    (void)reg_size;
    (void)data;
    (void)len;
    return I2C_TIMEOUT;
}

uint32_t i2c_scan(uint8_t *found, uint32_t max)
{
    /* TODO: every address that answers, stored up to max, but all of them counted. */
    (void)found;
    (void)max;
    return 0;
}

i2c_status_t i2c_bus_recover(void)
{
    /* TODO: the four steps in i2c.h: clock a stuck device free by hand.
     *       Return whether SDA came back. */
    return I2C_BUS_STUCK;
}
