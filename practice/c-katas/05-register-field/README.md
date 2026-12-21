# Kata 05: register fields (read-modify-write, and BSRR)

**New to this topic?** Start with [`LESSON.md`](LESSON.md): a worked example you can run and change, then come back here.

**Prefer to see it move?** Open [`visual/register-field.html`](../../visual/register-field.html) in a browser: tap bits, run the code line by line, break it, then practise predicting.

Most peripheral registers pack several settings into one 32-bit word. To change one field you read the register once, clear the field, OR in the new value, and write it back once. Every other bit must stay unchanged.

```
MODER before   ... 11 11 11 11 ...        pin 5 = bits 11..10
mask           ... 00 11 00 00 ...  = 0b11 << (2*5) = 0x00000C00
& ~mask        ... 11 00 11 11 ...
| (1 << 10)    ... 11 01 11 11 ...        pin 5 = mode 1 (output)
```

BSRR works differently. It is write-only, and writing a 1 sets or resets that pin in hardware. It needs no read, so an interrupt that changes another pin of the same port cannot be lost in between. With MODER, an interrupt that writes the register between your read and your write loses its change.

The tests use plain variables as fake registers. On a chip the same functions take `&GPIOA->MODER`.

## What to write
`ones`, `reg_field_write`, `reg_field_read`, `gpio_set_mode`, `gpio_get_mode` and `gpio_write_bsrr` in `exercise.c`.

Stuck? [`HINTS.md`](HINTS.md) has a nudge for each part, then the steps.

## Run
```bash
make
```

## Traps this kata tests
- `|=` without clearing first: the old bits stay set.
- A value wider than the field spilling into the next pin.
- `(1u << 32) - 1` for a 32-bit field. This is undefined behaviour, and the sanitizer reports `shift exponent 32 is too large`.
- `*bsrr |= bit`: reading a write-only register, which returns garbage.

## Check yourself
1. Your read-modify-write runs in main, and an ISR changes another pin's mode in the same MODER. What can go wrong, and what are two ways to fix it?
2. Why is the pointer parameter `volatile uint32_t *`? What could the compiler do without `volatile`?
3. In ST's HAL, find `MODIFY_REG(REG, CLEARMASK, SETMASK)`. What does it expand to?
