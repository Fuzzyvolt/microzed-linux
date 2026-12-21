# 01 - Tasks, priorities and `vTaskDelay()`

**Start here:** [`visual/tasks.html`](../../visual/tasks.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

## Concept

A **task** is a C function with an endless loop. FreeRTOS gives each task its own stack and decides which task uses the CPU.

Every task is always in one of these states:

```
              vTaskDelay(), waiting on a queue/mutex...
   RUNNING  ---------------------------------------------->  BLOCKED
     ^  |                                                       |
     |  | a higher-priority task                                | delay over / data arrived
     |  | became ready (preemption)                             |
     |  v                                                       v
   READY  <--------------------------------------------------------
```

(There is also SUSPENDED, which you do not need yet.)

The scheduler rule is short: **the highest-priority READY task runs.** With `configUSE_PREEMPTION = 1`, it applies the rule on every tick and whenever a task becomes ready. A low-priority task that is in the middle of a calculation is paused at once when a higher-priority task wakes up.

Two ways to "wait":

- `busy_wait_ticks(n)` (from `common/`): the task keeps the CPU and spins. Lower-priority tasks cannot run. This stands in for real work, such as a calculation.
- `vTaskDelay(n)`: the task **blocks**. It leaves the CPU and the scheduler ignores it until `n` ticks have passed. Lower-priority tasks, or the idle task, run meanwhile.

The timeline you should see:

```
time (ms)    0    5         255  260       305              505  510
HIGH (p2)   [##]..sleeping...[##]...sleeping.....................[##]...
LOW  (p1)       [##########  ..  #########]....sleeping.....[####  ...
                             ^
                  LOW is paused here: HIGH woke up and took the CPU
```

## What to write

Open `exercise.c` and fill in TODO 1 to 6:

1. `low_priority_task`: log, work, log, sleep.
2. `high_priority_task`: the same pattern with the HIGH values.
3. `main()`: create both tasks and check the result.

Delete the placeholder lines as the TODOs tell you.

Stuck? The page has a hint for each TODO, then the steps: "Your turn", then "Write it".

## Build and run

From `practice/freertos/`:

```
make EX=01-tasks && ./build/01-tasks
```

The model answer:

```
make EX=01-tasks SOLUTION=1 && ./build/01-tasks-solution
```

The page's example, a music player with two tasks (it stops after 3 seconds):

```
make EX=01-tasks example
```

Stop your own program and the model answer with Ctrl-C. To stop by itself after 3 seconds and keep a copy of the log:

```
timeout -s INT 3 ./build/01-tasks | tee run.log
```

## Expected output

The numbers in brackets are the tick count (1 tick = 1 ms). They can differ by a tick or two from run to run, because the simulator runs on top of Linux and Linux is not real-time.

```
[     0] main: creating tasks
[     0] main: starting the scheduler (stop the program with Ctrl-C)
[     0] HIGH: woke up, 5 ms of work
[     5] HIGH: done, sleep 250 ms
[     5] LOW : cycle 1, start 300 ms of work
[   255] HIGH: woke up, 5 ms of work        <-- between LOW's "start" and "done"
[   260] HIGH: done, sleep 250 ms
[   305] LOW : cycle 1, work done, sleep 200 ms
[   505] LOW : cycle 2, start 300 ms of work
[   510] HIGH: woke up, 5 ms of work        <-- again inside LOW's work
[   515] HIGH: done, sleep 250 ms
```

Patterns to look for:

- HIGH runs first at tick 0, although LOW was created first. The highest-priority ready task wins.
- HIGH lines appear **between** a LOW "start" and the matching LOW "done". That is preemption.
- A LOW line never appears between HIGH "woke up" and HIGH "done". LOW can never interrupt HIGH.

## Try this

- Give both tasks the same priority. With `configUSE_TIME_SLICING = 1` they now share the CPU tick by tick. HIGH's 5 ms of work can stretch, because LOW gets every other tick.
- Swap the priorities. HIGH now often has to wait until LOW finishes its 300 ms.
- Replace LOW's `busy_wait_ticks()` with `vTaskDelay()`. The tasks hardly ever compete, because both spend their time blocked. Real firmware should look like this: tasks that block most of the time.

## Check yourself

1. Why does HIGH print first, although `main()` created LOW first?
2. What would happen to LOW if HIGH used `busy_wait_ticks()` instead of `vTaskDelay()` for its sleep?
3. `vTaskDelay(pdMS_TO_TICKS(250))` at 1000 Hz is 250 ticks. What is it at `configTICK_RATE_HZ = 100`? And what does `vTaskDelay(250)` (no macro) mean at 100 Hz?
4. `vTaskDelay(1)` can block for much less than 1 ms. Why? (Hint: when does the next tick come?)
5. Which task runs when both LOW and HIGH are blocked?

## Common mistakes

- **Returning from a task function.** A task must never `return`. If it is finished, it calls `vTaskDelete(NULL)`. On a Cortex-M port a return lands in `prvTaskExitError()`, which asserts and stops. Other ports behave differently, so never rely on it.
- **Forgetting `pdMS_TO_TICKS()`.** `vTaskDelay(100)` means 100 **ticks**. That is only 100 ms when the tick rate is 1000 Hz.
- **Busy-waiting instead of blocking.** A high-priority task that spins starves every task below it. Use a delay, a queue or a notification so the task blocks.
- **Bad priority choice.** Give the highest priorities to short, time-critical tasks, not to "important" long-running ones. A long computation at high priority makes everything else late.
- **Stack size in bytes.** The third argument of `xTaskCreate()` is in **words** (`StackType_t`). That is 4 bytes on a Cortex-M and 8 bytes on this 64-bit simulator. On an MCU, measure it with `uxTaskGetStackHighWaterMark()`. On this port the number is mostly bookkeeping, because each task runs on a Linux thread stack.
- **Not checking `xTaskCreate()`.** It returns `errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY` when the heap is full. Check for `pdPASS`.

## Read more

- Kernel book, chapter 4 "Task Management": <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch04.md>
- `vTaskDelay()` API page: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/01-vTaskDelay>
- `xTaskCreate()` is documented in the comment above its declaration in `~/FreeRTOS-Kernel/include/task.h`.
