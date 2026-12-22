/*
 * Linux 07 - threads and sockets: model solution.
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
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void store_put(const struct sample *s)
{
    pthread_mutex_lock(&lock);
    newest = *s;
    pthread_mutex_unlock(&lock);
}

void store_get(struct sample *s)
{
    pthread_mutex_lock(&lock);
    *s = newest;
    pthread_mutex_unlock(&lock);
}

int listen_on(uint16_t port)
{
    struct sockaddr_in a = { 0 };
    int on = 1;
    int s = socket(AF_INET, SOCK_STREAM, 0);

    if (s < 0) {
        return -1;
    }
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    /* Without this, bind() fails for about a minute after a restart. */
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0 || listen(s, 5) < 0) {
        close(s);
        return -1;
    }
    return s;
}

int read_line(int fd, char *line, size_t size)
{
    size_t n = 0;

    while (1) {
        char c;
        ssize_t got = read(fd, &c, 1);

        if (got < 0 && errno == EINTR) {
            continue;
        }
        if (got <= 0) {
            return -1;          /* 0: the client left. -1: an error. */
        }
        if (c == '\n') {
            line[n] = '\0';
            return (int)n;
        }
        if (n + 1 < size) {     /* keep one byte for the '\0' */
            line[n] = c;
            n++;
        }
    }
}

void *client_thread(void *arg)
{
    int fd = *(int *)arg;
    char line[32];

    free(arg);
    while (read_line(fd, line, sizeof line) >= 0) {
        struct sample s;
        char out[32];

        store_get(&s);
        if (strcmp(line, "temp") == 0) {
            snprintf(out, sizeof out, "%.1f\n", (double)s.milli_c / 1000.0);
        } else if (strcmp(line, "number") == 0) {
            snprintf(out, sizeof out, "%lu\n", s.number);
        } else {
            snprintf(out, sizeof out, "?\n");
        }
        /* MSG_NOSIGNAL: if the client has left, return an error instead of
         * ending the whole program with SIGPIPE. */
        if (send(fd, out, strlen(out), MSG_NOSIGNAL) < 0) {
            break;
        }
    }
    close(fd);
    return NULL;
}

int serve(int listener)
{
    while (1) {
        pthread_t t;
        int *arg;
        int c = accept(listener, NULL, NULL);

        if (c < 0) {
            if (errno == EINTR || errno == ECONNABORTED) {
                continue;
            }
            return -1;
        }
        arg = malloc(sizeof *arg);      /* each thread gets its own copy */
        if (arg == NULL) {
            close(c);
            continue;
        }
        *arg = c;
        if (pthread_create(&t, NULL, client_thread, arg) != 0) {
            free(arg);
            close(c);
            continue;
        }
        pthread_detach(t);              /* nobody will join it */
    }
}
