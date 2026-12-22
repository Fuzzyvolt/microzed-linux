# 07: A measurement server with threads and sockets

**Start here:** [`visual/tcp-server.html`](../../visual/tcp-server.html). One page with the picture, an example program explained line by line, practice questions, and hints for each function. Open it in a browser, on the laptop or the phone.

The board measures its temperature once per second. Any number of computers can connect over the network and ask for it, at the same time:

```
sensor thread --> [ newest sample ] --> thread for client 1 <--> laptop
                    (one mutex)     --> thread for client 2 <--> phone
main thread: waits for new clients
```

A client sends one word per line and gets one line back: `temp` gives `46.9`, `number` gives the number of samples so far, anything else gives `?`.

You don't need the board to write it. The checks run on the laptop.

## What to write

In `exercise.c` (what each function must do is in `server.h`):

- `store_put`, `store_get`: the newest sample, shared by all threads
- `listen_on`: a TCP socket that waits for clients
- `read_line`: one line from a client, also if it comes in pieces
- `client_thread`: answer one client until it leaves
- `serve`: a thread for each new client

`main.c` is given: it reads the sensor (exercise 01) and calls your functions.

## Run

**laptop**: the checks

```bash
cd ~/microzed-linux/practice/linux/07-tcp-server && make
```

**laptop**: the whole server, with made-up temperatures

```bash
make run
```

**laptop**, in a second terminal: type `temp` and Enter, Ctrl-C to leave

```bash
nc localhost 5007
```

**laptop**: copy it to the board

```bash
make push
```

**board**:

```bash
/root/ex07/server
```

Then connect from two terminals on the laptop with `nc 10.0.0.134 5007`. Both get answers.

## Expected output

`make solution` ends with `35 of 35 checks passed - all good.`, and then `7 of 7` for the second run with ThreadSanitizer, which finds data that two threads use without a lock.

On the board, the server prints:

```
sensor: /sys/bus/iio/devices/iio:device0
port 5007: waiting for clients. Ctrl-C to stop.
```

What was tested: the checks with the model solution on Ubuntu 24.04, and 26 typical mistakes, which were all caught. The checks, the server and the example also ran on an emulated Zynq board (QEMU, Linux 6.8), built with Ubuntu's gcc 13.3. **Not tested:** the real board, a real network, and Buildroot's compiler.

## Common mistakes

- **A lock only in `store_put`.** The reader needs it, too. The values may look right for days: ThreadSanitizer reports it at once.
- **Passing `&c` to the thread.** The next `accept` changes `c` before the thread has read it. Two threads then talk to one client, and nobody to the other.
- **One `read()` per question.** TCP delivers bytes, not lines: `te` and `mp\n`, or two lines at once.
- **`read()` returned 0, and the loop goes on.** 0 means that the client left. The loop then uses 100 % of a CPU core.
- **No `MSG_NOSIGNAL`.** Writing to a client that has left sends SIGPIPE, which ends the whole server without a message.
- **`pthread_join` in `serve`.** It waits for the client to leave, so the others wait again. Use `pthread_detach`.
- **No `SO_REUSEADDR`.** After a restart: `Address already in use`, for about a minute.

## Check yourself

1. Why does `client_thread` copy the sample into a local variable instead of sending while it holds the lock?
2. A laptop goes to sleep while it's connected. What does its thread do now? What would you change? (The page's “At work” part has the answer.)
3. On the board, about 380 clients fit. What sets this limit, and why is it much higher on your laptop?
4. Everybody in your network can ask your server. What would have to change before it could also switch something, such as an LED?

Reference: the man pages `accept(2)`, `tcp(7)`, `send(2)`, `pthread_create(3)` (man7.org).
