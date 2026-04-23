#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>

/* SimpleOS init / shell — single process, no fork()/exec() yet.
 * Built-ins cover the classic day-zero commands. */

#define LINE_MAX 256
static char line[LINE_MAX];

static size_t read_line(void) {
    size_t i = 0;
    while (i < LINE_MAX - 1) {
        char c;
        if (read(0, &c, 1) != 1) continue;

        if (c == '\n' || c == '\r') {
            write(1, "\n", 1);
            line[i] = 0;
            return i;
        }
        if (c == '\b' || c == 127) {             /* backspace              */
            if (i > 0) {
                i--;
                write(1, "\b \b", 3);
            }
            continue;
        }
        if (c < ' ') continue;                     /* drop other controls  */
        line[i++] = c;
        write(1, &c, 1);
    }
    line[i] = 0;
    return i;
}

static int split(char *s, char **argv, int cap) {
    int n = 0;
    while (*s == ' ') s++;
    while (*s && n < cap) {
        argv[n++] = s;
        while (*s && *s != ' ') s++;
        while (*s == ' ') *s++ = 0;
    }
    return n;
}

/* ---------------- built-ins ---------------- */

static int cmd_help(int argc, char **argv) {
    (void) argc; (void) argv;
    printf("SimpleOS shell — built-ins:\n");
    printf("  help           show this text\n");
    printf("  echo ARGS...   write arguments to stdout\n");
    printf("  ls [PATH]      list directory entries (defaults to /)\n");
    printf("  cat PATH       print file contents\n");
    printf("  clear          clear the screen (ANSI)\n");
    printf("  exit           leave the shell\n");
    return 0;
}

static int cmd_echo(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) write(1, " ", 1);
        write(1, argv[i], strlen(argv[i]));
    }
    write(1, "\n", 1);
    return 0;
}

static int cmd_cat(int argc, char **argv) {
    if (argc < 2) { printf("cat: usage: cat PATH\n"); return 1; }
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) { printf("cat: %s: not found\n", argv[1]); return 1; }
    char buf[128];
    long n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        write(1, buf, n);
    }
    close(fd);
    return 0;
}

static int cmd_ls(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "/";
    int fd = open(path, O_RDONLY);
    if (fd < 0) { printf("ls: %s: no such file or directory\n", path); return 1; }

    char name[64];
    int  first = 1;
    long n;
    while ((n = readdir_fd(fd, name, sizeof(name))) > 0) {
        if (!first) write(1, "  ", 2);
        write(1, name, strlen(name));
        first = 0;
    }
    write(1, "\n", 1);
    close(fd);
    return 0;
}

static int cmd_clear(int argc, char **argv) {
    (void) argc; (void) argv;
    /* ANSI: erase screen + cursor to top-left. */
    write(1, "\033[2J\033[H", 7);
    return 0;
}

/* ---------------- dispatcher ---------------- */

int main(void) {
    printf("\nSimpleOS 0.1 shell — type 'help' for commands, 'exit' to leave\n\n");

    for (;;) {
        write(1, "$ ", 2);
        if (read_line() == 0) continue;

        char *argv[16];
        int argc = split(line, argv, 16);
        if (argc == 0) continue;

        if (strcmp(argv[0], "exit") == 0) break;
        else if (strcmp(argv[0], "help")  == 0) cmd_help(argc, argv);
        else if (strcmp(argv[0], "echo")  == 0) cmd_echo(argc, argv);
        else if (strcmp(argv[0], "cat")   == 0) cmd_cat(argc, argv);
        else if (strcmp(argv[0], "ls")    == 0) cmd_ls(argc, argv);
        else if (strcmp(argv[0], "clear") == 0) cmd_clear(argc, argv);
        else printf("%s: command not found\n", argv[0]);
    }

    printf("bye\n");
    return 0;
}
