# Kata 02: byte order (put/get big- and little-endian)

Protocols fix the byte order. Modbus registers are big-endian, and so are most network headers. The CPU has its own order: Cortex-M and x86 are little-endian. Code that builds or parses frames must use shifts, not `memcpy` or pointer casts, so it works the same on every CPU and at any alignment.

```
value 0x12345678       >> 24   >> 16   >> 8    >> 0
                        0x12    0x34    0x56    0x78
big-endian buf:        [0]     [1]     [2]     [3]
little-endian buf:     [3]     [2]     [1]     [0]
```

## What to write
In `exercise.c`: `put/get_u16_be`, `put/get_u32_be`, `put/get_u32_le`.

## Run
```bash
make
```

## Traps this kata tests
- **Cast before shift.** `(uint8_t)value >> 24` casts first, so the result is 0. Write `(uint8_t)(value >> 24)`.
- **Integer promotion.** In `buf[0] << 24`, `buf[0]` first becomes a signed `int`. For 0x80 and above the result overflows `int`, which is undefined behaviour. On Linux the sanitizer stops the test with `runtime error: left shift of 255 by 24 places`. Write `(uint32_t)buf[0] << 24`.
- Writing a fifth byte: the test checks guard bytes on both sides.

## Check yourself
1. Without the sanitizer, `buf[0] << 24` usually "works" on gcc. Why is it still a bug?
2. Why is `*(uint32_t *)&buf[1]` wrong in two different ways?
3. How would you write `get_u16_le` in one line each for high and low byte?
