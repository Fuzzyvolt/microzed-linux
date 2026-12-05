/*
 * Kata 05 - register fields. Your code goes here.
 * Read reg_field.h (the MODER and BSRR pictures) and README.md.
 */
#include "reg_field.h"

/*
 * Return a mask of 'width' ones, right-aligned: width 2 -> 0x3, width 8 -> 0xFF.
 * Write this first; both reg_field functions use it.
 *
 * Trap: for width 32, (1u << 32) - 1 is undefined behaviour in C (shifting
 * by the full width of the type). The sanitizer stops the test if you do it.
 * Handle width 32 with an if.
 */
static uint32_t ones(uint32_t width)
{
    /* TODO */
    (void)width;
    return 0;
}

void reg_field_write(volatile uint32_t *reg, uint32_t shift, uint32_t width, uint32_t value)
{
    /* TODO, one step per line with named variables:
     *   field_mask   = ones(width) << shift
     *   new_bits     = (value << shift) & field_mask   (the mask drops bits that
     *                                                   don't fit in the field)
     *   current     = *reg              (ONE read of the register)
     *   updated      = (current & ~field_mask) | new_bits
     *   *reg         = updated           (ONE write)
     */
    (void)reg;
    (void)shift;
    (void)width;
    (void)value;
    (void)ones;   /* remove once ones() is used */
}

uint32_t reg_field_read(uint32_t reg, uint32_t shift, uint32_t width)
{
    /* TODO: shift the register right, then keep 'width' bits */
    (void)reg;
    (void)shift;
    (void)width;
    return 0;
}

void gpio_set_mode(volatile uint32_t *moder, uint32_t pin, uint32_t mode)
{
    /* TODO: 2 bits per pin -> reg_field_write with shift = 2 * pin */
    (void)moder;
    (void)pin;
    (void)mode;
}

uint32_t gpio_get_mode(uint32_t moder, uint32_t pin)
{
    /* TODO */
    (void)moder;
    (void)pin;
    return 0;
}

void gpio_write_bsrr(volatile uint32_t *bsrr, uint32_t pin, bool high)
{
    /* TODO: high -> write bit 'pin'; low -> write bit 'pin + 16'.
     *       A plain "=" write, not "|=": BSRR is write-only. */
    (void)bsrr;
    (void)pin;
    (void)high;
}
