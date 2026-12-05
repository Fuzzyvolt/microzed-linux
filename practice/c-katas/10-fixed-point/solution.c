/*
 * Kata 10 - fixed-point sensor maths. Model solution.
 */
#include "fixed_point.h"

#define Q15_FRACTION_BITS 15
#define Q15_ROUND_HALF    (1L << 14)

/* num / den rounded half away from zero, on int64_t. den >= 1. */
static int64_t div_round_s64(int64_t num, int64_t den)
{
    int64_t half = den / 2;
    int64_t result;

    if (num >= 0) {
        result = (num + half) / den;
    } else {
        result = (num - half) / den;
    }
    return result;
}

/* Clamp an int64_t into [low, high]. */
static int64_t clamp_s64(int64_t value, int64_t low, int64_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

int32_t div_round(int32_t num, int32_t den)
{
    /* int64_t: INT32_MAX + den / 2 would overflow an int32_t. */
    int64_t result = div_round_s64((int64_t)num, (int64_t)den);

    return (int32_t)result;     /* |num / den| <= |num|: always fits */
}

uint16_t adc_to_mv(uint16_t raw)
{
    uint32_t clamped = raw;
    uint32_t scaled;
    uint32_t mv;

    if (clamped > ADC_MAX_RAW) {
        clamped = ADC_MAX_RAW;
    }

    scaled = clamped * ADC_VREF_MV;                       /* multiply first */
    mv = (scaled + ADC_MAX_RAW / 2u) / ADC_MAX_RAW;       /* rounded (all positive) */
    return (uint16_t)mv;
}

int16_t q15_sat_add(int16_t a, int16_t b)
{
    int32_t sum = (int32_t)a + (int32_t)b;     /* cannot overflow in 32 bits */
    int64_t clamped = clamp_s64(sum, INT16_MIN, INT16_MAX);

    return (int16_t)clamped;
}

int16_t q15_mul(int16_t a, int16_t b)
{
    int32_t product = (int32_t)a * (int32_t)b;          /* Q30, at most 2^30 */
    int32_t rounded = product + (int32_t)Q15_ROUND_HALF;
    int32_t shifted = rounded >> Q15_FRACTION_BITS;      /* arithmetic shift */
    int64_t clamped = clamp_s64(shifted, INT16_MIN, INT16_MAX);

    return (int16_t)clamped;
}

int32_t cal_apply(int32_t counts, const calibration_t *cal)
{
    int64_t diff = (int64_t)counts - (int64_t)cal->offset;
    int64_t scaled = diff * (int64_t)cal->gain_num;
    int64_t rounded = div_round_s64(scaled, (int64_t)cal->gain_den);
    int64_t clamped = clamp_s64(rounded, cal->min_out, cal->max_out);

    return (int32_t)clamped;
}
