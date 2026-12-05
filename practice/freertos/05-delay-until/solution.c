/*
 * Exercise 05 - periodic task: vTaskDelay() vs xTaskDelayUntil()  (MODEL SOLUTION)
 *
 * Two tasks both want to run "every 100 ms" and both do a variable amount
 * of work each cycle (the same table of workloads):
 *
 *   DELAY task: work, then vTaskDelay( 100 ms )
 *               -> the period is "work + 100 ms", so it drifts later and
 *                  later.
 *   UNTIL task: work, then xTaskDelayUntil( &last_wake, 100 ms )
 *               -> wakes at start + 100, +200, +300 ... no drift.
 *
 * One workload (130 ms) is longer than the period, to show what
 * xTaskDelayUntil() does when a deadline is missed.
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main_helpers.h"

/* Same priority for both, so neither one gets an advantage. Time slicing
 * shares the CPU while both are busy-working; busy_wait_ticks() measures
 * elapsed time, so the work durations are not affected. */
#define PERIODIC_TASK_PRIORITY     ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define PERIOD_MS                  100

/* Work per cycle, in ms. Cycle 1 uses entry 0, and so on, then it wraps.
 * Entry 5 (130 ms) is longer than the 100 ms period on purpose. */
#define WORKLOAD_COUNT             8
static const uint32_t g_workload_ms[ WORKLOAD_COUNT ] =
{
    10, 30, 5, 45, 20, 130, 15, 25
};

/* The tick at which both tasks start their first cycle, so their logs line
 * up and "ideal" wake times are easy to compute: 100, 200, 300 ... */
#define FIRST_WAKE_TICK            ( ( TickType_t ) 100 )

/* ------------------------------------------------------------------------ */
/* Small helpers                                                             */
/* ------------------------------------------------------------------------ */

static uint32_t workload_for_cycle( uint32_t cycle )
{
    uint32_t index = cycle % WORKLOAD_COUNT;

    return g_workload_ms[ index ];
}

/* Signed difference "actual - ideal" in ticks. TickType_t is unsigned, so a
 * plain subtraction would turn -3 into a huge number. We convert to signed
 * first. (Fine for the small tick values in this exercise.) */
static long drift_ticks( TickType_t actual, TickType_t ideal )
{
    long actual_signed = ( long ) actual;
    long ideal_signed = ( long ) ideal;

    return actual_signed - ideal_signed;
}

/* Wait (blocked) until FIRST_WAKE_TICK, so both tasks start together. */
static void wait_for_common_start( void )
{
    TickType_t now = xTaskGetTickCount();

    if( now < FIRST_WAKE_TICK )
    {
        TickType_t ticks_to_wait = FIRST_WAKE_TICK - now;
        vTaskDelay( ticks_to_wait );
    }
}

/* ------------------------------------------------------------------------ */
/* Version 1: vTaskDelay() - relative delay                                  */
/* ------------------------------------------------------------------------ */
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

        /* "Sleep 100 ms FROM NOW". "Now" is already late by the work time,
         * so every cycle adds its work time to the drift. */
        vTaskDelay( period_ticks );
    }
}

/* ------------------------------------------------------------------------ */
/* Version 2: xTaskDelayUntil() - absolute wake times                        */
/* ------------------------------------------------------------------------ */
void until_task( void * parameters )
{
    ( void ) parameters;

    const TickType_t period_ticks = pdMS_TO_TICKS( PERIOD_MS );

    wait_for_common_start();

    /* xTaskDelayUntil() needs to remember when we LAST woke up (or should
     * have). We start it at the ideal first wake time; the kernel adds one
     * period to it on every call. */
    TickType_t last_wake_time = FIRST_WAKE_TICK;

    for( uint32_t cycle = 0; ; cycle++ )
    {
        TickType_t now = xTaskGetTickCount();
        TickType_t ideal = FIRST_WAKE_TICK + ( cycle * period_ticks );
        long drift = drift_ticks( now, ideal );
        uint32_t work_ms = workload_for_cycle( cycle );

        log_line( "UNTIL: cycle %2lu woke at %5lu (ideal %5lu) drift %+5ld ms, work %3lu ms",
                  ( unsigned long ) cycle, ( unsigned long ) now,
                  ( unsigned long ) ideal, drift, ( unsigned long ) work_ms );

        busy_wait_ticks( pdMS_TO_TICKS( work_ms ) );

        /* "Sleep until last_wake_time + 100 ms", then
         * last_wake_time = last_wake_time + 100 ms.
         * Returns pdFALSE if that moment has ALREADY passed (we overran the
         * period): then it does not block at all. */
        BaseType_t was_delayed = xTaskDelayUntil( &last_wake_time, period_ticks );

        if( was_delayed == pdFALSE )
        {
            log_line( "UNTIL: cycle %2lu OVERRAN its %d ms period: no sleep, "
                      "next cycle starts at once",
                      ( unsigned long ) cycle, PERIOD_MS );
        }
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
