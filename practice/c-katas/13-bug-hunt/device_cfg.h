/*
 * device_cfg.h - load a small device settings file. Do not change this file.
 *
 * <dir>/device.cfg looks like this:
 *
 *     # pump controller, board 2
 *     name=pump
 *     gain=1200
 *     offset=35
 *     rate_hz=500
 *
 * One key=value per line. Blank lines and lines starting with '#' are
 * skipped. Keys: name (up to 7 characters), gain and offset (0..65535),
 * rate_hz (0..100000).
 *
 * cfg_load() returns 0, or a negative errno:
 *   -ENAMETOOLONG  the path "<dir>/device.cfg" does not fit in the path
 *                  buffer, or a name value has more than 7 characters
 *   -ENOENT, ...   the file can't be opened (the errno fopen() set)
 *   -EINVAL        a line without '=', an unknown key, or a bad number
 *
 * On an error, fields set by earlier lines keep their new values and no
 * other field changes (in particular, a too-long name changes nothing).
 * The file is closed on every path, error or not.
 */
#ifndef DEVICE_CFG_H
#define DEVICE_CFG_H

#include <stdint.h>

#define CFG_FILE_NAME "device.cfg"
#define CFG_NAME_MAX  7u            /* characters, without the '\0' */

typedef struct {
    char name[CFG_NAME_MAX + 1u];   /* up to 7 characters + '\0' */
    uint16_t gain;
    uint16_t offset;
    uint32_t rate_hz;
} device_cfg_t;

int cfg_load(const char *dir, device_cfg_t *cfg);

#endif /* DEVICE_CFG_H */
