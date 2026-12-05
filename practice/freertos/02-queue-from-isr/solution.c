/*
 * Exercise 02 - queue from an ISR  (MODEL SOLUTION)
 *
 *   "ADC conversion complete" ISR, every 50 ms
 *        |  xQueueSendFromISR()  (never blocks; drops the sample if full)
 *        v
 *   [ queue, 5 samples deep ]
 *        |  xQueueReceive()      (blocks until a sample arrives)
 *        v
 *   processing task: prints each sample, sometimes does a slow 400 ms job
 *
 * During the slow job the queue fills up (5 x 50 ms = 250 ms of room) and
 * the ISR has to drop samples. The ISR counts the drops, and the task sees
 * a gap in the sequence numbers.
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "main_helpers.h"

#define PROCESSING_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_WORDS            ( configMINIMAL_STACK_SIZE * 2 )

#define ADC_PERIOD_MS               50   /* one sample every 50 ms */
#define ADC_QUEUE_LENGTH            5    /* room for 5 samples */
#define SLOW_JOB_EVERY_N_SAMPLES    20   /* about once a second */
#define SLOW_JOB_MS                 400  /* longer than 5 x 50 ms */

/* One queue item. The queue stores a COPY of the whole struct, so the ISR
 * can reuse its local variable right after sending. */
typedef struct
{
    uint32_t sequence_number;   /* 0, 1, 2 ... so lost samples show as gaps */
    uint16_t value;             /* the "ADC reading", 0..4000 */
    TickType_t tick_taken;      /* when the ISR ran */
} adc_sample_t;

static QueueHandle_t g_adc_queue = NULL;

/* Used only inside the ISR. */
static uint32_t g_next_sequence_number = 0;

/* Written by the ISR, read by the task. volatile: see main_helpers.c.
 * A 32-bit aligned read or write is a single instruction on a Cortex-M
 * (and on x86-64), so the task can never see a half-updated value. */
static volatile uint32_t g_dropped_samples = 0;

/* Pretend ADC: a sawtooth 0, 100, 200 ... 4000, 0, 100 ... */
static uint16_t fake_adc_read( uint32_t sequence_number )
{
    uint32_t step = sequence_number % 41;
    uint32_t value = step * 100;

    return ( uint16_t ) value;
}

/* ------------------------------------------------------------------------ */
/* The "ISR". Called from the tick interrupt every ADC_PERIOD_MS.            */
/* Rules: no blocking, only ...FromISR() functions, no printing.             */
/* ------------------------------------------------------------------------ */
void adc_conversion_complete_isr( void )
{
    /* Step 1: build the sample (on a real MCU: read the ADC data register). */
    adc_sample_t sample;

    sample.sequence_number = g_next_sequence_number;
    sample.value = fake_adc_read( g_next_sequence_number );
    sample.tick_taken = xTaskGetTickCountFromISR();

    g_next_sequence_number = g_next_sequence_number + 1;

    /* Step 2: hand it to the task.
     * higher_priority_task_woken MUST start as pdFALSE. xQueueSendFromISR()
     * sets it to pdTRUE if sending woke a task whose priority is higher than
     * the task this interrupt interrupted. It never sets it back to pdFALSE. */
    BaseType_t higher_priority_task_woken = pdFALSE;

    BaseType_t send_result = xQueueSendFromISR( g_adc_queue,
                                                &sample,
                                                &higher_priority_task_woken );

    /* Step 3: the full-queue case. An ISR cannot wait for room, so the
     * sample is simply not stored. All we can do is count it. */
    if( send_result == errQUEUE_FULL )
    {
        g_dropped_samples = g_dropped_samples + 1;
    }

    /* Step 4: request a context switch if needed.
     * On a Cortex-M this line would be:
     *     portYIELD_FROM_ISR( higher_priority_task_woken );
     * In the simulator, the tick handler does the switch for us right after
     * this function returns; this call only counts the request. */
    simulated_yield_from_isr( higher_priority_task_woken );
}

/* ------------------------------------------------------------------------ */
/* The processing task                                                       */
/* ------------------------------------------------------------------------ */
void adc_processing_task( void * parameters )
{
    ( void ) parameters;

    uint32_t expected_sequence_number = 0;
    uint32_t samples_processed = 0;

    for( ; ; )
    {
        adc_sample_t sample;

        /* Block (use no CPU at all) until the ISR sends a sample. */
        BaseType_t receive_result = xQueueReceive( g_adc_queue,
                                                   &sample,
                                                   portMAX_DELAY );

        if( receive_result != pdPASS )
        {
            /* Cannot happen with portMAX_DELAY (and INCLUDE_vTaskSuspend = 1),
             * but checking costs nothing. */
            continue;
        }

        /* Did we miss any samples? */
        if( sample.sequence_number != expected_sequence_number )
        {
            uint32_t missing = sample.sequence_number - expected_sequence_number;
            uint32_t drops_counted_by_isr = g_dropped_samples;

            log_line( "PROC: GAP before #%lu: %lu sample(s) lost "
                      "(ISR drop counter total = %lu)",
                      ( unsigned long ) sample.sequence_number,
                      ( unsigned long ) missing,
                      ( unsigned long ) drops_counted_by_isr );
        }

        expected_sequence_number = sample.sequence_number + 1;

        /* How long did the sample wait in the queue? */
        TickType_t now = xTaskGetTickCount();
        TickType_t waited_ticks = now - sample.tick_taken;
        UBaseType_t still_queued = uxQueueMessagesWaiting( g_adc_queue );

        log_line( "PROC: sample #%3lu value %4u  waited %3lu ms  "
                  "(%lu more in queue)",
                  ( unsigned long ) sample.sequence_number,
                  ( unsigned int ) sample.value,
                  ( unsigned long ) waited_ticks,
                  ( unsigned long ) still_queued );

        samples_processed = samples_processed + 1;

        /* Now and then, a slow job (for example writing a page of flash).
         * The ISR keeps running meanwhile and fills the queue. */
        if( ( samples_processed % SLOW_JOB_EVERY_N_SAMPLES ) == 0 )
        {
            log_line( "PROC: slow job for %d ms (ISR yield requests so far: %lu)",
                      SLOW_JOB_MS,
                      ( unsigned long ) simulated_yield_request_count() );

            busy_wait_ticks( pdMS_TO_TICKS( SLOW_JOB_MS ) );
        }
    }
}

int main( void )
{
    helpers_init();

    /* The queue holds ADC_QUEUE_LENGTH items of sizeof(adc_sample_t) bytes.
     * It must exist BEFORE the ISR can run. */
    g_adc_queue = xQueueCreate( ADC_QUEUE_LENGTH, sizeof( adc_sample_t ) );
    configASSERT( g_adc_queue != NULL );

    BaseType_t result = xTaskCreate( adc_processing_task,
                                     "PROC",
                                     TASK_STACK_WORDS,
                                     NULL,
                                     PROCESSING_TASK_PRIORITY,
                                     NULL );
    configASSERT( result == pdPASS );

    /* "Enable the interrupt": from now on the tick interrupt calls our
     * ISR every ADC_PERIOD_MS. */
    simulated_isr_start( adc_conversion_complete_isr,
                         pdMS_TO_TICKS( ADC_PERIOD_MS ) );

    log_line( "main: starting the scheduler (stop with Ctrl-C)" );
    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
