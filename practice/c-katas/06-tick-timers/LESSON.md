# Lesson for kata 06: time without waiting

1. Read this page and `example.c` side by side.
2. Answer "Predict" on paper, **then** run the example.
3. Do "Change it". Small edits, run after each one.
4. Close the example and start the kata.

## The problem

A beginner's program waits: "switch the LED on, wait 500 ms, switch it off". While it waits, it can't do anything else: no buttons, no UART.

Real firmware never waits. It has a loop that runs thousands of times a second, and every time round it asks: **has enough time passed?** If not, it goes on with other work.

```
 while (1) {
     if (time for the LED?)     toggle it
     if (time for the sensor?)  read it
     check the buttons
 }
```

The clock is `HAL_GetTick()`: the number of milliseconds since power-on. The example uses it to switch a screen off after 10 seconds without a key press.

## The C you need

- **`bool`** is true or false (from `stdbool.h`).
- **Unsigned numbers wrap.** A `uint32_t` counts to 4294967295, and then the next value is 0. A millisecond counter gets there after 49.7 days.
- **Unsigned subtraction wraps too**, and that's what saves you. Think of a 12-hour clock: from 11 to 2 is 3 hours, although 2 is less than 11.

`fake_hal.c` gives you a clock that the program can move by hand, so "49 days later" takes no time.

## How the example works

There's one variable, `last_key_ms`: **when did the last key press happen?** That's the main idea. You don't count time yourself. You remember when something happened, and later you subtract:

```c
elapsed = now - s->last_key_ms;
```

Every key press stores the current tick, so the 10 seconds start again. Nothing else is needed.

`screen_is_on_wrong` looks just as good: "is now before the end time?" But the end time is an *addition*, and near the wrap it becomes a small number.

## Predict, then run

The tick is 4294967000, and a key is pressed. The counter wraps 296 ms later.

1. What is `last_key_ms + 10000`, roughly: very large or very small?
2. So what does the wrong version say right after the key press?

```bash
make example
```

<details>
<summary>Answers</summary>

1. It wraps, to 9704.
2. "Is 4294967000 less than 9704?" No, so the screen is off, at the moment you press a key. The correct version says ON. This bug shows up once every 49.7 days, usually at the customer's.

</details>

## Change it

1. Make the screen switch off after 3 seconds. Which lines of the output change?
2. Write `screen_ms_left()`: how many ms until the screen goes dark, and 0 when it's already dark. Which check must come before the subtraction?
3. What changes if you write `<=` instead of `<` in `screen_is_on`? Which line of the output shows it?

<details>
<summary>Answers</summary>

1. "9 s later" and "9.999 s later" become off. "1 s later" stays ON.
2. First check `elapsed >= SCREEN_OFF_MS` and return 0. Otherwise `SCREEN_OFF_MS - elapsed` could go below 0, and an unsigned number wraps to a huge one.
3. The screen stays on 1 ms longer: at exactly 10 s it would still be ON.

</details>

## Now the kata

Your kata has two small timers, both built on "remember when, then subtract".

| | Example | Kata 06 |
|---|---|---|
| `every_500ms` | the time runs out once | it runs out **again and again** |
| `debounce` | a key press restarts the time | a **change** of the input restarts it |

New for you:
- **Repeating without drift.** After 500 ms you need a new start time. If your loop was late and you notice at 530 ms, where should the next period begin? The picture in `timers.h` shows it.
- **Debounce.** A real button's contacts bounce: for a few ms one press looks like ten. So you believe a new value only after it stayed the same for 20 ms. The screen example is close: "nothing happened for a while" becomes "the input didn't change for a while".
