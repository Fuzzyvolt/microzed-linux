/*
 * example.c - runners cross a finish line. An interrupt puts each
 * number in a queue, and a task prints the results.
 * It runs on the laptop, on the real FreeRTOS kernel. Run it from the
 * practice/freertos folder:
 *
 *     make EX=02-queue-from-isr example
 *
 * The lesson page practice/visual/queue-from-isr.html explains it line by
 * line. Change both together.
 */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "main_helpers.h"

static const int runners[4] =
    { 17, 4, 23, 8 };
static int next = 0;
static volatile int lost = 0;
static QueueHandle_t finish;

static void finish_isr(void)
{
    if (next == 4) {
        return;
    }
    int bib = runners[next];
    next = next + 1;

    BaseType_t woken = pdFALSE;
    BaseType_t ok;
    ok = xQueueSendFromISR(
        finish, &bib, &woken);
    if (ok != pdPASS) {
        lost = lost + 1;
    }
    simulated_yield_from_isr(woken);
}

static void result_task(void *arg)
{
    int bib;
    (void)arg;

    for (;;) {
        xQueueReceive(
            finish, &bib,
            portMAX_DELAY);
        log_line("bib %d, lost %d",
                 bib, lost);
        busy_wait_ticks(80);
    }
}

int main(void)
{
    helpers_init();
    finish = xQueueCreate(
        2, sizeof(int));
    configASSERT(finish != NULL);

    xTaskCreate(
        result_task, "result",
        1024, NULL, 2, NULL);
    simulated_isr_start(
        finish_isr, 25);
    vTaskStartScheduler();
    return 0;
}
