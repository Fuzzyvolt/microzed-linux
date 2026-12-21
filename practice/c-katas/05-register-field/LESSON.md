# Lesson for kata 05: changing bits

1. Read this page and `example.c` side by side.
2. Answer "Predict" on paper, **then** run the example.
3. Do "Change it". Small edits, run after each one.
4. Close the example and start the kata.

## The problem

You control hardware by writing numbers to special addresses, called **registers**. One register often holds several settings, a few bits each:

```
 bit:   7   6   5   4   3   2   1   0
        -   [  SPEED  ]  -   -  DIR  ON
```

You want to change one setting and leave all the other bits exactly as they were. The example does this for a made-up motor register.

## The C you need

| Code | Does | Example |
|---|---|---|
| `1u << 4` | move a 1 up 4 places | `0001 0000` |
| `a \| b` | OR: 1 if either is 1 | **sets** bits |
| `a & b` | AND: 1 only if both are 1 | **keeps** some bits, drops the rest |
| `~a` | NOT: flip every bit | `~0000 0010` is `1111 1101` |
| `a >> 4` | move everything down 4 places | brings a field to the right end |

`0x88` is hexadecimal: each digit is 4 bits, and 8 is `1000`, so `0x88` is `1000 1000`.

A **mask** is a number with 1s at the bits you care about.

## How the example works

- **Set a bit:** `motor | MOTOR_ON`. OR with 0 changes nothing, so only the masked bit changes.
- **Clear a bit:** `motor & ~MOTOR_DIR`. The flipped mask is 1 everywhere except at that bit. AND with 1 changes nothing, AND with 0 gives 0.
- **Test a bit:** `(motor & MOTOR_ON) != 0`.
- **Write three bits:** *clear* all three, then OR in the new value. The clear matters: OR can only turn bits on, never off.
- **Read three bits:** shift them down, then AND with 7 (`111`) to drop everything above them.

## Predict, then run

The register is `1101 1001`, so SPEED is 5 (`101`). Someone forgets to clear, and only ORs in a 2 (`010`).

1. What does the register look like?
2. Which speed is that?

```bash
make example
```

<details>
<summary>Answers</summary>

`1111 1001`. The three SPEED bits are `111`: `101 | 010`. So you asked for speed 2 and got 7, the maximum. A nice bug to have on a motor.

</details>

## Change it

1. Use speed 7 instead of 5. Which bits change in the output?
2. Now use speed **9** instead of 5 (it doesn't fit in three bits). What does the speed read back as? Which other bit is in danger?
3. `^` (XOR) flips the bits that are 1 in the mask. Use it to change DIR twice, and print the register after each time.

<details>
<summary>Answers</summary>

1. All three SPEED bits are 1: `1111 1001`.
2. It reads back as 1. 9 is `1001`: the low three bits (`001`) land in SPEED, and the top 1 lands in bit 7, which belongs to someone else. Here bit 7 was already 1, so you can't see the damage. Start with `0x08` instead of `0x88` and you can.
3. `motor = motor ^ MOTOR_DIR;` gives DIR = 1 the first time and 0 the second.

</details>

## Now the kata

| | Example | Kata 05 |
|---|---|---|
| Field | always 3 bits, starting at bit 4 | **any** width, starting at **any** bit |
| Too-big values | spill over (change 2) | must be cut off |
| Register | a normal variable | reached through a pointer, `*reg` |

New for you:
- The 7 (`111`) and the 4 become calculated values. Start with the helper `ones()`: which number has `width` ones?
- `volatile uint32_t *reg` is a pointer to a register. `volatile` tells the compiler that the hardware may change it, so every read and write in your code must really happen.
- `BSRR`, a register where you don't need the read and clear at all. `reg_field.h` explains it.
