/*
 * Tests for kata 10 - fixed-point maths. Do not edit; fix exercise.c instead.
 * Expected values were computed with exact fractions in Python.
 */
#include <stdio.h>

#include "check.h"
#include "fixed_point.h"

static void expect_div(int32_t num, int32_t den, int32_t expected)
{
    char name[100];

    snprintf(name, sizeof(name), "div_round(%ld, %ld)", (long)num, (long)den);
    check_int(name, (long)expected, (long)div_round(num, den));
}

static void test_div_round(void)
{
    check_section("div_round: half away from zero");
    expect_div(7, 2, 4);
    expect_div(-7, 2, -4);
    expect_div(5, 3, 2);
    expect_div(-5, 3, -2);
    expect_div(1, 3, 0);
    expect_div(-1, 3, 0);
    expect_div(6, 3, 2);
    expect_div(-6, 4, -2);
    expect_div(0, 5, 0);

    check_section("div_round: no overflow at the int32_t limits");
    expect_div(INT32_MAX, 2, 1073741824);
    expect_div(INT32_MIN, 3, -715827883);
    expect_div(INT32_MIN, 1, INT32_MIN);
}

static void expect_mv(uint16_t raw, uint16_t expected)
{
    char name[100];

    snprintf(name, sizeof(name), "adc_to_mv(%u)", (unsigned int)raw);
    check_int(name, (long)expected, (long)adc_to_mv(raw));
}

static void test_adc(void)
{
    check_section("adc_to_mv: 12 bits, 3300 mV, rounded");
    expect_mv(0, 0);
    expect_mv(1, 1);            /* 0.806 mV */
    expect_mv(2, 2);            /* 1.61 mV: truncation would give 1 */
    expect_mv(1241, 1000);
    expect_mv(2048, 1650);
    expect_mv(4094, 3299);
    expect_mv(4095, 3300);
    expect_mv(4096, 3300);      /* bad reading: clamped */
    expect_mv(0xFFFF, 3300);
}

static void expect_add(int16_t a, int16_t b, int16_t expected)
{
    char name[100];

    snprintf(name, sizeof(name), "q15_sat_add(%d, %d)", (int)a, (int)b);
    check_int(name, (long)expected, (long)q15_sat_add(a, b));
}

static void expect_mul(int16_t a, int16_t b, int16_t expected, const char *meaning)
{
    char name[120];

    snprintf(name, sizeof(name), "q15_mul(%d, %d) %s", (int)a, (int)b, meaning);
    check_int(name, (long)expected, (long)q15_mul(a, b));
}

static void test_q15(void)
{
    check_section("Q15 saturating add");
    expect_add(100, -200, -100);
    expect_add(30000, 10000, 32767);
    expect_add(-30000, -10000, -32768);
    expect_add(32767, 1, 32767);
    expect_add(-32768, -1, -32768);

    check_section("Q15 multiply (rounded, saturated)");
    expect_mul(16384, 16384, 8192, "0.5 x 0.5 = 0.25");
    expect_mul(-16384, 16384, -8192, "-0.5 x 0.5 = -0.25");
    expect_mul(32767, 32767, 32766, "0.99997^2");
    expect_mul(-32768, -32768, 32767, "-1 x -1 = +1 does not fit: saturate");
    expect_mul(3, -16384, -1, "tiny negative result rounds to -1");
    expect_mul(0, -32768, 0, "zero");
}

static calibration_t ppm_cal(int32_t min_out)
{
    calibration_t cal;

    cal.offset = 512;           /* sensor reads 512 counts at 0 ppm */
    cal.gain_num = 125;         /* 0.125 ppm per count */
    cal.gain_den = 1000;
    cal.min_out = min_out;
    cal.max_out = 5000;         /* sensor range */
    return cal;
}

static calibration_t wide_cal(int32_t offset, int32_t gain_num, int32_t gain_den)
{
    calibration_t cal;

    cal.offset = offset;
    cal.gain_num = gain_num;
    cal.gain_den = gain_den;
    cal.min_out = INT32_MIN;
    cal.max_out = INT32_MAX;
    return cal;
}

static void expect_cal(const char *what, int32_t counts, calibration_t cal, int32_t expected)
{
    char name[140];

    snprintf(name, sizeof(name), "cal_apply(%ld) %s", (long)counts, what);
    check_int(name, (long)expected, (long)cal_apply(counts, &cal));
}

static void test_calibration(void)
{
    check_section("calibration: offset, gain, rounding, clamp");
    expect_cal("at the offset -> 0 ppm", 512, ppm_cal(0), 0);
    expect_cal("8000 counts above offset -> 1000 ppm", 8512, ppm_cal(0), 1000);
    expect_cal("+0.5 ppm rounds to 1", 516, ppm_cal(0), 1);
    expect_cal("-0.5 ppm rounds to -1 (min_out -5000)", 508, ppm_cal(-5000), -1);
    expect_cal("-1.5 ppm rounds to -2 (min_out -5000)", 500, ppm_cal(-5000), -2);
    expect_cal("-1.5 ppm clamped to min_out 0", 500, ppm_cal(0), 0);
    expect_cal("12436 ppm clamped to max_out 5000", 100000, ppm_cal(0), 5000);

    check_section("calibration: intermediate values that do not fit in int32_t");
    expect_cal("x3.000: product 3e9 overflows int32_t, result fits", 1000000, wide_cal(0, 3000, 1000), 3000000);
    expect_cal("x3.000 negative", -1000000, wide_cal(0, 3000, 1000), -3000000);
    expect_cal("counts - offset overflows int32_t -> clamped to INT32_MIN",
               INT32_MIN + 10, wide_cal(100, 1, 1), INT32_MIN);
    expect_cal("counts - offset overflows upward -> clamped to INT32_MAX",
               INT32_MAX, wide_cal(-5, 1, 1), INT32_MAX);
}

int main(void)
{
    printf("Kata 10 - fixed-point maths\n");
    test_div_round();
    test_adc();
    test_q15();
    test_calibration();
    return check_summary();
}
