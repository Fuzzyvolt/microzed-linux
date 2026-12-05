# Kata 10: fixed-point sensor maths

Sensor firmware turns counts into engineering units, such as millivolts, ppm or °C, often on an MCU without a floating-point unit. Doing it in integers means choosing the order of operations, the width of the intermediate values, how to round, and what to do when a result does not fit.

```
counts --(- offset)--> diff --(x gain_num)--> scaled --(/ gain_den, rounded)--> value --(clamp)--> ppm
         int64_t              int64_t: 1e6 x 3000 = 3e9 > INT32_MAX           [min_out, max_out]
```

The five rules (rounding, multiply first, overflow, Q15, saturation) are in `fixed_point.h`.

## What to write
In `exercise.c`: `div_round`, `adc_to_mv`, `q15_sat_add`, `q15_mul` and `cal_apply`. A private `div_round_s64` helper is worth writing, so the last two functions can share it.

## Run
```bash
make
```
On Linux, a signed overflow stops the test with `runtime error: signed integer overflow: 1000000 * 3000`. That is the sanitizer doing its job.

## Traps this kata tests
- Truncation instead of rounding, and rounding negative numbers the wrong way.
- `raw / 4095 * 3300` instead of `raw * 3300 / 4095`.
- 32-bit intermediates that overflow even though the final result fits: `INT32_MAX + 1` in the rounding step, `1e6 * 3000` in the calibration.
- Q15 `-1 x -1` wrapping to -1 instead of saturating.
- A saturating add that wraps.

## Check yourself
1. Why does a wrapped value (+32767 becoming -32768) cause worse bugs in a control loop than a saturated one?
2. `cal_apply` uses a 64-bit multiply. What does that cost on a Cortex-M0 (no 32x32->64 instruction) compared with a Cortex-M4?
3. How would you choose `gain_num / gain_den` to represent 0.0123 ppm per count with less than 0.01 % error?
4. The XADC on your MicroZed reports temperature as `raw`, `offset` and `scale`. Write the integer formula for milli-degrees.

Reference: Arm's CMSIS-DSP documentation describes the q15 and q31 types and their saturating functions (`arm_add_q15`, `arm_mult_q15`).
