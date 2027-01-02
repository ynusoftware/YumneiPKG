#ifndef YPORT_UNISTD_H
#define YPORT_UNISTD_H
#include <stddef.h>
int isatty(int fd);
int close(int fd);
long read(int fd, void *buf, size_t n);
long write(int fd, const void *buf, size_t n);
#endif
