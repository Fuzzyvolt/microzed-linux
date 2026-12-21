/*
 * Worked example for exercise 03: two tasks send data over one SPI
 * bus, and a third task wants the CPU at the wrong moment.
 * practice/visual/mutex.html runs this program line by line and
 * explains it. Run it here, for 3 seconds, in practice/freertos:
 *     make EX=03-mutex example
 */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "main_helpers.h"

SemaphoreHandle_t bus;
const char *chip = "nobody";

void spi_send(const char *to, int n)
{
    xSemaphoreTake(bus,
                   portMAX_DELAY);
    chip = to;
    for (int i = 0; i < n; i++) {
        busy_wait_ticks(6);
        log_line("for %s: to %s",
                 to, chip);
    }
    chip = "nobody";
    xSemaphoreGive(bus);
}

void motor_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(50);
        spi_send("motor", 1);
    }
}

void calc_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(55);
        busy_wait_ticks(20);
    }
}

void save_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(40);
        spi_send("flash", 3);
    }
}

int main(void)
{
    helpers_init();
    bus = xSemaphoreCreateMutex();
    configASSERT(bus != NULL);

    xTaskCreate(motor_task, "motor",
        1024, NULL, 3, NULL);
    xTaskCreate(calc_task, "calc",
        1024, NULL, 2, NULL);
    xTaskCreate(save_task, "save",
        1024, NULL, 1, NULL);
    vTaskStartScheduler();
    return 0;
}
