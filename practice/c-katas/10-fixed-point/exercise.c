/*
 * Kata 10 - fixed-point sensor maths. Your code goes here.
 * Read fixed_point.h (the 5 rules) and README.md first.
 */
#include "fixed_point.h"

int32_t div_round(int32_t num, int32_t den)
{
    /* TODO: work in int64_t (INT32_MAX + den / 2 overflows an int32_t):
     *   wide_num = (int64_t)num, half = den / 2
     *   if wide_num >= 0: result = (wide_num + half) / den
     *   else:             result = (wide_num - half) / den
     *   return it cast back to int32_t (it always fits)
     *   Careful with even divisors: half of 2 is 1, so 7 -> (7 + 1) / 2 = 4. Good.
     *   For odd divisors (den 3: half = 1), 5 -> (5 + 1) / 3 = 2. Also good. */
    (void)num;
    (void)den;
    return 0;
}

uint16_t adc_to_mv(uint16_t raw)
{
    /* TODO: clamp raw > ADC_MAX_RAW, then a rounded raw * 3300 / 4095
     *       (multiply first; uint32_t is wide enough here). */
    (void)raw;
    return 0;
}

int16_t q15_sat_add(int16_t a, int16_t b)
{
    /* TODO: add in int32_t (cannot overflow), clamp to INT16_MIN..INT16_MAX, cast back. */
    (void)a;
    (void)b;
    return 0;
}

int16_t q15_mul(int16_t a, int16_t b)
{
    /* TODO: product in int32_t, add 1 << 14, shift right 15, saturate, cast back. */
    (void)a;
    (void)b;
    return 0;
}

int32_t cal_apply(int32_t counts, const calibration_t *cal)
{
    /* TODO, one step per line, all in int64_t:
     *   diff    = (int64_t)counts - cal->offset      (can overflow int32_t!)
     *   scaled  = diff * cal->gain_num
     *   rounded = scaled / gain_den, rounded half away from zero
     *             (same idea as div_round, but on int64_t: write a helper)
     *   clamp rounded to [min_out, max_out], then cast to int32_t */
    (void)counts;
    (void)cal;
    return 0;
}
