# Project 02: a button, debounced, with short and long presses

Read the blue USER button, clean up its bounce, tell a short press from a long one, and use that to step through LED modes. Katas 06 (debounce) and 07 (state machine) on the real button.

```
 PC13 raw    ____|‾|_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_|‾|________
 debounced   _________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|____
                <20ms>                          <20ms>
 press event                                       SHORT (if < 800 ms)

 mode:  OFF --SHORT--> SLOW --SHORT--> FAST --SHORT--> ALTERNATE --SHORT--> OFF
        LONG from anywhere -> OFF
```

**Why pass `now_ms` in?** `debounce_update`, `press_update` and `mode_next` never read the clock or a pin themselves. The caller passes the time and the input. So `main.c` can test them with exact, repeatable times (including the 32-bit wrap) before the real button is involved, and the same code would compile and test on the laptop. Keep hardware access at the edges and logic in the middle: it's one of the most useful habits in embedded code.

## What to write
In `exercise.c`: `button_init`, `button_raw`, `debounce_init`, `debounce_update`, `press_init`, `press_update` and `mode_next`. The rules and pictures are in `button.h`. The LEDs and the tick now come from `common/` (project 01's model solution).

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

The checks run first: the pin setup, then debounce, presses and modes with exact times. Then the board asks you to press the real button, quickly once and then held. You get 10 seconds for each. After the summary, each short press steps the LED mode, a long press turns the LEDs off, and every change is printed.

## Traps
- **`GPIOC->MODER = 0`** to make pin 13 an input: the LED pins on port C become inputs too. The check `the LED pins are still outputs` catches it.
- **Forgetting the pull-down**: the pin floats when the button is up and reads random values.
- **Not restarting the debounce wait on a bounce**: a quick double bounce is taken as a press.
- **Sending SHORT on release after a LONG**: one long press then triggers two actions.
- **LONG sent on every call while held**, instead of once.
- **`mode + 1`** arithmetic on the enum: it breaks as soon as someone adds or reorders a mode. Write the cases out.

## Check yourself
1. Measure a bounce: set a breakpoint, or count raw changes in a 50 ms window after the first edge. How many bounces does this button make? Is 20 ms a sensible debounce time?
2. Why does `mode_next` have a `default:` case that returns `MODE_OFF`, if all four modes are handled? (Hint: a cosmic ray, or a stray pointer write.)
3. This polls the button in the main loop. How would you do it with the EXTI interrupt on line 13 instead? What does the interrupt still not solve? (Hint: the bounce makes several interrupts.)
4. `show_mode` in `main.c` uses `(now / 500) % 2` instead of an `every_t` timer. What is the difference when the mode changes in the middle of a period?
5. A user presses the button during reset and holds it. What does your code do? Is that what a product should do?

## References
- RM0468: "General-purpose I/Os (GPIO)": MODER, PUPDR, IDR.
- UM2679: "Push-buttons" (B1 USER on PC13).
- Jack Ganssle, "A Guide to Debouncing" (ganssle.com): measured bounce times of real switches.
