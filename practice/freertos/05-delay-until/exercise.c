/*
 * Exercise 05 - periodic task: vTaskDelay() vs xTaskDelayUntil()  (STARTER)
 *
 * The DELAY task is finished: work, then vTaskDelay( 100 ms ). Run the
 * starter and watch its "drift" column grow.
 *
 * Your job: write the UNTIL task, which must wake at exactly
 * 100, 200, 300 ... ms (drift 0) using xTaskDelayUntil(), and report the
 * cycle where the work (130 ms) is longer than the period.
 *
 * Build and run:   make EX=05-delay-until run
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main_helpers.h"

#define PERIODIC_TASK_PRIORITY     ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define PERIOD_MS                  100

#define WORKLOAD_COUNT             8
static const uint32_t g_workload_ms[ WORKLOAD_COUNT ] =
{
    10, 30, 5, 45, 20, 130, 15, 25
};

#define FIRST_WAKE_TICK            ( ( TickType_t ) 100 )

static uint32_t workload_for_cycle( uint32_t cycle )
{
    uint32_t index = cycle % WORKLOAD_COUNT;

    return g_workload_ms[ index ];
}

/* Signed "actual - ideal" (TickType_t is unsigned, so convert first). */
static long drift_ticks( TickType_t actual, TickType_t ideal )
{
    long actual_signed = ( long ) actual;
    long ideal_signed = ( long ) ideal;

    return actual_signed - ideal_signed;
}

static void wait_for_common_start( void )
{
    TickType_t now = xTaskGetTickCount();

    if( now < FIRST_WAKE_TICK )
    {
        TickType_t ticks_to_wait = FIRST_WAKE_TICK - now;
        vTaskDelay( ticks_to_wait );
    }
}

/* ---- Version 1: vTaskDelay() (complete) ---- */
void delay_task( void * parameters )
{
    ( void ) parameters;

    const TickType_t period_ticks = pdMS_TO_TICKS( PERIOD_MS );

    wait_for_common_start();

    for( uint32_t cycle = 0; ; cycle++ )
    {
        TickType_t now = xTaskGetTickCount();
        TickType_t ideal = FIRST_WAKE_TICK + ( cycle * period_ticks );
        long drift = drift_ticks( now, ideal );
        uint32_t work_ms = workload_for_cycle( cycle );

        log_line( "DELAY: cycle %2lu woke at %5lu (ideal %5lu) drift %+5ld ms, work %3lu ms",
                  ( unsigned long ) cycle, ( unsigned long ) now,
                  ( unsigned long ) ideal, drift, ( unsigned long ) work_ms );

        busy_wait_ticks( pdMS_TO_TICKS( work_ms ) );

        vTaskDelay( period_ticks );
    }
}

/* ---- Version 2: xTaskDelayUntil() (your turn) ---- */
void until_task( void * parameters )
{
    ( void ) parameters;

    wait_for_common_start();

    /* TODO 1: declare   TickType_t last_wake_time = FIRST_WAKE_TICK;
     *         and   const TickType_t period_ticks = pdMS_TO_TICKS( PERIOD_MS ); */

    for( uint32_t cycle = 0; ; cycle++ )
    {
        /* TODO 2: copy the logging and the busy_wait_ticks() lines from
         *         delay_task (change "DELAY" to "UNTIL"). */

        /* TODO 3: instead of vTaskDelay(), call
         *     BaseType_t was_delayed = xTaskDelayUntil( &last_wake_time, period_ticks );
         *         If was_delayed is pdFALSE, log that this cycle OVERRAN its
         *         period. */

        /* Placeholders: delete when TODO 1-3 are done. */
        ( void ) cycle;
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    }
}

int main( void )
{
    helpers_init();

    BaseType_t result = pdFAIL;

    result = xTaskCreate( delay_task, "DELAY", TASK_STACK_WORDS,
                          NULL, PERIODIC_TASK_PRIORITY, NULL );
    configASSERT( result == pdPASS );

    result = xTaskCreate( until_task, "UNTIL", TASK_STACK_WORDS,
                          NULL, PERIODIC_TASK_PRIORITY, NULL );
    configASSERT( result == pdPASS );

    log_line( "main: both tasks start at tick %lu, period %d ms. Stop with Ctrl-C.",
              ( unsigned long ) FIRST_WAKE_TICK, PERIOD_MS );

    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
