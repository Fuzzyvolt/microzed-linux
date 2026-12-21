/*
 * Kata 05 - register fields. Your code goes here.
 * Read reg_field.h (the MODER and BSRR pictures) and README.md.
 *
 * Stuck? Hints for each function: practice/visual/register-field.html, "Your turn".
 */
#include "reg_field.h"

/*
 * Return a mask of 'width' ones, right-aligned: width 2 -> 0x3, width 8 -> 0xFF.
 * Write this first; both reg_field functions use it.
 */
static uint32_t ones(uint32_t width)
{
    /* TODO: works for every width from 1 to 32. */
    (void)width;
    return 0;
}

void reg_field_write(volatile uint32_t *reg, uint32_t shift, uint32_t width, uint32_t value)
{
    /* TODO: put value in the field, leave every other bit alone. A value
     *       too big for the field must not spill into its neighbours.
     *       How many times may you read *reg, and how many times write it? */
    (void)reg;
    (void)shift;
    (void)width;
    (void)value;
    (void)ones;   /* remove once ones() is used */
}

uint32_t reg_field_read(uint32_t reg, uint32_t shift, uint32_t width)
{
    /* TODO: return the field right-aligned. */
    (void)reg;
    (void)shift;
    (void)width;
    return 0;
}

void gpio_set_mode(volatile uint32_t *moder, uint32_t pin, uint32_t mode)
{
    /* TODO: use reg_field_write. */
    (void)moder;
    (void)pin;
    (void)mode;
}

uint32_t gpio_get_mode(uint32_t moder, uint32_t pin)
{
    /* TODO: use reg_field_read. */
    (void)moder;
    (void)pin;
    return 0;
}

void gpio_write_bsrr(volatile uint32_t *bsrr, uint32_t pin, bool high)
{
    /* TODO: one write to *bsrr, no read. Which half of the register sets
     *       a pin, and which half resets it? */
    (void)bsrr;
    (void)pin;
    (void)high;
}
