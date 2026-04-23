#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/syscall.h>

ssize_t write(int fd, const void *buf, size_t count) {
    return (ssize_t) syscall(SYS_WRITE, fd, (long) buf, (long) count, 0, 0, 0);
}

ssize_t read(int fd, void *buf, size_t count) {
    return (ssize_t) syscall(SYS_READ, fd, (long) buf, (long) count, 0, 0, 0);
}

int open(const char *path, int flags) {
    return (int) syscall(SYS_OPEN, (long) path, flags, 0, 0, 0, 0);
}

int close(int fd) {
    return (int) syscall(SYS_CLOSE, fd, 0, 0, 0, 0, 0);
}

long readdir_fd(int fd, char *name_buf, size_t buf_size) {
    return syscall(SYS_READDIR, fd, (long) name_buf, (long) buf_size, 0, 0, 0);
}

void _exit(int status) {
    syscall(SYS_EXIT, status, 0, 0, 0, 0, 0);
    for (;;) { __asm__ volatile ("hlt"); }
}
