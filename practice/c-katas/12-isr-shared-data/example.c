/*
 * Worked example for kata 12: a clock that an interrupt updates.
 * Read it with LESSON.md. Run it with: make example
 *
 * An interrupt adds one second to the time. The main program reads the
 * minutes and the seconds: two reads, and the interrupt can come between
 * them. Here the "interrupt" comes exactly where we ask for it, so you
 * can see what each version does. In real life it comes when it likes.
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ---------------- a very small fake CPU ---------------- */

static volatile uint32_t g_minutes;
static volatile uint32_t g_seconds;
static bool g_interrupts_on = true;
static bool g_pending;          /* an interrupt is waiting to run */

static void clock_isr(void)     /* the interrupt: one second has passed */
{
    g_seconds = g_seconds + 1u;
    if (g_seconds == 60u) {
        g_seconds = 0;
        g_minutes = g_minutes + 1u;
    }
}

static void interrupt_arrives(void)
{
    if (g_interrupts_on) {
        clock_isr();            /* the CPU stops here and runs it now */
    } else {
        g_pending = true;       /* held back, not lost */
    }
}

static bool interrupts_off(void)        /* returns how it was before */
{
    bool was_on = g_interrupts_on;

    g_interrupts_on = false;
    return was_on;
}

static void interrupts_restore(bool was_on)
{
    g_interrupts_on = was_on;
    if (g_interrupts_on && g_pending) {
        g_pending = false;
        clock_isr();            /* the waiting interrupt runs now */
    }
}

/* ---------------- two ways to read the time, in seconds ---------------- */

static uint32_t read_unsafe(void)
{
    uint32_t minutes = g_minutes;

    interrupt_arrives();                /* the worst possible moment */
    uint32_t seconds = g_seconds;
    return minutes * 60u + seconds;
}

static uint32_t read_interrupts_off(void)
{
    bool was_on = interrupts_off();
    uint32_t minutes = g_minutes;

    interrupt_arrives();                /* same moment, but now it waits */
    uint32_t seconds = g_seconds;

    interrupts_restore(was_on);
    return minutes * 60u + seconds;
}

/* ---------------- handing data to another thread ---------------- */

/* A mailbox for one number. The flag says whose turn it is. */
static uint32_t g_letter;               /* a plain variable */
static atomic_bool g_letter_ready;      /* the flag */

static void *writer_thread(void *unused)
{
    (void)unused;
    g_letter = 1234u;                                   /* 1. the data */
    atomic_store_explicit(&g_letter_ready, true,
                          memory_order_release);        /* 2. "it is there" */
    return NULL;
}

static uint32_t wait_for_letter(void)
{
    while (!atomic_load_explicit(&g_letter_ready,
                                 memory_order_acquire)) {
        /* not yet, look again */
    }
    return g_letter;                    /* safe: the flag was seen first */
}

/* ---------------- main ---------------- */

static void set_clock(uint32_t minutes, uint32_t seconds)
{
    g_minutes = minutes;
    g_seconds = seconds;
}

static void print_time(const char *what, uint32_t total)
{
    printf("%-24s %02u:%02u\n", what, (unsigned)(total / 60u), (unsigned)(total % 60u));
}

int main(void)
{
    pthread_t writer;

    set_clock(7, 59);
    print_time("the time is:", g_minutes * 60u + g_seconds);
    printf("...and the interrupt comes in the middle of each read:\n");
    print_time("unsafe:", read_unsafe());

    set_clock(7, 59);
    print_time("interrupts off:", read_interrupts_off());
    print_time("the clock afterwards:", g_minutes * 60u + g_seconds);

    if (pthread_create(&writer, NULL, writer_thread, NULL) != 0) {
        printf("could not start the thread\n");
        return 1;
    }
    printf("letter from the thread:  %u\n", (unsigned)wait_for_letter());
    pthread_join(writer, NULL);
    return 0;
}
