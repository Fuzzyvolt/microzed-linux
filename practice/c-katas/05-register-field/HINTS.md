# Hints: Kata 05: register fields

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`ones`**: How do you get 0b111 from 0b1000? Now try the same idea for width 32: what does C say about shifting a 32-bit value by 32?
- **`reg_field_write`**: Use pin 5 of MODER as an example and write three 32-bit numbers on paper: the mask, the register with the field cleared, the new value in position. Work on a local copy: the hardware should never see a half-done value.
- **`reg_field_read`**: Two operations: one moves the field, one drops everything else. You already have a helper for the second.
- **`gpio_set_mode`**: How many bits does each pin have in MODER, so where does the field of pin 5 start?
- **`gpio_get_mode`**: Same field position as `gpio_set_mode`.
- **`gpio_write_bsrr`**: BSRR ignores every bit you write as 0. So what do you need to know about the other pins? And what would `|=` do first?

## Steps (nearly the answer)

<details>
<summary>ones</summary>

```text
Trap: for width 32, (1u << 32) - 1 is undefined behaviour in C (shifting
by the full width of the type). The sanitizer stops the test if you do it.
Handle width 32 with an if.
```

</details>

<details>
<summary>reg_field_write</summary>

```text
one step per line with named variables:
field_mask   = ones(width) << shift
new_bits     = (value << shift) & field_mask   (the mask drops bits that
                                                don't fit in the field)
current     = *reg              (ONE read of the register)
updated      = (current & ~field_mask) | new_bits
*reg         = updated           (ONE write)
```

</details>

<details>
<summary>reg_field_read</summary>

```text
shift the register right, then keep 'width' bits
```

</details>

<details>
<summary>gpio_set_mode</summary>

```text
2 bits per pin -> reg_field_write with shift = 2 * pin
```

</details>

<details>
<summary>gpio_write_bsrr</summary>

```text
high -> write bit 'pin'; low -> write bit 'pin + 16'.
A plain "=" write, not "|=": BSRR is write-only.
```

</details>
