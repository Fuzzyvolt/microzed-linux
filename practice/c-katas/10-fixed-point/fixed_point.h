/*
 * fixed_point.h - sensor maths in integers: scaling, rounding, saturation,
 * Q15, and a calibration with a 64-bit intermediate.
 * Do not change this file; write exercise.c.
 *
 * Why integers: many MCUs have no FPU, floats are slow there, and integer
 * results are exact and repeatable (the same reading gives the same bits).
 *
 * 1) Rounding a division. C's '/' truncates toward zero:
 *        7 / 2 = 3      -7 / 2 = -3
 *    Round half away from zero instead:
 *        7 / 2 -> 4     -7 / 2 -> -4     5 / 3 -> 2     -5 / 3 -> -2
 *    Trick: add half the divisor to the numerator (subtract it when the
 *    numerator is negative), then divide.
 *
 * 2) Multiply BEFORE dividing, or the small result loses its precision:
 *        raw * 3300 / 4095      good (13 million max: fits easily)
 *        raw / 4095 * 3300      always 0 or 3300
 *
 * 3) Overflow. int32_t holds +-2.1 billion. 1 000 000 counts x 3000 = 3e9
 *    does not fit, even if the final answer (after / 1000) does. Signed
 *    overflow is undefined behaviour; the sanitizer stops the test. Do the
 *    multiplication in int64_t: (int64_t)a * b.
 *
 * 4) Q15: a number in [-1, 1) stored in an int16_t as value * 32768.
 *        0.5 = 16384      -0.5 = -16384      0.99997 = 32767      -1.0 = -32768
 *    Multiply: (a * b) has 30 fraction bits; shift right 15 to get back to Q15,
 *    adding 1 << 14 first to round. -1.0 x -1.0 = +1.0 does not fit: saturate
 *    to 32767.
 *    Note: >> on a negative int is "implementation-defined" in C. gcc and
 *    every ARM compiler do an arithmetic shift (floor), which is what we want.
 *
 * 5) Saturation: clamp to the limits instead of wrapping. A sensor reading
 *    that wraps from +32767 to -32768 is a far worse bug than one stuck at max.
 */
#ifndef FIXED_POINT_H
#define FIXED_POINT_H

#include <stdint.h>

#define ADC_MAX_RAW   4095u     /* 12-bit ADC */
#define ADC_VREF_MV   3300u

/*
 * num / den rounded half away from zero. den >= 1. Must work for every
 * int32_t num, including INT32_MIN and INT32_MAX.
 */
int32_t div_round(int32_t num, int32_t den);

/*
 * 12-bit ADC reading to millivolts, rounded: raw * 3300 / 4095.
 * A raw value above 4095 is a bad reading: return 3300 (clamp).
 */
uint16_t adc_to_mv(uint16_t raw);

/* a + b, saturated to [-32768, 32767]. */
int16_t q15_sat_add(int16_t a, int16_t b);

/* a x b in Q15, rounded (add 1 << 14 before >> 15), saturated. */
int16_t q15_mul(int16_t a, int16_t b);

/*
 * Linear calibration:  out = (counts - offset) * gain_num / gain_den,
 * rounded half away from zero, then clamped to [min_out, max_out].
 * gain_den >= 1. Use int64_t for every intermediate step.
 */
typedef struct {
    int32_t offset;      /* counts at zero */
    int32_t gain_num;    /* gain = gain_num / gain_den output units per count */
    int32_t gain_den;
    int32_t min_out;
    int32_t max_out;
} calibration_t;

int32_t cal_apply(int32_t counts, const calibration_t *cal);

#endif /* FIXED_POINT_H */
