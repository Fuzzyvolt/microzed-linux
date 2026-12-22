/*
 * Linux 08 - check the boot files: YOUR code goes here.
 * boot_check.h says what each function must do.
 *
 *   make                               run the checks, on the laptop
 *   make run DIR=~/br-microzed/images  check the files of your own build
 *
 * Stuck? Hints for each function: practice/visual/boot-chain.html, "Your turn".
 */
#include <string.h>

#include "boot_check.h"

enum uimage_result uimage_check(const uint8_t *img, size_t len, struct uimage *out)
{
    /* TODO */
    (void)img;
    (void)len;
    (void)out;
    return UIMAGE_SHORT;
}

bool conf_get(const char *conf, const char *key, char *value, size_t size)
{
    /* TODO */
    (void)conf;
    (void)key;
    (void)size;
    value[0] = '\0';
    return false;
}

bool cmdline_get(const char *cmdline, const char *name, char *value, size_t size)
{
    /* TODO */
    (void)cmdline;
    (void)name;
    (void)size;
    value[0] = '\0';
    return false;
}

enum boot_result boot_check(const struct boot_files *f)
{
    /* TODO */
    (void)f;
    return BOOT_NO_KERNEL_LINE;
}
