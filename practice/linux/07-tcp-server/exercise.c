/*
 * Linux 07 - threads and sockets: YOUR code goes here.
 * server.h says what each function must do.
 *
 *   make          build it with test.c and run the checks, on the laptop
 *   make run      run the whole server on the laptop
 *   make push     build it for the board and copy it there
 *
 * Stuck? Hints for each function: practice/visual/tcp-server.html, "Your turn".
 */
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "server.h"

static struct sample newest;

void store_put(const struct sample *s)
{
    /* TODO: other threads may read newest at this moment */
    newest = *s;
}

void store_get(struct sample *s)
{
    /* TODO: the same here */
    *s = newest;
}

int listen_on(uint16_t port)
{
    /* TODO */
    (void)port;
    return -1;
}

int read_line(int fd, char *line, size_t size)
{
    /* TODO */
    (void)fd;
    (void)size;
    line[0] = '\0';
    return -1;
}

void *client_thread(void *arg)
{
    int fd = *(int *)arg;

    free(arg);
    /* TODO: answer each line until the client leaves */
    close(fd);
    return NULL;
}

int serve(int listener)
{
    /* TODO */
    (void)listener;
    return -1;
}
