/*
 * Linux 08 - check the boot files: model solution.
 */
#include <string.h>

#include "boot_check.h"

/* Four bytes, high byte first. */
static uint32_t get_be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* n characters as a string. Keep the beginning if they don't fit. */
static void copy_text(char *value, size_t size, const char *from, size_t n)
{
    if (n > size - 1) {
        n = size - 1;
    }
    memcpy(value, from, n);
    value[n] = '\0';
}

enum uimage_result uimage_check(const uint8_t *img, size_t len, struct uimage *out)
{
    uint8_t header[UIMAGE_HEADER];
    uint32_t size;

    if (len < UIMAGE_HEADER) {
        return UIMAGE_SHORT;
    }
    if (get_be32(img) != UIMAGE_MAGIC) {
        return UIMAGE_BAD_MAGIC;
    }
    memcpy(header, img, sizeof header);     /* a copy: img is const */
    memset(header + 4, 0, 4);
    if (crc32_calc(header, sizeof header) != get_be32(img + 4)) {
        return UIMAGE_BAD_HEADER;
    }
    size = get_be32(img + 12);
    if (size > len - UIMAGE_HEADER) {       /* not size + 64 > len: that could wrap */
        return UIMAGE_SHORT;
    }
    if (crc32_calc(img + UIMAGE_HEADER, size) != get_be32(img + 24)) {
        return UIMAGE_BAD_DATA;
    }
    out->size = size;
    out->load = get_be32(img + 16);
    out->entry = get_be32(img + 20);
    memcpy(out->name, img + 32, 32);
    out->name[32] = '\0';
    return UIMAGE_OK;
}

bool conf_get(const char *conf, const char *key, char *value, size_t size)
{
    size_t key_len = strlen(key);
    const char *p = conf;

    value[0] = '\0';
    while (*p != '\0') {
        size_t rest;

        p += strspn(p, " \t");
        rest = strcspn(p, "\n");            /* what is left of this line */
        if (rest >= key_len && strncmp(p, key, key_len) == 0
            && (rest == key_len || p[key_len] == ' ' || p[key_len] == '\t')) {
            const char *text = p + key_len;

            text += strspn(text, " \t");
            copy_text(value, size, text, strcspn(text, "\n"));
            return true;
        }
        p += rest;
        if (*p == '\n') {
            p++;
        }
    }
    return false;
}

bool cmdline_get(const char *cmdline, const char *name, char *value, size_t size)
{
    size_t name_len = strlen(name);
    const char *p = cmdline;
    bool found = false;

    value[0] = '\0';
    while (*p != '\0') {
        size_t word;

        p += strspn(p, " \n");
        word = strcspn(p, " \n");
        if (word >= name_len && strncmp(p, name, name_len) == 0) {
            if (word == name_len) {
                value[0] = '\0';
                found = true;
            } else if (p[name_len] == '=') {
                copy_text(value, size, p + name_len + 1, word - name_len - 1);
                found = true;
            }
        }
        p += word;
    }
    return found;
}

enum boot_result boot_check(const struct boot_files *f)
{
    struct uimage u;
    char line[256], root[64];

    if (!conf_get(f->conf, "kernel", line, sizeof line)) {
        return BOOT_NO_KERNEL_LINE;
    }
    if (uimage_check(f->kernel, f->kernel_len, &u) != UIMAGE_OK) {
        return BOOT_BAD_KERNEL;
    }
    if (f->dtb_len < 8 || get_be32(f->dtb) != DTB_MAGIC || get_be32(f->dtb + 4) > f->dtb_len) {
        return BOOT_BAD_DTB;
    }
    if (!conf_get(f->conf, "append", line, sizeof line)
        || !cmdline_get(line, "root", root, sizeof root) || root[0] == '\0') {
        return BOOT_NO_ROOT;
    }
    return BOOT_OK;
}
