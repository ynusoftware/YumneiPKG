#ifndef YPORT_ERRNO_H
#define YPORT_ERRNO_H
extern int y_errno;
#define errno y_errno
#define EDOM 33
#define ERANGE 34
#define ENOENT 2
#define EIO 5
#define ENOMEM 12
#define EINVAL 22
#define EINTR 4
#endif
