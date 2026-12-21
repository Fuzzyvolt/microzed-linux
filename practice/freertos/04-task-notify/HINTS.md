# Hints: FreeRTOS 04: task notifications

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1**: A notification belongs to a task, so you need a handle to the *task*, not to a separate object.
- **TODO 2**: You want "add 1 to the task's counter", from an ISR. Look in `task.h` for a name with both `NotifyGive` and `FromISR`.
- **TODO 3**: The matching call is `ulTaskNotifyTake`. It returns a number. Its first argument chooses between "reset to 0" and "subtract 1": which one fits a task that handles all pending events at once?
- **TODO 4**: Delete the create call and its assert.
- **TODO 5**: Which argument of `xTaskCreate()` have you always passed as NULL?

## Steps (nearly the answer)

<details>
<summary>TODO 1</summary>

```text
TODO 1: delete the semaphore handle and add
static TaskHandle_t g_event_task_handle = NULL;
```

</details>

<details>
<summary>TODO 2</summary>

```text
TODO 2: replace this line with
    vTaskNotifyGiveFromISR( g_event_task_handle, higher_priority_task_woken );
Note: if the semaphore is already "given", this call fails and
returns errQUEUE_FULL. That is where events get lost.
```

</details>

<details>
<summary>TODO 3</summary>

```text
TODO 3: replace these two lines with
    uint32_t pending_events = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
pdTRUE means: return the count of pending events and reset it to 0.
```

</details>

<details>
<summary>TODO 4</summary>

```text
TODO 4: delete the semaphore creation.
```

</details>

<details>
<summary>TODO 5</summary>

```text
TODO 5: pass &g_event_task_handle as the last argument instead of
NULL, so the ISR knows which task to notify.
```

</details>
