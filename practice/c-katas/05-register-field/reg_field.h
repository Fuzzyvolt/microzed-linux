/*
 * reg_field.h - change one field of a hardware register without touching the
 * other bits. Do not change this file; write exercise.c.
 *
 * On an STM32, GPIOx->MODER has 2 bits per pin:
 *
 *   bit:  31 30 | 29 28 | ... | 11 10 | 9 8 | ... | 1 0
 *         pin15 | pin14 | ... | pin5  | pin4| ... | pin0
 *
 *   mode: 0 = input, 1 = output, 2 = alternate function, 3 = analog
 *
 * Read-modify-write of a field (shift = 2 * pin, width = 2):
 *
 *   mask   = ((1 << width) - 1) << shift      pin 5: 0b11 << 10 = 0x00000C00
 *   reg    = reg & ~mask                       clear the field
 *   reg    = reg | ((value << shift) & mask)   set the new value (masked, so
 *                                              a too-big value cannot spill)
 *
 * GPIOx->BSRR is different: write-only, and a write changes ONLY the pins
 * whose bit is 1. Bits 0..15 set pins 0..15 high, bits 16..31 set them low.
 * So you just write the one bit: no read, no |=. That is what makes it safe
 * when an interrupt also drives pins of the same port.
 *
 * The tests use plain uint32_t variables as fake registers. On a real chip the
 * pointer would be (volatile uint32_t *)0x48000000, or &GPIOA->MODER.
 */
#ifndef REG_FIELD_H
#define REG_FIELD_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Write 'value' into bits [shift + width - 1 .. shift] of *reg, keep all other
 * bits. width is 1..32 and shift + width <= 32. Bits of value above 'width'
 * are ignored.
 */
void reg_field_write(volatile uint32_t *reg, uint32_t shift, uint32_t width, uint32_t value);

/* Read bits [shift + width - 1 .. shift] of reg, returned right-aligned. */
uint32_t reg_field_read(uint32_t reg, uint32_t shift, uint32_t width);

/* MODER helpers built on the two functions above (pin 0..15, mode 0..3). */
void gpio_set_mode(volatile uint32_t *moder, uint32_t pin, uint32_t mode);
uint32_t gpio_get_mode(uint32_t moder, uint32_t pin);

/* Drive a pin high or low with ONE write to BSRR (no read-modify-write). */
void gpio_write_bsrr(volatile uint32_t *bsrr, uint32_t pin, bool high);

#endif /* REG_FIELD_H */
