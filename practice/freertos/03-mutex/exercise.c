/*
 * Exercise 03 - sharing a "UART" with a mutex  (STARTER)
 *
 *   STATUS task (priority 1) --+
 *                              +--> uart_send_string() --> one character
 *   ALARM  task (priority 3) --+    per millisecond (about 9600 baud)
 *
 * Step 1: build and run this file AS IT IS. There is no lock, so the ALARM
 *         text lands in the middle of STATUS lines. Look at the mess.
 * Step 2: fill in the TODOs to protect the UART with a mutex. Run again.
 *
 * Build and run:   make EX=03-mutex run
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "main_helpers.h"

#define STATUS_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )
#define ALARM_TASK_PRIORITY        ( tskIDLE_PRIORITY + 3 )
#define TASK_STACK_WORDS           ( configMINIMAL_STACK_SIZE * 2 )

#define STATUS_PERIOD_MS           100
#define ALARM_PERIOD_MS            75
#define UART_CHARACTER_TICKS       1

/* TODO 1: declare the mutex handle here:
 *     static SemaphoreHandle_t g_uart_mutex = NULL;          */

/* ---- The pretend UART driver ---- */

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

static void uart_lock( void )
{
    /* TODO 2: take the mutex, waiting as long as needed:
     *     xSemaphoreTake( g_uart_mutex, portMAX_DELAY );          */
}

static void uart_unlock( void )
{
    /* TODO 3: give the mutex back:
     *     xSemaphoreGive( g_uart_mutex );                         */
}

/* ---- Tasks ---- */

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

        /* TODO 5 (after the mutex works): while still holding the lock,
         * read our own priority with uxTaskPriorityGet( NULL ). If it is
         * not STATUS_TASK_PRIORITY, send a short note such as
         * "  ^ sent at priority 3 (inherited)\n". */

        uart_unlock();

        vTaskDelay( pdMS_TO_TICKS( STATUS_PERIOD_MS ) );
    }
}

void alarm_task( void * parameters )
{
    ( void ) parameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( ALARM_PERIOD_MS ) );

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

int main( void )
{
    helpers_init();

    /* TODO 4: create the mutex BEFORE the tasks that use it:
     *     g_uart_mutex = xSemaphoreCreateMutex();
     *     configASSERT( g_uart_mutex != NULL );                   */

    BaseType_t result = pdFAIL;

    result = xTaskCreate( status_task, "STATUS", TASK_STACK_WORDS,
                          NULL, STATUS_TASK_PRIORITY, NULL );
    configASSERT( result == pdPASS );

    result = xTaskCreate( alarm_task, "ALARM", TASK_STACK_WORDS,
                          NULL, ALARM_TASK_PRIORITY, NULL );
    configASSERT( result == pdPASS );

    log_line( "main: starting the scheduler (stop with Ctrl-C)" );

    vTaskStartScheduler();

    log_line( "main: the scheduler stopped - this should never happen" );
    return 1;
}
