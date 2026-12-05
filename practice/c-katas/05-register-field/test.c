/*
 * Tests for kata 05 - register fields. Do not edit; fix exercise.c instead.
 */
#include <stdio.h>

#include "check.h"
#include "reg_field.h"

static void test_moder_pin5(void)
{
    volatile uint32_t moder;

    check_section("MODER: pin 5 to mode 1 (output), other bits unchanged");

    moder = 0x00000000u;
    gpio_set_mode(&moder, 5, 1);
    check_u32("from 0x00000000: only bit 10 set", 0x00000400u, moder);

    moder = 0xFFFFFFFFu;
    gpio_set_mode(&moder, 5, 1);
    check_u32("from 0xFFFFFFFF: only bit 11 cleared", 0xFFFFF7FFu, moder);

    moder = 0xABCDEF01u;
    gpio_set_mode(&moder, 5, 1);
    check_u32("from 0xABCDEF01: bits 11..10 = 01, the rest as before", 0xABCDE701u, moder);
    check_int("gpio_get_mode reads pin 5 back", 1, (long)gpio_get_mode(moder, 5));
}

static void test_moder_edges(void)
{
    volatile uint32_t moder;

    check_section("MODER: first pin, last pin, value too big");

    moder = 0x55555555u;                     /* every pin in mode 1 */
    gpio_set_mode(&moder, 0, 2);
    check_u32("pin 0 -> mode 2", 0x55555556u, moder);

    moder = 0x55555555u;
    gpio_set_mode(&moder, 15, 3);
    check_u32("pin 15 -> mode 3 (bits 31..30)", 0xD5555555u, moder);
    check_int("gpio_get_mode(pin 15)", 3, (long)gpio_get_mode(moder, 15));

    moder = 0x00000000u;
    gpio_set_mode(&moder, 5, 5);             /* 0b101: only the low 2 bits fit */
    check_u32("mode 5 (too big) is masked to 1 and does not spill into pin 6", 0x00000400u, moder);
}

static void test_generic_fields(void)
{
    volatile uint32_t reg;

    check_section("reg_field_write / reg_field_read with other widths");

    reg = 0x12345678u;
    reg_field_write(&reg, 8, 8, 0xAB);
    check_u32("8-bit field at bit 8", 0x1234AB78u, reg);
    check_u32("read it back", 0xABu, reg_field_read(reg, 8, 8));

    reg = 0x00000000u;
    reg_field_write(&reg, 31, 1, 1);
    check_u32("1-bit field at bit 31", 0x80000000u, reg);

    reg = 0x12345678u;
    reg_field_write(&reg, 0, 32, 0xCAFEF00Du);
    check_u32("full 32-bit field (the (1u << 32) trap)", 0xCAFEF00Du, reg);
    check_u32("read the full 32-bit field", 0xCAFEF00Du, reg_field_read(reg, 0, 32));

    reg = 0xFFFFFFFFu;
    reg_field_write(&reg, 4, 4, 0);
    check_u32("clear a 4-bit field", 0xFFFFFF0Fu, reg);
}

static void test_bsrr(void)
{
    volatile uint32_t bsrr;

    check_section("BSRR: one plain write, no read-modify-write");

    bsrr = 0xDEADBEEFu;     /* garbage: a write-only register reads back junk */
    gpio_write_bsrr(&bsrr, 5, true);
    check_u32("pin 5 high -> write bit 5 only", 0x00000020u, bsrr);

    bsrr = 0xDEADBEEFu;
    gpio_write_bsrr(&bsrr, 5, false);
    check_u32("pin 5 low -> write bit 21 only", 0x00200000u, bsrr);

    bsrr = 0xDEADBEEFu;
    gpio_write_bsrr(&bsrr, 15, false);
    check_u32("pin 15 low -> write bit 31 only", 0x80000000u, bsrr);
}

int main(void)
{
    printf("Kata 05 - register fields\n");
    test_moder_pin5();
    test_moder_edges();
    test_generic_fields();
    test_bsrr();
    return check_summary();
}
