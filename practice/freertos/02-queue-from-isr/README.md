# 02 - Queue from an ISR (`xQueueSendFromISR` + `portYIELD_FROM_ISR`)

**Start here:** [`visual/queue-from-isr.html`](../../visual/queue-from-isr.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

## Concept

This is the most common pattern in interrupt-driven firmware. The ISR does the minimum (grab the data, hand it over) and a task does the real work.

```
   hardware: ADC conversion done
              |
              v
   +-----------------------------+
   | ISR (interrupt context)     |   must be short, must never block
   |  read ADC data register     |
   |  xQueueSendFromISR(...)  ---+---> [s5][s4][s3][s2][s1]  queue (5 deep)
   |  portYIELD_FROM_ISR(woken)  |                      |
   +-----------------------------+                      | xQueueReceive(..., portMAX_DELAY)
                                                        v
                                         +---------------------------+
                                         | processing task (prio 2)  |
                                         |  blocked until data comes |
                                         |  filter / print / store   |
                                         +---------------------------+
```

Key points:

- **A queue copies the data.** `xQueueSendFromISR(q, &sample, ...)` copies `sizeof(adc_sample_t)` bytes into the queue's own storage. The ISR's local `sample` can go out of scope right away.
- **The task blocks on `xQueueReceive()`.** It uses no CPU until a sample arrives. The kernel wakes it as soon as the ISR sends something.
- **An ISR can never wait.** If the queue is full, `xQueueSendFromISR()` returns `errQUEUE_FULL` at once and the sample is **lost**. The ISR cannot "try again later". It can only count the loss.

### The `woken` flag and `portYIELD_FROM_ISR`

On a real Cortex-M the ISR ends like this:

```c
void ADC_IRQHandler(void)
{
    BaseType_t higher_priority_task_woken = pdFALSE;
    adc_sample_t sample = read_adc();

    xQueueSendFromISR(adc_queue, &sample, &higher_priority_task_woken);

    portYIELD_FROM_ISR(higher_priority_task_woken);
}
```

Why the two-step dance:

1. The ISR interrupted some task, for example the idle task or a low-priority logger.
2. Sending to the queue may wake the processing task. If that task has a **higher** priority than the interrupted one, `xQueueSendFromISR()` sets `higher_priority_task_woken = pdTRUE`.
3. `portYIELD_FROM_ISR(pdTRUE)` sets the PendSV interrupt pending. When the ADC ISR returns, PendSV runs and switches straight to the processing task.
4. If you **forget** `portYIELD_FROM_ISR`, the data is still in the queue, but the CPU goes back to the interrupted low-priority task. The processing task only runs at the next tick (up to 1 ms later) or when that task blocks. The firmware still works, but latency gets worse in a way that is hard to see.

### What is different in this simulator

The simulated ISR is called from the **tick hook**, which runs inside the port's tick signal handler (see "How the ISR is simulated" in the top-level README). After the tick hook returns, the kernel's tick handler checks whether a higher-priority task was woken and switches to it.

So the simulated ISR ends with `simulated_yield_from_isr(higher_priority_task_woken)` instead. It does **not** switch tasks. It only counts the requests, which the task prints during the "slow job" line. Everything else, including the `woken` variable and the `FromISR` call, is exactly the Cortex-M code.

Calling the port's real `portYIELD_FROM_ISR()` from the tick hook would call `vPortYield()` and switch Linux threads in the middle of the tick handler. The port's own demo never does that, so this kit does not either.

## What to write

In `exercise.c`:

1. `main()`: create the queue.
2. The ISR: send the sample, count the ones that don't fit, ask for a task switch if one is needed.
3. The task: sleep until a sample arrives, detect gaps in `sequence_number`, print each sample, and run the slow job every 20 samples.

Stuck? The page has a hint for each TODO, then the steps: "Your turn", then "Write it".

## Build and run

```
make EX=02-queue-from-isr && ./build/02-queue-from-isr
```

Model answer:

```
make EX=02-queue-from-isr SOLUTION=1 && ./build/02-queue-from-isr-solution
```

## Expected output

```
[     0] main: starting the scheduler (stop with Ctrl-C)
[    50] PROC: sample #  0 value    0  waited   0 ms  (0 more in queue)
[   100] PROC: sample #  1 value  100  waited   0 ms  (0 more in queue)
...
[  1000] PROC: sample # 19 value 1900  waited   0 ms  (0 more in queue)
[  1000] PROC: slow job for 400 ms (ISR yield requests so far: 20)
[  1400] PROC: sample # 20 value 2000  waited 350 ms  (4 more in queue)
[  1400] PROC: sample # 21 value 2100  waited 300 ms  (3 more in queue)
[  1400] PROC: sample # 22 value 2200  waited 250 ms  (2 more in queue)
[  1400] PROC: sample # 23 value 2300  waited 200 ms  (1 more in queue)
[  1400] PROC: sample # 24 value 2400  waited 150 ms  (0 more in queue)
[  1450] PROC: GAP before #28: 3 sample(s) lost (ISR drop counter total = 3)
[  1450] PROC: sample # 28 value 2800  waited   0 ms  (0 more in queue)
```

Patterns to look for:

- In normal operation each sample waits **0 ms**. The task wakes in the same tick as the ISR, because it has a higher priority than the idle task it interrupted.
- After the slow job, five samples come out at once with growing wait times. That is the queue acting as a buffer.
- Then a **GAP**. The number of missing samples matches the ISR's drop counter. Exact numbers can be off by one, depending on where the slow job falls between two ISR calls.
- The yield request count goes up by one per sample while the task is idle. It stops growing during the slow job, because the task is already running and nothing of higher priority gets woken.

## Check yourself

1. Why can the ISR not call `xQueueSend(q, &s, portMAX_DELAY)` and simply wait for room?
2. The queue holds 5 samples, the ISR runs every 50 ms. What is the longest slow job that loses nothing?
3. Name three ways to stop losing samples. Hints: queue length, the priority or duration of the slow job, or a bigger block per queue item (DMA filling a whole buffer, ISR sending only a pointer to it).
4. What happens to latency if you delete the `simulated_yield_from_isr()` line here? What would happen on a Cortex-M if you deleted `portYIELD_FROM_ISR()`?
5. Why is the sample struct copied into the queue, and when would you queue a pointer instead? What new problem does a pointer bring?

## Common mistakes

- **Calling a non-FromISR function in an ISR** (`xQueueSend`, `xSemaphoreGive`, `vTaskDelay`, `log_line`, `printf`). The normal versions may try to block or switch tasks from the wrong context. On a Cortex-M with `configASSERT` on, the port often catches it. Without the assert you get random corruption.
- **Forgetting `portYIELD_FROM_ISR()`.** Nothing crashes. The woken task just runs late. This is the hardest of these mistakes to find.
- **Not initialising `higher_priority_task_woken` to `pdFALSE`.** The FromISR functions only ever set it to `pdTRUE`. They never clear it.
- **Ignoring the return value of `xQueueSendFromISR()`.** You then lose data without knowing it. Always count `errQUEUE_FULL`.
- **Blocking in the ISR** (waiting for room, waiting on a mutex, a busy loop). An ISR must finish in microseconds.
- **ISR priority on a Cortex-M.** An ISR that calls FromISR functions must have an NVIC priority numerically **greater than or equal to** `configMAX_SYSCALL_INTERRUPT_PRIORITY`, which means lower urgency. The default priority 0 is the most urgent, so it is **wrong** for such an ISR. This mistake is very common. Lesson and exercise: [`c-katas/17-irq-priority`](../../c-katas/17-irq-priority/README.md).
- **Processing task priority too low.** If it sits below a busy task, the queue fills even without a slow job.

## Read more

- Kernel book, chapter 5 "Queue Management" and chapter 7 "Interrupt Management": <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch05.md>, <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch07.md>
- `xQueueSendFromISR()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/06-Queues/04-xQueueSendFromISR>
- `xQueueReceive()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/06-Queues/09-xQueueReceive>
