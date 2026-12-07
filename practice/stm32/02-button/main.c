/*
 * Project 02 - self-checks, then LED modes driven by the button.
 * Given: do not change.
 */
#include "button.h"
#include "hwcheck.h"

#define WAIT_FOR_USER_MS 10000u

static const char *mode_name(led_mode_t mode)
{
    switch (mode) {
    case MODE_OFF:       return "OFF";
    case MODE_SLOW:      return "SLOW";
    case MODE_FAST:      return "FAST";
    case MODE_ALTERNATE: return "ALTERNATE";
    default:             return "(not a mode)";
    }
}

static void check_pin(void)
{
    hw_section("button pin PC13");
    button_init();
    hw_check_u32("MODER pin 13 = 00 (input)", 0u, (GPIOC->MODER >> 26) & 3u);
    hw_check_u32("PUPDR pin 13 = 10 (pull-down)", 2u, (GPIOC->PUPDR >> 26) & 3u);
    hw_check_u32("the LED pins are still outputs (MODER pins 2, 3 = 01 01)", 0x5u,
                 (GPIOC->MODER >> 4) & 0xFu);
    hw_check_true("button_raw() is false (don't hold the button during reset)", !button_raw());
}

static void expect_stable(debounce_t *db, uint32_t now, bool raw, bool expected, const char *what)
{
    hw_check_true(what, debounce_update(db, raw, now) == expected);
}

static void check_debounce(void)
{
    debounce_t db;

    hw_section("debounce (exact times, no real button)");
    debounce_init(&db, false, 0);
    expect_stable(&db, 100, true, false, "t=100 pressed: not yet");
    expect_stable(&db, 105, false, false, "t=105 bounce back to 0");
    expect_stable(&db, 107, true, false, "t=107 pressed again: the wait restarts");
    expect_stable(&db, 126, true, false, "t=126: 19 ms held, not yet");
    expect_stable(&db, 127, true, true, "t=127: 20 ms held -> pressed");
    expect_stable(&db, 500, false, true, "t=500 released: not yet");
    expect_stable(&db, 520, false, false, "t=520: 20 ms released -> released");

    debounce_init(&db, false, 0xFFFFFFF0u);
    expect_stable(&db, 0xFFFFFFF5u, true, false, "across the wrap: pressed 11 ms before it");
    expect_stable(&db, 0x00000008u, true, false, "19 ms later, after the wrap: not yet");
    expect_stable(&db, 0x00000009u, true, true, "20 ms later: pressed");
}

static void expect_event(press_t *p, uint32_t now, bool pressed, press_event_t expected, const char *what)
{
    hw_check_dec(what, (uint32_t)expected, (uint32_t)press_update(p, pressed, now));
}

static void check_press(void)
{
    press_t p;

    hw_section("short and long presses (0 = NONE, 1 = SHORT, 2 = LONG)");
    press_init(&p);
    expect_event(&p, 900, false, PRESS_NONE, "t=900 not pressed: NONE");
    expect_event(&p, 1000, true, PRESS_NONE, "t=1000 pressed: NONE (we don't know yet)");
    expect_event(&p, 1500, true, PRESS_NONE, "t=1500 held 500 ms: NONE");
    expect_event(&p, 1600, false, PRESS_SHORT, "t=1600 released after 600 ms: SHORT");
    expect_event(&p, 1700, false, PRESS_NONE, "t=1700 still released: NONE (only once)");
    expect_event(&p, 2000, true, PRESS_NONE, "t=2000 pressed again: NONE");
    expect_event(&p, 2799, true, PRESS_NONE, "t=2799 held 799 ms: NONE");
    expect_event(&p, 2800, true, PRESS_LONG, "t=2800 held 800 ms: LONG, while still held");
    expect_event(&p, 3500, true, PRESS_NONE, "t=3500 still held: NONE (LONG only once)");
    expect_event(&p, 3600, false, PRESS_NONE, "t=3600 released after a LONG: NONE, not SHORT");
}

static void check_modes(void)
{
    hw_section("mode_next (0 OFF, 1 SLOW, 2 FAST, 3 ALTERNATE)");
    hw_check_dec("OFF + SHORT -> SLOW", MODE_SLOW, mode_next(MODE_OFF, PRESS_SHORT));
    hw_check_dec("SLOW + SHORT -> FAST", MODE_FAST, mode_next(MODE_SLOW, PRESS_SHORT));
    hw_check_dec("FAST + SHORT -> ALTERNATE", MODE_ALTERNATE, mode_next(MODE_FAST, PRESS_SHORT));
    hw_check_dec("ALTERNATE + SHORT -> OFF", MODE_OFF, mode_next(MODE_ALTERNATE, PRESS_SHORT));
    hw_check_dec("FAST + LONG -> OFF", MODE_OFF, mode_next(MODE_FAST, PRESS_LONG));
    hw_check_dec("OFF + LONG -> OFF", MODE_OFF, mode_next(MODE_OFF, PRESS_LONG));
    hw_check_dec("SLOW + NONE -> SLOW", MODE_SLOW, mode_next(MODE_SLOW, PRESS_NONE));
}

/* Wait (up to 10 s) for one event from the real button. */
static press_event_t wait_for_event(debounce_t *db, press_t *p)
{
    uint32_t start = tick_ms();

    while ((uint32_t)(tick_ms() - start) < WAIT_FOR_USER_MS) {
        uint32_t now = tick_ms();
        press_event_t event = press_update(p, debounce_update(db, button_raw(), now), now);

        if (event != PRESS_NONE) {
            return event;
        }
    }
    return PRESS_NONE;
}

static void check_real_button(void)
{
    debounce_t db;
    press_t p;

    hw_section("the real button (10 s for each step)");
    debounce_init(&db, button_raw(), tick_ms());
    press_init(&p);

    uart_puts("  >>> press and release the blue USER button quickly\n");
    hw_check_dec("a quick press gives SHORT (1)", PRESS_SHORT, wait_for_event(&db, &p));
    uart_puts("  >>> now press and HOLD it for a second\n");
    hw_check_dec("holding gives LONG (2)", PRESS_LONG, wait_for_event(&db, &p));
    uart_puts("  >>> release it\n");
    while (debounce_update(&db, button_raw(), tick_ms())) {
    }
    (void)press_update(&p, false, tick_ms());
}

/* What the LEDs do in each mode. Called continuously from the main loop. */
static void show_mode(led_mode_t mode, uint32_t now)
{
    switch (mode) {
    case MODE_SLOW:
        led_set(LED_GREEN, (now / 500u) % 2u == 0u);
        led_set(LED_RED, false);
        break;
    case MODE_FAST:
        led_set(LED_GREEN, (now / 100u) % 2u == 0u);
        led_set(LED_RED, false);
        break;
    case MODE_ALTERNATE:
        led_set(LED_GREEN, (now / 250u) % 2u == 0u);
        led_set(LED_RED, (now / 250u) % 2u != 0u);
        break;
    case MODE_OFF:
    default:
        led_set(LED_GREEN, false);
        led_set(LED_RED, false);
        break;
    }
}

int main(void)
{
    debounce_t db;
    press_t p;
    led_mode_t mode = MODE_OFF;

    uart_init();
    led_init();
    tick_init();
    uart_puts("\n\n######## Project 02 - button\n");

    check_pin();
    check_debounce();
    check_press();
    check_modes();
    check_real_button();
    hw_summary();

    uart_puts("\nShort press: next LED mode. Long press: OFF.\n");
    debounce_init(&db, button_raw(), tick_ms());
    press_init(&p);
    for (;;) {
        uint32_t now = tick_ms();
        press_event_t event = press_update(&p, debounce_update(&db, button_raw(), now), now);
        led_mode_t next = mode_next(mode, event);

        if (next != mode) {
            uart_puts(event == PRESS_LONG ? "LONG  -> " : "SHORT -> ");
            uart_puts(mode_name(next));
            uart_puts("\n");
            mode = next;
        }
        show_mode(mode, now);
    }
}
