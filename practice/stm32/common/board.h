/*
 * board.h - the STM32H735G-DK as this track uses it. Given.
 *
 * Pins come from ST's board support package (stm32h735g_discovery.h) and
 * the board's user manual, UM2679:
 *
 *   LED1 green   PC3   on when the pin is LOW  (active low)
 *   LED2 red     PC2   on when the pin is LOW
 *   USER button  PC13  reads 1 while pressed (pull-down)
 *   USART3 TX    PD8   AF7  \  to the ST-LINK: the USB serial port
 *   USART3 RX    PD9   AF7  /  /dev/ttyACM0 on the laptop
 *
 * Clocks: 64 MHz HSI for everything (see system.c).
 *
 * The functions below live in the common .c files. Early projects write their own
 * versions of some of them (project 01: leds and tick; 02: button), and
 * from then on use these.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32h7xx.h"

#define SYSCLK_HZ   64000000u   /* CPU clock */
#define PCLK1_HZ    64000000u   /* APB1: USART3, TIM2 */

#define LED_GREEN_PIN   3u      /* PC3 */
#define LED_RED_PIN     2u      /* PC2 */
#define BUTTON_PIN      13u     /* PC13 */

typedef enum {
    LED_GREEN,
    LED_RED
} led_t;

/* ---- leds.c: LEDs (project 01 writes these) ---- */
void led_init(void);
void led_set(led_t led, bool on);
void led_toggle(led_t led);

/* ---- tick.c: 1 ms SysTick counter (project 01 writes these) ---- */
void tick_init(void);
uint32_t tick_ms(void);             /* ms since tick_init(); wraps after 49.7 days */
void tick_wait_ms(uint32_t ms);     /* busy wait, for given code only */

/* ---- button.c: raw USER button (project 02 writes these) ---- */
void button_init(void);
bool button_raw(void);              /* true while pressed, not debounced */

/* ---- uart.c: USART3 to the ST-LINK serial port, 115200 8N1. Given. ---- */
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *text);   /* "\n" is sent as "\r\n" */
void uart_put_u32(uint32_t value);  /* decimal */
void uart_put_hex32(uint32_t value);/* 0x0000ABCD */
int uart_try_getc(void);            /* the received character, or -1 if none (polling) */

#endif /* BOARD_H */
