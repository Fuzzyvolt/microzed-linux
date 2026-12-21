# Project 03: receiving on the UART with an interrupt

**Start here:** [`visual/uart-rx.html`](../../visual/uart-rx.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Sending is easy: wait until there's room, write a byte. Receiving is the hard direction, because bytes arrive when *they* want: one every 87 µs at 115200 baud. The USART holds just one received byte. This project catches each byte in an interrupt, keeps it in kata 01's ring buffer, and builds a small command shell on top.

```
 picocom ──USB──> ST-LINK ──PD9──> USART3 RDR (1 byte!)
                                      │ RXNE interrupt
                                      v
                            USART3_IRQHandler: rb_put(&g_rx, RDR)
                                      │
           [ . . h e l l o . . . . . . . . . ]   64-slot ring
                                      │
 main loop: c = uart_getc() ──> line_add(&line, c) ──> "led red on" ──> run_command
```

The `busy` command shows why this matters: it blocks the main loop for 3 seconds. Keep typing during it. With the interrupt and the ring, nothing is lost (up to 63 characters). Without them, only one byte would be left, because that's all the USART has room for.

## What to write
In `exercise.c`:
- The ring buffer `rb_init`, `rb_put`, `rb_get`. Your kata 01 code with `RX_SIZE` 64: copy it over.
- `uart_rx_irq_init`, `USART3_IRQHandler`, `uart_getc`.
- The line editor `line_init`, `line_clear`, `line_add`.

The rules are in `uart_rx.h`. `uart_init()` and sending (`uart_putc`, `uart_puts`) are given in `common/uart.c`. Read it: it's the sending half you'd write yourself.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

`make example` runs the page's program, `example.c`, on the laptop with a pretend chip (`example.h`). It was run that way, and its syntax was checked against ST's headers. The exercise itself compiles without errors, but has not run on a board.

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

After the checks, the board asks you to type `hello` and press Enter, through your interrupt. Then you get a `>` prompt. Try `help`, `led red on`, `ticks`, and `busy` (type during it, then try `stats`).

## Traps
- **Forgetting `NVIC_EnableIRQ`**: the USART raises its interrupt flag, but the CPU never sees it.
- **`CR1 = USART_CR1_RXNEIE_RXFNEIE`** instead of `|=`: the USART switches off (UE = 0).
- **Not clearing `ORE`**: its interrupt stays active, so the handler runs again and again and the main loop never runs. The board seems to hang after the first lost byte.
- **Publishing `head` before storing the byte** (kata 01, kata 12): the main loop can read a slot the ISR hasn't filled yet.
- **Treating the `\n` of `\r\n` as a second Enter**: every command runs twice, the second time empty.
- **Writing past `text[LINE_MAX]`** when the line is full: the 33rd character overwrites the next field of the struct (kata 13).

## Check yourself
1. Without the ring buffer, how long may the main loop be busy before a byte is lost at 115200 baud? At 1 Mbaud?
2. `g_rx.head` is `volatile uint32_t`, with no atomics or critical section. Why is that enough here, with one ISR writer and one main-loop reader on a single core? What would change with two cores?
3. While the ISR is running, a second byte arrives. Does the `while (RXNE)` loop help? When would the USART's 16-byte FIFO (`FIFOEN` in CR1) help more?
4. `busy` uses `tick_wait_ms`, which relies on the SysTick interrupt. If the USART interrupt had a higher priority than SysTick and was busy for a long time, what would happen to `tick_ms()`?
5. What would you add to `run_command` to accept `LED RED ON` and extra spaces? Where does that code belong: in the ISR, the line editor or the command parser?

## References
- RM0468: "Universal synchronous/asynchronous receiver transmitter (USART/UART)": ISR, ICR, CR1, RDR.
- PM0253: "Nested vectored interrupt controller (NVIC)".
- Kata 01 (ring buffer) and kata 12 (data shared with an interrupt).
