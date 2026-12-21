# Hints: Kata 01: ring buffer

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`rb_next`**: What comes after slot 7 when there are 8 slots?
- **`rb_init`**: The header says what "empty" looks like in terms of `head` and `tail`. Does it matter what is in `data[]`?
- **`rb_put`**: Draw the 8 slots with 7 bytes in them. Where is `head`, where is `tail`, and what would `head` become if you added one more? That picture is your "full" test. Then: which of the two writes tells the reader that a byte is there?
- **`rb_get`**: It mirrors `rb_put`: check, move the data, then move your own index. If the test reads the same byte forever, which of the three is missing?
- **`rb_count`**: Try `head = 2, tail = 6` on paper. What is `head - tail` as a `size_t`, and how many bytes are really there?

## Steps (nearly the answer)

<details>
<summary>rb_next</summary>

```text
index + 1, wrapping to 0 when it reaches RB_SIZE.
Use an if/else (or % RB_SIZE).
```

</details>

<details>
<summary>rb_init</summary>

```text
make the buffer empty (what must head and tail be?).
```

</details>

<details>
<summary>rb_put</summary>

```text
1. compute where head would go next
2. if that is tail, the buffer is full: return false
3. store the byte at the CURRENT head
4. store the new head (don't forget this step!)
```

</details>

<details>
<summary>rb_get</summary>

```text
1. if head == tail the buffer is empty: return false, don't touch *out
2. copy the byte at tail into *out
3. store the new tail
```

</details>

<details>
<summary>rb_count</summary>

```text
number of bytes between tail and head.
Careful when head has wrapped and is now smaller than tail:
head - tail on size_t would underflow to a huge number.
```

</details>
