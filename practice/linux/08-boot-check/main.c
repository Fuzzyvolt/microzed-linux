/*
 * Linux 08 - a program around your functions. Nothing to change.
 *
 *   ./bootcheck <folder>
 *
 * The folder is ~/br-microzed/images, or the SD card's first partition. It
 * only reads the files.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "boot_check.h"

/* A whole file, with a '\0' behind it, or NULL. */
static uint8_t *load(const char *dir, const char *name, size_t *len)
{
    char path[512];
    uint8_t *buf = NULL;
    long size;
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) >= 0 && fseek(f, 0, SEEK_SET) == 0) {
        buf = malloc((size_t)size + 1);
        if (buf != NULL) {
            *len = fread(buf, 1, (size_t)size, f);
            buf[*len] = '\0';
        }
    }
    fclose(f);
    return buf;
}

int main(int argc, char **argv)
{
    static const char *const text[] = {
        "looks good: U-Boot can load it, and the kernel knows its root= file system",
        "extlinux.conf has no \"kernel\" line: U-Boot doesn't know what to load",
        "the kernel file is damaged, or not a uImage: U-Boot refuses to start it",
        "the device tree is damaged: the kernel can't start",
        "no root= in \"append\": the kernel starts, and then panics"
    };
    struct boot_files f = { 0 };
    struct uimage u;
    char kernel[128], dtb[128], append[256], value[128];
    uint8_t *conf, *k = NULL, *d = NULL;
    size_t conf_len = 0;
    enum boot_result r;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <folder with extlinux.conf, uImage and system.dtb>\n", argv[0]);
        return 2;
    }
    conf = load(argv[1], "extlinux/extlinux.conf", &conf_len);
    if (conf == NULL) {
        conf = load(argv[1], "extlinux.conf", &conf_len);
    }
    if (conf == NULL) {
        fprintf(stderr, "no extlinux.conf in %s\n", argv[1]);
        return 2;
    }
    f.conf = (const char *)conf;
    if (conf_get(f.conf, "kernel", kernel, sizeof kernel)) {
        k = load(argv[1], kernel, &f.kernel_len);
        printf("kernel:      %s%s\n", kernel, k == NULL ? "  (no such file)" : "");
    }
    if (conf_get(f.conf, "devicetree", dtb, sizeof dtb)) {
        d = load(argv[1], dtb, &f.dtb_len);
        printf("device tree: %s%s\n", dtb, d == NULL ? "  (no such file)" : "");
    }
    f.kernel = k;
    f.dtb = d;
    if (k != NULL && uimage_check(k, f.kernel_len, &u) == UIMAGE_OK) {
        printf("  \"%s\", %lu bytes, goes to 0x%08lx\n", u.name, (unsigned long)u.size, (unsigned long)u.load);
    }
    if (conf_get(f.conf, "append", append, sizeof append)) {
        if (cmdline_get(append, "console", value, sizeof value)) {
            printf("console:     %s\n", value);
        } else {
            printf("console:     not given (the device tree may name one)\n");
        }
        if (cmdline_get(append, "root", value, sizeof value)) {
            printf("root:        %s", value);
            printf("%s\n", cmdline_get(append, "rootwait", value, sizeof value) ? ", waits for the card" : "");
        }
    }
    r = boot_check(&f);
    printf("\n%s\n", text[r]);
    free(conf);
    free(k);
    free(d);
    return r == BOOT_OK ? 0 : 1;
}
