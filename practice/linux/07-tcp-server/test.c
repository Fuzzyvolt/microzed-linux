/*
 * Checks for Linux 07. Do not edit; fix exercise.c instead.
 *
 *   ./test_exercise         all checks
 *   ./race_exercise race    only the parts with several threads (ThreadSanitizer)
 */
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "check.h"
#include "server.h"

/* ---- when something goes badly wrong --------------------------------- */

static void die(const char *text)
{
    ssize_t r = write(1, text, strlen(text));

    (void)r;
    _exit(1);
}

static void on_alarm(int sig)
{
    (void)sig;
    die("  FAIL  STOPPED: this takes too long. Does a loop never end, or does\n"
        "        something wait for a client that sends nothing?\n");
}

static void on_pipe(int sig)
{
    (void)sig;
    die("  FAIL  SIGPIPE: a client left, and writing to it would have ended\n"
        "        the whole server\n");
}

/* ---- helpers: the client side ---------------------------------------- */

static void limit(int fd)
{
    struct timeval tv = { 2, 0 };

    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
}

static void say(int fd, const char *text)
{
    ssize_t r = send(fd, text, strlen(text), MSG_NOSIGNAL);

    (void)r;
}

/* Up to '\n' into buf. "(left)": the server closed it. "(nothing)": no answer. */
static const char *hear(int fd, char *buf, size_t size)
{
    size_t n = 0;

    while (n + 1 < size) {
        ssize_t r = recv(fd, buf + n, 1, 0);

        if (r <= 0) {
            snprintf(buf, size, r == 0 || errno == ECONNRESET ? "(left)" : "(nothing)");
            return buf;
        }
        if (buf[n] == '\n') {
            break;
        }
        n++;
    }
    buf[n] = '\0';
    return buf;
}

static void same(const char *what, const char *want, const char *got)
{
    if (strcmp(want, got) == 0) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected \"%s\", got \"%s\"\n", want, got);
    }
}

static uint16_t port_of(int ls)
{
    struct sockaddr_in a;
    socklen_t len = sizeof a;

    memset(&a, 0, sizeof a);
    getsockname(ls, (struct sockaddr *)&a, &len);
    return ntohs(a.sin_port);
}

static int call_server(uint16_t port)
{
    struct sockaddr_in a = { 0 };
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    limit(fd);
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/* ---- the store -------------------------------------------------------- */

#define ROUNDS 20000

static int torn;

static void *writer(void *arg)
{
    unsigned long i;

    (void)arg;
    for (i = 1; i <= ROUNDS; i++) {
        struct sample s = { i, (long)i * 10 };

        store_put(&s);
    }
    return NULL;
}

static void test_store(void)
{
    struct sample in = { 7, 46900 }, out = { 0, 0 };
    pthread_t t;
    int i;

    check_section("store: put and get");
    store_put(&in);
    store_get(&out);
    check_true("the number comes back", out.number == 7);
    check_true("the temperature comes back", out.milli_c == 46900);

    check_section("store: one thread writes, another one reads");
    in.number = 0;
    in.milli_c = 0;
    store_put(&in);
    pthread_create(&t, NULL, writer, NULL);
    for (i = 0; i < ROUNDS; i++) {
        store_get(&out);
        if (out.milli_c != (long)out.number * 10) {
            torn = 1;
        }
    }
    pthread_join(t, NULL);
    check_false("the number of one sample with the temperature of another", torn);
}

/* ---- read_line -------------------------------------------------------- */

static void *slow_sender(void *arg)
{
    int fd = *(int *)arg;

    say(fd, "te");
    usleep(50000);
    say(fd, "mp\nnum");
    usleep(50000);
    say(fd, "ber\n");
    return NULL;
}

static void test_read_line(void)
{
    char line[16], small[6];
    pthread_t t;
    int p[2];

    socketpair(AF_UNIX, SOCK_STREAM, 0, p);
    limit(p[0]);

    check_section("read_line: whole lines");
    say(p[1], "temp\n");
    check_int("length of \"temp\"", 4, read_line(p[0], line, sizeof line));
    same("the text, without the \\n", "temp", line);
    say(p[1], "\n");
    check_int("an empty line has length 0", 0, read_line(p[0], line, sizeof line));
    same("and is an empty string", "", line);

    check_section("read_line: two lines arrive at once");
    say(p[1], "one\ntwo\n");
    read_line(p[0], line, sizeof line);
    same("the first", "one", line);
    read_line(p[0], line, sizeof line);
    same("the second is still there", "two", line);

    check_section("read_line: lines arrive in pieces: te | mp\\nnum | ber\\n");
    pthread_create(&t, NULL, slow_sender, &p[1]);
    read_line(p[0], line, sizeof line);
    same("first line", "temp", line);
    read_line(p[0], line, sizeof line);
    same("second line", "number", line);
    pthread_join(t, NULL);

    check_section("read_line: an array of 6 bytes");
    say(p[1], "12345\n123456789\nok\n");
    check_int("length with 5 characters", 5, read_line(p[0], small, sizeof small));
    same("5 characters fit", "12345", small);
    check_int("length with 9 characters: cut", 5, read_line(p[0], small, sizeof small));
    same("the beginning is kept", "12345", small);
    read_line(p[0], small, sizeof small);
    same("the rest of the long line is gone", "ok", small);

    check_section("read_line: the client leaves");
    say(p[1], "tem");
    close(p[1]);
    check_int("in the middle of a line", -1, read_line(p[0], line, sizeof line));
    check_int("and again", -1, read_line(p[0], line, sizeof line));
    close(p[0]);
}

/* ---- client_thread ----------------------------------------------------- */

static pthread_t start_client(int p[2])
{
    pthread_t t;
    int *arg = malloc(sizeof *arg);

    socketpair(AF_UNIX, SOCK_STREAM, 0, p);
    limit(p[1]);
    *arg = p[0];
    pthread_create(&t, NULL, client_thread, arg);
    return t;
}

static void test_client(void)
{
    struct sample s = { 17, 46940 };
    char buf[32];
    pthread_t t;
    int p[2];

    store_put(&s);

    check_section("client_thread: questions and answers");
    t = start_client(p);
    say(p[1], "temp\n");
    same("temp", "46.9", hear(p[1], buf, sizeof buf));
    say(p[1], "number\n");
    same("number", "17", hear(p[1], buf, sizeof buf));
    say(p[1], "hello\n");
    same("something else", "?", hear(p[1], buf, sizeof buf));
    say(p[1], "temperature\n");
    same("temperature isn't temp", "?", hear(p[1], buf, sizeof buf));
    s.number = 18;
    s.milli_c = -5200;
    store_put(&s);
    say(p[1], "temp\nnumber\n");
    same("a new sample, below zero", "-5.2", hear(p[1], buf, sizeof buf));
    same("two questions at once", "18", hear(p[1], buf, sizeof buf));

    check_section("client_thread: the client leaves");
    shutdown(p[1], SHUT_WR);
    same("the socket gets closed", "(left)", hear(p[1], buf, sizeof buf));
    pthread_join(t, NULL);
    close(p[1]);

    check_section("client_thread: the client leaves without listening");
    t = start_client(p);
    say(p[1], "temp\ntemp\ntemp\n");
    close(p[1]);
    pthread_join(t, NULL);
    check_record_pass("the program goes on");
}

/* ---- listen_on and serve ------------------------------------------------ */

static void test_listen(void)
{
    int ls, c, d;
    uint16_t port;

    check_section("listen_on");
    ls = listen_on(0);          /* 0: Linux picks a free port */
    check_true("returns a socket", ls >= 0);
    if (ls < 0) {
        return;
    }
    port = port_of(ls);
    close(ls);
    ls = listen_on(port);
    check_int("uses the port that you asked for", port, ls < 0 ? -1 : port_of(ls));
    if (ls < 0) {
        return;
    }
    c = call_server(port);
    check_true("a client can connect", c >= 0);
    d = listen_on(port);
    check_int("the port is taken: -1", -1, d);

    /* The server hangs up first. Its side of the connection then stays for
     * a minute (TIME_WAIT), and that must not stop a restart. */
    if (c >= 0) {
        close(accept(ls, NULL, NULL));
        usleep(20000);
        close(c);
    }
    close(ls);
    usleep(20000);
    ls = listen_on(port);
    check_true("works right after the server was stopped", ls >= 0);
    if (ls >= 0) {
        close(ls);
    }
}

static int serve_result;

static void *run_serve(void *arg)
{
    serve_result = serve(*(int *)arg);
    return NULL;
}

#define CLIENTS 20

static void test_serve(void)
{
    struct sample s = { 5, 21500 };
    int ls = listen_on(0), quiet, c[CLIENTS], i, good = 0;
    char buf[32];
    pthread_t t;

    check_section("serve: a quiet client, and another one");
    if (ls < 0) {
        check_true("listen_on must work first", false);
        return;
    }
    store_put(&s);
    pthread_create(&t, NULL, run_serve, &ls);
    quiet = call_server(port_of(ls));   /* connects and says nothing */
    c[0] = call_server(port_of(ls));
    say(c[0], "temp\n");
    same("the second one doesn't have to wait", "21.5", hear(c[0], buf, sizeof buf));
    say(quiet, "number\n");
    same("the quiet one asks at last", "5", hear(quiet, buf, sizeof buf));
    close(quiet);
    close(c[0]);

    check_section("serve: 20 clients at the same time");
    for (i = 0; i < CLIENTS; i++) {
        c[i] = call_server(port_of(ls));
        say(c[i], "number\n");
    }
    for (i = 0; i < CLIENTS && good == i; i++) {
        good += strcmp(hear(c[i], buf, sizeof buf), "5") == 0;
    }
    check_int("clients with an answer", CLIENTS, good);
    for (i = 0; i < CLIENTS; i++) {
        close(c[i]);
    }

    shutdown(ls, SHUT_RDWR);            /* accept() fails from now on */
    pthread_join(t, NULL);
    check_int("accept() fails for good: -1", -1, serve_result);
    close(ls);
    usleep(100000);                     /* let the client threads end */
}

int main(int argc, char **argv)
{
    signal(SIGALRM, on_alarm);
    signal(SIGPIPE, on_pipe);
    setvbuf(stdout, NULL, _IOLBF, 0);
    alarm(20);
    if (argc > 1 && strcmp(argv[1], "race") == 0) {
        signal(SIGALRM, SIG_DFL);   /* ThreadSanitizer would delay on_alarm */
        printf("\nThe same with ThreadSanitizer. \"data race\" means: a lock is missing.\n");
        test_store();
        test_serve();
        return check_summary();
    }
    test_store();
    test_read_line();
    test_client();
    test_listen();
    test_serve();
    return check_summary();
}
