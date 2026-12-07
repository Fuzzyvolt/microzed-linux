/*
 * mkimage.c - turn an app's .bin into a slot image. Runs on the laptop.
 * Given. The Makefile calls it after each app build:
 *
 *   build/mkimage [--corrupt] [--hw-id N] VERSION app.bin slot.bin
 *
 *   VERSION    (major << 16) | (minor << 8) | patch, e.g. 0x00010100 = 1.1.0
 *   --hw-id N  the board id in the header (default BOARD_HW_ID, 0x0735)
 *   --corrupt  flip one bit in the middle of the app AFTER the CRC is
 *              computed: the image a bad download or a flash error gives.
 *              The bootloader must refuse it (make flash-bad).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bootloader.h"
#include "wrap.h"

static uint8_t g_app[SLOT_SIZE];
static uint8_t g_image[SLOT_SIZE];

static int usage(void)
{
    fprintf(stderr, "usage: mkimage [--corrupt] [--hw-id N] VERSION app.bin slot.bin\n");
    return 2;
}

int main(int argc, char **argv)
{
    int arg = 1;
    int corrupt = 0;
    unsigned long hw_id = BOARD_HW_ID;
    unsigned long long version;
    FILE *in;
    FILE *out;
    size_t app_len;
    size_t image_len;
    char *end;

    while (arg < argc && strncmp(argv[arg], "--", 2) == 0) {
        if (strcmp(argv[arg], "--corrupt") == 0) {
            corrupt = 1;
            arg++;
        } else if (strcmp(argv[arg], "--hw-id") == 0 && arg + 1 < argc) {
            hw_id = strtoul(argv[arg + 1], &end, 0);
            if (*end != '\0' || hw_id > 0xFFFFu) {
                return usage();
            }
            arg += 2;
        } else {
            return usage();
        }
    }
    if (argc - arg != 3) {
        return usage();
    }
    version = strtoull(argv[arg], &end, 0);
    if (*end != '\0' || version > 0xFFFFFFFFull) {
        return usage();
    }

    in = fopen(argv[arg + 1], "rb");
    if (in == NULL) {
        perror(argv[arg + 1]);
        return 1;
    }
    app_len = fread(g_app, 1, sizeof(g_app), in);
    if (!feof(in) || app_len < 8u) {
        fprintf(stderr, "%s: empty, or too big for a %u KB slot\n", argv[arg + 1], SLOT_SIZE / 1024u);
        fclose(in);
        return 1;
    }
    fclose(in);

    image_len = image_wrap(g_app, app_len, (uint16_t)hw_id, (uint32_t)version, g_image, sizeof(g_image));
    if (image_len == 0u) {
        fprintf(stderr, "%s: too big for a %u KB slot\n", argv[arg + 1], SLOT_SIZE / 1024u);
        return 1;
    }
    if (corrupt) {
        g_image[APP_VECTORS_OFFSET + app_len / 2u] ^= 0x01u;
    }

    out = fopen(argv[arg + 2], "wb");
    if (out == NULL) {
        perror(argv[arg + 2]);
        return 1;
    }
    if (fwrite(g_image, 1, image_len, out) != image_len || fclose(out) != 0) {
        perror(argv[arg + 2]);
        return 1;
    }

    printf("mkimage: %s -> %s: version %llu.%llu.%llu, hw_id 0x%04lX, %zu bytes%s\n",
           argv[arg + 1], argv[arg + 2], version >> 16, (version >> 8) & 0xFFu, version & 0xFFu,
           hw_id, image_len, corrupt ? ", ONE BIT FLIPPED after the CRC" : "");
    return 0;
}
