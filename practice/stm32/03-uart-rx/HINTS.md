# Hints: Project 03: UART receive

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`rb_init`**: Copy it from kata 01.
- **`rb_put`**: Copy it from kata 01. The order of the two writes matters for real now.
- **`rb_get`**: Copy it from kata 01.
- **`uart_rx_irq_init`**: An interrupt passes two gates: the peripheral must raise it, and the CPU's interrupt controller must let it through. `uart_rx.h` names both. When should the ring be ready: before or after the gates open? And for CR1: `=` or `|=`?
- **`USART3_IRQHandler`**: Two flags can bring you here: RXNE and ORE. For each one, find in `uart_rx.h` what clears it. One clears when you read a register, the other needs a write.
- **`uart_getc`**: Why is the return type `int` and not `uint8_t`?
- **`line_init`**: `line_clear` does most of it. Which field does it leave alone?
- **`line_clear`**: Think of a terminal that sends `\r\n`: when is `line_clear` called, and what arrives next?
- **`line_add`**: Sort the characters into groups first: line endings, erase, not printable, printable. Handle one group per `if`, and let only the last group touch the buffer. The awkward one is `\n` after `\r`: what do you need to remember from the previous call, and when do you update it?

## Steps (nearly the answer)

<details>
<summary>rb_init</summary>

```text
empty: head = tail = 0
```

</details>

<details>
<summary>rb_put</summary>

```text
next = (head + 1) % RX_SIZE; full if next == tail;
store the byte at head FIRST, then publish head = next.
```

</details>

<details>
<summary>rb_get</summary>

```text
empty if head == tail; *out = data[tail]; tail = next.
```

</details>

<details>
<summary>uart_rx_irq_init</summary>

```text
rb_init(&g_rx), both counters = 0
USART3->CR1 |= USART_CR1_RXNEIE_RXFNEIE
NVIC_EnableIRQ(USART3_IRQn)
```

</details>

<details>
<summary>USART3_IRQHandler</summary>

```text
  if ISR has ORE: count it in g_rx_overruns, clear it (ICR = USART_ICR_ORECF)
  while ISR has RXNE:
      byte = (uint8_t)USART3->RDR        (reading clears RXNE)
      if rb_put fails: count it in g_rx_dropped
Forgetting to clear ORE: the interrupt fires again at once, forever.
```

</details>

<details>
<summary>uart_getc</summary>

```text
if rb_get(&g_rx, &byte) gives a byte, return it, else -1
```

</details>

<details>
<summary>line_init</summary>

```text
line_clear(line), and last_was_cr = false
```

</details>

<details>
<summary>line_clear</summary>

```text
len = 0, text[0] = '\0', overflow = false. Leave last_was_cr alone.
```

</details>

<details>
<summary>line_add</summary>

```text
in this order:
was_cr = line->last_was_cr;  line->last_was_cr = (c == '\r')
'\n' right after '\r'         -> IGNORED (same Enter)
'\r' or '\n'                  -> text[len] = '\0'; DONE
0x08 or 0x7F (backspace/DEL)  -> remove the last char: ERASED, or IGNORED if empty
not 0x20..0x7E                -> IGNORED
line full (len == LINE_MAX)   -> overflow = true; IGNORED
otherwise                     -> text[len++] = c; text[len] = '\0'; ADDED
```

</details>
