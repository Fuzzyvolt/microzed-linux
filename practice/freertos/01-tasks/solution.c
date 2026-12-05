/*
 * Exercise 01 - tasks, priorities and vTaskDelay()  (MODEL SOLUTION)
 *
 * Two tasks:
 *   LOW  (priority 1): does 300 ms of busy work, then sleeps 200 ms.
 *   HIGH (priority 2): wakes every 250 ms, does 5 ms of work, sleeps again.
 *
 * Because HIGH has the higher priority and the scheduler is preemptive,
 * HIGH's lines appear in the MIDDLE of LOW's work: LOW is paused, HIGH runs,
 * then LOW continues where it stopped.
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main_helpers.h"

/* Priorities are relative to the idle task (priority 0).
 * Bigger number = more important. */
#define LOW_TASK_PRIORITY     ( tskIDLE_PRIORITY + 1 )
#define HIGH_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )

/* Stack size in words, not bytes. Twice the minimum is generous for tasks
 * that call log_line() (it uses snprintf, which needs some stack). */
#define TASK_STACK_WORDS      ( configMINIMAL_STACK_SIZE * 2 )

#define LOW_WORK_MS           300
#define LOW_SLEEP_MS          200
#define HIGH_WORK_MS          5
#define HIGH_SLEEP_MS         250

/* A FreeRTOS task is a normal C function that takes one void* parameter
 * and never returns. The endless loop is the "life" of the task. */
void low_priority_task( void * parameters )
{
    /* We do not use the parameter. The cast to void tells the compiler
     * that this is on purpose (no "unused parameter" warning). */
    ( void ) parameters;

    uint32_t cycle = 0;

    for( ; ; )
    {
        cycle = cycle + 1;

        log_line( "LOW : cycle %lu, start %d ms of work",
                  ( unsigned long ) cycle, LOW_WORK_MS );

        /* Busy work: LOW keeps the CPU, it does NOT block. Only a task with
         * a higher priority can take the CPU away now (preemption). */
        busy_wait_ticks( pdMS_TO_TICKS( LOW_WORK_MS ) );

        log_line( "LOW : cycle %lu, work done, sleep %d ms",
                  ( unsigned long ) cycle, LOW_SLEEP_MS );

        /* vTaskDelay() BLOCKS this task: it leaves the CPU and is not even
         * considered by the scheduler until the time is up. While LOW
         * sleeps, HIGH can run, or the idle task if nobody is ready. */
        vTaskDelay( pdMS_TO_TICKS( LOW_SLEEP_MS ) );
    }
}

void high_priority_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        log_line( "HIGH: woke up, %d ms of work", HIGH_WORK_MS );

        busy_wait_ticks( pdMS_TO_TICKS( HIGH_WORK_MS ) );

        log_line( "HIGH: done, sleep %d ms", HIGH_SLEEP_MS );

        vTaskDelay( pdMS_TO_TICKS( HIGH_SLEEP_MS ) );
    }
}

int main( void )
{
    helpers_init();

    log_line( "main: creating tasks" );

    BaseType_t result = pdFAIL;

    /* xTaskCreate( function, name, stack size in words, parameter,
     *              priority, where to store the handle (NULL = not needed) ) */
    result = xTaskCreate( low_priority_task,
                          "LOW",
                          TASK_STACK_WORDS,
                          NULL,
                          LOW_TASK_PRIORITY,
                          NULL );
    configASSERT( result == pdPASS );

    result = xTaskCreate( high_priority_task,
                          "HIGH",
                          TASK_STACK_WORDS,
                          NULL,
                          HIGH_TASK_PRIORITY,
                          NULL );
    configASSERT( result == pdPASS );

    log_line( "main: starting the scheduler (stop the program with Ctrl-C)" );

    /* From here on the kernel decides which task runs. This call only
     * returns if the scheduler could not start (for example: not enough
     * heap for the idle task). */
    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
