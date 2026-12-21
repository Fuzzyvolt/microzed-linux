# Hints: Project 08: I²C master

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`i2c_timingr_100k`**: Only PRESC depends on the clock. Check the invalid cases before you compute it: what does `0 / 4 MHz - 1` give in unsigned maths? The header has a worked example to test against.
- **`i2c_error_from_isr`**: Three bits, one after the other. What do you return when none is set?
- **`i2c_addr_reserved`**: Two comparisons cover both reserved ranges and everything above 7 bits.
- **`i2c_init`**: Do it in three blocks: clocks (RCC), pins (GPIOF), peripheral (I2C4). For the pins, kata 05 again, and MODER comes last: until then the pin is not connected to I2C4. AFR has 4 bits per pin and is split in two registers: which one holds pins 14 and 15? TIMINGR can only be written in one state of PE.
- **`wait_flag`**: Read ISR once per round and look at that one value twice. The timeout is kata 06.
- **`begin`**: Two jobs. Flags are cleared in ICR, not ISR. Then a wait with a timeout, but for a flag to go *away*: can you use `wait_flag`?
- **`finish`**: Three groups: OK (almost nothing to do), NACK (the hardware still sends a STOP: wait for it), everything else (reset the peripheral with PE). Write the reset as its own small function, because the NACK path may need it too.
- **`i2c_probe`**: An address and nothing else: NBYTES is 0. Who sends the STOP? And how is the 7-bit address placed in CR2? After success, one flag is still set.
- **`i2c_write_reg`**: NBYTES counts everything after the address. Write a small helper that sends one byte (wait, then TXDR), and use it for the register bytes and for the data. What do you do when it returns an error in the middle?
- **`i2c_read_regs`**: Compare the two CR2 lines of `i2c_read_regs` in the header. Which bit is missing in the first one, and which flag tells you that phase is over?
- **`i2c_scan`**: Two functions you already wrote do the work. Keep "how many I found" and "how many I may store" apart.
- **`i2c_bus_recover`**: You are the clock now: pins as plain open-drain outputs, BSRR for every edge, IDR to see what the line really does. Read SDA *before* each pulse, so a free bus gets none. When do you check whether SDA is released: before or after `i2c_init()`?

## Steps (nearly the answer)

<details>
<summary>i2c_timingr_100k</summary>

```text
0 if kernel_hz is 0 or not a multiple of 4 000 000
presc = kernel_hz / 4 000 000 - 1;  0 if presc > 15
return the five fields, each shifted to its place (I2C_TIMINGR_PRESC_Pos, ...):
  PRESC = presc, SCLDEL = 4, SDADEL = 2, SCLH = 15, SCLL = 19
```

</details>

<details>
<summary>i2c_error_from_isr</summary>

```text
BERR -> I2C_BUS_ERROR, else ARLO -> I2C_ARB_LOST,
else NACKF -> I2C_NACK, else I2C_OK
```

</details>

<details>
<summary>i2c_addr_reserved</summary>

```text
true below 0x08 and above 0x77
```

</details>

<details>
<summary>i2c_init</summary>

```text
RCC->AHB4ENR GPIOFEN, RCC->APB4ENR I2C4EN, read back
RCC->APB4RSTR: set I2C4RST, then clear it (every I2C4 register to reset)
RCC->D3CCIPR: I2C4SEL = 00, PCLK4. Clear the two bits.
PF14, PF15:
  BSRR: both high first (released)
  OTYPER: open-drain (1)
  OSPEEDR: low speed (00) is plenty for 100 kHz
  PUPDR: pull-up (01), a backup for the board's resistors
  AFR[1]: AF4, 4 bits per pin at (pin - 8) * 4
  MODER: alternate function (10). Clear, then set (kata 05).
I2C4->CR1 = 0 (TIMINGR can be written only while PE = 0)
I2C4->TIMINGR = i2c_timingr_100k(I2C_KERNEL_HZ)
I2C4->CR1 = I2C_CR1_PE
```

</details>

<details>
<summary>wait_flag</summary>

```text
start = tick_ms()
forever:
  isr = I2C4->ISR
  error = i2c_error_from_isr(isr): if not OK, return it   (errors FIRST)
  if isr has flag: return I2C_OK
  if tick_ms() - start > I2C_TIMEOUT_MS: return I2C_TIMEOUT
```

</details>

<details>
<summary>begin</summary>

```text
ICR = NACKCF | STOPCF | BERRCF | ARLOCF      (old flags away)
while ISR has BUSY: after I2C_TIMEOUT_MS, return I2C_BUSY
return I2C_OK
```

</details>

<details>
<summary>finish</summary>

```text
NACK:  ICR = NACKCF; wait_flag(STOPF); if that fails, CR2 |= STOP and
       wait again; if that fails too, do the reset below. ICR = STOPCF.
TIMEOUT, BUS_ERROR, ARB_LOST (anything but OK and NACK): reset:
       CR2 = 0; CR1 &= ~PE; while CR1 still reads PE: wait; CR1 |= PE
always: ISR = I2C_ISR_TXE (flush TXDR); CR2 = 0
```

</details>

<details>
<summary>i2c_probe</summary>

```text
addr7 > 0x7F: I2C_BAD_ARG
begin(); if not OK, return it
CR2 = (addr7 << 1) | AUTOEND | START          (NBYTES = 0: address only)
wait STOPF; if OK, clear it (ICR = STOPCF)
return finish(status)
```

</details>

<details>
<summary>i2c_write_reg</summary>

```text
bad arguments: I2C_BAD_ARG (rules in i2c.h)
begin()
CR2 = (addr7 << 1) | ((reg_size + len) << I2C_CR2_NBYTES_Pos) | AUTOEND | START
register bytes, MSB first (only the low byte if reg_size is 1), then
data[0..len-1]: each one: wait TXIS, then TXDR = byte
wait STOPF, clear it
return finish(status)        (on every path after begin(), errors too)
```

</details>

<details>
<summary>i2c_read_regs</summary>

```text
bad arguments: I2C_BAD_ARG
begin()
write phase: CR2 = SADD | NBYTES(reg_size) | START          (NO AUTOEND)
             register bytes via TXIS, then wait TC
read phase:  CR2 = SADD | RD_WRN | NBYTES(len) | AUTOEND | START   (repeated START)
             each byte: wait RXNE, data[i] = (uint8_t)RXDR
wait STOPF, clear it
return finish(status)
```

</details>

<details>
<summary>i2c_scan</summary>

```text
for addr 0..0x7F: skip reserved ones; if i2c_probe(addr) is OK,
store it in found[count] (only while count < max), count++.
Return count.
```

</details>

<details>
<summary>i2c_bus_recover</summary>

```text
1. RCC GPIOFEN on; PF14, PF15: BSRR high, OTYPER open-drain, MODER 01 (output)
2. while SDA (GPIOF->IDR bit 15) is low, at most 9 times:
     SCL low, cycles_wait(I2C_HALF_BIT_CYCLES), SCL high, cycles_wait(...)
3. STOP: SCL low, wait, SDA low, wait, SCL high, wait, SDA high, wait
   released = SDA reads high
4. i2c_init()
return released ? I2C_OK : I2C_BUS_STUCK
```

</details>
