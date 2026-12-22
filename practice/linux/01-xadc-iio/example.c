/*
 * The worked example of practice/visual/sysfs.html: how fast is each network
 * connection? It runs on the laptop (make example) and on the board
 * (make push-example). The page shows this file exactly, so change both together.
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NET "/sys/class/net"

static int read_value(
    const char *card,
    const char *file,
    char *text, int size)
{
    char path[300];
    snprintf(path, sizeof(path),
        NET "/%s/%s", card, file);

    FILE *f = fopen(path, "r");
    if (f == NULL)
        return -1;
    char *ok = fgets(text, size, f);
    fclose(f);
    if (ok == NULL)
        return -1;
    text[strcspn(text, "\n")] = 0;
    return 0;
}

int main(void)
{
    struct dirent *e;
    char text[32];
    double mbit;

    DIR *d = opendir(NET);
    if (d == NULL)
        return 1;
    for (;;) {
        e = readdir(d);
        if (e == NULL)
            break;
        char *card = e->d_name;
        if (card[0] == '.')
            continue;
        int bad = read_value(card,
            "speed", text, 32);
        if (bad) {
            printf("%s: no speed\n",
                card);
            continue;
        }
        mbit = strtod(text, NULL);
        printf("%s: %.1f MB/s\n",
            card, mbit / 8);
    }
    closedir(d);
    return 0;
}
