# Lesson for kata 12: when an interrupt gets in between

1. Read this page and `example.c` side by side.
2. Answer "Predict" on paper, **then** run the example.
3. Do "Change it". Small edits, run after each one.
4. Close the example and start the kata.

This is the hardest of the C katas. Do it in three sittings if you like: it has three separate parts.

## The problem

An **interrupt** is the hardware saying "now!". The CPU stops your program, runs a short function (the interrupt service routine, ISR), and then continues where it was. Your program doesn't notice, and that's the danger:

```
 main program:   read minutes (7)                    read seconds (0)
                                  |                 ^
                                  v                 |
 interrupt:                       07:59 -> 08:00 ---+

 result: 7 minutes, 0 seconds = 07:00.  Wrong by a whole minute!
```

Each read was correct. Together they're nonsense, because the time changed between them. This can happen whenever your code needs **more than one step** for something the interrupt also touches.

## The C you need

- **`volatile`**: this variable can change behind the compiler's back, so really read it every time.
- **`x = x + 1` is three steps** for the CPU: load, add, store. An interrupt can come between them too.
- **Threads** (`pthread_create`) run two functions at the same time. The example uses one to stand for a second CPU core.
- **`atomic_bool`** and `atomic_store_explicit` / `atomic_load_explicit`: a flag that two threads can use safely.

## How the example works

**Part A: interrupts off.** The fake CPU at the top has a switch, `g_interrupts_on`. `interrupt_arrives()` marks the worst moment, so you see the problem every time.

- `read_unsafe`: the interrupt runs between the two reads.
- `read_interrupts_off`: switch interrupts off, read both, put them back. The interrupt isn't lost. It **waits**, and runs a moment later.

`interrupts_off()` returns how it was before, and `interrupts_restore()` puts *that* back. Why not simply switch them on? Because whoever called you may already have had them off, and still need them off.

**Part B: a mailbox.** One thread writes a number and then raises a flag. The other one waits for the flag and then reads the number.

```
 writer:  1. put the letter in    2. raise the flag    (release)
 reader:  1. see the flag         2. take the letter   (acquire)
```

The order is everything: never raise the flag before the letter is in. You wrote it in the right order, but the compiler and the CPU may reorder things to go faster. *Release* means "everything I wrote before this must be visible first". *Acquire* means "don't read anything after this until I've seen the flag".

## Predict, then run

1. The real time goes from 07:59 to 08:00. Which results would be acceptable for a reader? Is 07:00 one of them?
2. After `read_interrupts_off`, what does the clock say?

```bash
make example
```

<details>
<summary>Answers</summary>

1. 07:59 (just before) or 08:00 (just after). Both are true at some moment. 07:00 never was.
2. 08:00. The interrupt waited until `interrupts_restore`, and then ran.

</details>

## Change it

1. Start both clocks at 07:30 instead of 07:59. Is `read_unsafe` still wrong? What does that tell you about finding this bug by testing?
2. Delete the call `interrupts_restore(was_on);` in `read_interrupts_off` (the compiler will warn, that's fine). What does the clock say afterwards, and why? Put it back.
3. In `writer_thread`, raise the flag first and write the letter second. The number may still arrive correctly. What does the tool say?

<details>
<summary>Answers</summary>

1. It gives 07:31, which is acceptable. The bug only shows when a minute rolls over at the wrong moment. You can test for a week and never see it.
2. 07:59: the interrupt still waits, and nothing will ever run it. Forgetting to restore stops your whole system.
3. `WARNING: ThreadSanitizer: data race`, with the two lines that touched `g_letter`. It reports the bug even when the result happened to be right. The kata uses the same tool, and its README explains how to read the report.

</details>

## Now the kata

| Kata part | Uses | New for you |
|---|---|---|
| 1 `stats_take` | part A | you copy **and reset**: both must be inside |
| 2 `timer_read64` | the 07:59 problem | the hardware counts, so switching interrupts off doesn't help |
| 3 `spsc_...` | part B and kata 01 | the ring buffer, with `head` and `tail` in the role of the flag |

For part 2, think of reading a digital clock that you can't stop. You read "7", then "00". How could you *check* that the minute didn't change while you looked at the seconds?
