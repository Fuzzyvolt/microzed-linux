# Hints: Kata 06: tick timers

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`every_init`**: The struct has one field. What does its comment say it holds?
- **`every_500ms`**: Two decisions. How do you compute the elapsed time so that the wrap does not matter? And if you are called at +530 ms, where should the next period start: +500 or +530?
- **`debounce_init`**: Three fields. What would `debounce_update` do on its first call if you left `changed_ms` at 0?
- **`debounce_update`**: There are two different questions: "is raw different from last time?" and "is raw different from the stable value?". Which one restarts the wait, and which one can end it? Follow the picture in `timers.h` with your finger, one call at a time.

## Steps (nearly the answer)

<details>
<summary>every_init</summary>

```text
remember the current tick as the start of the first period
```

</details>

<details>
<summary>every_500ms</summary>

```text
now     = HAL_GetTick()
elapsed = now - timer->start_ms        (uint32_t: wrap-safe)
if elapsed >= EVERY_PERIOD_MS:
    move start_ms forward by EVERY_PERIOD_MS (store it!)
    return true
return false
```

</details>

<details>
<summary>debounce_init</summary>

```text
stable and last_raw = initial, changed_ms = now
```

</details>

<details>
<summary>debounce_update</summary>

```text
now = HAL_GetTick()
if raw differs from last_raw:
    it just changed (or bounced): remember raw and restart the wait (changed_ms = now)
else if raw differs from stable and it has held for >= DEBOUNCE_MS:
    accept it: stable = raw
return stable
```

</details>
