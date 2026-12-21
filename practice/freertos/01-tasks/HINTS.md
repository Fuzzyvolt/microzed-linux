# Hints: FreeRTOS 01: tasks

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1**: `log_line()` takes a format string, like `printf`.
- **TODO 2**: Two ways to wait are described in the README. Which one keeps the CPU?
- **TODO 3**: Print the cycle number again: it makes the log easier to read.
- **TODO 4**: The other way to wait. Ticks again.
- **TODO 5**: Copy the shape of the LOW task. Which two constants change?
- **TODO 6**: Six arguments: the function, a name, a stack size in words, a parameter, a priority, a handle. Two of them can be NULL here. What does it return on success, and which macro stops the program?

## Steps (nearly the answer)

<details>
<summary>TODO 1</summary>

```text
TODO 1: log_line() that cycle `cycle` starts its work.
```

</details>

<details>
<summary>TODO 2</summary>

```text
TODO 2: pretend to work for LOW_WORK_MS with busy_wait_ticks().
Remember: it takes TICKS. Convert with pdMS_TO_TICKS().
```

</details>

<details>
<summary>TODO 3</summary>

```text
TODO 3: log_line() that the work is done.
```

</details>

<details>
<summary>TODO 4</summary>

```text
TODO 4: block for LOW_SLEEP_MS with vTaskDelay().
```

</details>

<details>
<summary>TODO 5</summary>

```text
TODO 5: log "woke up", busy work HIGH_WORK_MS, log "done",
vTaskDelay() HIGH_SLEEP_MS.
```

</details>

<details>
<summary>TODO 6</summary>

```text
TODO 6: create both tasks with xTaskCreate():
    xTaskCreate( function, "NAME", TASK_STACK_WORDS, NULL,
                 priority, NULL );
Store the return value in a BaseType_t and check it with
    configASSERT( result == pdPASS );
```

</details>
