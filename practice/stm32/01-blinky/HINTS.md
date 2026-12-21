# Hints: Project 01: blinky

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`led_init`**: Three registers, and the order matters. Which one makes the other two work at all? If you switch a pin to output first and set its level second, what does the LED do in between? For MODER, this is kata 05.
- **`led_set`**: "On" means the pin is LOW. Which half of BSRR makes a pin low?
- **`led_toggle`**: BSRR is write-only. Which register in the list in `blinky.h` tells you the current level? Then reuse `led_set`.
- **`SysTick_Handler`**: One line.
- **`tick_init`**: Three registers: LOAD, VAL, CTRL. The counter includes 0, so how many counts is one round if LOAD = 9? CTRL needs three bits, all named in `blinky.h`.
- **`tick_ms`**: One line.
- **`tick_wait_ms`**: Kata 06's subtraction in a loop. If it never returns: is `SysTick_Handler` running, and is `g_tick_ms` volatile?
- **`every_init`**: Kata 06, with the period stored in the struct.
- **`every_due`**: Copy your kata 06 code. What replaces `EVERY_PERIOD_MS`?

## Steps (nearly the answer)

<details>
<summary>led_init</summary>

```text
1. RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN, then read it back once
   ((void)RCC->AHB4ENR) so the clock is running before step 2
2. both LEDs OFF first: pins 2 and 3 HIGH, with one write to GPIOC->BSRR
3. GPIOC->MODER: for pins 2 and 3, clear the 2-bit field, then set it
   to 01 (output). Read MODER once, change the copy, write it once.
   Leave every other pin's bits alone.
```

</details>

<details>
<summary>led_set</summary>

```text
pin = LED_GREEN_PIN or LED_RED_PIN.
on  -> pin LOW:  GPIOC->BSRR = 1 << (pin + 16)
off -> pin HIGH: GPIOC->BSRR = 1 << pin
```

</details>

<details>
<summary>led_toggle</summary>

```text
read GPIOC->ODR: if the pin is HIGH (LED off), turn it on, else off.
```

</details>

<details>
<summary>SysTick_Handler</summary>

```text
add 1 to g_tick_ms
```

</details>

<details>
<summary>tick_init</summary>

```text
SysTick->LOAD = SYSCLK_HZ / 1000 - 1
SysTick->VAL  = 0                  (start counting from LOAD)
SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk
              | SysTick_CTRL_ENABLE_Msk
```

</details>

<details>
<summary>tick_ms</summary>

```text
return g_tick_ms
```

</details>

<details>
<summary>tick_wait_ms</summary>

```text
start = tick_ms(); wait while (uint32_t)(tick_ms() - start) < ms
```

</details>

<details>
<summary>every_init</summary>

```text
start_ms = tick_ms(), period_ms = period_ms
```

</details>

<details>
<summary>every_due</summary>

```text
if (uint32_t)(tick_ms() - start_ms) >= period_ms:
    start_ms += period_ms        (store it!)
    return true
return false
```

</details>
