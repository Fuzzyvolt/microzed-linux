/*
 * Kata 13 - bug hunt. This code is finished, it compiles without warnings,
 * and it has four bugs.
 *
 * Don't read it top to bottom looking for them. The point of this kata is
 * the tools: for each failing test section, use the tool README.md names,
 * let it point you to the line, and only then read the code there.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device_cfg.h"

/* Copy a C string (a helper the rest of the firmware uses too). */
static void copy_str(char *dst, const char *src)
{
    while (*src != '\0') {
        *dst = *src;
        dst++;
        src++;
    }
    *dst = '\0';
}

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
        copy_str(cfg->name, value);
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
    char path[24];
    char line[128];
    FILE *file;
    int rc;

    snprintf(path, sizeof(path), "%s/%s", dir, CFG_FILE_NAME);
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
        *equals = '\0';             /* line is now the key, equals + 1 the value */
        rc = apply(cfg, line, equals + 1);
        if (rc != 0) {
            return rc;
        }
    }

    fclose(file);
    return 0;
}
