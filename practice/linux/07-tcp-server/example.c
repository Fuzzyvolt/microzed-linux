/*
 * Linux 07 - the lesson's example: a clock that you ask over the network.
 * It goes with practice/visual/tcp-server.html, "Code".
 *
 *   make example         build it and run it on the laptop
 *   nc localhost 8000    in a second terminal: prints the time, for example 12:59
 */
#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

static pthread_mutex_t lock =
    PTHREAD_MUTEX_INITIALIZER;
static int min, sec;

static void *clock_run(void *arg)
{
    (void)arg;
    while (1) {
        sleep(1);
        pthread_mutex_lock(&lock);
        sec++;
        if (sec == 60) {
            sec = 0;
            min++;
        }
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(void)
{
    struct sockaddr_in a = { 0 };
    pthread_t t;
    char text[32];
    int ls, c, m, s, n;

    pthread_create(&t, NULL,
                   clock_run, NULL);

    ls = socket(AF_INET,
                SOCK_STREAM, 0);
    a.sin_family = AF_INET;
    a.sin_port = htons(8000);
    if (bind(ls, (void *)&a,
             sizeof a) < 0) {
        perror("bind");
        return 1;
    }
    listen(ls, 5);

    while (1) {
        c = accept(ls, NULL, NULL);
        pthread_mutex_lock(&lock);
        m = min;
        s = sec;
        pthread_mutex_unlock(&lock);
        n = snprintf(text, 32,
            "%02d:%02d\n", m, s);
        send(c, text, (size_t)n, 0);
        close(c);
    }
}
