/*
 * Linux 08 - check the files on the boot partition, like the boot chain does.
 *
 *   chip's ROM -> boot.bin -> u-boot.img -> extlinux.conf -> uImage + system.dtb -> init
 *                                           ^^^^^^^^^^^^^    ^^^^^^   ^^^^^^^^^^
 *                                           your code checks these three
 *
 * extlinux.conf is a text file. U-Boot reads it to find out what to load:
 *
 *   label linux
 *     kernel /uImage
 *     devicetree /system.dtb
 *     append console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait
 *
 * uImage is the kernel with a header of 64 bytes in front. The numbers in the
 * header are big-endian: the high byte comes first.
 *
 *   byte   size
 *    0      4     magic number 0x27051956
 *    4      4     CRC-32 of the header, calculated with these 4 bytes set to 0
 *    8      4     time
 *   12      4     size of the data after the header
 *   16      4     load address: where the kernel goes in memory
 *   20      4     entry address: where it starts
 *   24      4     CRC-32 of the data
 *   28      4     kind of system, CPU, image and compression, one byte each
 *   32     32     name, filled up with zeros. All 32 bytes can be used.
 *   64            the data
 *
 * system.dtb is the device tree. It also begins with big-endian numbers:
 * 0xD00DFEED, then the size of the whole tree.
 */
#ifndef BOOT_CHECK_H
#define BOOT_CHECK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UIMAGE_HEADER 64
#define UIMAGE_MAGIC  0x27051956u
#define DTB_MAGIC     0xD00DFEEDu

struct uimage {
    uint32_t size;      /* of the data, without the header */
    uint32_t load;
    uint32_t entry;
    char name[33];      /* always ends with '\0' */
};

enum uimage_result {
    UIMAGE_OK,
    UIMAGE_SHORT,       /* less than 64 bytes, or less data than the header says */
    UIMAGE_BAD_MAGIC,
    UIMAGE_BAD_HEADER,  /* the header's CRC is wrong */
    UIMAGE_BAD_DATA     /* the data's CRC is wrong */
};

/* Check a uImage of len bytes. Don't believe any number in the header before
 * the header's CRC is right. There may be more bytes after the data; ignore
 * them. Fills *out only if the result is UIMAGE_OK. */
enum uimage_result uimage_check(const uint8_t *img, size_t len, struct uimage *out);

/* Find the line that starts with key in extlinux.conf, and copy the rest of
 * this line to value. Spaces and tabs before the key, and between the key and
 * the rest, don't count. The key is the whole first word: "kernel" doesn't
 * find "kernels". The first such line wins, and the last line may end without
 * '\n'. If the text doesn't fit into size bytes, keep the beginning.
 * Returns false if there's no such line; then value is "". */
bool conf_get(const char *conf, const char *key, char *value, size_t size);

/* Find name in the kernel's command line. It's a list of words with spaces
 * between them: "name=value", or only "name" (then value is ""). "root"
 * doesn't find "rootwait". If a name is there twice, the last one wins, like
 * for root= in Linux. If the value doesn't fit, keep the beginning.
 * Returns false if the name isn't there; then value is "". */
bool cmdline_get(const char *cmdline, const char *name, char *value, size_t size);

struct boot_files {
    const char *conf;           /* the text of extlinux.conf */
    const uint8_t *kernel;      /* uImage */
    size_t kernel_len;
    const uint8_t *dtb;         /* system.dtb */
    size_t dtb_len;
};

enum boot_result {
    BOOT_OK,
    BOOT_NO_KERNEL_LINE,        /* extlinux.conf has no "kernel" line */
    BOOT_BAD_KERNEL,            /* uimage_check isn't UIMAGE_OK */
    BOOT_BAD_DTB,               /* wrong magic number, or shorter than its size */
    BOOT_NO_ROOT                /* no "append" line, or no root= with a value */
};

/* Where does the chain break first? Check in the order of the list above. */
enum boot_result boot_check(const struct boot_files *f);

/* Given (crc32.c): CRC-32 as in U-Boot, zip and Ethernet. */
uint32_t crc32_calc(const uint8_t *data, size_t len);

#endif
