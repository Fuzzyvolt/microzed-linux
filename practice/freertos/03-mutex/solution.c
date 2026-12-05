/*
 * Exercise 03 - sharing a "UART" with a mutex  (MODEL SOLUTION)
 *
 *   STATUS task (priority 1) --+
 *                              +--> uart_send_string() --> one character
 *   ALARM  task (priority 3) --+    per millisecond (about 9600 baud)
 *
 * Without a lock, ALARM interrupts STATUS in the middle of a line and the
 * two texts get mixed. With a mutex, ALARM waits until STATUS has sent its
 * whole line, and STATUS temporarily inherits ALARM's priority while it
 * finishes.
 *
 * Experiments (change the two settings below, rebuild, compare):
 *   UART_LOCK_TYPE = LOCK_NONE              garbled lines
 *   UART_LOCK_TYPE = LOCK_MUTEX             clean lines, short waits
 *   UART_LOCK_TYPE = LOCK_BINARY_SEMAPHORE  clean lines, BUT ...
 *   START_MEDIUM_HOG = 1                    ... add a CPU hog at priority 2
 *                                           and compare the ALARM waits
 *                                           for MUTEX vs BINARY_SEMAPHORE.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "main_helpers.h"

/* ---- Settings for the experiments ---- */
#define LOCK_NONE                  0
#define LOCK_MUTEX                 1
#define LOCK_BINARY_SEMAPHORE      2

#define UART_LOCK_TYPE             LOCK_MUTEX
#define START_MEDIUM_HOG           0

/* ---- Tasks ---- */
#define STATUS_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )
#define HOG_TASK_PRIORITY          ( tskIDLE_PRIORITY + 2 )
#define ALARM_TASK_PRIORITY        ( tskIDLE_PRIORITY + 3 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define STATUS_PERIOD_MS           100
#define ALARM_PERIOD_MS            75
#define HOG_SLEEP_MS               150
#define HOG_WORK_MS                200

/* Time to send one character. 9600 baud with 8N1 framing is 10 bits per
 * character = about 1.04 ms, so "1 tick per character" is close. */
#define UART_CHARACTER_TICKS       1

/* The lock that protects the UART (a mutex, a binary semaphore, or
 * nothing, depending on UART_LOCK_TYPE). */
static SemaphoreHandle_t g_uart_lock = NULL;

/* ------------------------------------------------------------------------ */
/* The pretend UART driver                                                   */
/* ------------------------------------------------------------------------ */

/* Send one character, then wait until it has "left the shift register".
 * The task keeps the CPU while waiting (like a polling UART driver), so a
 * higher-priority task can preempt it between two characters. */
static void uart_send_char( char character )
{
    write_raw_bytes( &character, 1 );
    busy_wait_ticks( UART_CHARACTER_TICKS );
}

static void uart_send_string( const char * text )
{
    size_t length = strlen( text );

    for( size_t index = 0; index < length; index++ )
    {
        uart_send_char( text[ index ] );
    }
}

/* Take the UART for a whole message. */
static void uart_lock( void )
{
    if( UART_LOCK_TYPE == LOCK_NONE )
    {
        /* No protection at all: this is the bug we want to see. */
    }
    else
    {
        /* Mutex and binary semaphore are taken the same way. */
        xSemaphoreTake( g_uart_lock, portMAX_DELAY );
    }
}

static void uart_unlock( void )
{
    if( UART_LOCK_TYPE == LOCK_NONE )
    {
        /* Nothing to release. */
    }
    else
    {
        xSemaphoreGive( g_uart_lock );
    }
}

/* ------------------------------------------------------------------------ */
/* Tasks                                                                     */
/* ------------------------------------------------------------------------ */

/* Low priority: a long status line every 100 ms. */
void status_task( void * parameters )
{
    ( void ) parameters;

    uint32_t cycle = 0;

    for( ; ; )
    {
        cycle = cycle + 1;

        char line[ 96 ];
        snprintf( line, sizeof( line ),
                  "status #%lu: temp=23.5C pressure=101.3kPa humidity=45%%\n",
                  ( unsigned long ) cycle );

        uart_lock();

        uart_send_string( line );

        /* Still holding the lock: what is our priority right now?
         * If ALARM is waiting for the mutex, the kernel has raised us to
         * ALARM's priority (priority inheritance). */
        UBaseType_t priority_now = uxTaskPriorityGet( NULL );

        if( priority_now != STATUS_TASK_PRIORITY )
        {
            /* Keep the note short: ALARM is waiting for us! */
            char note[ 48 ];
            snprintf( note, sizeof( note ),
                      "  ^ sent at priority %lu (inherited)\n",
                      ( unsigned long ) priority_now );
            uart_send_string( note );
        }

        uart_unlock();

        vTaskDelay( pdMS_TO_TICKS( STATUS_PERIOD_MS ) );
    }
}

/* High priority: a short, urgent line every 75 ms. */
void alarm_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( ALARM_PERIOD_MS ) );

        /* Measure how long we had to wait for the UART. */
        TickType_t tick_before_lock = xTaskGetTickCount();
        uart_lock();
        TickType_t tick_after_lock = xTaskGetTickCount();
        TickType_t waited_ticks = tick_after_lock - tick_before_lock;

        char line[ 64 ];
        snprintf( line, sizeof( line ),
                  "ALARM! door open (waited %lu ms for the UART)\n",
                  ( unsigned long ) waited_ticks );

        uart_send_string( line );

        uart_unlock();
    }
}

/* Medium priority: does not use the UART at all, just eats CPU time.
 * Only started when START_MEDIUM_HOG is 1. */
void medium_hog_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( HOG_SLEEP_MS ) );
        busy_wait_ticks( pdMS_TO_TICKS( HOG_WORK_MS ) );
    }
}

/* ------------------------------------------------------------------------ */

static void create_uart_lock( void )
{
    if( UART_LOCK_TYPE == LOCK_MUTEX )
    {
        /* A mutex starts "available" and has an owner while taken. */
        g_uart_lock = xSemaphoreCreateMutex();
        configASSERT( g_uart_lock != NULL );
    }
    else if( UART_LOCK_TYPE == LOCK_BINARY_SEMAPHORE )
    {
        /* A binary semaphore starts EMPTY, so give it once to make it
         * "available". It has no owner and no priority inheritance. */
        g_uart_lock = xSemaphoreCreateBinary();
        configASSERT( g_uart_lock != NULL );
        xSemaphoreGive( g_uart_lock );
    }
    else
    {
        g_uart_lock = NULL;
    }
}

static void create_task( TaskFunction_t function, const char * name, UBaseType_t priority )
{
    BaseType_t result = xTaskCreate( function, name, TASK_STACK_WORDS,
                                     NULL, priority, NULL );

    configASSERT( result == pdPASS );
}

int main( void )
{
    helpers_init();

    create_uart_lock();

    create_task( status_task, "STATUS", STATUS_TASK_PRIORITY );
    create_task( alarm_task, "ALARM", ALARM_TASK_PRIORITY );

    if( START_MEDIUM_HOG == 1 )
    {
        create_task( medium_hog_task, "HOG", HOG_TASK_PRIORITY );
    }

    log_line( "main: lock type %d, medium hog %d. Stop with Ctrl-C.",
              UART_LOCK_TYPE, START_MEDIUM_HOG );

    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
