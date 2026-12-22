# Visual lessons

Interactive pages that show an idea before you write it. Open one in a browser, on the laptop or the phone. They need no server.

**Start with `index.html`**, the main page. It lists a warm-up and the 24 lessons in the order of the short path, opens the one where you stopped, and lets you mark an exercise as done. The marks are kept in that browser only.

**One file for the phone, without internet:** `node offline.js` packs the main page, all lessons and the fonts into `practice/embedded-lessons.html`. Make it again after a change.

| Page | Goes with |
|---|---|
| `index.html` | the main page: all lessons in order |
| `c-warm-up.html` | C kata 00, before lesson 1 |
| `ring-buffer.html` | C kata 01 |
| `register-field.html` | C kata 05 |
| `tick-timers.html` | C kata 06 |
| `state-machine.html` | C kata 07 |
| `isr-shared-data.html` | C kata 12 |
| `bug-hunt.html` | C kata 13 |
| `irq-priority.html` | C kata 17 |
| `gpio-tick.html` | STM32 01 |
| `uart-rx.html` | STM32 03 |
| `hardfault.html` | STM32 05 |
| `adc-dma.html` | STM32 07 |
| `i2c.html` | STM32 08 |
| `tasks.html` | FreeRTOS 01 |
| `queue-from-isr.html` | FreeRTOS 02 |
| `mutex.html` | FreeRTOS 03 |
| `task-notify.html` | FreeRTOS 04 |
| `sysfs.html` | Linux 01 |
| `gpio-lines.html` | Linux 02 |
| `boot-chain.html` | Linux 08 |
| `boot.html` | Linux 03 |
| `char-driver.html` | Linux 04 |
| `device-tree.html` | Linux 05 |
| `driver-irq.html` | Linux 06 |
| `tcp-server.html` | Linux 07 |
| `design.html` | the design sheet: four small pictures in the shared style |

## One page per topic

The page is the whole lesson. The only other thing to open is the exercise's starter file, on the laptop. Nothing has to be typed on the phone. Six parts, in this order:

1. **In short:** what it is in one or two sentences, the problem it solves, where you meet it, what to know first, and what you can do afterwards.
2. **See it:** the smallest version of the idea, one line of C at a time.
3. **Code:** the complete `example.c` beside its picture. "Next line" runs it, and tapping a line explains what it means.
4. **Break it:** remove the important line, and watch what goes wrong.
5. **At work:** the same idea in a real device, with something to adjust.
6. **Your turn:** *Predict* (quick questions, five in a row), *Write it* (what each function must do, a hint, then the steps), and *Recap* (the key lines of C with their meaning, and the rules to remember). The recap is also the place to start when you do the exercise again a week later: hide the meanings and say them yourself. Kata 13 has bugs to find instead of functions to write, so there the second step is called *Find them*.

`ring-buffer.html` and `register-field.html` are the models for a C kata, `tasks.html` for FreeRTOS, `gpio-tick.html` for STM32 and `char-driver.html` for Linux. The hints live only on the page: there's no separate hints file.

A part can have two or more steps, shown as tabs (`steps`).

## Rules for a new lesson

**Look**
- Use `kit.css` and `kit.js` as they are. No new colours, fonts or button styles in a lesson. If something is missing, add it to the kit, so every lesson can use it.
- Coral (`write`) is the side that writes: an interrupt or the hardware. Blue (`read`) is the side that reads: the main loop. Solid is data, a 1 or the active state. Outlined is empty or 0. Striped (`broken`) is wrong or lost.
- C code is coloured by the kit (listing, code line and `Kit.prog`). For code anywhere else in a `<pre>`, use `Kit.colour(text)`.
- Always in this order: picture, one or two sentences on what just happened, the line of C that did it, the buttons.
- It must work at 360 px wide, with no sideways scrolling. The buttons must not jump when the picture changes.

**Content**
- Assume only the C of the warm-up (`c-warm-up.html`): pointers, structs, arrays, `volatile`. Explain any other word the first time it's used.
- The example is the kata's `example.c`, a *different* problem from the kata. The page shows the file exactly, so keep its lines to 36 characters and change both together.
- Don't show the kata's answer. Read its `exercise.c`, header and README first, and never copy from `solution.c`. A question that points at the next step is fine.
- Say things once. One line per page on what was emulated or pretended. The words running, ready and blocked are explained in `tasks.html`: link there.
- The sentence says what changed and why, with the actual numbers.
- The lines of the recap come from `example.c`, never from the kata's answer. Its rules are things the page has already shown.
- Every "Break it" shows a bug that really happens in firmware, and what you'd notice.

**Check before you commit**
- Run the general checks (script errors, width, code the same as `example.c`, every line explained, buttons that jump, the links of “In short” and the lines of the recap). They need Node and Playwright:

  ```bash
  node practice/visual/test/check.js ring-buffer.html 01-ring-buffer /tmp/shots
  ```
  For an exercise outside `c-katas/`, give its folder: `stm32/01-blinky`, `freertos/01-tasks`.
- Compute every result a second time in a test, not with the page's own code. For the Code part, step the compiled `example.c` in gdb with `test/trace.py` and compare the lines and values with the page. For several tasks, use `test/trace_lines.py`.
- Answer at least 50 Predict questions with a script. Give some wrong answers too.
- After a new page, or a change to `kit.js`, `index.html` or the short path, check the main page and the links between the lessons: `node practice/visual/test/index.js /tmp/shots`.
- Look at every part and step at 390 px and 760 px wide.

## Pages for the other parts

The page has the same six parts. What differs is how `example.c` runs:

| Part | `example.c` | Run it | Checked with |
|---|---|---|---|
| C katas | plain C | `make example` on the laptop | gdb |
| FreeRTOS | real tasks on the real kernel | `make EX=01-tasks example` on the laptop | gdb, and the program's log |
| STM32 | ST's real register names. `example.h` is a pretend chip: plain variables, and a function that plays the hardware | `make example` on the laptop | gdb. Also compile it against ST's headers, so the names and bits are right |
| Linux 01, 02 | a normal program | `make push-example`, then run it on the board | gdb, and an emulated Zynq board (QEMU) with Linux 6.8 and simulated pins |
| Linux 03 | a shell script, `example.sh`. The page sets `shell: true` in `Kit.lesson` | `make push-example`, then run it on the board | `bash -x`, and an emulated Zynq board with BusyBox init, built like Buildroot's |
| Linux 04–06 | a real module, `example/example.c`, with its own one-line `Makefile` | `make push-example`, then load it on the board | an emulated ARM board (QEMU) with Linux 6.12 |
| Linux 07 | a normal program with two threads | `make example` on the laptop | gdb, and the emulated Zynq board |
| Linux 08 | a tiny init, the first program that the kernel starts | `make example` on the laptop (it needs `sudo`), or by hand at the U-Boot prompt | `gcov`, and the emulated Zynq board from the SPL on |

- The page says where the example runs, and what is pretended.
- Shorten long lines by breaking them, not by shortening the kernel's or ST's names.
- The Linux example is indented with 4 spaces, not the kernel's tabs, so it fits on a phone.

## How a page is built

Copy the head and body of `ring-buffer.html`, then describe the parts. The kit makes “In short” from `short` and “Recap” from `recap`, so don't add those two yourself:

```js
Kit.lesson({
short: {
  is: 'A register is one number that controls a part of the hardware.',   // plain text, under 190 characters
  problem: ['A paragraph.', 'Another one.'],     // HTML from here on
  where: ['A real device'],
  first: ['Basic C.', ['ring-buffer', 'what you need from it']],            // a text, or an earlier lesson
  then: ['Switch one bit on or off']
},
recap: {
  main: 'The one sentence to remember.',         // plain text
  lines: [['motor = motor | ON;', 'Set a bit.']],                          // 3 or 4, each at most 34 characters wide
  rules: ['Three to five rules (HTML).'],
  file: 'exercise.c'                             // the starter file, only needed if it has another name
},
parts: [
  { id: 'see-it', name: 'See it',
    init: () => ({ on: 0 }),                       // the state: plain data only
    view: s => ({                                  // draw it, never change s here
      pic: Kit.bits({ rows: [{ name: 'led', v: s.on }] }),
      say: s.on ? 'The LED is on.' : 'The LED is off.',
      line: `led = ${s.on};`,
      ctl: Kit.row(Kit.btn('flip', 'Flip it', 'w'), Kit.btn('reset', 'Start again')),
      low: '<section><h2>More</h2><p>Text below the picture.</p></section>'
    }),
    on: { flip(s) { s.on ^= 1; } } },              // one function per button
  Kit.code({ lines, steps, means, pic, intro, low }),
  // ... break-it, at-work ...
  { id: 'your-turn', name: 'Your turn', steps: [Kit.quiz({ ask, pic, why, ready }), Kit.write({ tasks, folder, low })] }
] });
```

A new lesson also goes in the list `lessons` in `kit.js`, in the order of the short path, and gets a small drawing in `kit.js` (`ART`, also shown under “In short”) and a place in `GROUPS` in `index.html`. The name must be the page's own `<h1>`: that's how the kit finds the lesson for “All lessons”, “Next lesson” and the last page you had open.

- `reset` works without a function: it calls `init` again.
- `tap(s, n)` is called when someone taps a slot or a bit in the picture.
- `tick(s)` runs again and again while `s.run` is true, and returns the delay in ms.
- Don't call a field of your state `run`, unless it's the play flag that goes with `tick`: the kit sets it to false when you change tabs.
- In `Kit.quiz`, an answer that looks like a number must be a number: `ans: 1`, not `ans: '1'`. The buttons give back numbers.
- In `Kit.quiz`, don't use `start` as the name of a field in a question. It means "tap the bits, then Check".
- `Kit.write` has `name`, `label`, `intro`, `first` and `after` to change its texts. Outside `c-katas/`, use `run` instead of `folder`: `[['On the laptop', ['cd ~/microzed-linux/practice/stm32/01-blinky', 'make flash']]]`.
- `Kit.code` has `big` for the text of its second button ("Whole call"), for programs where another stop makes more sense, such as the next task switch.
- `say` has room for three lines. If a page needs four, add `.say{min-height:5.6em}` to it.
- `say` and `line` are plain text. `pic`, `ctl` and `low` are HTML.

| Picture | Shows |
|---|---|
| `Kit.ring` | slots in a circle, with `head` and `tail` |
| `Kit.cells` | the same slots as they are in memory |
| `Kit.bits` | rows of bits, with field names |
| `Kit.time` | the main loop's steps, and where the interrupt hits |
| `Kit.lanes` | who has the CPU over time: one row per task or interrupt |
| `Kit.chart` | boxes with arrows: a state diagram, or the path of data |
| `Kit.wave` | signals on wires: 0 and 1 over time |
| `Kit.term` | a terminal with commands and output |
| `Kit.vars` | variables and their values |
| `Kit.prog` | a short code listing with the current line |

Controls: `Kit.btn`, `Kit.row`, `Kit.nums`, `Kit.slider`. Each function has a comment in `kit.js`.
