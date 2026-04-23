#pragma once

#include <stddef.h>

typedef long     ssize_t;
typedef int      pid_t;

ssize_t write(int fd, const void *buf, size_t count);
ssize_t read (int fd, void       *buf, size_t count);

int     close(int fd);

__attribute__((noreturn))
void    _exit(int status);
