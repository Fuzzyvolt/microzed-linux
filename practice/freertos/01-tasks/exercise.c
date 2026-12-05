/*
 * Exercise 01 - tasks, priorities and vTaskDelay()  (STARTER)
 *
 * Goal: two tasks at different priorities, and a log that shows the
 * high-priority task interrupting (preempting) the low-priority one.
 *
 *   LOW  (priority 1): log "start", busy work for 300 ms, log "done",
 *                      then vTaskDelay() for 200 ms. Repeat.
 *   HIGH (priority 2): log "woke up", busy work for 5 ms, log "done",
 *                      then vTaskDelay() for 250 ms. Repeat.
 *
 * This file compiles and runs as it is (it only prints the two main lines).
 * Fill in the TODOs, then compare with solution.c.
 * Build and run:   make EX=01-tasks run
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main_helpers.h"

#define LOW_TASK_PRIORITY     ( tskIDLE_PRIORITY + 1 )
#define HIGH_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS      ( configMINIMAL_STACK_SIZE * 2 )

#define LOW_WORK_MS           300
#define LOW_SLEEP_MS          200
#define HIGH_WORK_MS          5
#define HIGH_SLEEP_MS         250

void low_priority_task( void * parameters )
{
    ( void ) parameters;

    uint32_t cycle = 0;

    for( ; ; )
    {
        cycle = cycle + 1;

        /* TODO 1: log_line() that cycle `cycle` starts its work. */

        /* TODO 2: pretend to work for LOW_WORK_MS with busy_wait_ticks().
         *         Remember: it takes TICKS. Convert with pdMS_TO_TICKS(). */

        /* TODO 3: log_line() that the work is done. */

        /* TODO 4: block for LOW_SLEEP_MS with vTaskDelay(). */

        /* Placeholders: delete both lines when you have written TODO 1-4.
         * The first one only silences "variable set but not used". */
        ( void ) cycle;
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    }
}

void high_priority_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        /* TODO 5: log "woke up", busy work HIGH_WORK_MS, log "done",
         *         vTaskDelay() HIGH_SLEEP_MS. */

        /* Placeholder: delete it when TODO 5 is done. */
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    }
}

int main( void )
{
    helpers_init();

    log_line( "main: creating tasks" );

    /* TODO 6: create both tasks with xTaskCreate():
     *     xTaskCreate( function, "NAME", TASK_STACK_WORDS, NULL,
     *                  priority, NULL );
     * Store the return value in a BaseType_t and check it with
     *     configASSERT( result == pdPASS );
     */

    log_line( "main: starting the scheduler (stop the program with Ctrl-C)" );

    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
