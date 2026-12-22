/*
 * xadc_read (starter) - print the Zynq die temperature and VCCINT.
 *
 * Fill in the TODOs. It compiles as it is; it prints "no IIO device" until
 * find_iio_device() works. Read README.md first. Compare with the model
 * solution when you are done:
 *     diff -u xadc_read.c solution.c
 *
 * Stuck? Hints for each function: practice/visual/sysfs.html, "Your turn".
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
 * (Given: this helper is not the point of the exercise.)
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
 * Read one attribute of a device (for example "in_temp0_raw") as a number.
 * Returns 0 on success, -1 on error.
 */
static int read_number(const char *device_dir, const char *attribute, double *value)
{
	char path[PATH_LEN];
	char text[TEXT_LEN];

	snprintf(path, sizeof(path), "%s/%s", device_dir, attribute);

	if (read_text_file(path, text, sizeof(text)) != 0) {
		fprintf(stderr, "cannot read %s\n", path);
		return -1;
	}

	/* TODO: turn text into a number and store it in *value.
	 *       If text is not a number, print an error and return -1. */
	*value = 0.0;
	return -1;
}

/*
 * Find the IIO device whose "name" file holds wanted_name.
 * On success, device_dir holds the folder path and the function returns 0.
 */
static int find_iio_device(const char *wanted_name, char *device_dir, size_t dir_size)
{
	/* TODO: go through the folders in IIO_DIR and find the one whose file
	 *       "name" holds wanted_name. Write its path into device_dir.
	 *       Return -1 if there is none. Do not assume iio:device0. */
	(void)wanted_name;
	(void)device_dir;
	(void)dir_size;
	return -1;
}

static int print_temperature(const char *device_dir)
{
	double raw;

	/* Given, as an example: */
	if (read_number(device_dir, "in_temp0_raw", &raw) != 0) {
		return -1;
	}

	/* TODO: get the offset and the scale too, and work out the temperature.
	 *       Print it in degrees C with one decimal, and the three values
	 *       you read (README, "Expected output"). Return 0. */
	return -1;
}

static int print_vccint(const char *device_dir)
{
	/* TODO: the same for the voltage in in_voltage0_vccint_*.
	 *       Print volts with three decimals. Return 0. */
	(void)device_dir;
	return -1;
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
