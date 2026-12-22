# Kata 17: interrupt priorities

**Start here:** [`visual/irq-priority.html`](../../visual/irq-priority.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Every interrupt has a priority. It decides which handler may cut in on which, and which handler may call FreeRTOS. You write the rules of the chip as plain C functions, and a check that finds a forgotten priority at the start of a program.

```
 0  1  2  3  4 | 5  6  7  8  9 10 11 12 13 14 15
 never wait    | wait while FreeRTOS is busy
 may NOT call  | may call the ...FromISR functions
 FreeRTOS      |
<- more urgent            less urgent ->
```

The rules are in `irq_priority.h`. The limit of 5 is this kata's choice, and a common one. In a real project it's `configMAX_SYSCALL_INTERRUPT_PRIORITY` in `FreeRTOSConfig.h`.

## What to write
In `exercise.c`: `prio_to_reg`, `may_use_rtos`, `can_run`, `next_irq` and `find_wrong_irq`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run
```bash
make
```

## Traps this kata tests
- A low number is more urgent, so "more urgent than" is `<`.
- The same priority doesn't cut in. It waits.
- 0 in BASEPRI means no limit. It doesn't block everything.
- BASEPRI holds the shifted value: 0x50, not 5.
- A number above 15, shifted into 8 bits, turns into something more urgent. 16 becomes 0.
- An urgent interrupt that doesn't call FreeRTOS is fine. So is a wrong one that isn't enabled.

## Check yourself
1. Your UART handler calls `xQueueSendFromISR`, and nobody set its priority. Why does it work for hours before something breaks?
2. A motor must stop within 5 µs, and a task must hear about it. The handler has priority 1. How can the task still find out?
3. Why does FreeRTOS set BASEPRI in a critical section on a Cortex-M4 or M7, and not simply switch all interrupts off?
4. FreeRTOS task priorities go the other way. Which one is more urgent: a task with priority 7, or an interrupt with priority 15?

## On the board
- `NVIC_SetPriority(irq, 6)` takes the plain number and shifts it for you. `configMAX_SYSCALL_INTERRUPT_PRIORITY` and `__set_BASEPRI` want the shifted one.
- An STM32H7 has 4 priority bits (`__NVIC_PRIO_BITS` in ST's header). Other chips can have fewer.
- These rules assume that all 4 bits are used to decide who cuts in. That's so after a reset, and with ST's HAL (`NVIC_PRIORITYGROUP_4`).
- Keep `configASSERT` on: FreeRTOS then checks the priority at every `...FromISR` call.
