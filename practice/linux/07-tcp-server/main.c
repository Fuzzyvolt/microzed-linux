/*
 * Linux 07 - the server program around your functions. Nothing to change.
 *
 * On the board, the sensor thread reads the chip's temperature (see
 * exercise 01). On a computer without that sensor, it makes values up.
 */
#include <errno.h>
#include <glob.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "server.h"

#define PORT 5007

static char dir[128];       /* the sensor's folder, or "" */

static double read_number(const char *name)
{
    char path[192];
    double v = 0.0;
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "r");
    if (f != NULL) {
        if (fscanf(f, "%lf", &v) != 1) {
            v = 0.0;
        }
        fclose(f);
    }
    return v;
}

static void *sensor_thread(void *arg)
{
    struct sample s = { 0, 0 };

    (void)arg;
    while (1) {
        s.number++;
        if (dir[0] != '\0') {
            s.milli_c = (long)((read_number("in_temp0_raw") + read_number("in_temp0_offset"))
                               * read_number("in_temp0_scale"));
        } else {
            s.milli_c = 45000 + (long)(s.number % 20) * 100;
        }
        store_put(&s);
        sleep(1);
    }
    return NULL;
}

int main(void)
{
    pthread_t t;
    glob_t g;
    int ls;

    if (glob("/sys/bus/iio/devices/iio:device*/in_temp0_raw", 0, NULL, &g) == 0) {
        snprintf(dir, sizeof dir, "%s", g.gl_pathv[0]);
        *strrchr(dir, '/') = '\0';
        globfree(&g);
    }
    if (pthread_create(&t, NULL, sensor_thread, NULL) != 0) {
        fprintf(stderr, "cannot start the sensor thread\n");
        return 1;
    }
    errno = 0;
    ls = listen_on(PORT);
    if (ls < 0) {
        fprintf(stderr, "listen_on returned -1: %s\n",
                errno != 0 ? strerror(errno) : "is it written yet?");
        return 1;
    }
    printf("sensor: %s\nport %d: waiting for clients. Ctrl-C to stop.\n",
           dir[0] != '\0' ? dir : "none, the values are made up", PORT);
    errno = 0;
    serve(ls);
    fprintf(stderr, "serve ended: %s\n",
            errno != 0 ? strerror(errno) : "is it written yet?");
    return 1;
}
