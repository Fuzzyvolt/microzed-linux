# Kata 07: non-blocking state machine

**Start here:** [`visual/state-machine.html`](../../visual/state-machine.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

This is a gas sampling cycle, the kind a DGA monitor runs: purge the line with the pump, then open the valve and wait for the sensor, with a timeout that leads to a fault. The code must never block. `sm_step()` is called again and again from the main loop (or a FreeRTOS task). It looks at the inputs and the clock, makes at most one transition, sets the outputs and returns.

```
main loop:   while (1) { read_inputs(&in); sm_step(&sm, &in, &out); write_outputs(&out); other_work(); }
                                         ^ never waits: no delay, no while(!sensor_ready)
```

The diagram, the transition table and the output table are in `sample_cycle.h`. `fake_hal.c` is the same fake clock as in kata 06.

## What to write
In `exercise.c`: `enter_state` and `time_in_state` (helpers), then `sm_init` and `sm_step`. How you split up `sm_step` is your choice: aim for short functions.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run
```bash
make
```

## Traps this kata tests
- Changing state without recording the entry time: the purge time is measured from the wrong moment.
- Priority of inputs: abort must win over `sensor_ready` when both are true in the same step.
- Counting a completed cycle twice while `sensor_ready` stays high.
- Outputs left at their old values because only some of them were set.
- Timeouts across the tick wrap.

## Check yourself
1. Why is a "Moore" machine (outputs from the state alone) easier to test than setting outputs inside each transition?
2. What happens if `sm->state` gets corrupted to 7? What does your `default:` do?
3. In FreeRTOS you could write this as a task with `vTaskDelay(2000)`. What do you lose? (Hint: abort.)
4. Add a "pump current too high" input that leads to FAULT from PURGE. Which tests would you write first?
