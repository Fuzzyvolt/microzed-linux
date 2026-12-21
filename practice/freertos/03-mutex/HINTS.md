# Hints: FreeRTOS 03: mutex

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1**: Mutexes and semaphores share one handle type, in `semphr.h`. Both tasks need it, so where does it live?
- **TODO 2**: The function name starts with `xSemaphoreTake`. The second argument is how long to wait.
- **TODO 3**: The counterpart of TODO 2, with one argument.
- **TODO 4**: A mutex, not a binary semaphore: the README says why. What does the create function return when it fails?
- **TODO 5**: A task can ask for its own priority: look for `uxTaskPriorityGet` and what NULL means as its argument. What would you compare it with?

## Steps (nearly the answer)

<details>
<summary>TODO 1</summary>

```text
TODO 1: declare the mutex handle here:
static SemaphoreHandle_t g_uart_mutex = NULL;
```

</details>

<details>
<summary>TODO 2</summary>

```text
TODO 2: take the mutex, waiting as long as needed:
xSemaphoreTake( g_uart_mutex, portMAX_DELAY );
```

</details>

<details>
<summary>TODO 3</summary>

```text
TODO 3: give the mutex back:
xSemaphoreGive( g_uart_mutex );
```

</details>

<details>
<summary>TODO 4</summary>

```text
TODO 4: create the mutex BEFORE the tasks that use it:
g_uart_mutex = xSemaphoreCreateMutex();
configASSERT( g_uart_mutex != NULL );
```

</details>

<details>
<summary>TODO 5</summary>

```text
TODO 5 (after the mutex works): while still holding the lock,
read our own priority with uxTaskPriorityGet( NULL ). If it is
not STATUS_TASK_PRIORITY, send a short note such as
"  ^ sent at priority 3 (inherited)\n".
```

</details>
