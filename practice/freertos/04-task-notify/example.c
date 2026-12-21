/*
 * Example for lesson 04: one alarm task that hears about three sensors.
 * An interrupt tells the task WHICH sensor fired: one bit per sensor, in
 * the task's own notification value.
 * A different problem from the exercise, with the same idea.
 *
 * Runs on the laptop, on the real FreeRTOS kernel (Linux simulator). The
 * interrupt is pretended: the kernel's tick calls sensor_isr().
 *
 * Run it (in practice/freertos):   make EX=04-task-notify example
 * Explained line by line:          practice/visual/task-notify.html
 */
#include "main_helpers.h"

#define DOOR  0x01u
#define HEAT  0x02u
#define LEAK  0x04u
#define ALL   0xFFFFFFFFu

static TaskHandle_t alarm_task;
static uint32_t calls;
static const uint32_t fired[6] = {
    DOOR, HEAT, LEAK, 0, 0, 0
};

void sensor_isr(void)
{
    BaseType_t woken = pdFALSE;
    uint32_t hit = fired[calls % 6];

    calls++;
    if (hit != 0) {
        xTaskNotifyFromISR(
            alarm_task, hit,
            eSetBits, &woken);
    }
    simulated_yield_from_isr(woken);
}

void alarm_run(void *arg)
{
    uint32_t got = 0;

    (void)arg;
    for (;;) {
        xTaskNotifyWait(
            0, ALL, &got,
            portMAX_DELAY);
        log_line("got 0x%02x",
                 (unsigned)got);
        if (got & DOOR) {
            log_line("  door");
        }
        if (got & HEAT) {
            log_line("  heat");
        }
        if (got & LEAK) {
            log_line("  leak");
        }
        busy_wait_ticks(240);
    }
}

int main(void)
{
    helpers_init();
    xTaskCreate(alarm_run, "ALARM",
        2048, NULL, 2, &alarm_task);
    simulated_isr_start(sensor_isr,
                        100);
    vTaskStartScheduler();
}
