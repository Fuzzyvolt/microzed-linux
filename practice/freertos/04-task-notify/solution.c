/*
 * Exercise 04 - ISR -> task signal with a task notification  (MODEL SOLUTION)
 *
 *   "pulse counter" ISR, every 200 ms
 *        |  vTaskNotifyGiveFromISR( event_task, &woken )   (+1 per pulse)
 *        v
 *   event task: ulTaskNotifyTake( pdTRUE, portMAX_DELAY )
 *               returns how many pulses arrived since last time
 *
 * Every 5th ISR call sees 3 pulses at once (as if three edges arrived
 * before the task got a chance to run). A binary semaphore would remember
 * only one of them. A notification used as a counter remembers all three.
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main_helpers.h"

#define EVENT_TASK_PRIORITY        ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define ISR_PERIOD_MS              200
#define BURST_EVERY_N_ISR_CALLS    5
#define PULSES_IN_A_BURST          3

/* The ISR needs to know WHICH task to notify. */
static TaskHandle_t g_event_task_handle = NULL;

/* Counters. ISR writes, task reads (volatile: see main_helpers.c). */
static volatile uint32_t g_isr_call_count = 0;
static volatile uint32_t g_events_raised_by_isr = 0;

/* ------------------------------------------------------------------------ */
/* The "ISR"                                                                 */
/* ------------------------------------------------------------------------ */

/* Signal one event to the task. Several calls in the same ISR are fine:
 * they share one `higher_priority_task_woken` flag. */
static void raise_one_event_from_isr( BaseType_t * higher_priority_task_woken )
{
    g_events_raised_by_isr = g_events_raised_by_isr + 1;

    /* Adds 1 to the task's notification value (like giving a counting
     * semaphore) and unblocks the task if it is waiting in
     * ulTaskNotifyTake(). */
    vTaskNotifyGiveFromISR( g_event_task_handle, higher_priority_task_woken );
}

void pulse_counter_isr( void )
{
    g_isr_call_count = g_isr_call_count + 1;

    /* How many pulses did the "hardware" see this time? */
    uint32_t pulses_this_time = 1;

    if( ( g_isr_call_count % BURST_EVERY_N_ISR_CALLS ) == 0 )
    {
        pulses_this_time = PULSES_IN_A_BURST;
    }

    BaseType_t higher_priority_task_woken = pdFALSE;

    for( uint32_t pulse = 0; pulse < pulses_this_time; pulse++ )
    {
        raise_one_event_from_isr( &higher_priority_task_woken );
    }

    /* Cortex-M: portYIELD_FROM_ISR( higher_priority_task_woken ); */
    simulated_yield_from_isr( higher_priority_task_woken );
}

/* ------------------------------------------------------------------------ */
/* The task                                                                  */
/* ------------------------------------------------------------------------ */
void event_task( void * parameters )
{
    ( void ) parameters;

    uint32_t events_handled = 0;

    for( ; ; )
    {
        /* Block until the notification value is non-zero.
         * pdTRUE  = clear the value to 0 on exit and return what it was:
         *           "give me ALL pending events at once".
         * pdFALSE = subtract 1 and return the old value: "one at a time"
         *           (then you loop once per event, like a counting
         *           semaphore). */
        uint32_t pending_events = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        events_handled = events_handled + pending_events;

        uint32_t events_raised = g_events_raised_by_isr;

        log_line( "TASK: got %lu event(s) this time | handled %lu, ISR raised %lu",
                  ( unsigned long ) pending_events,
                  ( unsigned long ) events_handled,
                  ( unsigned long ) events_raised );
    }
}

int main( void )
{
    helpers_init();

    /* Keep the handle: the ISR needs it to address the notification. */
    BaseType_t result = xTaskCreate( event_task,
                                     "EVENT",
                                     TASK_STACK_WORDS,
                                     NULL,
                                     EVENT_TASK_PRIORITY,
                                     &g_event_task_handle );
    configASSERT( result == pdPASS );

    /* Start the ISR only after the handle is valid. */
    simulated_isr_start( pulse_counter_isr, pdMS_TO_TICKS( ISR_PERIOD_MS ) );

    log_line( "main: starting the scheduler (stop with Ctrl-C)" );
    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
