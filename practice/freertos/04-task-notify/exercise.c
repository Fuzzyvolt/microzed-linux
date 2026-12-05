/*
 * Exercise 04 - ISR -> task signal with a task notification  (STARTER)
 *
 * This starter WORKS, using a binary semaphore:
 *
 *   "pulse counter" ISR, every 200 ms
 *        |  xSemaphoreGiveFromISR( semaphore, &woken )   (once per pulse)
 *        v
 *   event task: xSemaphoreTake( semaphore, portMAX_DELAY )
 *
 * Every 5th ISR call sees 3 pulses at once. Run it and watch the two
 * counters "handled" and "ISR raised" drift apart: the binary semaphore can
 * only remember ONE pending event.
 *
 * Then replace the semaphore with a direct-to-task notification (TODOs).
 * Build and run:   make EX=04-task-notify run
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "main_helpers.h"

#define EVENT_TASK_PRIORITY        ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define ISR_PERIOD_MS              200
#define BURST_EVERY_N_ISR_CALLS    5
#define PULSES_IN_A_BURST          3

/* TODO 1: delete the semaphore handle and add
 *     static TaskHandle_t g_event_task_handle = NULL;            */
static SemaphoreHandle_t g_event_semaphore = NULL;

static volatile uint32_t g_isr_call_count = 0;
static volatile uint32_t g_events_raised_by_isr = 0;

/* ---- The "ISR" ---- */

static void raise_one_event_from_isr( BaseType_t * higher_priority_task_woken )
{
    g_events_raised_by_isr = g_events_raised_by_isr + 1;

    /* TODO 2: replace this line with
     *     vTaskNotifyGiveFromISR( g_event_task_handle, higher_priority_task_woken );
     * Note: if the semaphore is already "given", this call fails and
     * returns errQUEUE_FULL. That is where events get lost. */
    xSemaphoreGiveFromISR( g_event_semaphore, higher_priority_task_woken );
}

void pulse_counter_isr( void )
{
    g_isr_call_count = g_isr_call_count + 1;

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

/* ---- The task ---- */

void event_task( void * parameters )
{
    ( void ) parameters;

    uint32_t events_handled = 0;

    for( ; ; )
    {
        /* TODO 3: replace these two lines with
         *     uint32_t pending_events = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
         * pdTRUE means: return the count of pending events and reset it to 0. */
        xSemaphoreTake( g_event_semaphore, portMAX_DELAY );
        uint32_t pending_events = 1;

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

    /* TODO 4: delete the semaphore creation. */
    g_event_semaphore = xSemaphoreCreateBinary();
    configASSERT( g_event_semaphore != NULL );

    /* TODO 5: pass &g_event_task_handle as the last argument instead of
     * NULL, so the ISR knows which task to notify. */
    BaseType_t result = xTaskCreate( event_task,
                                     "EVENT",
                                     TASK_STACK_WORDS,
                                     NULL,
                                     EVENT_TASK_PRIORITY,
                                     NULL );
    configASSERT( result == pdPASS );

    simulated_isr_start( pulse_counter_isr, pdMS_TO_TICKS( ISR_PERIOD_MS ) );

    log_line( "main: starting the scheduler (stop with Ctrl-C)" );
    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
