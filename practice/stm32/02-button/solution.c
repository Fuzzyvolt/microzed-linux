/*
 * Project 02 - model solution. Compare with your exercise.c after you finish.
 */
#include "button.h"

/* ---------------- the pin ---------------- */

void button_init(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;

    GPIOC->MODER &= ~(3uL << (BUTTON_PIN * 2u));
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3uL << (BUTTON_PIN * 2u))) | (2uL << (BUTTON_PIN * 2u));
}

bool button_raw(void)
{
    return (GPIOC->IDR & (1uL << BUTTON_PIN)) != 0u;
}

/* ---------------- debounce ---------------- */

void debounce_init(debounce_t *db, bool initial, uint32_t now_ms)
{
    db->stable = initial;
    db->last_raw = initial;
    db->changed_ms = now_ms;
}

bool debounce_update(debounce_t *db, bool raw, uint32_t now_ms)
{
    if (raw != db->last_raw) {
        db->last_raw = raw;
        db->changed_ms = now_ms;
    } else if (raw != db->stable && (uint32_t)(now_ms - db->changed_ms) >= DEBOUNCE_MS) {
        db->stable = raw;
    }
    return db->stable;
}

/* ---------------- short and long presses ---------------- */

void press_init(press_t *press)
{
    press->down = false;
    press->down_ms = 0;
    press->long_sent = false;
}

press_event_t press_update(press_t *press, bool pressed, uint32_t now_ms)
{
    if (pressed && !press->down) {
        press->down = true;
        press->down_ms = now_ms;
        press->long_sent = false;
        return PRESS_NONE;
    }
    if (pressed && press->down) {
        if (!press->long_sent && (uint32_t)(now_ms - press->down_ms) >= LONG_PRESS_MS) {
            press->long_sent = true;
            return PRESS_LONG;
        }
        return PRESS_NONE;
    }
    if (!pressed && press->down) {
        press->down = false;
        return press->long_sent ? PRESS_NONE : PRESS_SHORT;
    }
    return PRESS_NONE;
}

/* ---------------- LED modes ---------------- */

led_mode_t mode_next(led_mode_t mode, press_event_t event)
{
    switch (event) {
    case PRESS_LONG:
        return MODE_OFF;
    case PRESS_SHORT:
        switch (mode) {
        case MODE_OFF:       return MODE_SLOW;
        case MODE_SLOW:      return MODE_FAST;
        case MODE_FAST:      return MODE_ALTERNATE;
        case MODE_ALTERNATE: return MODE_OFF;
        default:             return MODE_OFF;   /* a corrupted value: back to a safe state */
        }
    case PRESS_NONE:
    default:
        return mode;
    }
}
