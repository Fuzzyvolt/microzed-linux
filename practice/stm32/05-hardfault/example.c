/*
 * example.c - a tiny profiler: in which function does the program spend its time?
 * It goes with practice/visual/hardfault.html, which explains every line.
 * It runs on the laptop. example.h is a pretend chip: it plays the SysTick timer.
 *
 * Run it:   make example
 */
#include <stdio.h>
#include "example.h"

#define TICKS 4

typedef struct {
    const char *name;
    uint32_t start;
    int hits;
} func_t;

static func_t table[3] = {
    { "main", 0, 0 },
    { "filter", 0, 0 },
    { "display", 0, 0 }
};
static volatile int ticks;

void on_tick(const uint32_t *frame)
{
    uint32_t pc = frame[6];
    func_t *best = &table[0];

    for (int i = 1; i < 3; i++) {
        func_t *f = &table[i];
        if (pc - f->start <
            pc - best->start) {
            best = f;
        }
    }
    best->hits++;
    ticks = ticks + 1;
}

__attribute__((noinline))
void filter(void)
{
    WORK();
    WORK();
    WORK();
}

__attribute__((noinline))
void display(void)
{
    WORK();
}

int main(void)
{
    table[0].start = START(main);
    table[1].start = START(filter);
    table[2].start = START(display);

    SysTick_Config(64000u);
    while (ticks < TICKS) {
        filter();
        display();
    }
    SysTick->CTRL = 0;

    for (int i = 0; i < 3; i++) {
        func_t *f = &table[i];
        printf("%s %d %%\n",
            f->name,
            f->hits * 100 / TICKS);
    }
    return 0;
}
