# Hints: Kata 07: state machine

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`enter_state`**: The timeouts are measured from the moment a state was entered. Who records that moment?
- **`time_in_state`**: Kata 06's subtraction.
- **`sm_init`**: Can you use one of the helpers instead of setting the state by hand?
- **`sm_step`**: Turn the transition table into code one row at a time. For MEASURE, three conditions can be true at once: the order of your `if`s is the priority. For the outputs: before or after the transition?

## Steps (nearly the answer)

<details>
<summary>sm_init</summary>

```text
IDLE, cycles_done = 0 (and entered_ms = now)
```

</details>

<details>
<summary>sm_step</summary>

```text
Suggested shape (small functions, one job each):
  enter_state()     change state AND remember the tick (never one without the other)
  step_idle()       |
  step_purge()      |  one function per state: look at inputs/time,
  step_measure()    |  call enter_state() if a transition is due
  step_fault()      |
  set_outputs()     pump/valve/fault_led from the state only
  sm_step()         switch on the state, then set_outputs()

sm_step:
switch (sm->state) { case STATE_IDLE: ... }  one transition at most
then set out->pump, out->valve, out->fault_led from the (new) state
```

</details>
