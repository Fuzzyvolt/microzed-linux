/*
 * Kata 05 - register fields. Model solution.
 */
#include "reg_field.h"

#define MODER_BITS_PER_PIN 2u
#define BSRR_RESET_OFFSET  16u

static uint32_t ones(uint32_t width)
{
    uint32_t mask;

    if (width >= 32u) {
        mask = 0xFFFFFFFFu;             /* 1u << 32 would be undefined */
    } else {
        mask = (1u << width) - 1u;
    }
    return mask;
}

void reg_field_write(volatile uint32_t *reg, uint32_t shift, uint32_t width, uint32_t value)
{
    uint32_t field_mask = ones(width) << shift;
    uint32_t new_bits = (value << shift) & field_mask;
    uint32_t current = *reg;                            /* one read  */
    uint32_t updated = (current & ~field_mask) | new_bits;

    *reg = updated;                                     /* one write */
}

uint32_t reg_field_read(uint32_t reg, uint32_t shift, uint32_t width)
{
    uint32_t shifted = reg >> shift;
    uint32_t field = shifted & ones(width);

    return field;
}

void gpio_set_mode(volatile uint32_t *moder, uint32_t pin, uint32_t mode)
{
    uint32_t shift = pin * MODER_BITS_PER_PIN;

    reg_field_write(moder, shift, MODER_BITS_PER_PIN, mode);
}

uint32_t gpio_get_mode(uint32_t moder, uint32_t pin)
{
    uint32_t shift = pin * MODER_BITS_PER_PIN;

    return reg_field_read(moder, shift, MODER_BITS_PER_PIN);
}

void gpio_write_bsrr(volatile uint32_t *bsrr, uint32_t pin, bool high)
{
    uint32_t bit;

    if (high) {
        bit = 1u << pin;                            /* BSx: set   */
    } else {
        bit = 1u << (pin + BSRR_RESET_OFFSET);      /* BRx: reset */
    }
    *bsrr = bit;    /* plain write: the hardware ignores the 0 bits */
}
