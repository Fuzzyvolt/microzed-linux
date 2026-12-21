/*
 * The pretend chip behind example.c: STM32H735 names, plain variables.
 * The program finds the same registers and bits as on the real chip, but
 * there are no wires. Every time the program touches I2C4, chip_runs() lets
 * the pretend hardware do a little work first.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

#ifdef __arm__
#include "stm32h7xx.h"          /* ST's own names, to check that example.c compiles for the chip */
#else

#include <stdint.h>

/* Try these: who is on the bus, and is a device holding SDA low? */
#define DEVICE_ADDRESS 0x26u    /* the port expander */
#define SDA_STUCK      0        /* 1: no START is possible, so no flag ever comes */

#define I2C_CR2_START      (1u << 13)
#define I2C_CR2_NBYTES_Pos 16u
#define I2C_CR2_AUTOEND    (1u << 25)
#define I2C_ISR_TXE        (1u << 0)
#define I2C_ISR_TXIS       (1u << 1)
#define I2C_ISR_NACKF      (1u << 4)
#define I2C_ISR_STOPF      (1u << 5)
#define I2C_ISR_BUSY       (1u << 15)
#define I2C_ICR_NACKCF     (1u << 4)
#define I2C_ICR_STOPCF     (1u << 5)

/* Only the registers that example.c uses. */
typedef struct {
    volatile uint32_t CR2, ISR, ICR, TXDR;
} I2C_TypeDef;

#define NO_BYTE 0xFFFFFFFFu     /* how the pretend chip knows that TXDR is empty */

static I2C_TypeDef regs = { 0, I2C_ISR_TXE, 0, NO_BYTE };
static uint32_t lamps;          /* the expander's eight outputs */
static enum { IDLE, SENDS_ADDRESS, WANTS_BYTE, SENDS_BYTE } state;
static int touches;             /* how many more times until that is done */

static void flags(uint32_t off, uint32_t on)
{
    regs.ISR = (regs.ISR & ~off) | on;
}

static I2C_TypeDef *chip_runs(void)
{
    flags(regs.ICR, 0);                         /* a 1 in ICR clears that flag in ISR */
    regs.ICR = 0;

    if ((regs.CR2 & I2C_CR2_START) && !SDA_STUCK) {
        regs.CR2 &= ~I2C_CR2_START;             /* START was asked for: go */
        flags(0, I2C_ISR_BUSY);
        state = SENDS_ADDRESS;
        touches = 3;
    }
    if (state == WANTS_BYTE && regs.TXDR != NO_BYTE) {
        flags(I2C_ISR_TXIS, 0);
        state = SENDS_BYTE;
        touches = 2;
    }
    if (touches > 0 && --touches == 0) {
        if (state == SENDS_BYTE) {              /* the device has the byte: ACK, then STOP */
            lamps = regs.TXDR & 0xFFu;
            regs.TXDR = NO_BYTE;
            flags(I2C_ISR_BUSY, I2C_ISR_STOPF);
            state = IDLE;
        } else if (((regs.CR2 >> 1) & 0x7Fu) == DEVICE_ADDRESS) {
            flags(0, I2C_ISR_TXIS);             /* ACK: somebody has this address */
            state = WANTS_BYTE;
        } else {                                /* NACK: the hardware sends STOP by itself */
            flags(I2C_ISR_BUSY, I2C_ISR_NACKF | I2C_ISR_STOPF);
            state = IDLE;
        }
    }
    return &regs;
}

#define I2C4 chip_runs()

#endif /* __arm__ */
#endif /* EXAMPLE_H */
