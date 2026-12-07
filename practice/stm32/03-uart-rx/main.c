/*
 * Project 03 - self-checks, then a tiny command shell over the serial port.
 * Given: do not change.
 */
#include <string.h>

#include "hwcheck.h"
#include "uart_rx.h"

#define TYPE_TIMEOUT_MS 30000u

/* ---------------- checks ---------------- */

static void check_registers(void)
{
    hw_section("receive interrupt: registers");
    uart_rx_irq_init();
    hw_check_true("USART3->CR1 RXNEIE is set", (USART3->CR1 & USART_CR1_RXNEIE_RXFNEIE) != 0u);
    hw_check_true("USART3->CR1 UE, TE, RE still set (not overwritten)",
                  (USART3->CR1 & (USART_CR1_UE | USART_CR1_TE | USART_CR1_RE))
                  == (USART_CR1_UE | USART_CR1_TE | USART_CR1_RE));
    hw_check_dec("NVIC: USART3 interrupt enabled", 1u, NVIC_GetEnableIRQ(USART3_IRQn));
}

static void check_ring(void)
{
    rx_buffer_t rb;
    uint8_t out = 0xAA;
    bool ok = true;
    uint32_t i;
    uint32_t round;

    hw_section("ring buffer (a local one, not the ISR's)");
    rb_init(&rb);
    hw_check_true("rb_get on an empty ring fails", !rb_get(&rb, &out));
    hw_check_u32("... and leaves *out alone", 0xAAu, out);
    for (i = 0; i < RX_SIZE - 1u; i++) {
        ok = ok && rb_put(&rb, (uint8_t)i);
    }
    hw_check_true("63 puts into 64 slots succeed", ok);
    hw_check_true("the 64th put fails (full)", !rb_put(&rb, 0xFF));
    ok = true;
    for (i = 0; i < RX_SIZE - 1u; i++) {
        ok = ok && rb_get(&rb, &out) && out == (uint8_t)i;
    }
    hw_check_true("63 gets return 0..62 in order", ok);
    ok = true;
    for (round = 0; round < 5u; round++) {
        for (i = 0; i < 40u; i++) {
            ok = ok && rb_put(&rb, (uint8_t)(round + i));
        }
        for (i = 0; i < 40u; i++) {
            ok = ok && rb_get(&rb, &out) && out == (uint8_t)(round + i);
        }
    }
    hw_check_true("5 rounds of 40 in, 40 out (the indices wrap)", ok);
}

/* Feed a string to the line editor; return the result of the last character. */
static line_result_t feed(line_t *line, const char *text)
{
    line_result_t result = LINE_IGNORED;

    while (*text != '\0') {
        result = line_add(line, *text);
        text++;
    }
    return result;
}

static void check_line(void)
{
    line_t line;
    uint32_t i;

    hw_section("line editor (0 ADDED, 1 ERASED, 2 IGNORED, 3 DONE)");
    line_init(&line);
    hw_check_dec("\"led on\" + '\\r' -> DONE", LINE_DONE, feed(&line, "led on\r"));
    hw_check_true("... text is \"led on\"", strcmp(line.text, "led on") == 0);
    line_clear(&line);
    hw_check_dec("the '\\n' of \"\\r\\n\" -> IGNORED (no empty second line)", LINE_IGNORED, line_add(&line, '\n'));
    hw_check_dec("\"x\" + '\\n' alone -> DONE", LINE_DONE, feed(&line, "x\n"));
    hw_check_true("... text is \"x\"", strcmp(line.text, "x") == 0);

    line_clear(&line);
    hw_check_dec("backspace on an empty line -> IGNORED", LINE_IGNORED, line_add(&line, '\b'));
    hw_check_dec("\"ledx\" then DEL (0x7F) -> ERASED", LINE_ERASED, feed(&line, "ledx\x7F"));
    hw_check_dec("then backspace (0x08) and \"d on\"", LINE_ADDED, feed(&line, "\bd on"));
    feed(&line, "\r");
    hw_check_true("... text is \"led on\"", strcmp(line.text, "led on") == 0);

    line_clear(&line);
    hw_check_dec("ESC (0x1B) -> IGNORED", LINE_IGNORED, line_add(&line, 0x1B));
    hw_check_dec("... and not stored (len still 0)", 0u, line.len);

    line_clear(&line);
    for (i = 0; i < 40u; i++) {
        (void)line_add(&line, (char)('a' + (i % 26u)));
    }
    hw_check_dec("40 characters typed: 32 kept", LINE_MAX, line.len);
    hw_check_true("... and overflow is set", line.overflow);
    hw_check_dec("Enter still ends the line", LINE_DONE, line_add(&line, '\r'));
    hw_check_true("... and the text is '\\0'-terminated at 32", line.text[LINE_MAX] == '\0');

    line_clear(&line);
    hw_check_dec("Enter twice: the second one is an empty line, DONE", LINE_DONE, feed(&line, "\r"));
    hw_check_true("... with empty text", line.text[0] == '\0');
}

/* Echo what the line editor did, so the user sees what they type. */
static void echo(line_result_t result, char c)
{
    switch (result) {
    case LINE_ADDED:
        uart_putc(c);
        break;
    case LINE_ERASED:
        uart_puts("\b \b");
        break;
    case LINE_DONE:
        uart_puts("\n");
        break;
    case LINE_IGNORED:
    default:
        break;
    }
}

/* Read a line from the user, with a timeout. True if one was entered. */
static bool read_line(line_t *line, uint32_t timeout_ms)
{
    uint32_t start = tick_ms();

    line_clear(line);
    while ((uint32_t)(tick_ms() - start) < timeout_ms) {
        int c = uart_getc();

        if (c >= 0) {
            line_result_t result = line_add(line, (char)c);

            echo(result, (char)c);
            if (result == LINE_DONE) {
                return true;
            }
        }
    }
    return false;
}

static void check_live(line_t *line)
{
    hw_section("live: typing through the interrupt and the ring buffer");
    uart_puts("  >>> type hello and press Enter (30 s): ");
    hw_check_true("a line arrived", read_line(line, TYPE_TIMEOUT_MS));
    hw_check_true("it is \"hello\"", strcmp(line->text, "hello") == 0);
    hw_check_dec("no bytes dropped or overrun", 0u, g_rx_dropped + g_rx_overruns);
}

/* ---------------- the shell ---------------- */

static void run_command(const char *cmd)
{
    if (strcmp(cmd, "help") == 0) {
        uart_puts("  help             this list\n"
                  "  led green on     (or off; or red)\n"
                  "  ticks            milliseconds since reset\n"
                  "  stats            bytes lost so far\n"
                  "  busy             block for 3 s: keep typing, then see what arrived\n");
    } else if (strcmp(cmd, "led green on") == 0) {
        led_set(LED_GREEN, true);
    } else if (strcmp(cmd, "led green off") == 0) {
        led_set(LED_GREEN, false);
    } else if (strcmp(cmd, "led red on") == 0) {
        led_set(LED_RED, true);
    } else if (strcmp(cmd, "led red off") == 0) {
        led_set(LED_RED, false);
    } else if (strcmp(cmd, "ticks") == 0) {
        uart_puts("  ");
        uart_put_u32(tick_ms());
        uart_puts(" ms\n");
    } else if (strcmp(cmd, "stats") == 0) {
        uart_puts("  dropped (ring full): ");
        uart_put_u32(g_rx_dropped);
        uart_puts("\n  overruns (ISR late): ");
        uart_put_u32(g_rx_overruns);
        uart_puts("\n");
    } else if (strcmp(cmd, "busy") == 0) {
        uart_puts("  busy for 3 s, type something...\n");
        tick_wait_ms(3000);
        uart_puts("  done. What you typed is in the ring and appears now:\n");
    } else if (cmd[0] != '\0') {
        uart_puts("  unknown command, try: help\n");
    }
}

int main(void)
{
    line_t line;

    uart_init();
    led_init();
    tick_init();
    uart_puts("\n\n######## Project 03 - UART receive interrupt\n");

    check_registers();
    check_ring();
    check_line();
    line_init(&line);
    check_live(&line);
    hw_summary();

    uart_puts("\nA tiny shell. Type help.\n");
    for (;;) {
        uart_puts("> ");
        while (!read_line(&line, 0xFFFFFFFFu)) {
        }
        if (line.overflow) {
            uart_puts("  line too long (max 32 characters)\n");
        } else {
            run_command(line.text);
        }
    }
}
