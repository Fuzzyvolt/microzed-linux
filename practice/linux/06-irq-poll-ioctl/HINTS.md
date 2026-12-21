# Hints: Linux 06: interrupt, poll and ioctl

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **TODO 1: pbutton_hardirq**: Two fields under one lock. The README table "Who touches what, and which lock" has the variant. Look for a `ktime_get_...` function that returns nanoseconds.
- **TODO 2: pbutton_thread**: After the sleep there is one level to read and one remembered level to compare it with. Only one of the combinations is a press. Then split the rest in two lists: what touches shared fields (under the lock) and what may be slow or wakes others (after it).
- **TODO 3: pbutton_read**: Take the events into a local array under the lock, copy them to user space after it. The second question in the TODO is about two readers waiting for one press: the answer is why there is a loop. Look up `kfifo_out()`, `wait_event_interruptible()` and `kfifo_is_empty_spinlocked()`.
- **TODO 4: pbutton_poll**: Two calls: one registers the queue, one checks the fifo. The README section "poll()" shows what each return value causes. Without the first one, when would `poll()` in user space wake up?
- **TODO 5: pbutton_ioctl**: One `switch`. For each command: which direction does the data go (look at `_IOR` / `_IOW`), and does it touch fields the lock protects? For the counters, take a snapshot under the lock and copy it out afterwards.

## Steps (nearly the answer)

<details>
<summary>TODO 1: pbutton_hardirq</summary>

```text
TODO 1: struct pbutton *pb = data;
        Take the time first: u64 now = ktime_get_ns().
        Under pb->lock: count the edge (pb->edges++) and store
        the time in pb->edge_ns.
        Which spin_lock variant here? Interrupts are already off.
        Return IRQ_WAKE_THREAD (it is already there). What happens
        if you return IRQ_HANDLED instead?
```

</details>

<details>
<summary>TODO 2: pbutton_thread</summary>

```text
TODO 2: debounce, then queue a press.
  a) Sleep READ_ONCE(pb->debounce_ms) ms with msleep() (skip if 0).
  b) level = gpiod_get_value_cansleep(pb->button).
     level < 0 or level == pb->stable: a bounce, return IRQ_HANDLED.
     Otherwise store it in pb->stable. level 0 (release): return.
  c) A press. Under pb->lock (which variant? interrupts are ON in
     a thread, and the hard handler takes the same lock):
     presses++, fill a struct pbutton_event (timestamp_ns from
     pb->edge_ns, count = presses), kfifo_put(&pb->events, ev).
     kfifo_put returns 0 when the queue is full: count pb->lost.
  d) After unlocking: wake_up_interruptible(&pb->wq), then
     dev_info() "press N" (not under the lock: printing is slow).
```

</details>

<details>
<summary>TODO 3: pbutton_read</summary>

```text
TODO 3: struct pbutton *pb = file_to_pbutton(file);
        struct pbutton_event ev[PBUTTON_READ_MAX];
  a) count smaller than one event: -EINVAL.
     max = the smaller of count / sizeof(ev[0]) and PBUTTON_READ_MAX.
  b) Loop:
     - under pb->lock: n = kfifo_out(&pb->events, ev, max)
     - n > 0: leave the loop
     - O_NONBLOCK set in file->f_flags: return -EAGAIN
     - wait_event_interruptible(pb->wq, <queue not empty>).
       Condition: !kfifo_is_empty_spinlocked(&pb->events, &pb->lock)
       Not 0 (a signal): return -ERESTARTSYS.
     Why a loop, and not one wait then one kfifo_out()?
  c) copy_to_user(buf, ev, n * sizeof(ev[0])), AFTER unlocking.
     Not 0 -> -EFAULT. Return the number of bytes.
```

</details>

<details>
<summary>TODO 4: pbutton_poll</summary>

```text
TODO 4: poll_wait(file, &pb->wq, wait) (it does not sleep),
        then EPOLLIN | EPOLLRDNORM if the queue is not empty,
        else 0.
        Without poll_wait(), when does poll() in user space wake up?
```

</details>

<details>
<summary>TODO 5: pbutton_ioctl</summary>

```text
TODO 5: switch (cmd), commands in pbutton.h. void __user *uarg =
        (void __user *)arg.
  PBUTTON_IOC_GET_COUNT: copy presses, edges, lost into a struct
      pbutton_count under the lock, unlock, then copy_to_user().
  PBUTTON_IOC_RESET: under the lock, zero the three counters and
      kfifo_reset(&pb->events).
  PBUTTON_IOC_SET_DEBOUNCE: copy_from_user() a u32. More than
      PBUTTON_DEBOUNCE_MAX_MS: -EINVAL. Else WRITE_ONCE().
  PBUTTON_IOC_GET_DEBOUNCE: READ_ONCE(), copy_to_user().
  copy_*_user not 0: -EFAULT.
  default: -ENOTTY (already here).
```

</details>
