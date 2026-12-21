# Hints: FreeRTOS 02: queue from an ISR

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1**: A queue needs two numbers: how many items, and how big one item is. What does the function return when there is no memory?
- **TODO 2**: In an ISR, only functions ending in `FromISR`. The third argument is a flag the kernel may set: what must it be before the call?
- **TODO 3**: The send function tells you with its return value. You cannot wait here.
- **TODO 4**: Which variable knows whether a higher-priority task was woken?
- **TODO 5**: Receiving can block for as long as you like. Which constant means "forever"? Where does the sample get copied to?
- **TODO 6**: Each sample has a number. Which number did you expect? After a gap, what do you expect next?
- **TODO 7**: The sample carries the tick when it was taken. The queue can tell you its length: look for a function starting with `uxQueue`.
- **TODO 8**: Count the samples you processed and use `%`. This job must keep the CPU: which of the two waits from exercise 01?

## Steps (nearly the answer)

<details>
<summary>TODO 1</summary>

```text
TODO 1: create the queue:
    g_adc_queue = xQueueCreate( ADC_QUEUE_LENGTH, sizeof( adc_sample_t ) );
    configASSERT( g_adc_queue != NULL );
It must exist before the ISR starts. (Try sending from the ISR before
you create the queue: the kernel's configASSERT stops the program and
prints the file and line.)
```

</details>

<details>
<summary>TODO 2</summary>

```text
TODO 2: declare   BaseType_t higher_priority_task_woken = pdFALSE;
and send the sample with xQueueSendFromISR( queue, &item, &woken ).
```

</details>

<details>
<summary>TODO 3</summary>

```text
TODO 3: if the send returned errQUEUE_FULL, add 1 to g_dropped_samples.
```

</details>

<details>
<summary>TODO 4</summary>

```text
TODO 4: end the ISR with
    simulated_yield_from_isr( higher_priority_task_woken );
(on a Cortex-M: portYIELD_FROM_ISR( higher_priority_task_woken );
 README.md explains the difference).
```

</details>

<details>
<summary>TODO 5</summary>

```text
TODO 5: block on xQueueReceive( g_adc_queue, &sample, portMAX_DELAY ).
Check that it returned pdPASS.
```

</details>

<details>
<summary>TODO 6</summary>

```text
TODO 6: if sample.sequence_number is not expected_sequence_number,
log a GAP line with the number of missing samples and
the value of g_dropped_samples. Then set
expected_sequence_number = sample.sequence_number + 1.
```

</details>

<details>
<summary>TODO 7</summary>

```text
TODO 7: log the sample: number, value, how long it waited
(xTaskGetTickCount() - sample.tick_taken) and
uxQueueMessagesWaiting( g_adc_queue ).
```

</details>

<details>
<summary>TODO 8</summary>

```text
TODO 8: count samples_processed; every SLOW_JOB_EVERY_N_SAMPLES
samples, log "slow job" and busy_wait_ticks() for
SLOW_JOB_MS.
```

</details>
