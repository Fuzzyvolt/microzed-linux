# Kata 01: ring buffer

**Start here:** [`visual/ring-buffer.html`](../../visual/ring-buffer.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

The UART receive interrupt puts bytes in, and the main loop takes them out. A ring buffer lets the two run at their own pace without a lock, as long as each index has only one writer.

```
 ISR (producer)                         main loop (consumer)
   rb_put(byte) --> [ . . A B C . . . ] --> rb_get(&byte)
                          ^tail ^head
   writes data[head],   only the ISR      reads data[tail],
   then moves head      moves head        then moves tail
```

## What to write
In `exercise.c`: `rb_next`, `rb_init`, `rb_put`, `rb_get`, `rb_count`. The rules are in `ring_buffer.h`.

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
- Computing the new index but never storing it (`rb->tail = next`). The test then reads the same byte forever.
- Off-by-one on the wrap: the last slot is `RB_SIZE - 1`.
- `head - tail` when head has wrapped below tail: a `size_t` underflow. The test prints it as `-2`.
- Writing `*out` when the buffer is empty.

## Check yourself
1. Why can 8 slots hold only 7 bytes? What would you add to use all 8?
2. In `rb_put`, why store the byte *before* moving `head`? What could the main loop read if you did it the other way round?
3. On a Cortex-M, is reading or writing a `size_t` index atomic? Would it still be atomic with a `uint64_t` index?
4. Two ISRs at different priorities both call `rb_put`. What breaks?
