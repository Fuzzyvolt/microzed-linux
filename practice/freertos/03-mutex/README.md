# 03 - Mutex: sharing a UART between tasks

**Start here:** [`visual/mutex.html`](../../visual/mutex.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

## Concept

Two tasks print to one UART. The UART sends **one character at a time**, so a line of 55 characters takes about 55 ms at 9600 baud. If a higher-priority task wakes up in the middle of that line and prints too, its characters land in the middle of the other line.

```
 STATUS (prio 1): "status #2: temp=23.5C pre"        "ssure=101.3kPa ..."
                                            \       /
 ALARM  (prio 3):                            "ALARM! door open\n"
                                                    ^
                          preempts STATUS between two characters
```

The fix is to make "send one whole message" an operation nobody can cut into. Each task **takes a mutex** before it sends and **gives it back** after the last character.

```
 STATUS: take --- s t a t u s ... 4 5 % \n --- give
 ALARM :            take (BLOCKS) ..................... got it --- A L A R M ... give
```

The UART here is pretend. `uart_send_char()` writes one byte with the Linux `write()` call and busy-waits 1 tick. It behaves like a polling UART driver on an MCU.

### Priority inheritance

Look at the second diagram. While ALARM waits, STATUS (priority 1) holds the mutex. Now picture a third task, MEDIUM (priority 2), that wakes up and runs a long calculation. MEDIUM outranks STATUS, so STATUS stops in the middle of its line. ALARM, the most important task, now waits for MEDIUM, a task it has nothing to do with. This is **priority inversion**, and it can go on for as long as MEDIUM keeps running. (It famously reset the Mars Pathfinder lander in 1997.)

A FreeRTOS **mutex** prevents most of this with **priority inheritance**. When ALARM blocks on a mutex that STATUS holds, the kernel temporarily raises STATUS to ALARM's priority (3). MEDIUM can no longer preempt it, STATUS finishes its line quickly and gives the mutex back, and its priority drops to 1 again. The solution prints a note when this happens (`^ sent at priority 3 (inherited)`).

### Why not a binary semaphore?

A binary semaphore can also be "taken" and "given", so it looks like a lock. But:

- It has **no owner**, so the kernel does not know whose priority to raise. **No priority inheritance.**
- Any task, or an ISR, can give it, even one that never took it. A bug like that silently breaks the lock.
- A mutex records its holder, and the kernel can check that the holder is the one who gives it back.

Rule of thumb: **mutex for protecting a resource, binary semaphore or task notification for signalling an event** (exercise 04). Never take a mutex in an ISR. An ISR cannot block, and it cannot inherit a priority.

## What to write

1. Run the starter **as it is** and look at the garbled output.
2. TODO 1 to 4: declare the mutex, create it in `main()`, take it in `uart_lock()` and give it back in `uart_unlock()`.
3. TODO 5: print the inherited priority note.

Stuck? The page has a hint for each part, then the steps: "Your turn", then "Write it".

## Build and run

```
make EX=03-mutex && ./build/03-mutex
```

Model answer (with switches for the experiments at the top of the file):

```
make EX=03-mutex SOLUTION=1 && ./build/03-mutex-solution
```

The page's example program (three tasks and an SPI bus, for 3 seconds):

```
make EX=03-mutex example
```

The starter, the model answer and `example.c` were compiled and run with the V11.3.3 kernel on Linux, in a cloud session. They have not been run on the Mint laptop yet.

## Expected output

The UART lines have no tick prefix, because they bypass `log_line()`. Exact positions of the breaks vary from run to run.

**Starter (no lock).** ALARM text appears inside STATUS lines, and ALARM never waits:

```
status #1: temp=23.5C pressure=101.3kPa humidity=45%
ALARM! door open (waited 0 ms for the UART)
status #2: temp=23.5C pressure=101.3kPa humALARM! door open (waited 0 ms for the UART)
idity=45%
status #3: temp=23ALARM! door open (waited 0 ms for the UART)
.5C pressure=101.3kPa humidity=45%
```

**With the mutex.** Every line is whole, ALARM sometimes waits, and STATUS sometimes inherits priority 3:

```
status #2: temp=23.5C pressure=101.3kPa humidity=45%
  ^ sent at priority 3 (inherited)
ALARM! door open (waited 14 ms for the UART)
status #3: temp=23.5C pressure=101.3kPa humidity=45%
ALARM! door open (waited 0 ms for the UART)
```

Patterns: no broken lines. The "waited" time is at most about one STATUS line plus the note (about 90 ms). The inherited note appears exactly in the cycles where ALARM had to wait.

**Experiment (solution file).** Set `UART_LOCK_TYPE` to `LOCK_BINARY_SEMAPHORE` and `START_MEDIUM_HOG` to `1`. Some ALARM waits now jump to 200 ms or more, because the hog preempts STATUS while STATUS holds the semaphore. Switch back to `LOCK_MUTEX` with the hog still on, and the waits drop back to one line or less.

## Check yourself

1. Why must the mutex be created **before** `vTaskStartScheduler()`, or at least before any task uses it?
2. ALARM measured "waited 0 ms" in the starter. Is that good news?
3. With the mutex, what is the worst-case time ALARM waits? Which numbers in the code decide it?
4. Why does the inherited-priority note only appear in some cycles?
5. Could you call `uart_lock()` from an ISR? What would you do instead if an ISR needs to print something?
6. Another fix is a **gatekeeper task**: the only task that touches the UART, fed through a queue of messages. What does it cost, and what does it gain compared with the mutex?

## Common mistakes

- **Forgetting to give the mutex** on an early `return` or error path. The next task blocks forever. Keep one take and one give per function, with no returns in between.
- **Holding a mutex for a long time,** for example around a slow flash write. Every task that needs it waits that long. Copy the data out under the mutex, then do the slow part after giving it back.
- **Taking a mutex in an ISR,** or giving one there. Not allowed. Use FromISR signalling instead.
- **Using a binary semaphore as a lock.** You lose priority inheritance (see above).
- **Taking the same (non-recursive) mutex twice in one task.** The task deadlocks with itself. Use a recursive mutex (`configUSE_RECURSIVE_MUTEXES`) only if you really need to nest.
- **Two mutexes taken in different orders** by two tasks. That is the classic deadlock. Always take them in the same order.
- **Stack size:** `snprintf()` needs a fair amount of stack. On an MCU a task that formats text often needs more than `configMINIMAL_STACK_SIZE`.

## Read more

- Kernel book, chapter 8 "Resource Management" (mutexes, priority inversion, gatekeeper tasks): <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch08.md>
- `xSemaphoreCreateMutex()`, `xSemaphoreTake()`, `xSemaphoreGive()`: see the comments above each macro in `~/FreeRTOS-Kernel/include/semphr.h`, or search the name on freertos.org.
