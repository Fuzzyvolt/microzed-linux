# Kata 00: C warm-up

**Start here:** [`visual/c-warm-up.html`](../../visual/c-warm-up.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Pointers, structs and `volatile`: the three parts of C that every later exercise uses. Five small functions, a few lines each. Skip this kata if you already read `t->level`, `&room` and `*out` without stopping.

```
 main                     swap
   x [ 5 ] <------------- a     a function gets copies,
   y [ 9 ] <------------- b     but a copy of an address
                                leads to the same place
```

## What to write
In `exercise.c`: `swap`, `thermo_init`, `thermo_add`, `find_byte`, `wait_ready`. The rules are in `warm_up.h`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run
```bash
make
```
```bash
make diff
```
`make diff` shows the model solution. Run it only once all checks pass, or when you are stuck.

## Traps this kata tests
- Losing the first number in `swap`, because it was overwritten before it was kept.
- Changing the pointer (`a = b`) instead of what it points to (`*a = *b`).
- Starting `low` or `high` at 0. That goes wrong for a thermometer that only sees -8.
- Reading one item past the end: `i <= len`.
- Writing `*where` when nothing was found.
- Copying `*ready` into a variable once, and then looking only at the copy.

## Check yourself
1. Why does `swap(a, b)` without pointers do nothing for the caller?
2. `find_byte` could return the position, and -1 for "not found". What is good and bad about that, compared with `bool` and `*where`?
3. Why does `find_byte` need `len`? What does it know about the array without it?
4. What may the compiler do with the loop in `wait_ready` if `volatile` is missing?
