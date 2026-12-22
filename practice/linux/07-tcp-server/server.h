/*
 * Linux 07 - a small measurement server (threads and sockets).
 *
 *   sensor thread --store_put--> [ newest sample ] --store_get--> client thread 1 <--> laptop
 *                                                  --store_get--> client thread 2 <--> phone
 *                                     main thread: serve() waits for new clients
 *
 * A client sends one word per line. The server answers with one line:
 *
 *   temp      46.9      the newest temperature, in degrees C
 *   number    17        how many samples there were so far
 *   (other)   ?
 */
#ifndef SERVER_H
#define SERVER_H

#include <stddef.h>
#include <stdint.h>

struct sample {
    unsigned long number;   /* 1 for the first sample */
    long milli_c;           /* temperature in 1/1000 degrees C */
};

/* Keep a copy of the newest sample / copy it out again. Many threads call
 * these at the same time. A reader must never get the number of one sample
 * with the temperature of another. */
void store_put(const struct sample *s);
void store_get(struct sample *s);

/* Open a TCP socket that waits for clients on this port, on all network
 * interfaces. It must also work right after the server was stopped.
 * Returns the socket, or -1. */
int listen_on(uint16_t port);

/* Read one line, up to '\n', and store it as a string without the '\n'.
 * If it doesn't fit into size bytes, keep the beginning and drop the rest.
 * Returns the length of the string, or -1 if the client left or on an
 * error. TCP may deliver the line in pieces, or two lines at once. */
int read_line(int fd, char *line, size_t size);

/* The thread for one client. arg points to its socket number, an int from
 * malloc(), and this thread frees it. Answer each line until the client
 * leaves, then close the socket. A client that leaves early must not end
 * the program. Returns NULL. */
void *client_thread(void *arg);

/* Wait for clients, and start a client_thread for each one. No client has
 * to wait for another. Returns -1 when accept() fails for good. */
int serve(int listener);

#endif
