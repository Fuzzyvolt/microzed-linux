/*
 * Worked example for kata 12: a clock that an interrupt updates.
 * practice/visual/isr-shared-data.html runs this program line by
 * line, with a picture and an explanation of each line.
 * Run it here with: make example
 *
 * The interrupt is simulated: tick() plays the hardware. It is
 * called at the worst moment, so you see the same thing every time.
 */
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

volatile int min = 7, sec = 59;
int letter = 7;
atomic_bool up = false;
bool irq_on = true, waiting = false;

void clock_isr(void)
{
    sec = sec + 1;
    if (sec == 60) {
        sec = 0;
        min = min + 1;
        letter = min;
        atomic_store_explicit(
            &up, true,
            memory_order_release);
    }
}

void run_waiting(void)
{
    if (irq_on && waiting) {
        waiting = false;
        clock_isr();
    }
}

void tick(void)
{
    waiting = true;
    run_waiting();
}

bool irq_save(void)
{
    bool was_on = irq_on;
    irq_on = false;
    return was_on;
}

void irq_restore(bool was_on)
{
    irq_on = was_on;
    run_waiting();
}

int main(void)
{
    bool was_on = irq_save();
    int m = min;
    tick();
    int s = sec;
    irq_restore(was_on);
    printf("%02d:%02d\n", m, s);

    if (atomic_load_explicit(&up,
            memory_order_acquire)) {
        printf("new: %d\n", letter);
        up = false;
    }
    return 0;
}
