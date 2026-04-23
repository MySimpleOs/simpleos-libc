#include <unistd.h>
#include <sys/syscall.h>

ssize_t write(int fd, const void *buf, size_t count) {
    return (ssize_t) syscall(SYS_WRITE, fd, (long) buf, (long) count, 0, 0, 0);
}

ssize_t read(int fd, void *buf, size_t count) {
    return (ssize_t) syscall(SYS_READ, fd, (long) buf, (long) count, 0, 0, 0);
}

void _exit(int status) {
    syscall(SYS_EXIT, status, 0, 0, 0, 0, 0);
    for (;;) { __asm__ volatile ("hlt"); }
}
