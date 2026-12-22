/*
 * Linux 08 - the lesson's example: a tiny init, the first program that the
 * kernel starts. It goes with practice/visual/boot-chain.html, "Code".
 *
 *   make example         laptop: run it as process 1 of its own small world
 *                        (sudo unshare: your laptop's own processes are not touched)
 *   make push-example    copy it to the board, then start the board with
 *                        init=/root/ex08/example (see README.md)
 */
#include <stdio.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    char line[256];
    FILE *f;
    pid_t shell;

    if (getpid() != 1) {
        puts("I must be process 1");
        return 1;
    }
    puts("Hello from process 1");

    mount("proc", "/proc", "proc",
          0, NULL);
    f = fopen("/proc/cmdline", "r");
    if (f != NULL) {
        if (fgets(line, 256, f))
            printf("Got: %s", line);
        fclose(f);
    }

    shell = fork();
    if (shell == 0) {
        execl("/bin/sh", "sh",
              NULL);
        return 1;
    }
    while (wait(NULL) != shell) {
    }

    puts("Shell ended. Restart!");
    sync();
    reboot(RB_AUTOBOOT);
    return 1;
}
