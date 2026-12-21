# Kata 12: data shared with an interrupt

**Start here:** [`visual/isr-shared-data.html`](../../visual/isr-shared-data.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

An interrupt can stop the main loop between any two instructions, even in the middle of `x++` (load, add, store). Any data that both the ISR and the main loop touch needs a plan. This kata practises the three usual plans:

```
 Part 1  critical section     interrupts off around a short copy + reset
 Part 2  read, check, retry   a 64-bit timer read as two 32-bit halves
 Part 3  lock-free queue      one writer per index, C11 atomics for order
```

Kata 01 used `volatile` for its ring buffer. This kata shows where `volatile` stops being enough.

## How the "interrupt" works on a PC

```
 microcontroller                  this kata (Linux program)
 ISR                              SIGALRM signal handler, every 20 us
 cpsid i / __disable_irq()        sigprocmask(SIG_BLOCK, SIGALRM)
 pending IRQ runs on enable       pending signal runs on unblock
 second core (Zynq has 2 x A9)    a second thread (part 3)
```

A signal really does stop the program at a random instruction, so part 1's bugs show up as lost samples, not just in theory.

## What to write
In `exercise.c`:
1. `stats_take`: copy `g_stats` and reset it to zero in one step.
2. `timer_read64`: read a 64-bit counter through two 32-bit registers, right even at the carry.
3. `spsc_init`, `spsc_put`, `spsc_get`: kata 01's queue with `_Atomic` indices. You choose the memory order of each load and store.

The rules and pictures are in `isr_shared.h`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run
```bash
make
```

This builds and runs two programs:
- `test_irq` (parts 1 and 2), with AddressSanitizer like the other katas.
- `test_queue` (part 3), with ThreadSanitizer (TSan). TSan reports *data races*: two threads touch the same memory, at least one of them writes, and nothing orders the two accesses. It can't be combined with AddressSanitizer, which is why there are two programs.

Part 3's two-thread test only runs once the one-thread checks pass.

## Reading a TSan report

If you publish `head` before writing `data[head]`, the values usually still arrive correctly on a PC: x86 keeps stores in order, and the timing is lucky. TSan reports it anyway:

```
WARNING: ThreadSanitizer: data race
  Read of size 4 at 0x555555559084 by main thread:
    #0 spsc_get exercise.c:70            <- the consumer reads data[tail]
  Previous write of size 4 at 0x555555559084 by thread T1:
    #0 spsc_put exercise.c:58            <- the producer wrote data[head]
  Location is global 'g_queue' of size 80
SUMMARY: ThreadSanitizer: data race exercise.c:70 in spsc_get
```

Read it as: "these two lines touched the same 4 bytes in `g_queue`, and nothing guaranteed which came first". The fix is never at the line TSan points to. It is in the ordering *around* it: which store is `release`, which load is `acquire`, and whether the data is written before the index is published.

## Traps this kata tests
- **No critical section** in `stats_take`: samples are lost, and snapshots have `sum != 3 * count` (the test feeds a constant sample of 3).
- **Reset after `irq_restore()`**: the copy is safe, but an interrupt that lands between the restore and the reset is wiped out.
- **`irq_disable()` / `irq_enable()` instead of save and restore**: correct on its own, but it switches interrupts back on in the middle of the caller's critical section.
- **HI then LO without the second HI read** (or LO then HI): wrong by 2^32 ticks, forwards or backwards in time, right at the carry.
- **Read HI, LO, HI2, then use HI2 with the old LO and no retry**: still wrong when LO was read before the carry.
- **`hi << 32` without casting `hi` to `uint64_t` first**: undefined behaviour, and the top half is lost.
- **Publishing `head` before writing the data**, or **`memory_order_relaxed` where release or acquire is needed**: TSan reports a data race.
- **Off-by-one in "full"**, or **not storing the new `tail`**: the ordinary checks fail.

## Check yourself
1. Why must the critical section be short? What does a 50 µs critical section do to a UART receiving at 1 Mbit/s with a 1-byte receive register?
2. On a single-core Cortex-M with no cache, do you still need `release`/`acquire` in the queue, or is the compiler the only problem? What does `atomic_store_explicit(..., memory_order_release)` compile to on Cortex-M4? (Hint: `dmb`.)
3. Part 1 turns interrupts off; part 3 never does. When would you pick each one?
4. `timer_read64` could loop forever in theory. Why doesn't it in practice?
5. On the Zynq, Linux runs on both A9 cores. Is `irq_save()` (`local_irq_save` in the kernel) enough to protect data shared with an ISR that may run on the other core? What does the kernel use instead? (Hint: `spin_lock_irqsave`.)
6. Does `stats_take` itself need `volatile` on `g_stats`, given that `irq_save()` is a function call the compiler can't see into (and `__disable_irq()` has a "memory" clobber)? Where would leaving `volatile` out break things? (Hint: a main loop that waits with `while (g_stats.count == 0) { }`.)

## References
- Cortex-A9 MPCore TRM, "Global timer": the read HI, LO, HI procedure. Xilinx's `XTime_GetTime()` (in `xtime_l.c`) does exactly this.
- cppreference: [memory_order](https://en.cppreference.com/w/c/atomic/memory_order).
- [Mastering the FreeRTOS Real Time Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel-Book): "Resource management" (critical sections, `taskENTER_CRITICAL_FROM_ISR`).
- Linux kernel documentation: `Documentation/core-api/circular-buffers.rst` is the same queue in kernel form.
