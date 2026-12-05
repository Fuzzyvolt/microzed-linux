/*
 * Kata 13 - model solution: the same code with the four bugs fixed.
 * Each fix is marked "FIX n" with the tool that finds it.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device_cfg.h"

/* Decimal number in 0..max, the whole text, nothing after it. */
static int parse_number(const char *text, unsigned long max, unsigned long *out)
{
    char *end;
    unsigned long value;

    errno = 0;
    value = strtoul(text, &end, 10);
    if (end == text || *end != '\0' || errno != 0 || value > max) {
        return -EINVAL;
    }
    *out = value;
    return 0;
}

/* Cut the line at "\n" (and "\r", for a file saved on Windows). */
static void strip_newline(char *line)
{
    line[strcspn(line, "\r\n")] = '\0';
}

/* Store one key=value into *cfg. */
static int apply(device_cfg_t *cfg, const char *key, const char *value)
{
    unsigned long number;

    if (strcmp(key, "name") == 0) {
        /* FIX 2 (gdb watchpoint): copy_str() had no size, so "pressure01"
         * (10 characters + '\0') ran 3 bytes past name[8], over gain and
         * offset. Check the length first; copy only if it fits. */
        size_t len = strlen(value);

        if (len > CFG_NAME_MAX) {
            return -ENAMETOOLONG;
        }
        memcpy(cfg->name, value, len + 1u);     /* + 1: the '\0' */
        return 0;
    }
    if (strcmp(key, "gain") == 0) {
        if (parse_number(value, 0xFFFFu, &number) != 0) {
            return -EINVAL;
        }
        cfg->gain = (uint16_t)number;
        return 0;
    }
    if (strcmp(key, "offset") == 0) {
        if (parse_number(value, 0xFFFFu, &number) != 0) {
            return -EINVAL;
        }
        cfg->offset = (uint16_t)number;
        return 0;
    }
    if (strcmp(key, "rate_hz") == 0) {
        if (parse_number(value, 100000u, &number) != 0) {
            return -EINVAL;
        }
        cfg->rate_hz = (uint32_t)number;
        return 0;
    }
    return -EINVAL;     /* unknown key */
}

int cfg_load(const char *dir, device_cfg_t *cfg)
{
    /* FIX 1 (strace): path[24] cut "/tmp/kata13-AbCdEf/device.cfg" to
     * "/tmp/kata13-AbCdEf/devi", and snprintf's return value, the length it
     * WANTED to write, was ignored. A bigger buffer, and check it. */
    char path[256];
    char line[128];
    FILE *file;
    int written;
    int rc = 0;

    written = snprintf(path, sizeof(path), "%s/%s", dir, CFG_FILE_NAME);
    if (written < 0 || (size_t)written >= sizeof(path)) {
        return -ENAMETOOLONG;
    }
    file = fopen(path, "r");
    if (file == NULL) {
        return -errno;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *equals;

        strip_newline(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        equals = strchr(line, '=');
        if (equals == NULL) {
            /* FIX 4 (addr2line on the fault address, or gdb + bt): strchr
             * returns NULL when there is no '=', and *equals wrote to
             * address 0. */
            rc = -EINVAL;
            break;
        }
        *equals = '\0';             /* line is now the key, equals + 1 the value */
        rc = apply(cfg, line, equals + 1);
        if (rc != 0) {
            /* FIX 3 (valgrind --track-fds=yes): "return rc" here left the
             * file open. One exit, through fclose(). */
            break;
        }
    }

    fclose(file);
    return rc;
}
