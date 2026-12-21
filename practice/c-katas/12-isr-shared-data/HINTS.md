# Hints: Kata 12: data shared with an interrupt

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`stats_take`**: Mark on the header's timeline where an interrupt would do damage. Everything between the first and the last of those points goes inside. Then compare `irq_save()` / `irq_restore()` with `irq_disable()` / `irq_enable()`: what does the second pair do to a caller that already had interrupts off?
- **`timer_read64`**: You cannot stop the counter. How could you *notice* that HI changed while you were reading LO, and what do you do then? Also: what type is `hi` when you shift it by 32?
- **`spsc_init`**: Both sides start after this call, so the memory order hardly matters here.
- **`spsc_put`**: Three index operations: load your own index, load the other side's index, store your own. Only you write your own index, so what can go wrong when you read it? Which store tells the consumer "the data is there"?
- **`spsc_get`**: It mirrors `spsc_put`. Storing the new `tail` gives the slot back to the producer: what must be finished before that?

## Steps (nearly the answer)

<details>
<summary>stats_take</summary>

```text
  state = irq_save()                (not irq_disable!)
  copy count, sum and max from g_stats into *out
  set the three fields of g_stats to 0
  irq_restore(state)
Nothing else inside: no printf, no waiting.
```

</details>

<details>
<summary>timer_read64</summary>

```text
do {
    hi  = gtimer_read_hi()
    lo  = gtimer_read_lo()
    hi2 = gtimer_read_hi()
} while hi != hi2
return hi in bits 63..32, lo in bits 31..0   (cast before shifting)
```

</details>

<details>
<summary>spsc_init</summary>

```text
head and tail = 0. atomic_init() or atomic_store_explicit().
```

</details>

<details>
<summary>spsc_put</summary>

```text
head = load own index           (memory_order_relaxed is enough)
next = (head + 1) & (SPSC_SIZE - 1)
tail = load the other index     (memory_order_acquire: the consumer
                                 has finished reading that slot)
if next == tail: full, return false
q->data[head] = value           (FIRST the data...)
store next into q->head         (...THEN publish: memory_order_release)
return true
```

</details>

<details>
<summary>spsc_get</summary>

```text
tail = load own index           (relaxed)
head = load the other index     (acquire: makes data[tail] visible)
if tail == head: empty, return false
*out = q->data[tail]
store (tail + 1) & (SPSC_SIZE - 1) into q->tail   (release)
return true
```

</details>
