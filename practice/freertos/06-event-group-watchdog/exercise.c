/*
 * Exercise 06 - software watchdog with an event group  (STARTER)
 *
 *   worker 0 "SENSOR" (every 100 ms) --set bit 0--+
 *   worker 1 "COMMS"  (every 150 ms) --set bit 1--+--> [ event group ]
 *   worker 2 "LOGGER" (every 200 ms) --set bit 2--+          |
 *                                                            v
 *                                                   WATCHDOG task (yours)
 *
 * The workers are complete: each sets its "alive" bit once per cycle.
 * After HANG_AFTER_MS, worker WORKER_TO_HANG stops (simulated hang).
 *
 * Your job: the watchdog task. It must wait for ALL bits with a 500 ms
 * timeout, report healthy windows, and on a timeout name the missing
 * worker(s).
 *
 * Build and run:   make EX=06-event-group-watchdog run
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

#include "main_helpers.h"

#define WORKER_TASK_PRIORITY       ( tskIDLE_PRIORITY + 2 )
#define WATCHDOG_TASK_PRIORITY     ( tskIDLE_PRIORITY + 3 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define WATCHDOG_WINDOW_MS         500

/* Fault injection. Set WORKER_TO_HANG to -1 for no fault. */
#define WORKER_TO_HANG             1
#define HANG_AFTER_MS              3000

#define WORKER_COUNT               3
#define WORKER_0_BIT               ( ( EventBits_t ) ( 1UL << 0 ) )
#define WORKER_1_BIT               ( ( EventBits_t ) ( 1UL << 1 ) )
#define WORKER_2_BIT               ( ( EventBits_t ) ( 1UL << 2 ) )
#define ALL_WORKER_BITS            ( WORKER_0_BIT | WORKER_1_BIT | WORKER_2_BIT )

typedef struct
{
    int index;
    const char * name;
    EventBits_t alive_bit;
    uint32_t period_ms;
} worker_config_t;

static const worker_config_t g_worker_configs[ WORKER_COUNT ] =
{
    { 0, "SENSOR", WORKER_0_BIT, 100 },
    { 1, "COMMS",  WORKER_1_BIT, 150 },
    { 2, "LOGGER", WORKER_2_BIT, 200 },
};

static EventGroupHandle_t g_alive_events = NULL;

/* ---- Workers (complete) ---- */

static BaseType_t worker_should_hang( const worker_config_t * config,
                                      TickType_t start_tick )
{
    if( config->index != WORKER_TO_HANG )
    {
        return pdFALSE;
    }

    TickType_t now = xTaskGetTickCount();
    TickType_t running_for = now - start_tick;

    if( running_for >= pdMS_TO_TICKS( HANG_AFTER_MS ) )
    {
        return pdTRUE;
    }
    else
    {
        return pdFALSE;
    }
}

void worker_task( void * parameters )
{
    const worker_config_t * config = ( const worker_config_t * ) parameters;

    TickType_t start_tick = xTaskGetTickCount();

    for( ; ; )
    {
        if( worker_should_hang( config, start_tick ) == pdTRUE )
        {
            log_line( "%s: simulating a hang (stuck waiting for a peripheral)",
                      config->name );

            for( ; ; )
            {
                vTaskDelay( portMAX_DELAY );
            }
        }

        xEventGroupSetBits( g_alive_events, config->alive_bit );

        vTaskDelay( pdMS_TO_TICKS( config->period_ms ) );
    }
}

/* ---- Watchdog (your turn) ---- */

static void report_missing_workers( EventBits_t alive_bits )
{
    /* TODO 3: loop over g_worker_configs with an index from 0 to
     *         WORKER_COUNT - 1. For each worker whose alive_bit is NOT set
     *         in alive_bits, log its index, name and bit. */
    ( void ) alive_bits;   /* placeholder: delete when TODO 3 is done */
}

void watchdog_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        /* TODO 1: call xEventGroupWaitBits( g_alive_events,
         *                                   ALL_WORKER_BITS,
         *                                   pdTRUE,     clear on exit
         *                                   pdTRUE,     wait for ALL bits
         *                                   pdMS_TO_TICKS( WATCHDOG_WINDOW_MS ) );
         *         Keep the returned EventBits_t and mask it with
         *         ALL_WORKER_BITS. Also measure how long the call took
         *         (xTaskGetTickCount() before and after). */

        /* TODO 2: if all bits are set: log "all workers alive after N ms"
         *         (this is where a real system kicks the hardware watchdog).
         *         Otherwise: log "TIMEOUT", call report_missing_workers(),
         *         and clear the bits with xEventGroupClearBits(), because
         *         the kernel does NOT clear them when the wait times out. */

        /* Placeholders: delete when TODO 1-2 are done. */
        report_missing_workers( ALL_WORKER_BITS );
        vTaskDelay( pdMS_TO_TICKS( WATCHDOG_WINDOW_MS ) );
    }
}

int main( void )
{
    helpers_init();

    g_alive_events = xEventGroupCreate();
    configASSERT( g_alive_events != NULL );

    for( int index = 0; index < WORKER_COUNT; index++ )
    {
        const worker_config_t * config = &g_worker_configs[ index ];

        BaseType_t worker_result = xTaskCreate( worker_task,
                                                config->name,
                                                TASK_STACK_WORDS,
                                                ( void * ) config,
                                                WORKER_TASK_PRIORITY,
                                                NULL );
        configASSERT( worker_result == pdPASS );
    }

    BaseType_t result = xTaskCreate( watchdog_task,
                                     "WDOG",
                                     TASK_STACK_WORDS,
                                     NULL,
                                     WATCHDOG_TASK_PRIORITY,
                                     NULL );
    configASSERT( result == pdPASS );

    log_line( "main: window %d ms, worker %d hangs after %d ms. Stop with Ctrl-C.",
              WATCHDOG_WINDOW_MS, WORKER_TO_HANG, HANG_AFTER_MS );

    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
