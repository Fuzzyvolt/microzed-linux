/*
 * Project 11 - the bootloader's main(). Given: do not change.
 *
 * Checks both slots with your boot_check_slot(), picks one, gives the UART
 * and the LEDs back to their reset state, and calls your boot_jump().
 * With no valid image it stays here and blinks the red LED.
 */
#include "board.h"
#include "bootloader.h"
#include "cycles.h"

static const char *result_text(boot_result_t result)
{
    switch (result) {
    case BOOT_OK:                 return "OK";
    case BOOT_EMPTY:              return "empty (erased flash)";
    case BOOT_ERR_MAGIC:          return "bad magic";
    case BOOT_ERR_HEADER_VERSION: return "unknown header version";
    case BOOT_ERR_HEADER_CRC:     return "header CRC wrong";
    case BOOT_ERR_WRONG_HW:       return "built for another board (hw_id)";
    case BOOT_ERR_LENGTH:         return "payload_len doesn't fit the slot";
    case BOOT_ERR_PAYLOAD_CRC:    return "payload CRC wrong (corrupted image)";
    case BOOT_ERR_VECTORS:        return "bad SP or reset vector (linked for another slot?)";
    default:                      return "(unknown result)";
    }
}

/* 0x00010200 -> "1.2.0" */
static void print_version(uint32_t version)
{
    uart_put_u32(version >> 16);
    uart_putc('.');
    uart_put_u32((version >> 8) & 0xFFu);
    uart_putc('.');
    uart_put_u32(version & 0xFFu);
}

typedef struct {
    char name;
    uint32_t addr;
    boot_result_t result;
    fw_header_t header;
} slot_t;

static void check_slot(slot_t *slot)
{
    slot->result = boot_check_slot((const uint8_t *)(uintptr_t)slot->addr, slot->addr, SLOT_SIZE,
                                   BOARD_HW_ID, &slot->header);

    uart_puts("  slot ");
    uart_putc(slot->name);
    uart_puts(" at ");
    uart_put_hex32(slot->addr);
    uart_puts(": ");
    uart_puts(result_text(slot->result));
    if (slot->result == BOOT_OK) {
        uart_puts(", version ");
        print_version(slot->header.fw_version);
        uart_puts(", ");
        uart_put_u32(slot->header.payload_len);
        uart_puts(" bytes");
    }
    uart_puts("\n");
}

/*
 * Kata 08's fw_choose_boot_slot() with no stored boot state: there is no
 * "confirmed" flag or boot counter in flash yet, so every valid image
 * counts as confirmed, and the newer one is the "active" one. That leaves:
 * the valid slot with the higher version; on a tie, A; none valid: -1.
 */
static int choose_slot(const slot_t slots[2])
{
    bool a_ok = (slots[0].result == BOOT_OK);
    bool b_ok = (slots[1].result == BOOT_OK);

    if (a_ok && b_ok) {
        return (slots[1].header.fw_version > slots[0].header.fw_version) ? 1 : 0;
    }
    if (a_ok) {
        return 0;
    }
    if (b_ok) {
        return 1;
    }
    return -1;
}

/*
 * Give back what the bootloader used, so the app finds the chip as after a
 * reset. The RCC reset bits put every register of a peripheral back to its
 * reset value. PD8/PD9 (the UART pins) are left as they are: the app sets
 * them the same way, and switching them off would glitch the serial line.
 */
static void release_peripherals(void)
{
    while ((USART3->ISR & USART_ISR_TC) == 0u) {     /* the last byte is out */
    }
    RCC->APB1LRSTR |= RCC_APB1LRSTR_USART3RST;
    RCC->APB1LRSTR &= ~RCC_APB1LRSTR_USART3RST;
    RCC->APB1LENR &= ~RCC_APB1LENR_USART3EN;

    RCC->AHB4RSTR |= RCC_AHB4RSTR_GPIOCRST;         /* the LED pins */
    RCC->AHB4RSTR &= ~RCC_AHB4RSTR_GPIOCRST;
}

/* Timed with the cycle counter, not SysTick: this also works after a
 * boot_jump() that turned the interrupts off and then returned. */
__attribute__((noreturn)) static void blink_forever(led_t led, uint32_t period_ms)
{
    for (;;) {
        led_toggle(led);
        cycles_wait((SYSCLK_HZ / 1000u) * (period_ms / 2u));
    }
}

int main(void)
{
    slot_t slots[2] = {
        { .name = 'A', .addr = SLOT_A_ADDR },
        { .name = 'B', .addr = SLOT_B_ADDR },
    };
    const slot_t *chosen;
    const volatile uint32_t *vectors;
    int index;
    int i;

    uart_init();
    led_init();
    cycles_init();
    tick_init();        /* SysTick runs from here on: boot_jump() must stop it */
    uart_puts("\n\n######## Project 11 - bootloader\n");

    check_slot(&slots[0]);
    check_slot(&slots[1]);

    index = choose_slot(slots);
    if (index < 0) {
        uart_puts("No valid image: staying in the bootloader (red LED).\n");
        blink_forever(LED_RED, 500u);
    }

    chosen = &slots[index];
    vectors = (const volatile uint32_t *)(uintptr_t)(chosen->addr + APP_VECTORS_OFFSET);
    uart_puts("Booting slot ");
    uart_putc(chosen->name);
    uart_puts(", version ");
    print_version(chosen->header.fw_version);
    uart_puts("\n  vector table ");
    uart_put_hex32(chosen->addr + APP_VECTORS_OFFSET);
    uart_puts(": SP ");
    uart_put_hex32(vectors[0]);
    uart_puts(", reset ");
    uart_put_hex32(vectors[1]);
    uart_puts("\n");

    /* Three quick green blinks: the bootloader is alive, and SysTick is busy. */
    for (i = 0; i < 6; i++) {
        led_toggle(LED_GREEN);
        tick_wait_ms(100u);
    }

    release_peripherals();
    boot_jump(chosen->addr + APP_VECTORS_OFFSET);

    /* Only reached while boot_jump() is still the starter version. The UART
     * was reset above: set it up again to say so. */
    uart_init();
    led_init();
    uart_puts("boot_jump() returned: write it in exercise.c (Part 2).\n");
    blink_forever(LED_RED, 200u);
}
