# Hints: Linux 04: misc driver

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`practice_read`**: Write the order as comments first: lock, end of file?, how many bytes, copy, move the position, unlock. Then ask what happens on each error: is the lock still held? `copy_to_user()` returns the bytes it could *not* copy. If `cat` never stops, what did you forget to move?
- **`practice_write`**: Same shape as read. How much room is left after `*ppos`, and what does that subtraction give if `*ppos` is already past the end? The return value tells the shell how much it still has to write.

## Steps (nearly the answer)

<details>
<summary>practice_read</summary>

```text
TODO 1: take practice_lock with mutex_lock_interruptible()
        (return -ERESTARTSYS if it fails). Unlock on EVERY way out.
TODO 2: if *ppos is at or past practice_len, return 0 (end of file).
TODO 3: bytes to copy = the smaller of count and (practice_len - *ppos).
        Do the subtraction only after the check in TODO 2. Why?
TODO 4: copy_to_user(ubuf, practice_buf + *ppos, n).
        It returns the number of bytes NOT copied: not 0 -> -EFAULT.
TODO 5: advance *ppos by n, return n.
```

</details>

<details>
<summary>practice_write</summary>

```text
TODO 1: take the lock (as in read).
TODO 2: free space = PRACTICE_BUF_SIZE - *ppos (careful if *ppos
        is already >= PRACTICE_BUF_SIZE). If count > space:
        pr_info() a message and return -ENOSPC.
TODO 3: copy_from_user(practice_buf + *ppos, ubuf, count);
        not 0 -> -EFAULT.
TODO 4: practice_len = *ppos + count; advance *ppos; return count.
        Not 0: why does "echo hi > /dev/practice" hang if write
        returns 0?
Never call write() or vfs_write() from in here.
```

</details>
