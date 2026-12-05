/*
 * xadc_read (model solution) - print the Zynq die temperature and VCCINT.
 *
 * The kernel's XADC driver is an IIO driver. IIO makes one folder per
 * device in /sys/bus/iio/devices/, with one small text file per value.
 * This program:
 *   1. finds the folder whose "name" file says "xadc"
 *   2. reads in_temp0_raw, in_temp0_offset, in_temp0_scale
 *      and computes  (raw + offset) * scale  = milli degrees C
 *   3. reads in_voltage0_vccint_raw, in_voltage0_vccint_scale
 *      and computes  raw * scale  = millivolts
 *
 * Build for the board:  make solution
 * Build for the laptop: make native   (reads a fake tree, see README)
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Where IIO devices live. "make native" points this at a fake folder. */
#ifndef IIO_DIR
#define IIO_DIR "/sys/bus/iio/devices"
#endif

#define WANTED_NAME "xadc"
#define PATH_LEN 512
#define TEXT_LEN 64

/*
 * Read a small text file (one sysfs value) into text[].
 * Removes the newline at the end, because sysfs values end with '\n'
 * and "xadc\n" would not compare equal to "xadc".
 * Returns 0 on success, -1 on error.
 */
static int read_text_file(const char *path, char *text, size_t text_size)
{
	FILE *file;
	char *line;
	size_t length;

	file = fopen(path, "r");
	if (file == NULL) {
		return -1;
	}

	line = fgets(text, (int)text_size, file);
	fclose(file);
	if (line == NULL) {
		return -1;
	}

	length = strlen(text);
	if (length > 0 && text[length - 1] == '\n') {
		text[length - 1] = '\0';
	}
	return 0;
}

/*
 * Read one attribute of a device as a number.
 * strtod() accepts all three forms IIO uses: "2618", "-2219", "123.040771484".
 * Returns 0 on success, -1 on error (and prints why).
 */
static int read_number(const char *device_dir, const char *attribute, double *value)
{
	char path[PATH_LEN];
	char text[TEXT_LEN];
	char *end_of_number;

	snprintf(path, sizeof(path), "%s/%s", device_dir, attribute);

	if (read_text_file(path, text, sizeof(text)) != 0) {
		fprintf(stderr, "cannot read %s\n", path);
		return -1;
	}

	*value = strtod(text, &end_of_number);
	if (end_of_number == text) {
		/* strtod did not use a single character: not a number */
		fprintf(stderr, "%s: not a number: '%s'\n", path, text);
		return -1;
	}
	return 0;
}

/*
 * Look at every entry of IIO_DIR and read its "name" file.
 * The entry numbers (iio:device0, iio:device1, ...) depend on the order
 * the drivers were loaded: with the adciio driver loaded, "adcsim" can be
 * iio:device0 and the XADC iio:device1. So we search by name.
 * On success, device_dir holds the folder path and the function returns 0.
 */
static int find_iio_device(const char *wanted_name, char *device_dir, size_t dir_size)
{
	DIR *dir;
	struct dirent *entry;
	char name_path[PATH_LEN];
	char name[TEXT_LEN];
	int found = 0;

	dir = opendir(IIO_DIR);
	if (dir == NULL) {
		perror(IIO_DIR);
		return -1;
	}

	while (found == 0) {
		entry = readdir(dir);
		if (entry == NULL) {
			break;		/* no more entries */
		}

		/* Skip "." and "..". */
		if (entry->d_name[0] == '.') {
			continue;
		}

		snprintf(name_path, sizeof(name_path), "%s/%s/name", IIO_DIR, entry->d_name);
		if (read_text_file(name_path, name, sizeof(name)) != 0) {
			continue;	/* no "name" file: not interesting */
		}

		if (strcmp(name, wanted_name) == 0) {
			snprintf(device_dir, dir_size, "%s/%s", IIO_DIR, entry->d_name);
			found = 1;
		}
	}

	closedir(dir);

	if (found == 0) {
		return -1;
	}
	return 0;
}

static int print_temperature(const char *device_dir)
{
	double raw;
	double offset;
	double scale;
	double millidegrees;
	double degrees;

	if (read_number(device_dir, "in_temp0_raw", &raw) != 0) {
		return -1;
	}
	if (read_number(device_dir, "in_temp0_offset", &offset) != 0) {
		return -1;
	}
	if (read_number(device_dir, "in_temp0_scale", &scale) != 0) {
		return -1;
	}

	/* IIO rule: add the offset first, then multiply by the scale.
	 * For temperature the result is in milli degrees Celsius. */
	millidegrees = (raw + offset) * scale;
	degrees = millidegrees / 1000.0;

	printf("Die temperature: %.1f C   (raw %.0f, offset %.0f, scale %.9f)\n",
	       degrees, raw, offset, scale);
	return 0;
}

static int print_vccint(const char *device_dir)
{
	double raw;
	double scale;
	double millivolts;
	double volts;

	/* Voltage channels have no offset file: value = raw * scale, in mV. */
	if (read_number(device_dir, "in_voltage0_vccint_raw", &raw) != 0) {
		return -1;
	}
	if (read_number(device_dir, "in_voltage0_vccint_scale", &scale) != 0) {
		return -1;
	}

	millivolts = raw * scale;
	volts = millivolts / 1000.0;

	printf("VCCINT:          %.3f V   (raw %.0f, scale %.9f)\n", volts, raw, scale);
	return 0;
}

int main(void)
{
	char device_dir[PATH_LEN];
	int errors = 0;

	if (find_iio_device(WANTED_NAME, device_dir, sizeof(device_dir)) != 0) {
		fprintf(stderr, "no IIO device named '%s' in %s\n", WANTED_NAME, IIO_DIR);
		return 1;
	}
	printf("XADC found at:   %s\n", device_dir);

	if (print_temperature(device_dir) != 0) {
		errors = errors + 1;
	}
	if (print_vccint(device_dir) != 0) {
		errors = errors + 1;
	}

	if (errors > 0) {
		return 1;
	}
	return 0;
}
