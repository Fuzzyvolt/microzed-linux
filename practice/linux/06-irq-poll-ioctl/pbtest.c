/*
 * pbtest (given) - test program for /dev/pbutton: poll() with a timeout,
 * read() of struct pbutton_event records, and the ioctls in pbutton.h.
 *
 * Usage:
 *   pbtest selftest            checks that need no button press (PASS/FAIL)
 *   pbtest wait N [seconds]    wait for N presses with poll(), default 3 in 30 s
 *   pbtest info                print the counters and the debounce time
 *   pbtest reset               PBUTTON_IOC_RESET
 *   pbtest debounce MS         PBUTTON_IOC_SET_DEBOUNCE
 *
 * The exit status is the number of failed checks (0 = all good).
 * Device: /dev/pbutton, or set PBUTTON_DEV=/path.
 *
 * Not an exercise: you write the driver. Read this file to see how user
 * space uses what you write.
 */
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "pbutton.h"

#define POLL_TIMEOUT_MS 5000

static int failures;

static void check(int ok, const char *what, const char *detail)
{
	if (ok) {
		printf("PASS  %s\n", what);
	} else {
		printf("FAIL  %s: %s\n", what, detail);
		failures++;
	}
}

static const char *device_path(void)
{
	const char *path = getenv("PBUTTON_DEV");

	return path ? path : "/dev/pbutton";
}

static int open_device(int flags)
{
	int fd = open(device_path(), flags);

	if (fd < 0) {
		fprintf(stderr, "open %s: %s\n", device_path(), strerror(errno));
		fprintf(stderr, "Is pbutton.ko loaded and bound? (dmesg | grep pbutton)\n");
	}
	return fd;
}

static uint64_t now_ns(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);	/* the clock ktime_get_ns() uses */
	return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

static void on_alarm(int sig)
{
	(void)sig;	/* only here to interrupt read() */
}

/* ---------------- selftest: no button press needed ---------------- */

static int selftest(void)
{
	char detail[128];
	struct pbutton_count c;
	struct pbutton_event ev;
	struct pollfd pfd;
	struct sigaction sa;
	uint32_t ms, old_ms = 20;
	ssize_t n;
	int fd, ret;

	fd = open_device(O_RDWR);
	if (fd < 0)
		return 1;

	printf("Do not press PB1 during the selftest.\n");

	/* 1. An ioctl number the driver does not know. */
	ret = ioctl(fd, _IO(PBUTTON_IOC_MAGIC, 99));
	snprintf(detail, sizeof(detail), "expected -1/ENOTTY, got %d/%s",
		 ret, ret < 0 ? strerror(errno) : "no error");
	check(ret < 0 && errno == ENOTTY, "unknown ioctl -> ENOTTY", detail);

	/* 2. Debounce: read, refuse a value out of range, set, read back. */
	ret = ioctl(fd, PBUTTON_IOC_GET_DEBOUNCE, &old_ms);
	snprintf(detail, sizeof(detail), "ioctl failed: %s", strerror(errno));
	check(ret == 0, "GET_DEBOUNCE", detail);

	ms = PBUTTON_DEBOUNCE_MAX_MS + 1;
	ret = ioctl(fd, PBUTTON_IOC_SET_DEBOUNCE, &ms);
	snprintf(detail, sizeof(detail), "expected -1/EINVAL, got %d/%s",
		 ret, ret < 0 ? strerror(errno) : "no error");
	check(ret < 0 && errno == EINVAL, "SET_DEBOUNCE 1001 ms -> EINVAL", detail);

	ms = 35;
	ret = ioctl(fd, PBUTTON_IOC_SET_DEBOUNCE, &ms);
	ms = 0;
	if (ret == 0)
		ret = ioctl(fd, PBUTTON_IOC_GET_DEBOUNCE, &ms);
	snprintf(detail, sizeof(detail), "ret %d (%s), read back %" PRIu32 " ms",
		 ret, ret < 0 ? strerror(errno) : "ok", ms);
	check(ret == 0 && ms == 35, "SET_DEBOUNCE 35, GET_DEBOUNCE -> 35", detail);
	if (old_ms <= PBUTTON_DEBOUNCE_MAX_MS)
		ioctl(fd, PBUTTON_IOC_SET_DEBOUNCE, &old_ms);	/* put it back */

	/* 3. A bad user pointer: the driver must not crash, but say EFAULT. */
	ret = ioctl(fd, PBUTTON_IOC_GET_COUNT, NULL);
	snprintf(detail, sizeof(detail), "expected -1/EFAULT, got %d/%s",
		 ret, ret < 0 ? strerror(errno) : "no error");
	check(ret < 0 && errno == EFAULT, "GET_COUNT with a NULL pointer -> EFAULT", detail);

	/* 4. Reset, then all counters are 0. */
	ret = ioctl(fd, PBUTTON_IOC_RESET);
	memset(&c, 0xff, sizeof(c));
	if (ret == 0)
		ret = ioctl(fd, PBUTTON_IOC_GET_COUNT, &c);
	snprintf(detail, sizeof(detail), "ret %d (%s), presses %" PRIu32 " edges %"
		 PRIu32 " lost %" PRIu32, ret, ret < 0 ? strerror(errno) : "ok",
		 c.presses, c.edges, c.lost);
	check(ret == 0 && c.presses == 0 && c.edges == 0 && c.lost == 0,
	      "RESET, then GET_COUNT -> 0 0 0", detail);

	/* 5. A buffer smaller than one event. */
	n = read(fd, &ev, 4);
	snprintf(detail, sizeof(detail), "expected -1/EINVAL, got %zd/%s",
		 n, n < 0 ? strerror(errno) : "no error");
	check(n < 0 && errno == EINVAL, "read() of 4 bytes -> EINVAL", detail);

	/* 6. poll() with nothing queued: times out (returns 0). */
	pfd.fd = fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	ret = poll(&pfd, 1, 300);
	snprintf(detail, sizeof(detail), "expected 0 (timeout), got %d, revents 0x%x",
		 ret, pfd.revents);
	check(ret == 0, "poll() 300 ms with no press -> timeout", detail);

	/* 7. Non-blocking read with nothing queued. */
	close(fd);
	fd = open_device(O_RDONLY | O_NONBLOCK);
	if (fd < 0)
		return failures + 1;
	n = read(fd, &ev, sizeof(ev));
	snprintf(detail, sizeof(detail), "expected -1/EAGAIN, got %zd/%s",
		 n, n < 0 ? strerror(errno) : "no error");
	check(n < 0 && errno == EAGAIN, "O_NONBLOCK read() with no press -> EAGAIN", detail);
	close(fd);

	/*
	 * 8. A blocking read() interrupted by a signal. sa_flags = 0 (no
	 * SA_RESTART): the driver's -ERESTARTSYS reaches us as EINTR. With
	 * SA_RESTART the kernel would restart read() and we would wait forever.
	 */
	fd = open_device(O_RDONLY);
	if (fd < 0)
		return failures + 1;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_alarm;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGALRM, &sa, NULL);
	alarm(1);
	n = read(fd, &ev, sizeof(ev));
	alarm(0);
	snprintf(detail, sizeof(detail), "expected -1/EINTR after 1 s, got %zd/%s",
		 n, n < 0 ? strerror(errno) : "no error");
	check(n < 0 && errno == EINTR, "blocking read() + signal -> EINTR (driver: -ERESTARTSYS)",
	      detail);
	close(fd);

	if (failures == 0)
		printf("all good\n");
	else
		printf("%d check(s) failed\n", failures);
	return failures;
}

/* ---------------- wait: poll() for presses ---------------- */

static int wait_presses(int wanted, int seconds)
{
	struct pbutton_event ev[4];
	struct pbutton_count c;
	struct pollfd pfd;
	char detail[128];
	uint64_t start = now_ns(), prev_ts = 0;
	uint32_t last_count = 0;
	int got = 0, have_last = 0;
	ssize_t n;
	int fd, ret, i;

	fd = open_device(O_RDONLY);
	if (fd < 0)
		return 1;

	printf("Press PB1 %d times (%d s).\n", wanted, seconds);
	while (got < wanted) {
		uint64_t elapsed_ms = (now_ns() - start) / 1000000u;
		uint64_t left_ms = (uint64_t)seconds * 1000u;
		int timeout_ms = POLL_TIMEOUT_MS;

		if (elapsed_ms >= left_ms) {
			printf("time is up\n");
			break;
		}
		left_ms -= elapsed_ms;
		if (left_ms < (uint64_t)timeout_ms)
			timeout_ms = (int)left_ms;	/* do not wait past the end */

		pfd.fd = fd;
		pfd.events = POLLIN;
		pfd.revents = 0;
		ret = poll(&pfd, 1, timeout_ms);
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			perror("poll");
			break;
		}
		if (ret == 0) {
			if (timeout_ms == POLL_TIMEOUT_MS)
				printf("no press in %d s, still waiting\n", POLL_TIMEOUT_MS / 1000);
			continue;
		}

		/* Ready. Ask for up to 4 events, plus 8 spare bytes: the
		 * driver must still return whole events only. */
		n = read(fd, ev, sizeof(ev) - 8);
		if (n < 0) {
			perror("read");
			failures++;
			break;
		}
		if (n == 0 || n % (ssize_t)sizeof(ev[0]) != 0) {
			printf("FAIL  read() returned %zd bytes: not a whole number of %zu-byte events\n",
			       n, sizeof(ev[0]));
			failures++;
			break;
		}

		for (i = 0; i < n / (ssize_t)sizeof(ev[0]); i++) {
			uint64_t ts = ev[i].timestamp_ns;
			uint64_t late = now_ns() - ts;

			printf("press %3" PRIu32 "  at %" PRIu64 ".%09" PRIu64 " s",
			       ev[i].count, ts / 1000000000u, ts % 1000000000u);
			if (prev_ts)
				printf("  +%6.3f s", (double)(ts - prev_ts) / 1e9);
			else
				printf("          ");
			printf("  read %.1f ms after the edge\n", (double)late / 1e6);

			if (have_last && ev[i].count != last_count + 1) {
				printf("FAIL  count jumped from %" PRIu32 " to %" PRIu32 "\n",
				       last_count, ev[i].count);
				failures++;
			}
			last_count = ev[i].count;
			have_last = 1;
			prev_ts = ts;
			got++;
		}
	}

	/* The ioctl count must match the last event's count. */
	if (got > 0 && ioctl(fd, PBUTTON_IOC_GET_COUNT, &c) == 0) {
		snprintf(detail, sizeof(detail), "GET_COUNT presses %" PRIu32
			 ", last event count %" PRIu32, c.presses, last_count);
		check(c.presses == last_count, "GET_COUNT matches the last event", detail);
		printf("edges %" PRIu32 " for %" PRIu32 " presses, lost %" PRIu32 "\n",
		       c.edges, c.presses, c.lost);
	}
	if (got < wanted) {
		printf("FAIL  got %d of %d presses\n", got, wanted);
		failures++;
	}
	close(fd);
	return failures;
}

/* ---------------- small commands ---------------- */

static int info(void)
{
	struct pbutton_count c;
	uint32_t ms;
	int fd = open_device(O_RDONLY);

	if (fd < 0)
		return 1;
	if (ioctl(fd, PBUTTON_IOC_GET_COUNT, &c) < 0 ||
	    ioctl(fd, PBUTTON_IOC_GET_DEBOUNCE, &ms) < 0) {
		perror("ioctl");
		close(fd);
		return 1;
	}
	printf("presses %" PRIu32 ", edges %" PRIu32 ", lost %" PRIu32 ", debounce %" PRIu32 " ms\n",
	       c.presses, c.edges, c.lost, ms);
	close(fd);
	return 0;
}

static int simple_ioctl(unsigned long cmd, void *arg, const char *name)
{
	int fd = open_device(O_RDONLY);
	int ret;

	if (fd < 0)
		return 1;
	ret = ioctl(fd, cmd, arg);
	if (ret < 0)
		fprintf(stderr, "%s: %s\n", name, strerror(errno));
	else
		printf("%s: ok\n", name);
	close(fd);
	return ret < 0;
}

static void usage(void)
{
	fprintf(stderr,
		"usage: pbtest selftest\n"
		"       pbtest wait N [seconds]\n"
		"       pbtest info | reset | debounce MS\n");
}

int main(int argc, char *argv[])
{
	uint32_t ms;

	if (argc < 2) {
		usage();
		return 2;
	}
	if (strcmp(argv[1], "selftest") == 0)
		return selftest();
	if (strcmp(argv[1], "wait") == 0)
		return wait_presses(argc > 2 ? atoi(argv[2]) : 3,
				    argc > 3 ? atoi(argv[3]) : 30);
	if (strcmp(argv[1], "info") == 0)
		return info();
	if (strcmp(argv[1], "reset") == 0)
		return simple_ioctl(PBUTTON_IOC_RESET, NULL, "reset");
	if (strcmp(argv[1], "debounce") == 0 && argc > 2) {
		ms = (uint32_t)strtoul(argv[2], NULL, 0);
		return simple_ioctl(PBUTTON_IOC_SET_DEBOUNCE, &ms, "debounce");
	}
	usage();
	return 2;
}
