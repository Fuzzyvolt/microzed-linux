/*
 * Worked example for FreeRTOS 01: a music player with two tasks.
 * practice/visual/tasks.html runs this program line by line, with
 * a picture and an explanation of each line.
 * It runs on the laptop, on the real FreeRTOS kernel in the
 * simulator. In practice/freertos: make EX=01-tasks example
 *
 * The music and the pictures are pretended: busy_wait_ticks()
 * keeps the CPU busy for as long as the real work would take.
 */
#include "FreeRTOS.h"
#include "task.h"
#include "main_helpers.h"

#define LOW     1
#define HIGH    2
#define STACK   1024

#define REFILL  pdMS_TO_TICKS(5)
#define PAUSE   pdMS_TO_TICKS(15)
#define DRAW    pdMS_TO_TICKS(50)
#define REST    pdMS_TO_TICKS(35)

void audio(void *arg)
{
    (void)arg;
    unsigned long now, last = 0;

    for (;;) {
        now = xTaskGetTickCount();
        log_line("audio: gap %lu",
                 now - last);
        last = now;
        busy_wait_ticks(REFILL);
        vTaskDelay(PAUSE);
    }
}

void screen(void *arg)
{
    (void)arg;
    int picture = 0;

    for (;;) {
        picture = picture + 1;
        log_line("screen: draw %d",
                 picture);
        busy_wait_ticks(DRAW);
        log_line("screen: done");
        vTaskDelay(REST);
    }
}

int main(void)
{
    helpers_init();

    BaseType_t s = xTaskCreate(
        screen, "screen", STACK,
        NULL, LOW, NULL);
    BaseType_t a = xTaskCreate(
        audio, "audio", STACK,
        NULL, HIGH, NULL);
    if (s != pdPASS ||
        a != pdPASS) {
        return 1;
    }

    vTaskStartScheduler();
    return 1;
}
