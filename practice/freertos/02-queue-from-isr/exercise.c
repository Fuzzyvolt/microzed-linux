/*
 * Exercise 02 - queue from an ISR  (STARTER)
 *
 *   "ADC conversion complete" ISR, every 50 ms
 *        |  xQueueSendFromISR()
 *        v
 *   [ queue, 5 samples deep ]
 *        |  xQueueReceive()
 *        v
 *   processing task: prints each sample, sometimes does a slow 400 ms job
 *
 * This file compiles and runs as it is, but nothing is sent or received yet.
 * Fill in the TODOs in order (main first, then the ISR, then the task).
 * Build and run:   make EX=02-queue-from-isr run
 *
 * Stuck? Hints for each TODO: practice/visual/queue-from-isr.html, "Your turn".
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "main_helpers.h"

#define PROCESSING_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS            ( configMINIMAL_STACK_SIZE * 2 )

#define ADC_PERIOD_MS               50
#define ADC_QUEUE_LENGTH            5
#define SLOW_JOB_EVERY_N_SAMPLES    20
#define SLOW_JOB_MS                 400

typedef struct
{
    uint32_t sequence_number;
    uint16_t value;
    TickType_t tick_taken;
} adc_sample_t;

static QueueHandle_t g_adc_queue = NULL;
static uint32_t g_next_sequence_number = 0;      /* ISR only */
static volatile uint32_t g_dropped_samples = 0;  /* ISR writes, task reads */

/* Pretend ADC: a sawtooth 0, 100, 200 ... 4000, 0, 100 ... */
static uint16_t fake_adc_read( uint32_t sequence_number )
{
    uint32_t step = sequence_number % 41;
    uint32_t value = step * 100;

    return ( uint16_t ) value;
}

/* The "ISR". Called from the tick interrupt every ADC_PERIOD_MS.
 * Rules: no blocking, only ...FromISR() functions, no log_line(). */
void adc_conversion_complete_isr( void )
{
    adc_sample_t sample;

    sample.sequence_number = g_next_sequence_number;
    sample.value = fake_adc_read( g_next_sequence_number );
    sample.tick_taken = xTaskGetTickCountFromISR();

    g_next_sequence_number = g_next_sequence_number + 1;

    /* TODO 2: send the sample to the queue. You are in an ISR: which
     *         version of the send function, and what is its third argument? */

    /* TODO 3: the queue may be full. Count what you lose. */

    /* TODO 4: end the ISR by asking for a task switch if one is needed
     *         (simulated_yield_from_isr here; README.md explains the
     *         difference from a Cortex-M). */

    ( void ) sample;   /* placeholder: delete when TODO 2 uses `sample` */
}

void adc_processing_task( void * parameters )
{
    ( void ) parameters;

    uint32_t expected_sequence_number = 0;
    uint32_t samples_processed = 0;

    for( ; ; )
    {
        /* TODO 5: sleep until a sample arrives, and check that you got one. */

        /* TODO 6: notice lost samples: log how many are missing and the
         *         ISR's drop counter (the GAP line in README.md). */

        /* TODO 7: log the sample, how long it waited in the queue, and how
         *         many more are waiting. */

        /* TODO 8: every SLOW_JOB_EVERY_N_SAMPLES samples, do a slow job that
         *         keeps the CPU for SLOW_JOB_MS, and log it. */

        /* Placeholders: delete when you write TODO 5-8. */
        ( void ) expected_sequence_number;
        ( void ) samples_processed;
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    }
}

int main( void )
{
    helpers_init();

    /* TODO 1: create the queue: ADC_QUEUE_LENGTH samples. Check the result.
     *         Why must it exist before the ISR starts? */

    BaseType_t result = xTaskCreate( adc_processing_task,
                                     "PROC",
                                     TASK_STACK_WORDS,
                                     NULL,
                                     PROCESSING_TASK_PRIORITY,
                                     NULL );
    configASSERT( result == pdPASS );

    simulated_isr_start( adc_conversion_complete_isr,
                         pdMS_TO_TICKS( ADC_PERIOD_MS ) );

    log_line( "main: starting the scheduler (stop with Ctrl-C)" );
    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
