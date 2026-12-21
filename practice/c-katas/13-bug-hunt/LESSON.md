# Lesson for kata 13: your first bug with gdb

1. Read this page with a terminal open, and type along.
2. Then do "Change it", and start the kata.

## The problem

When a program does something wrong, the first idea is to read the code again, or to add `printf`. On real firmware the code is too long for that. A **debugger** lets you stop the program anywhere, look at every variable, and ask: *who changed this?*

The example is a small sensor program. Build it and run it, in this folder (laptop):

```bash
make example
```

```text
max = 35, limit = 0
ALARM! (but 35 is far below 100...)
```

`main` sets the limit to 100, and nobody seems to change it. But it's 0. Don't search in the code: let gdb find it.

## The commands you need

| Command | Short | Does |
|---|---|---|
| `break main` | `b main` | stop when `main` starts |
| `run` | `r` | start the program |
| `next` | `n` | run one line |
| `print x` | `p x` | show a variable |
| `continue` | `c` | run on until the next stop |
| `watch -l x` | | stop when `x` changes |
| `bt` | | "backtrace": who called whom to get here |
| `quit` | `q` | leave |

When gdb shows a line, that line has **not run yet**. It's the next one.

## Step 1: when does it go wrong?

```bash
gdb ./run_example
```

Then at the `(gdb)` prompt, one line at a time:

```
break main
run
next
next
print sensor.limit
next
print sensor.limit
```

The first `print` gives 100, the second gives 0. Between them, one line ran: `sensor_clear(&sensor);`. So you know *which function* does it, without reading any of it.

## Step 2: which line exactly?

Start again, and let gdb watch the variable:

```
run
```

(gdb asks whether to restart the program: answer `y`.)

```
next
next
watch -l sensor.limit
continue
```

gdb stops by itself and shows the old and the new value:

```
Hardware watchpoint 2: -location sensor.limit

Old value = 100
New value = 0
```

Now ask where you are:

```
bt
print i
```

You're in `sensor_clear`, in the loop, and `i` is 4.

**Before you read on:** `samples` has 4 slots. What is slot 4?

<details>
<summary>The bug</summary>

The slots are 0, 1, 2 and 3. The loop says `i <= 4`, so it also writes slot 4, which doesn't exist. What comes right after `samples` in the struct is `limit`, so that gets the 0. In C, nothing stops you from writing past the end of an array.

Change `<=` to `<`, and run `make example` again: `max = 35, limit = 100`, `all good`.

</details>

## Change it

1. Before you fix it: swap the two fields in the struct, so `limit` comes first. Is the alarm gone? Is the bug gone?
2. Fix the bug, then use `break sensor_max` and `print *s` to see the whole struct at once.

<details>
<summary>Answers</summary>

1. The alarm is gone, but the bug isn't. The 0 now lands behind the struct, on whatever is there. That's why "I moved something and now it works" is not a fix.
2. `{samples = {20, 35, 0, 0}, limit = 100}`

</details>

## Now the kata

Four bugs, and each one has its own tool. You now know gdb and the watchpoint. The three new tools each answer one question:

| Tool | Question |
|---|---|
| `strace` | What did the program ask Linux for? (which file did it really open?) |
| `valgrind` | What was opened or allocated, and never given back? |
| `addr2line` | The program crashed at address 0x40218e. Which line is that? |

If one is missing (laptop):

```bash
sudo apt install gdb strace valgrind
```

The kata's README gives you the exact commands. New C there: opening and reading files (`fopen`, `fgets`, `fclose`) and text functions like `strchr`. `man fopen` in the terminal explains any of them.
