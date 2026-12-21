/*
 * Worked example for kata 06: a screen that switches itself off
 * after 10 seconds without a key press.
 * practice/visual/tick-timers.html runs this program line by
 * line and explains it. Run it here with: make example
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "fake_hal.h"

#define SCREEN_OFF_MS 10000u

typedef struct {
    uint32_t last_key_ms;
} screen_t;

void key_pressed(screen_t *s)
{
    s->last_key_ms = HAL_GetTick();
}

bool screen_is_on(const screen_t *s)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed;
    elapsed = now - s->last_key_ms;
    return elapsed < SCREEN_OFF_MS;
}

void show(const screen_t *s)
{
    unsigned t = HAL_GetTick();
    printf("tick %u: ", t);
    if (screen_is_on(s)) {
        printf("on\n");
    } else {
        printf("off\n");
    }
}

int main(void)
{
    screen_t screen;

    fake_tick_set(1000u);
    key_pressed(&screen);
    fake_tick_advance(9000u);
    show(&screen);
    fake_tick_advance(1000u);
    show(&screen);

    fake_tick_set(4294962296u);
    key_pressed(&screen);
    show(&screen);
    fake_tick_advance(9000u);
    show(&screen);
    fake_tick_advance(1000u);
    show(&screen);
    return 0;
}
