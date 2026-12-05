# Kata 04: frame check (and the size_t underflow)

A receiver gets `len` bytes: payload, then a 2-byte CRC (high byte first). It must decide whether the frame is valid. It must also never read outside the buffer, whatever `len` is.

```
frame:   [ p0 p1 ... p(n-1) ][ CRC_hi ][ CRC_lo ]       len = n + 2
                             ^ frame[len - 2]

len = 1  ->  len - 2 = 18446744073709551615   (size_t cannot go negative)
         ->  crc16(frame, huge) reads all of memory  ->  crash
```

`crc16_given.c` is already written (it is your kata 03 answer).

## What to write
`frame_is_valid` and `frame_build` in `exercise.c`.

## Run
```bash
make
```
If the program stops with `AddressSanitizer: stack-buffer-underflow` or `negative-size-param`, look at the last `==` heading printed. That case caused it.

## Traps this kata tests
- `len - 2` computed before checking `len >= 2`.
- CRC bytes assembled in the wrong order. The test sends them swapped.
- `payload_len + 2 > out_size` can wrap when `payload_len` is huge. Use `payload_len > out_size - 2`, after checking `out_size >= 2`.
- A 2-byte frame is legal: the payload is empty and the CRC of nothing is 0xFFFF.

## Check yourself
1. Write the length check two ways: one that is safe, and one that underflows. Explain the difference.
2. Who should check the maximum frame length: the UART receive code, or `frame_is_valid`? Why?
3. Why does a CRC go at the *end* of the frame, not at the start?
