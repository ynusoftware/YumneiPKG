#ifndef YPORT_STDIO_H
#define YPORT_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
typedef struct YFILE YFILE;
typedef struct YFILE FILE;
extern YFILE *stdin;
extern YFILE *stdout;
extern YFILE *stderr;
int printf(const char *fmt, ...);
int fprintf(YFILE *f, const char *fmt, ...);
int sprintf(char *s, const char *fmt, ...);
int snprintf(char *s, size_t n, const char *fmt, ...);
int vprintf(const char *fmt, va_list ap);
int vfprintf(YFILE *f, const char *fmt, va_list ap);
int vsnprintf(char *s, size_t n, const char *fmt, va_list ap);
int fputc(int c, YFILE *f);
int fputs(const char *s, YFILE *f);
int puts(const char *s);
int fgetc(YFILE *f);
int getchar(void);
int fileno(YFILE *f);
char *fgets(char *s, int n, YFILE *f);
size_t fread(void *ptr, size_t size, size_t nmemb, YFILE *f);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, YFILE *f);
YFILE *fopen(const char *path, const char *mode);
int fclose(YFILE *f);
int fflush(YFILE *f);
int fseek(YFILE *f, long offset, int whence);
long ftell(YFILE *f);
int feof(YFILE *f);
int ferror(YFILE *f);
void perror(const char *s);
int remove(const char *path);
int rename(const char *oldpath, const char *newpath);
#endif
