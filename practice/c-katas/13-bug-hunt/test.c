/*
 * Tests for kata 13 - bug hunt. Do not edit; fix exercise.c instead.
 *
 * Each section names the tool to use. The FAIL lines describe what you
 * would see from outside (a symptom), not where the bug is.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE                 /* REG_RIP, for the fault handler */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

#include "check.h"
#include "device_cfg.h"

static const char *g_program = "test_exercise";
static char g_dir[] = "/tmp/kata13-XXXXXX";
static char g_file[64];

/* ---------------- a fault handler, like firmware has ---------------- */

/*
 * A microcontroller's HardFault handler, or the Linux kernel's oops,
 * prints the program counter (PC) where the CPU stopped. With the ELF file
 * that was built with -g, addr2line turns that number into file:line.
 * This handler does the same for a crash in this test program.
 */
static void on_fault(int sig, siginfo_t *info, void *context)
{
    char text[400];
    unsigned long pc = 0;
    int len;

#if defined(__x86_64__)
    pc = (unsigned long)((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
    pc = (unsigned long)((ucontext_t *)context)->uc_mcontext.pc;
#else
    (void)context;
#endif
    len = snprintf(text, sizeof(text),
                   "\n*** FAULT: signal %d (%s), bad address %p\n"
                   "*** pc = 0x%lx\n"
                   "*** find the line:  addr2line -f -e %s 0x%lx\n",
                   sig, sig == SIGSEGV ? "SIGSEGV" : "SIGBUS", info->si_addr,
                   pc, g_program, pc);
    if (len > 0) {
        ssize_t ignored = write(STDOUT_FILENO, text, (size_t)len);
        (void)ignored;
    }
    unlink(g_file);                 /* tidy up /tmp, then stop */
    rmdir(g_dir);
    _exit(3);
}

static void install_fault_handler(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
}

/* ---------------- helpers ---------------- */

static void write_cfg(const char *text)
{
    FILE *f = fopen(g_file, "w");

    if (f == NULL) {
        printf("  (could not create %s: %s)\n", g_file, strerror(errno));
        exit(2);
    }
    fputs(text, f);
    fclose(f);
}

/* The lowest free file descriptor. It goes up by one for every fd leaked. */
static int lowest_free_fd(void)
{
    int fd = open("/dev/null", O_RDONLY);

    if (fd >= 0) {
        close(fd);
    }
    return fd;
}

static void fresh_cfg(device_cfg_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    memcpy(cfg->name, "old", 4);
}

static void check_rc(const char *what, int expected, int actual)
{
    if (expected == actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected %d (%s), got %d (%s)\n", expected, strerror(-expected),
               actual, actual == 0 ? "success" : strerror(-actual));
    }
}

/* ---------------- 1: strace ---------------- */

static void test_open(void)
{
    device_cfg_t cfg;
    char long_dir[400];
    int before;
    int rc;

    check_section("1. the file is there, but cfg_load can't open it   (tool: strace)");
    write_cfg("# pump controller, board 2\nname=pump\ngain=1200\noffset=35\nrate_hz=500\n");
    printf("  info  the test wrote %s\n", g_file);

    fresh_cfg(&cfg);
    before = lowest_free_fd();
    rc = cfg_load(g_dir, &cfg);
    check_rc("cfg_load on a good file", 0, rc);
    check_int("gain", 1200, cfg.gain);
    check_int("offset", 35, cfg.offset);
    check_int("rate_hz", 500, (long)cfg.rate_hz);
    check_true("name is \"pump\"", strcmp(cfg.name, "pump") == 0);
    check_int("file descriptors left open", 0, lowest_free_fd() - before);

    memset(long_dir, 'a', sizeof(long_dir));
    long_dir[0] = '/';
    long_dir[sizeof(long_dir) - 1] = '\0';
    fresh_cfg(&cfg);
    rc = cfg_load(long_dir, &cfg);
    check_rc("a 399-character directory: path too long, not some other file", -ENAMETOOLONG, rc);
}

/* ---------------- 2: gdb watchpoint ---------------- */

static void test_name_too_long(void)
{
    device_cfg_t cfg;
    int rc;

    check_section("2. a setting changes on its own   (tool: gdb watchpoint on cfg->gain)");
    write_cfg("gain=1200\noffset=35\nname=pressure01\nrate_hz=500\n");
    fresh_cfg(&cfg);
    rc = cfg_load(g_dir, &cfg);
    check_int("gain (set to 1200 by line 1, and no later line sets it)", 1200, cfg.gain);
    check_int("offset (set to 35 by line 2)", 35, cfg.offset);
    check_rc("name=pressure01 is 10 characters, more than 7", -ENAMETOOLONG, rc);
    check_true("name left as it was (\"old\")", memcmp(cfg.name, "old", 4) == 0);

    write_cfg("gain=1200\nname=sensor1\n");
    fresh_cfg(&cfg);
    rc = cfg_load(g_dir, &cfg);
    check_rc("name=sensor1: exactly 7 characters is allowed", 0, rc);
    check_true("name is \"sensor1\"", strcmp(cfg.name, "sensor1") == 0);
    check_int("gain still 1200", 1200, cfg.gain);

    write_cfg("gain=1200\nname=pressure\n");
    fresh_cfg(&cfg);
    rc = cfg_load(g_dir, &cfg);
    check_rc("name=pressure: 8 characters is one too many", -ENAMETOOLONG, rc);
    check_int("gain still 1200", 1200, cfg.gain);
}

/* ---------------- 3: valgrind --track-fds ---------------- */

static void test_unknown_key(void)
{
    device_cfg_t cfg;
    int before;
    int rc;
    int i;

    check_section("3. a daemon that runs out of files after a few days   "
                  "(tool: valgrind --track-fds=yes)");
    write_cfg("gain=1200\ncolour=blue\n");
    before = lowest_free_fd();
    for (i = 0; i < 10; i++) {
        fresh_cfg(&cfg);
        rc = cfg_load(g_dir, &cfg);
    }
    check_rc("unknown key \"colour\"", -EINVAL, rc);
    check_int("file descriptors left open after 10 failed loads", 0, lowest_free_fd() - before);
}

/* ---------------- 4: addr2line / gdb backtrace ---------------- */

static void test_missing_equals(void)
{
    device_cfg_t cfg;
    int before;
    int rc;

    check_section("4. a typo in the file crashes the program   (tool: addr2line, or gdb + bt)");
    write_cfg("gain=1200\nrate_hz 500\n");
    fresh_cfg(&cfg);
    before = lowest_free_fd();
    rc = cfg_load(g_dir, &cfg);
    check_rc("line \"rate_hz 500\" (no '=')", -EINVAL, rc);
    check_int("gain from line 1 kept", 1200, cfg.gain);
    check_int("file descriptors left open", 0, lowest_free_fd() - before);
}

int main(int argc, char **argv)
{
    int result;

    (void)argc;
    g_program = argv[0];
    install_fault_handler();
    setvbuf(stdout, NULL, _IONBF, 0);       /* every line out at once, even before a crash */

    if (mkdtemp(g_dir) == NULL) {
        printf("could not create a directory in /tmp: %s\n", strerror(errno));
        return 2;
    }
    snprintf(g_file, sizeof(g_file), "%s/%s", g_dir, CFG_FILE_NAME);

    printf("Kata 13 - bug hunt\n");
    test_open();
    test_name_too_long();
    test_unknown_key();
    test_missing_equals();
    result = check_summary();

    unlink(g_file);
    rmdir(g_dir);
    return result;
}
