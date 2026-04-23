#pragma once

#include <stddef.h>

/* Blocking directory iteration. Call readdir_fd(fd, buf, sizeof(buf)) in a
 * loop; returns bytes written (including terminator) on success, 0 at end
 * of directory, -1 on error. */
long readdir_fd(int fd, char *name_buf, size_t buf_size);
