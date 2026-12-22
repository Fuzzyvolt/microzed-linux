/*
 * Checks for Linux 08. Do not edit; fix exercise.c instead.
 */
#include <stdlib.h>
#include <string.h>

#include "boot_check.h"
#include "check.h"

/* Made by U-Boot's own mkimage: -a 0x8000 -e 0x8040 -n Linux-6.12.60, and
 * the data is "hello, kernel!\n". */
static const uint8_t real_uimage[] = {
    0x27, 0x05, 0x19, 0x56, 0x7f, 0x51, 0xaf, 0xd9, 0x69, 0x49, 0x20, 0x00,
    0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0x40,
    0xea, 0x2f, 0x59, 0x29, 0x05, 0x02, 0x02, 0x00, 0x4c, 0x69, 0x6e, 0x75,
    0x78, 0x2d, 0x36, 0x2e, 0x31, 0x32, 0x2e, 0x36, 0x30, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x68, 0x65, 0x6c, 0x6c, 0x6f, 0x2c, 0x20, 0x6b,
    0x65, 0x72, 0x6e, 0x65, 0x6c, 0x21, 0x0a,
};

#define DATA_LEN 15

static const uint8_t good_dtb[] = { 0xD0, 0x0D, 0xFE, 0xED, 0, 0, 0, 12, 1, 2, 3, 4 };

static const char good_conf[] =
    "label linux\n"
    "  kernel /uImage\n"
    "  devicetree /system.dtb\n"
    "  append console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait\n";

static void same(const char *what, const char *want, const char *got)
{
    if (strcmp(want, got) == 0) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected \"%s\", got \"%s\"\n", want, got);
    }
}

static void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* Correct the header's CRC after a change. */
static void sign(uint8_t *img)
{
    put_be32(img + 4, 0);
    put_be32(img + 4, crc32_calc(img, UIMAGE_HEADER));
}

/* Exactly len bytes from malloc, so that reading behind them is found. */
static uint8_t *exact(const uint8_t *from, size_t len)
{
    uint8_t *p = malloc(len > 0 ? len : 1);

    if (len > 0) {
        memcpy(p, from, len);
    }
    return p;
}

static enum uimage_result check_len(const uint8_t *img, size_t len)
{
    struct uimage u;
    uint8_t *p = exact(img, len);
    enum uimage_result r = uimage_check(p, len, &u);

    free(p);
    return r;
}

static void test_uimage(void)
{
    uint8_t img[sizeof real_uimage + 8];
    struct uimage u;

    memset(&u, 0, sizeof u);
    memset(img, 0xFF, sizeof img);
    memcpy(img, real_uimage, sizeof real_uimage);

    check_section("uimage_check: a real one, made by mkimage");
    check_int("result", UIMAGE_OK, uimage_check(real_uimage, sizeof real_uimage, &u));
    check_u32("size", DATA_LEN, u.size);
    check_u32("load address", 0x8000, u.load);
    check_u32("entry address", 0x8040, u.entry);
    same("name", "Linux-6.12.60", u.name);
    check_int("more bytes behind it don't matter", UIMAGE_OK, check_len(img, sizeof img));

    check_section("uimage_check: too short");
    check_int("no bytes at all", UIMAGE_SHORT, check_len(img, 0));
    check_int("63 bytes", UIMAGE_SHORT, check_len(img, 63));
    check_int("only the header", UIMAGE_SHORT, check_len(img, 64));
    check_int("the last byte is missing", UIMAGE_SHORT, check_len(img, sizeof real_uimage - 1));

    check_section("uimage_check: damaged");
    img[0] ^= 1;
    check_int("the magic number", UIMAGE_BAD_MAGIC, check_len(img, sizeof real_uimage));
    img[0] ^= 1;
    img[17] ^= 1;
    check_int("the load address", UIMAGE_BAD_HEADER, check_len(img, sizeof real_uimage));
    img[17] ^= 1;
    img[12] ^= 0x80;
    check_int("the size: the header's CRC comes first", UIMAGE_BAD_HEADER, check_len(img, sizeof real_uimage));
    img[12] ^= 0x80;
    img[63] ^= 1;
    check_int("the header's last byte", UIMAGE_BAD_HEADER, check_len(img, sizeof real_uimage));
    img[63] ^= 1;
    img[64 + DATA_LEN - 1] ^= 1;
    check_int("the last byte of the data", UIMAGE_BAD_DATA, check_len(img, sizeof real_uimage));
    img[64 + DATA_LEN - 1] ^= 1;

    check_section("uimage_check: strange, but the header's CRC is right");
    put_be32(img + 12, 0xFFFFFFF0u);
    sign(img);
    check_int("a size of nearly 4 GB", UIMAGE_SHORT, check_len(img, sizeof real_uimage));
    put_be32(img + 12, DATA_LEN);
    memset(img + 32, 'x', 32);
    put_be32(img + 16, 0x80008000u);
    sign(img);
    memset(&u, 0xFF, sizeof u);
    check_int("a name of 32 characters", UIMAGE_OK, uimage_check(img, sizeof real_uimage, &u));
    u.name[32] = u.name[32] == '\0' ? '\0' : '!';
    check_int("its length", 32, (long)strnlen(u.name, sizeof u.name));
    check_u32("a high load address", 0x80008000u, u.load);
}

static void test_conf(void)
{
    static const char other[] =
        "# kernel /comment\n"
        "\n"
        "timeout 5\n"
        "label linux\n"
        "\tkernels /wrong\n"
        "\tkernel \t /first\n"
        "\tkernel /second\n"
        "\tappend\n"
        "\tfdt /last";
    char v[64], small[8];

    check_section("conf_get: your board's extlinux.conf");
    check_true("kernel", conf_get(good_conf, "kernel", v, sizeof v));
    same("kernel", "/uImage", v);
    conf_get(good_conf, "devicetree", v, sizeof v);
    same("devicetree", "/system.dtb", v);
    conf_get(good_conf, "append", v, sizeof v);
    same("append: the whole rest of the line", "console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait", v);
    check_false("initrd isn't there", conf_get(good_conf, "initrd", v, sizeof v));
    same("then the value is empty", "", v);
    check_false("\"linux\" isn't the first word", conf_get(good_conf, "linux", v, sizeof v));

    check_section("conf_get: a stranger file");
    conf_get(other, "kernel", v, sizeof v);
    same("not the comment, not \"kernels\", the first one", "/first", v);
    check_true("the last line has no \\n", conf_get(other, "fdt", v, sizeof v));
    same("the last line", "/last", v);
    check_true("a key without a value", conf_get(other, "append", v, sizeof v));
    same("its value", "", v);
    check_false("an empty file", conf_get("", "kernel", v, sizeof v));

    check_section("conf_get: an array of 8 bytes");
    conf_get(good_conf, "kernel", small, sizeof small);
    same("7 characters fit", "/uImage", small);
    conf_get(good_conf, "devicetree", small, sizeof small);
    same("more are cut", "/system", small);
}

static void test_cmdline(void)
{
    static const char line[] = "console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait";
    char v[64], small[6];

    check_section("cmdline_get: your board's command line");
    check_true("root", cmdline_get(line, "root", v, sizeof v));
    same("root", "/dev/mmcblk0p2", v);
    cmdline_get(line, "console", v, sizeof v);
    same("console: the first word", "ttyPS0,115200", v);
    check_false("init isn't there", cmdline_get(line, "init", v, sizeof v));
    same("then the value is empty", "", v);
    check_true("rootwait: the last word", cmdline_get(line, "rootwait", v, sizeof v));
    same("it has no value", "", v);

    check_section("cmdline_get: names that look alike");
    check_false("rootwait isn't root", cmdline_get("rw rootwait", "root", v, sizeof v));
    check_false("rdinit isn't init", cmdline_get("rdinit=/bin/sh", "init", v, sizeof v));
    check_true("the right one comes later", cmdline_get("rootwait root=/dev/sda1", "root", v, sizeof v));
    same("the right one comes later", "/dev/sda1", v);
    check_false("a value isn't a name", cmdline_get("mode=root", "root", v, sizeof v));

    check_section("cmdline_get: more");
    cmdline_get("root=/dev/mmcblk0p2 root=/dev/mmcblk0p3", "root", v, sizeof v);
    same("twice: the last one wins", "/dev/mmcblk0p3", v);
    cmdline_get("root=UUID=1234-5678 rw", "root", v, sizeof v);
    same("a value with = in it", "UUID=1234-5678", v);
    cmdline_get("  quiet   root=/dev/ram0  ", "root", v, sizeof v);
    same("several spaces", "/dev/ram0", v);
    check_true("root= without a value", cmdline_get("root= rw", "root", v, sizeof v));
    same("root= without a value", "", v);
    check_false("an empty line", cmdline_get("", "root", v, sizeof v));
    cmdline_get(line, "root", small, sizeof small);
    same("an array of 6 bytes", "/dev/", small);
}

static enum boot_result boot_with(const char *conf, const uint8_t *k, size_t k_len, const uint8_t *d, size_t d_len)
{
    struct boot_files f;
    uint8_t *kernel = exact(k, k_len), *dtb = exact(d, d_len);
    enum boot_result r;

    f.conf = conf;
    f.kernel = kernel;
    f.kernel_len = k_len;
    f.dtb = dtb;
    f.dtb_len = d_len;
    r = boot_check(&f);
    free(kernel);
    free(dtb);
    return r;
}

static void test_boot(void)
{
    static const char no_root[] = "kernel /uImage\nappend console=ttyPS0,115200 rootwait\n";
    static const char empty_root[] = "kernel /uImage\nappend root= rw\n";
    static const char no_append[] = "kernel /uImage\n";
    static const char no_kernel[] = "append root=/dev/mmcblk0p2\n";
    static const uint8_t text[] = "not a device tree";
    const uint8_t *k = real_uimage;
    size_t n = sizeof real_uimage, d = sizeof good_dtb;

    check_section("boot_check");
    check_int("everything is right", BOOT_OK, boot_with(good_conf, k, n, good_dtb, d));
    check_int("no kernel line", BOOT_NO_KERNEL_LINE, boot_with(no_kernel, k, n, good_dtb, d));
    check_int("half a kernel", BOOT_BAD_KERNEL, boot_with(good_conf, k, n - 5, good_dtb, d));
    check_int("a device tree that isn't one", BOOT_BAD_DTB, boot_with(good_conf, k, n, text, sizeof text));
    check_int("half a device tree", BOOT_BAD_DTB, boot_with(good_conf, k, n, good_dtb, d - 1));
    check_int("a device tree of 4 bytes", BOOT_BAD_DTB, boot_with(good_conf, k, n, good_dtb, 4));
    check_int("no root=", BOOT_NO_ROOT, boot_with(no_root, k, n, good_dtb, d));
    check_int("root= without a value", BOOT_NO_ROOT, boot_with(empty_root, k, n, good_dtb, d));
    check_int("no append line", BOOT_NO_ROOT, boot_with(no_append, k, n, good_dtb, d));

    check_section("boot_check: more than one thing is wrong, the first one counts");
    check_int("all four", BOOT_NO_KERNEL_LINE, boot_with("", k, 10, text, 3));
    check_int("kernel, device tree and root", BOOT_BAD_KERNEL, boot_with(no_root, k, 10, text, 3));
    check_int("device tree and root", BOOT_BAD_DTB, boot_with(no_root, k, n, text, 3));
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    test_uimage();
    test_conf();
    test_cmdline();
    test_boot();
    return check_summary();
}
