#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

static int dump_file(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        printf("  open(%s) failed: %d\n", path, fd);
        return 1;
    }
    printf("  --- %s ---\n", path);
    char buf[256];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        write(1, buf, n);
    }
    close(fd);
    return 0;
}

int main(void) {
    printf("Hello from libc!\n");
    printf("Faz 9: reading files out of initrd via the VFS\n\n");

    dump_file("/etc/version");
    dump_file("/etc/greeting.txt");
    dump_file("/readme.txt");
    dump_file("/nonexistent");   /* exercises the error path */

    return 0;
}
