# 04 - Task notifications instead of a binary semaphore

**Start here:** [`visual/task-notify.html`](../../visual/task-notify.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

## Concept

Often an ISR has no data to pass. It only needs to say "something happened, go and deal with it" (a button edge, "DMA transfer complete", "frame received"). The classic tool is a **binary semaphore**. The ISR gives it and the task takes it.

FreeRTOS has a lighter tool: every task has a built-in 32-bit **notification value**. An ISR can add 1 to it, and the task can block until it is non-zero. No separate kernel object is needed.

```
 Binary semaphore                         Task notification
 ----------------                         -----------------
 ISR --give--> [ semaphore ] --take--> T   ISR --give--> [ T's own 32-bit value ] --take--> T
               (separate object,                         (part of the task's control
                holds 0 or 1)                             block, counts 0,1,2,3...)
```

Why use notifications:

- **Faster and smaller.** No queue object, and less RAM. FreeRTOS documents notifications as much faster than semaphores for this kind of signal.
- **They count.** `vTaskNotifyGiveFromISR()` adds 1 each time. A binary semaphore can only be "given" once. A second give before the task runs fails, and **that event is lost**.

Limits:

- Only **one task** can receive a given notification (the one whose handle you pass). If several tasks must wait for the same event, use a semaphore, a queue or an event group.
- An ISR can send a notification but cannot wait for one.
- The sender must know the receiver's **task handle**.

This exercise makes the lost-event problem visible. Every 5th ISR call raises **3 pulses at once**, as if three edges came in before the task got to run.

```
 ISR call:     1    2    3    4    5(x3)   6 ...
 semaphore:    1    1    1    1    1  <- 2 extra gives fail, 2 events lost
 notification: 1    1    1    1    3  <- task gets "3" in one go
```

## What to write

The starter works with a binary semaphore. Run it first and watch the counters drift apart. Then follow TODO 1 to 5:

- Replace the semaphore handle with a handle to the event task.
- In the ISR: notify that task instead of giving the semaphore.
- In the task: wait for notifications, and use the count you get.

Stuck? The page has a hint for each TODO, then the steps: "Your turn", then "Write it".

## Build and run

```
make EX=04-task-notify && ./build/04-task-notify
```

Model answer:

```
make EX=04-task-notify SOLUTION=1 && ./build/04-task-notify-solution
```

## Expected output

**Starter (binary semaphore).** After each burst, "handled" falls 2 further behind "ISR raised":

```
[   200] TASK: got 1 event(s) this time | handled 1, ISR raised 1
[   400] TASK: got 1 event(s) this time | handled 2, ISR raised 2
[   600] TASK: got 1 event(s) this time | handled 3, ISR raised 3
[   800] TASK: got 1 event(s) this time | handled 4, ISR raised 4
[  1000] TASK: got 1 event(s) this time | handled 5, ISR raised 7   <-- 2 lost
[  1200] TASK: got 1 event(s) this time | handled 6, ISR raised 8
...
[  2000] TASK: got 1 event(s) this time | handled 10, ISR raised 14  <-- 4 lost
```

**Notification.** The two counters stay equal:

```
[   800] TASK: got 1 event(s) this time | handled 4, ISR raised 4
[  1000] TASK: got 3 event(s) this time | handled 7, ISR raised 7
[  1200] TASK: got 1 event(s) this time | handled 8, ISR raised 8
```

## Check yourself

1. Why does the task not wake up three times during a burst, once per give? (Hint: when does the task get to run, relative to the ISR?)
2. Change `pdTRUE` to `pdFALSE` in `ulTaskNotifyTake()`. What does the log look like now, and are any events lost?
3. A **counting** semaphore (`xSemaphoreCreateCounting(10, 0)`) would also fix the starter. What does the notification still do better? Where would the counting semaphore be the better choice?
4. What happens if the ISR fires before `xTaskCreate()` has filled in `g_event_task_handle`? How does `main()` prevent that?
5. Add a timeout, `ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500))`, and stop the ISR from firing. What does the call return, and how would you use that to detect a dead sensor?

## Common mistakes

- **Notifying a NULL or deleted task handle.** The kernel's `configASSERT` catches NULL. A stale handle to a deleted task is undefined behaviour.
- **Using `xTaskNotifyGive()` (no FromISR) in an ISR.** Same rule as every other API call: in an ISR, only `...FromISR()`.
- **Forgetting `portYIELD_FROM_ISR(woken)`** on a Cortex-M. The task still gets the event, just late.
- **Mixing two uses of the same notification.** For example, the default index used both as a counter here and as a bit mask with `xTaskNotify(..., eSetBits)` elsewhere. Each use needs its own index (`configTASK_NOTIFICATION_ARRAY_ENTRIES` and the `...Indexed` functions).
- **Assuming one wake-up equals one event.** With `pdTRUE`, always use the returned count.
- **Event task priority below a busy task.** Events then pile up (the count grows) and the response time suffers.

## Read more

- Kernel book, chapter 10 "Task Notifications": <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch10.md>
- Feature overview: <https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/03-Direct-to-task-notifications/01-Task-notifications>
- `vTaskNotifyGiveFromISR()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/05-Direct-to-task-notifications/02-vTaskNotifyGiveFromISR>
- `ulTaskNotifyTake()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/05-Direct-to-task-notifications/03-ulTaskNotifyTake>
