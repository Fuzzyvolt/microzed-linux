# Lesson for kata 01: arrays that go round

1. Read this page and `example.c` side by side.
2. Answer "Predict" on paper, **then** run the example.
3. Do "Change it". Small edits, run after each one.
4. Close the example and start the kata.

## The problem

Data keeps arriving, but memory is limited. So you use a fixed number of slots, and when you reach the end you go back to the start:

```
 slot:    0    1    2    3
        [ 20][ 22][ 24][ 26]
          ^                |
          +--- next one ---+     after slot 3 comes slot 0
```

The example keeps the last 4 temperatures and prints their average. It's a small sensor filter, and it uses the same trick as your kata.

## The C you need

- **`struct`** groups variables that belong together: here the 4 readings, `next` and `count`. `typedef` gives the struct a short name, `history_t`.
- **A pointer** is the address of something. `history_add(&history, 20)` passes the *address* of `history`, so the function can change the original. Without `&` it would get a copy.
- **`h->next`** means "the field `next` of the struct that `h` points to".
- **`const history_t *h`** promises that the function only reads the struct.
- **`uint32_t`** is an unsigned 32-bit number: 0 and up, never negative. The `u` in `4u` makes the constant unsigned too.

## How the example works

Look at `history_add`. It has three steps:

1. **Store the data** in slot `next`.
2. **Move `next`** one further. If it's past the last slot, set it to 0.
3. **Count** the slots in use, up to 4.

`history_average` has two results: "did it work?" and the average. C functions return one value, so it returns the first and writes the second through the pointer `out`. With no data it returns -1 and doesn't touch `*out`. You'll see this pattern in nearly all embedded C.

## Predict, then run

After 20, 22, 24 and 26 the array is full and `next` is 0. Now 30 arrives.

1. Which slot does 30 go into, and which reading is lost?
2. What are `next` and `count` after that?

```bash
make example
```

<details>
<summary>Answers</summary>

30 goes into slot 0 and replaces 20, the oldest reading. Then `next = 1` and `count` stays 4:

```text
add 30:  [ 30][ 22][ 24][ 26]   next = 1  count = 4  average = 25
```

(102 / 4 is 25.5. Integer division drops the .5.)

</details>

## Change it

1. Set `HISTORY_SIZE` to 3. What will the last average be? Predict it, then run.
2. Delete the `if` that sets `next` back to 0 (three lines) and run. Read the error: which line, and which index? Put the `if` back.
3. Write a function `history_newest()` that gives the reading added last. Careful: where is it when `next` is 0?

<details>
<summary>Answers</summary>

1. 29: the last three readings are 26, 30 and 32.
2. `index 4 out of bounds for type 'int32_t [4]'`: slots 0 to 3 exist, slot 4 doesn't. On a microcontroller you'd get no error: it would silently write over whatever is next in memory.
3. The newest reading is one slot *before* `next`. When `next` is 0, that's the last slot, `HISTORY_SIZE - 1`. Return -1 when `count` is 0, as `history_average` does.

</details>

## Now the kata

| | Example | Kata 01 |
|---|---|---|
| Stores | temperatures | bytes from a UART |
| When full | replaces the oldest | **refuses** the new byte |
| Reading | looks at all of them | **takes out** the oldest one |
| Positions | one: `next` | two: `head` (write here), `tail` (read here) |

New for you: with two positions there's no `count`. You work out "empty" and "full" by comparing `head` and `tail`. The picture in `ring_buffer.h` shows how. Copy it onto paper before you write any code.
