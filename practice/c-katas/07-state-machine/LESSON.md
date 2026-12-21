# Lesson for kata 07: state machines

1. Read this page and `example.c` side by side.
2. Answer "Predict" on paper, **then** run the example.
3. Do "Change it". Small edits, run after each one.
4. Close the example and start the kata.

Do kata 06 first: this lesson uses its "remember when, then subtract".

## The problem

A pedestrian crossing does one thing after another: button, cars stop, people walk, cars go. You could write it with waits, but then the program is deaf while it waits (kata 06).

The other way is to give each situation a name, a **state**, and to remember which one you're in:

```
            button              5 s                 3 s
   CARS_GO --------> CARS_STOP ----> PEOPLE_WALK --------> CARS_GO
```

Every arrow says: *in this state, if this happens, go to that state*. A function looks at the current state, checks only that state's arrows, and returns at once. The main loop calls it again and again.

## The C you need

- **`enum`** gives names to numbers: `CARS_GO` is 0, `CARS_STOP` is 1, `PEOPLE_WALK` is 2. The code reads better than with 0, 1, 2.
- **`switch (c->state)`** jumps to the matching `case`. Each `case` ends with `break`. Without it, the program runs on into the next `case`.
- **`default:`** catches everything else, for example a state that got corrupted in memory. It should do something safe.

## How the example works

- `crossing_step` is the state machine. One `case` per state, one `if` per arrow.
- Whenever the state changes, `since_ms` is set too. The two belong together: "which state" and "since when".
- `crossing_print` decides the lights from the state alone. So the lights can never disagree with the state.

Follow the diagram with your finger while you read the `switch`. There should be exactly one `if` for each arrow.

## Predict, then run

The main loop calls `crossing_step` once per second. The button is pressed at 2 s and again at 4 s.

1. At which second does the walk sign go on, and when do the cars get green again?
2. What does the second button press do?

```bash
make example
```

<details>
<summary>Answers</summary>

1. The walk sign goes on at 7 s (2 + 5), and the cars go again at 10 s (7 + 3).
2. Nothing. At 4 s the state is `CARS_STOP`, and that `case` doesn't look at the button. Ignoring an input in the wrong state costs you no code at all.

</details>

## Change it

1. In `case CARS_STOP`, delete `c->since_ms = now;` and run. How long is the walk sign on now, and why? Put the line back.
2. Give people 6 seconds to walk. Do you see the whole walk phase in the output?
3. Add a state `WALK_BLINK` for 2 seconds after `PEOPLE_WALK`. Draw the new diagram first. Which places in the code must change?

<details>
<summary>Answers</summary>

1. Only 1 second, 7 s to 8 s. `since_ms` still says 2 s, so at 8 s the elapsed time is 6 s, and that's more than 3 s. This is the most common state machine bug.
2. The walk phase now ends at 13 s, and the loop in `main` stops after 12 s. Make the loop longer.
3. The `enum`, a new `case`, the target of the arrow out of `PEOPLE_WALK`, a `#define` for the time, and the `names` list, in the same order as the `enum`.

</details>

## Now the kata

| | Example | Kata 07 |
|---|---|---|
| States | 3 | 4: idle, purge, measure, fault |
| Arrows out of a state | one | up to **three**, with an order of priority |
| Inputs | a button | start, abort, sensor ready, reset |
| Extra | - | counts finished cycles |

New for you:
- When two arrows are possible in the same step, the more important one wins. In code that's simply the order of your `if`s.
- The example repeats two lines at every change of state. In the kata, a helper function does both, so you can't forget one.
