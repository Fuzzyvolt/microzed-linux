# FreeRTOS practice kit (Linux simulator)

Six small exercises that teach the FreeRTOS basics by writing them yourself: tasks, a queue fed by an ISR, a mutex, task notifications, periodic timing, and an event-group watchdog. They run on the Mint laptop with the official FreeRTOS **POSIX/Linux port**. No board is needed.

> **Tested** with gcc 13.3 on Ubuntu 24.04 and the kernel release below: all starters and model solutions build and run, and the solutions print what the READMEs show, apart from a tick or two. Not tried on Linux Mint. If `make` fails, paste the first error and it will be fixed.

## How each exercise works

Each folder `0N-name/` has:

- `README.md`: the concept with a diagram, what to write, the expected output, "Check yourself" questions and common mistakes. **Read it first.**
- `exercise.c`: a starter that compiles and runs, with `/* TODO */` markers.
- `solution.c`: a model answer. Compare after you have tried.

01 to 04 also have a lesson page in [`../visual/`](../visual/README.md), with the hints, and `example.c`, the complete program that the page explains. New to the topic? Start there.

Starters can show "unused variable" warnings until you fill in the TODOs. They are harmless.

Suggested order: 01, 02, 03, 04, 05, 06. 02 introduces the simulated ISR, which 04 uses again.

| Folder | Topic |
| --- | --- |
| `01-tasks` | `xTaskCreate`, priorities, `vTaskDelay`, preemption |
| `02-queue-from-isr` | ISR to task with `xQueueSendFromISR`, full queue, dropped samples |
| `03-mutex` | Shared UART, `xSemaphoreCreateMutex`, priority inheritance |
| `04-task-notify` | `vTaskNotifyGiveFromISR` / `ulTaskNotifyTake` vs binary semaphore |
| `05-delay-until` | `vTaskDelay` vs `xTaskDelayUntil`, drift, overrun |
| `06-event-group-watchdog` | `xEventGroupWaitBits` (all bits, clear on exit, timeout) |

## Setup (once, on the Mint laptop)

`gcc` and `make` are already installed. You need one more thing: the FreeRTOS kernel source. The kit is pinned to the release tag **V11.3.3**, the latest FreeRTOS-Kernel release when this was written.

**1. Download the kernel source.** This clones one snapshot of the V11.3.3 tag, without history, from GitHub into `~/FreeRTOS-Kernel`. It is a few tens of MB. Most of that is ports for other CPUs, which are never compiled here.

```
git clone --depth 1 --branch V11.3.3 https://github.com/FreeRTOS/FreeRTOS-Kernel.git ~/FreeRTOS-Kernel
```

To undo, delete the folder: `rm -rf ~/FreeRTOS-Kernel`. Nothing else is installed or changed.

**2. Check that the POSIX port is there.** You should see `port.c`, `portmacro.h` and a `utils` folder.

```
ls ~/FreeRTOS-Kernel/portable/ThirdParty/GCC/Posix
```

**3. Check the size** (optional):

```
du -sh ~/FreeRTOS-Kernel
```

**4. Get the kit.** It comes with the repo:

```
cd ~/microzed-linux && git pull
```

If you cloned the kernel somewhere else, add `FREERTOS_KERNEL=/your/path` to every `make` command.

## Build and run

Run everything from this folder:

```
cd ~/microzed-linux/practice/freertos
```

Build your version of exercise 01:

```
make EX=01-tasks
```

Run it (stop with Ctrl-C):

```
./build/01-tasks
```

Build and run the model solution:

```
make EX=01-tasks SOLUTION=1 && ./build/01-tasks-solution
```

Shortcut that builds and runs in one go:

```
make EX=01-tasks run
```

Run the lesson's example for 3 seconds (01 to 04):

```
make EX=01-tasks example
```

Run for 3 seconds only and keep the log in a file:

```
timeout -s INT 3 ./build/01-tasks | tee run.log
```

(Use `-s INT`. The port never blocks SIGINT, so it always stops the program. Other signals may be blocked while the kernel is in a critical section.)

Delete all built programs:

```
make clean
```

Every build compiles the kernel files too. That takes a few seconds and keeps the Makefile simple.

### What the Makefile compiles

The same file set as the official `FreeRTOS/Demo/Posix_GCC` demo in the FreeRTOS/FreeRTOS repository, minus its demo and trace code:

- Kernel: `tasks.c`, `queue.c`, `list.c`, `timers.c`, `event_groups.c`
- Port: `portable/ThirdParty/GCC/Posix/port.c` and `portable/ThirdParty/GCC/Posix/utils/wait_for_event.c`
- Heap: `portable/MemMang/heap_4.c`. The demo uses `heap_3.c`, a `malloc()` wrapper. `heap_4` is what you would normally use on an MCU.
- Ours: `common/main_helpers.c` and the exercise's `exercise.c` or `solution.c`
- Include paths: this folder (for `FreeRTOSConfig.h`), `common/`, `include/`, the Posix port folder and its `utils/`
- `-pthread` when compiling and linking, because every task is a Linux thread

`FreeRTOSConfig.h` in this folder is shared by all exercises. Every setting has a comment.

## How the simulator works (and where it differs from an MCU)

On a Cortex-M, the kernel switches tasks by saving and restoring CPU registers, and the tick is the SysTick interrupt. The POSIX port fakes both with Linux tools:

```
   Linux process
   +--------------------------------------------------------------------+
   |  thread "LOW"   thread "HIGH"   thread "IDLE"  ...  (one per task)  |
   |     running        waiting         waiting                          |
   |        ^                                                            |
   |        |  SIGALRM every 1 ms ("tick interrupt")                     |
   |  tick thread: loop { pthread_kill(current task's thread, SIGALRM); |
   |                      usleep(1000); }                               |
   +--------------------------------------------------------------------+
```

- **Each task is a pthread.** Only one of them runs at a time. The others wait on a condition variable. A "context switch" wakes the next thread and puts the current one to sleep.
- **The tick** is a `SIGALRM` signal. A hidden tick thread sends it to whichever thread runs the current task, about every millisecond. The signal handler (`vPortSystemTickHandler` in `port.c`) calls `xTaskIncrementTick()` and switches tasks if needed. That signal handler is the port's "interrupt context".
- **"Disabling interrupts"** (critical sections) means blocking signals with `pthread_sigmask()`. SIGINT is never blocked, so Ctrl-C always works.
- **Not real-time.** Linux can delay any thread. Expect tick values in the logs to vary by a tick or two, and a tick to be a bit longer than 1 ms of wall-clock time. Measure everything in ticks, as the exercises do.

Rules this port imposes. Breaking them gives strange hangs, not clean errors:

1. **Threads that FreeRTOS did not create must not call FreeRTOS functions.** No `pthread_create()` plus `xQueueSend()`. The port keeps track of its own threads and refuses or asserts on others.
2. **`printf()` from several tasks** must be serialised with a FreeRTOS mutex. The port's source says so. glibc's `printf` takes an internal lock, and the kernel can freeze a thread while it holds that lock. `log_line()` in `common/` avoids `printf` completely and uses one mutex. See the comment at the top of `common/main_helpers.c`.
3. **Linux calls can return `EINTR`.** The tick signal interrupts system calls such as `write()` and `usleep()` (the port installs its handler without `SA_RESTART`). `common/` handles this for `write()`.
4. **Stack sizes are bookkeeping.** Each task runs on its Linux thread's own stack, so the number passed to `xTaskCreate()` and stack-overflow checking mean little here. On an MCU they are critical. Measure with `uxTaskGetStackHighWaterMark()`.

## How the ISR is simulated, and why

Exercises 02 and 04 need an interrupt that feeds a task. On real hardware, an ADC or GPIO interrupt would do that. The Linux port has no interrupt controller, so something has to stand in for it. The options:

- **A separate pthread that calls `xQueueSendFromISR()`.** Wrong. It is a thread FreeRTOS did not create (rule 1 above). It runs truly in parallel with the task threads, and in this port the FromISR functions do not mask anything (`portSET_INTERRUPT_MASK_FROM_ISR()` is a no-op that relies on running inside the signal handler). It might seem to work and then corrupt a queue.
- **A FreeRTOS task or software-timer callback that calls the FromISR functions.** Legal FreeRTOS code, but it runs in task context, not interrupt context. It teaches the wrong mental model.
- **The tick hook. This is what the kit uses.** With `configUSE_TICK_HOOK = 1`, the kernel calls `vApplicationTickHook()` from `xTaskIncrementTick()`, which runs inside the port's SIGALRM handler. That is this port's interrupt context: all signals are blocked and the interrupted task is frozen. It is the context the FromISR functions expect here. The official `Posix_GCC` demo uses its tick hook the same way: its full demo calls FromISR functions such as `vTaskNotifyGiveFromISR()` from the tick hook.

`common/main_helpers.c` implements the tick hook. It counts ticks and calls your registered function every N ticks:

```c
simulated_isr_start(adc_conversion_complete_isr, pdMS_TO_TICKS(50));
```

Inside that function, the real ISR rules apply. Use only `...FromISR()` functions. Never block. No `log_line()` and no `printf()`.

### The `portYIELD_FROM_ISR` difference

Real Cortex-M ISR:

```c
BaseType_t woken = pdFALSE;
xQueueSendFromISR(q, &v, &woken);   /* may set woken = pdTRUE */
portYIELD_FROM_ISR(woken);          /* pend PendSV: switch tasks when the ISR returns */
```

Simulated ISR in this kit:

```c
BaseType_t woken = pdFALSE;
xQueueSendFromISR(q, &v, &woken);   /* identical */
simulated_yield_from_isr(woken);    /* only counts the request */
```

Why the last line differs:

- In this port, `portYIELD_FROM_ISR(x)` is `portEND_SWITCHING_ISR(x)`, which calls `vPortYield()` when `x` is true. `vPortYield()` switches Linux threads immediately.
- Our "ISR" runs **inside** the tick handler, half-way through `xTaskIncrementTick()`. Switching threads there would freeze the tick handler in the middle of its work.
- It is also unnecessary. When an ISR wakes a higher-priority task, the kernel marks a "yield pending" (`xYieldPendings` in `tasks.c`). Right after the tick hook, `xTaskIncrementTick()` sees that flag and returns "switch needed". The port's tick handler then does the switch, so the woken task still runs in the same tick, just as with `portYIELD_FROM_ISR` on hardware.
- The official demo agrees: when it notifies from the tick hook, it passes `NULL` for the woken flag and never yields there.

So `simulated_yield_from_isr()` keeps the shape of the real code (you still write the `woken` variable and pass it on), and only counts how often a switch was requested. On your real target, replace it with `portYIELD_FROM_ISR(woken)`.

A difference to remember: here the "ISR" fires only on tick boundaries (1 ms resolution), and it cannot interrupt another ISR. Real interrupts arrive at any moment and can nest according to their NVIC priority.

## Files

```
practice/freertos/
  README.md            this file
  Makefile             make EX=<folder> [SOLUTION=1] [run], or make EX=<folder> example
  FreeRTOSConfig.h     kernel configuration, every line commented
  common/
    main_helpers.h     log_line(), busy_wait_ticks(), simulated ISR API
    main_helpers.c     ... and the hook functions the kernel calls
  01-tasks/ ... 06-event-group-watchdog/
    README.md  exercise.c  solution.c  (01 to 04: example.c)
  build/               created by make (not in git)
```

## Reading

- **"Mastering the FreeRTOS Real Time Kernel"**, the free official tutorial book, now maintained on GitHub as the FreeRTOS Kernel Book: <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book>. The relevant chapters: 4 "Task Management" (`ch04.md`), 5 "Queue Management" (`ch05.md`), 7 "Interrupt Management" (`ch07.md`), 8 "Resource Management" (`ch08.md`), 9 "Event Groups" (`ch09.md`), 10 "Task Notifications" (`ch10.md`). The book page on freertos.org: <https://www.freertos.org/Documentation/02-Kernel/07-Books-and-manual/01-RTOS_book>
- **API reference:** <https://www.freertos.org/Documentation/02-Kernel/04-API-references/01-Task-creation/00-TaskHandle> (use the menu on the left). The same text is in the comments of the kernel headers, `~/FreeRTOS-Kernel/include/task.h`, `queue.h`, `semphr.h` and `event_groups.h`, which always match the version you compile.
- **The Linux simulator page:** <https://www.freertos.org/FreeRTOS-simulator-for-Linux.html>
- **The port source** is short and readable. The comment block at the top of `~/FreeRTOS-Kernel/portable/ThirdParty/GCC/Posix/port.c` lists the port's limitations.
- **The official demo** this kit is based on: <https://github.com/FreeRTOS/FreeRTOS/tree/main/FreeRTOS/Demo/Posix_GCC> (`Makefile`, `FreeRTOSConfig.h`, `main.c`).
