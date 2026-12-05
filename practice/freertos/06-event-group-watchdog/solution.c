/*
 * Exercise 06 - software watchdog with an event group  (MODEL SOLUTION)
 *
 *   worker 0 "SENSOR" (every 100 ms) --set bit 0--+
 *   worker 1 "COMMS"  (every 150 ms) --set bit 1--+--> [ event group ]
 *   worker 2 "LOGGER" (every 200 ms) --set bit 2--+          |
 *                                                            | xEventGroupWaitBits(
 *                                                            |   all 3 bits, clear on exit,
 *                                                            |   wait for ALL, 500 ms timeout)
 *                                                            v
 *                                                   WATCHDOG task
 *                         all bits within 500 ms -> healthy (would kick the hardware watchdog)
 *                         timeout                 -> report which worker is missing
 *
 * After HANG_AFTER_MS, worker WORKER_TO_HANG stops checking in, as if it
 * were stuck waiting for a peripheral that never answers.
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

/* Fault injection: which worker hangs, and when. Set WORKER_TO_HANG to -1
 * to run without a fault. */
#define WORKER_TO_HANG             1
#define HANG_AFTER_MS              3000

/* One bit per worker. With 32-bit ticks an event group has 24 usable bits
 * (0..23); the top 8 are used by the kernel itself. */
#define WORKER_COUNT               3
#define WORKER_0_BIT               ( ( EventBits_t ) ( 1UL << 0 ) )
#define WORKER_1_BIT               ( ( EventBits_t ) ( 1UL << 1 ) )
#define WORKER_2_BIT               ( ( EventBits_t ) ( 1UL << 2 ) )
#define ALL_WORKER_BITS            ( WORKER_0_BIT | WORKER_1_BIT | WORKER_2_BIT )

/* Everything a worker needs to know about itself. One struct per worker is
 * passed to the task as its parameter, so all three workers can share one
 * task function. */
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

/* ------------------------------------------------------------------------ */
/* Workers                                                                   */
/* ------------------------------------------------------------------------ */

/* Decide whether this worker should simulate a hang now. */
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
    /* Get our own settings back from the void* parameter. */
    const worker_config_t * config = ( const worker_config_t * ) parameters;

    TickType_t start_tick = xTaskGetTickCount();

    for( ; ; )
    {
        /* ... the worker's real job would be here ... */

        if( worker_should_hang( config, start_tick ) == pdTRUE )
        {
            log_line( "%s: simulating a hang (stuck waiting for a peripheral)",
                      config->name );

            /* Stuck forever: blocked, never sets its bit again. */
            for( ; ; )
            {
                vTaskDelay( portMAX_DELAY );
            }
        }

        /* "I finished one cycle and I am alive." */
        xEventGroupSetBits( g_alive_events, config->alive_bit );

        vTaskDelay( pdMS_TO_TICKS( config->period_ms ) );
    }
}

/* ------------------------------------------------------------------------ */
/* Watchdog                                                                  */
/* ------------------------------------------------------------------------ */

static void report_missing_workers( EventBits_t alive_bits )
{
    for( int index = 0; index < WORKER_COUNT; index++ )
    {
        const worker_config_t * config = &g_worker_configs[ index ];
        EventBits_t this_bit_set = alive_bits & config->alive_bit;

        if( this_bit_set == 0 )
        {
            log_line( "WDOG:   missing: worker %d %s (bit 0x%02lx)",
                      config->index, config->name,
                      ( unsigned long ) config->alive_bit );
        }
    }
}

void watchdog_task( void * parameters )
{
    ( void ) parameters;

    uint32_t healthy_windows = 0;

    for( ; ; )
    {
        TickType_t wait_start = xTaskGetTickCount();

        /* Wait until ALL worker bits are set, or the window runs out.
         *   pdTRUE (clear on exit): if all bits came, clear them before
         *                           returning, so the next window starts
         *                           fresh. NOTE: on a TIMEOUT the kernel
         *                           does NOT clear them.
         *   pdTRUE (wait for all):  AND, not OR.
         * Returns the event group bits as they were when the call ended. */
        EventBits_t bits_at_return = xEventGroupWaitBits( g_alive_events,
                                                          ALL_WORKER_BITS,
                                                          pdTRUE,
                                                          pdTRUE,
                                                          pdMS_TO_TICKS( WATCHDOG_WINDOW_MS ) );

        TickType_t waited_ticks = xTaskGetTickCount() - wait_start;
        EventBits_t alive_bits = bits_at_return & ALL_WORKER_BITS;

        if( alive_bits == ALL_WORKER_BITS )
        {
            healthy_windows = healthy_windows + 1;

            /* On real hardware: kick (refresh) the hardware watchdog here,
             * and ONLY here. */
            log_line( "WDOG: all %d workers alive after %lu ms (healthy windows: %lu)",
                      WORKER_COUNT, ( unsigned long ) waited_ticks,
                      ( unsigned long ) healthy_windows );
        }
        else
        {
            log_line( "WDOG: TIMEOUT after %lu ms, bits seen 0x%02lx of 0x%02lx",
                      ( unsigned long ) waited_ticks,
                      ( unsigned long ) alive_bits,
                      ( unsigned long ) ALL_WORKER_BITS );

            report_missing_workers( alive_bits );

            /* The bits that DID arrive are still set (no clear on timeout).
             * Clear them by hand so the next window starts fresh. */
            xEventGroupClearBits( g_alive_events, ALL_WORKER_BITS );

            /* On real hardware: stop kicking the hardware watchdog (the MCU
             * resets), or log the fault and restart the stuck task. */
        }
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

        /* The struct is const and lives for the whole program, so passing
         * its address is safe. (Never pass the address of a local variable
         * of main() or of a loop: it may be gone when the task reads it.)
         * The cast removes "const" only because xTaskCreate() takes a
         * plain void*. The task treats it as const again. */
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
