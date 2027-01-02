/* Freestanding Yumnei YEX port layer for the Y_ interpreter. */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "math.h"
#include "time.h"
#include "errno.h"

enum { SYS_EXIT, SYS_WRITE, SYS_ARGS, SYS_READ, SYS_SAVE, SYS_LIST,
       SYS_KEY, SYS_INFO, SYS_CLEAR, SYS_EXISTS, SYS_SCREEN, SYS_EXEC,
       SYS_COLOR, SYS_STATUS, SYS_MKDIR, SYS_REMOVE, SYS_MOUNT, SYS_UPDATE,
       SYS_DOWNLOAD = 18, SYS_YPKG_INSTALL = 19, SYS_BLOCKS = 20,
       SYS_CDCHK = 21, SYS_PREAD = 22, SYS_APPEND = 23 };

static long ysys(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "memory");
    return r;
}
static long y_write_all(int fd, const void *buffer, size_t length)
{
    const unsigned char *p = buffer;
    size_t done = 0;
    while (done < length) {
        size_t chunk = length - done;
        if (chunk > 4096u) chunk = 4096u;
        long r = ysys(SYS_WRITE, fd, (long)(p + done), (long)chunk);
        if (r < 0) return -1;
        done += chunk;
    }
    return (long)length;
}

/* ---------------- string/memory ---------------- */
void *memcpy(void *d, const void *s, size_t n)
{
    unsigned char *dd = d; const unsigned char *ss = s;
    while (n--) *dd++ = *ss++;
    return d;
}
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *dd = d; const unsigned char *ss = s;
    if (dd < ss) while (n--) *dd++ = *ss++;
    else { dd += n; ss += n; while (n--) *--dd = *--ss; }
    return d;
}
void *memset(void *d, int c, size_t n)
{
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    while (n--) { if (*x != *y) return (int)*x - (int)*y; ++x; ++y; }
    return 0;
}
void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;
    while (n--) { if (*p == (unsigned char)c) return (void *)p; ++p; }
    return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s && s[n]) ++n; return n; }
int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
int strncmp(const char *a, const char *b, size_t n)
{
    while (n && *a && *a == *b) { ++a; ++b; --n; }
    return n ? (int)(unsigned char)*a - (int)(unsigned char)*b : 0;
}
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) {} return r; }
char *strncpy(char *d, const char *s, size_t n)
{
    char *r = d;
    while (n && (*d++ = *s++)) --n;
    while (n--) *d++ = 0;
    return r;
}
char *strcat(char *d, const char *s) { char *r = d; while (*d) ++d; while ((*d++ = *s++)) {} return r; }
char *strncat(char *d, const char *s, size_t n)
{
    char *r = d; while (*d) ++d;
    while (n-- && *s) *d++ = *s++;
    *d = 0; return r;
}
char *strchr(const char *s, int c)
{
    do { if (*s == (char)c) return (char *)s; } while (*s++);
    return 0;
}
char *strrchr(const char *s, int c)
{
    const char *last = 0;
    do { if (*s == (char)c) last = s; } while (*s++);
    return (char *)last;
}
char *strstr(const char *h, const char *n)
{
    size_t nl = strlen(n);
    if (!nl) return (char *)h;
    for (; *h; ++h) if (!strncmp(h, n, nl)) return (char *)h;
    return 0;
}
size_t strspn(const char *s, const char *accept)
{
    size_t n = 0;
    for (; s[n]; ++n) if (!strchr(accept, s[n])) break;
    return n;
}
size_t strcspn(const char *s, const char *reject)
{
    size_t n = 0;
    for (; s[n]; ++n) if (strchr(reject, s[n])) break;
    return n;
}

/* ---------------- heap ---------------- */
#define HEAP_SIZE (3072u * 1024u)
static unsigned char heap[HEAP_SIZE] __attribute__((aligned(16)));
struct HBlock { size_t size; int free; struct HBlock *next; unsigned char align_pad[8]; };
#define HB_SIZE (sizeof(struct HBlock))
static struct HBlock *heap_head;
static void heap_init(void)
{
    heap_head = (struct HBlock *)heap;
    heap_head->size = HEAP_SIZE - HB_SIZE;
    heap_head->free = 1;
    heap_head->next = 0;
}
static struct HBlock *heap_block(void *p) { return (struct HBlock *)((unsigned char *)p - HB_SIZE); }
void *malloc(size_t size)
{
    if (!heap_head) heap_init();
    size = (size + 15u) & ~(size_t)15u;
    for (struct HBlock *b = heap_head; b; b = b->next) {
        if (b->free && b->size >= size) {
            if (b->size >= size + HB_SIZE + 32u) {
                struct HBlock *n = (struct HBlock *)((unsigned char *)(b + 1) + size);
                n->size = b->size - size - HB_SIZE;
                n->free = 1; n->next = b->next;
                b->next = n; b->size = size;
            }
            b->free = 0;
            return b + 1;
        }
    }
    return 0;
}
void *calloc(size_t n, size_t size)
{
    size_t total = n * size;
    void *p = malloc(total);
    if (p) memset(p, 0, total);
    return p;
}
void free(void *p)
{
    if (!p) return;
    struct HBlock *b = heap_block(p);
    b->free = 1;
    for (struct HBlock *c = heap_head; c && c->next;) {
        if (c->free && c->next->free) {
            c->size += HB_SIZE + c->next->size;
            c->next = c->next->next;
        } else c = c->next;
    }
}
void *realloc(void *p, size_t size)
{
    if (!p) return malloc(size);
    if (!size) { free(p); return 0; }
    struct HBlock *b = heap_block(p);
    if (b->size >= size) return p;
    void *n = malloc(size);
    if (!n) return 0;
    size_t copy = b->size < size ? b->size : size;
    memcpy(n, p, copy);
    free(p);
    return n;
}
char *strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *r = malloc(n);
    if (r) memcpy(r, s, n);
    return r;
}
char *strerror(int err)
{
    switch (err) {
    case ENOENT: return "no such file";
    case EIO: return "I/O error";
    case ENOMEM: return "out of memory";
    case EINVAL: return "invalid argument";
    case EINTR: return "interrupted";
    case EDOM: return "domain";
    case ERANGE: return "range";
    default: return "error";
    }
}
void exit(int status) { ysys(SYS_EXIT, status, 0, 0); for (;;) {} }
void abort(void) { exit(134); }
char *getenv(const char *name) { (void)name; return 0; }
int y_errno;

int atoi(const char *s) { return (int)strtol(s, 0, 10); }
long atol(const char *s) { return strtol(s, 0, 10); }
double atof(const char *s) { return strtod(s, 0); }
long strtol(const char *s, char **end, int base)
{
    while (*s == ' ' || *s == '\t') ++s;
    int neg = 0;
    if (*s == '-') { neg = 1; ++s; } else if (*s == '+') ++s;
    if (!base) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
        else base = 10;
    }
    long v = 0;
    for (;;) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else break;
        if (d >= base) break;
        v = v * base + d; ++s;
    }
    if (end) *end = (char *)s;
    return neg ? -v : v;
}
double strtod(const char *s, char **end)
{
    while (*s == ' ' || *s == '\t') ++s;
    int neg = 0;
    if (*s == '-') { neg = 1; ++s; } else if (*s == '+') ++s;
    double whole = 0;
    while (*s >= '0' && *s <= '9') whole = whole * 10.0 + (*s++ - '0');
    double frac = 0, scale = 1;
    if (*s == '.') { ++s; while (*s >= '0' && *s <= '9') { frac = frac * 10.0 + (*s++ - '0'); scale *= 10.0; } }
    double v = whole + frac / scale;
    if (*s == 'e' || *s == 'E') {
        ++s; int eneg = 0, ev = 0;
        if (*s == '-') { eneg = 1; ++s; } else if (*s == '+') ++s;
        while (*s >= '0' && *s <= '9') ev = ev * 10 + (*s++ - '0');
        double p = 1;
        while (ev--) p *= 10.0;
        if (eneg) v /= p; else v *= p;
    }
    if (end) *end = (char *)s;
    return neg ? -v : v;
}
int rand(void) { static unsigned seed = 123456789; seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) & 32767u); }
void srand(unsigned seed) { (void)seed; }

/* ---------------- math ---------------- */
double fabs(double x) { return x < 0 ? -x : x; }
double fmin(double x, double y) { return x < y ? x : y; }
double fmax(double x, double y) { return x > y ? x : y; }
double floor(double x)
{
    long long i = (long long)x;
    return (double)(i - (x < (double)i ? 1 : 0));
}
double ceil(double x) { return -floor(-x); }
double trunc(double x) { return x < 0 ? ceil(x) : floor(x); }
double fmod(double x, double y)
{
    if (y == 0) return 0;
    long long q = (long long)(x / y);
    return x - (double)q * y;
}
double sqrt(double x)
{
    if (x <= 0) return 0;
    double r = x;
    for (int i = 0; i < 40; ++i) r = 0.5 * (r + x / r);
    return r;
}
double cbrt(double x)
{
    int neg = x < 0; if (neg) x = -x;
    double r = x ? x : 1;
    for (int i = 0; i < 40; ++i) r = (2 * r + x / (r * r)) / 3;
    return neg ? -r : r;
}
double exp(double x)
{
    if (x > 709) return 1e308;
    if (x < -709) return 0;
    const double ln2 = 0.6931471805599453;
    long k = (long)floor(x / ln2 + 0.5);
    double r = x - (double)k * ln2;
    double term = 1, sum = 1;
    for (int i = 1; i < 40; ++i) { term *= r / i; sum += term; }
    double p = 1;
    if (k >= 0) for (long i = 0; i < k; ++i) p *= 2;
    else for (long i = 0; i < -k; ++i) p /= 2;
    return sum * p;
}
double log(double x)
{
    if (x <= 0) return -1e308;
    int e = 0;
    while (x >= 1.0) { x *= 0.5; ++e; }
    while (x < 0.5) { x *= 2.0; --e; }
    double y = (x - 1) / (x + 1), y2 = y * y, term = y, sum = 0;
    for (int i = 1; i < 80; i += 2) { sum += term / i; term *= y2; }
    return 2 * sum + e * 0.6931471805599453;
}
double log2(double x) { return log(x) / 0.6931471805599453; }
double log10(double x) { return log(x) / 2.302585092994046; }
double pow(double x, double y)
{
    if (y == 0) return 1;
    if (x == 0) return 0;
    if (y == floor(y) && fabs(y) < 1e6) {
        long n = (long)y; int neg = n < 0; if (neg) n = -n;
        double r = 1, b = x;
        while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
        return neg ? 1 / r : r;
    }
    return exp(y * log(x < 0 ? -x : x));
}
static double trig_reduce(double x)
{
    const double pi = 3.14159265358979323846;
    return fmod(x, 2 * pi);
}
double sin(double x)
{
    x = trig_reduce(x);
    double term = x, sum = x, x2 = x * x;
    for (int i = 1; i < 18; ++i) { term *= -x2 / ((2 * i) * (2 * i + 1)); sum += term; }
    return sum;
}
double cos(double x)
{
    x = trig_reduce(x);
    double term = 1, sum = 1, x2 = x * x;
    for (int i = 1; i < 18; ++i) { term *= -x2 / ((2 * i - 1) * (2 * i)); sum += term; }
    return sum;
}
double tan(double x) { double c = cos(x); return c ? sin(x) / c : 0; }
double atan(double x)
{
    int neg = x < 0; if (neg) x = -x;
    int inv = x > 1; if (inv) x = 1 / x;
    double x2 = x * x, term = x, sum = x;
    for (int i = 1; i < 60; ++i) { term *= -x2; sum += term / (2 * i + 1); }
    if (inv) sum = 1.5707963267948966 - sum;
    return neg ? -sum : sum;
}
double atan2(double y, double x)
{
    if (x > 0) return atan(y / x);
    if (x < 0) return y >= 0 ? atan(y / x) + 3.141592653589793 : atan(y / x) - 3.141592653589793;
    return y > 0 ? 1.5707963267948966 : y < 0 ? -1.5707963267948966 : 0;
}
double asin(double x) { return atan2(x, sqrt(1 - x * x)); }
double acos(double x) { return 1.5707963267948966 - asin(x); }
double hypot(double x, double y)
{
    double ax = fabs(x), ay = fabs(y);
    if (ax < ay) { double t = ax; ax = ay; ay = t; }
    return ax ? ax * sqrt(1 + (ay / ax) * (ay / ax)) : 0;
}
double round(double x) { return x < 0 ? ceil(x - 0.5) : floor(x + 0.5); }

time_t time(time_t *t) { if (t) *t = 0; return 0; }
clock_t clock(void) { return 0; }
int nanosleep(const struct timespec *req, struct timespec *rem) { (void)req; if (rem) *rem = (struct timespec){0,0}; return 0; }
struct tm *localtime(const time_t *t) { (void)t; static struct tm tm0; return &tm0; }
int isatty(int fd) { (void)fd; return 0; } /* Yumnei console has no ANSI escapes */
int close(int fd) { (void)fd; return 0; }
long read(int fd, void *buf, size_t n) { (void)fd; (void)buf; (void)n; return 0; }
long write(int fd, const void *buf, size_t n) { return y_write_all(fd, buf, n); }

/* ---------------- stdio ---------------- */
struct YFILE {
    int fd, used, cap, pos, error, eof, writable;
    char path[220];
    unsigned char *buf;
};
static YFILE y_stdin = {0,0,0,0,0,0,0,"",0};
static YFILE y_stdout = {1,0,0,0,0,0,0,"",0};
static YFILE y_stderr = {2,0,0,0,0,0,0,"",0};
YFILE *stdin = &y_stdin, *stdout = &y_stdout, *stderr = &y_stderr;
static unsigned char sys_chunk[65536];

static int file_flush(YFILE *f)
{
    if (!f || f->fd >= 0 || !f->writable || !f->path[0]) return 0;
    long r = ysys(SYS_SAVE, (long)f->path, (long)f->buf, f->used);
    return r == 0 ? 0 : EOF;
}
int fflush(YFILE *f) { return file_flush(f); }
YFILE *fopen(const char *path, const char *mode)
{
    static YFILE pool[12];
    if (!path || !mode) return 0;
    int readm = mode[0] == 'r', writem = mode[0] == 'w' || mode[0] == 'a';
    int plus = strchr(mode, '+') != 0;
    if (!readm && !writem) return 0;
    YFILE *f = 0;
    for (unsigned i = 0; i < sizeof(pool)/sizeof(pool[0]); ++i) if (!pool[i].buf && pool[i].fd == -99) { f = &pool[i]; break; }
    if (!f) for (unsigned i = 0; i < sizeof(pool)/sizeof(pool[0]); ++i) if (!pool[i].path[0] && pool[i].fd == 0 && !pool[i].buf) { f = &pool[i]; break; }
    if (!f) return 0;
    memset(f, 0, sizeof(*f));
    f->fd = -1; f->writable = writem || plus;
    size_t pl = strlen(path); if (pl >= sizeof(f->path)) return 0;
    memcpy(f->path, path, pl + 1);
    if (readm || (plus && mode[0] != 'w') || mode[0] == 'a') {
        /* Stream the file in 4 KiB SYS_PREAD chunks (SYS_READ is whole-file). */
        size_t cap = 8192, used = 0;
        unsigned char *buf = malloc(cap);
        if (!buf) return 0;
        long offset = 0;
        for (;;) {
            long n = ysys(SYS_PREAD, (long)path, (long)sys_chunk, offset);
            if (n < 0) {
                if (mode[0] == 'r' && offset == 0) { free(buf); return 0; }
                break;
            }
            if (n == 0) break;
            if (used + (size_t)n + 1 > cap) {
                size_t ncap = cap;
                while (used + (size_t)n + 1 > ncap) ncap *= 2;
                unsigned char *nb = realloc(buf, ncap);
                if (!nb) { free(buf); return 0; }
                buf = nb; cap = ncap;
            }
            memcpy(buf + used, sys_chunk, (size_t)n);
            used += (size_t)n;
            offset += n;
        }
        buf[used] = 0;
        f->buf = buf;
        f->used = (int)used; f->cap = (int)cap;
        if (mode[0] == 'a') f->pos = f->used;
    } else {
        f->cap = 4096; f->buf = malloc(f->cap);
        if (!f->buf) return 0;
    }
    return f;
}
int fclose(YFILE *f)
{
    if (!f || f == stdin || f == stdout || f == stderr) return 0;
    file_flush(f);
    if (f->buf) free(f->buf);
    memset(f, 0, sizeof(*f));
    f->fd = 0;
    return 0;
}
int fseek(YFILE *f, long off, int whence)
{
    if (!f || f->fd >= 0) return -1;
    long base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? f->pos : f->used;
    long p = base + off;
    if (p < 0 || p > f->used) return -1;
    f->pos = (int)p; f->eof = 0;
    return 0;
}
long ftell(YFILE *f) { return f && f->fd < 0 ? f->pos : -1; }
int feof(YFILE *f) { return f ? f->eof : 1; }
int ferror(YFILE *f) { return f ? f->error : 1; }
int fputc(int c, YFILE *f)
{
    unsigned char b = (unsigned char)c;
    if (!f) return EOF;
    if (f->fd >= 0) return y_write_all(f->fd, &b, 1) == 1 ? c : EOF;
    if (!f->writable) return EOF;
    if (f->used + 1 > f->cap) {
        int nc = f->cap * 2; if (nc < f->used + 1) nc = f->used + 4096;
        unsigned char *nb = realloc(f->buf, nc); if (!nb) { f->error = 1; return EOF; }
        f->buf = nb; f->cap = nc;
    }
    f->buf[f->used++] = b;
    if (f->pos == f->used - 1) f->pos = f->used;
    return c;
}
int fputs(const char *s, YFILE *f)
{
    size_t n = strlen(s);
    if (f && f->fd >= 0) return y_write_all(f->fd, s, n) >= 0 ? (int)n : EOF;
    while (*s) if (fputc((unsigned char)*s++, f) == EOF) return EOF;
    return (int)n;
}
int puts(const char *s) { fputs(s, stdout); fputc('\n', stdout); return 0; }
size_t fwrite(const void *ptr, size_t size, size_t nmemb, YFILE *f)
{
    size_t n = size * nmemb;
    const unsigned char *p = ptr;
    if (f && f->fd >= 0) return y_write_all(f->fd, p, n) >= 0 ? nmemb : 0;
    for (size_t i = 0; i < n; ++i) if (fputc(p[i], f) == EOF) return i / size;
    return nmemb;
}
size_t fread(void *ptr, size_t size, size_t nmemb, YFILE *f)
{
    size_t want = size * nmemb, got = 0;
    unsigned char *out = ptr;
    if (!f || f->fd >= 0) return 0;
    while (got < want && f->pos < f->used) { out[got++] = f->buf[f->pos++]; }
    if (got < want) f->eof = 1;
    return size ? got / size : 0;
}
int fgetc(YFILE *f)
{
    if (!f || f->fd >= 0) return EOF;
    if (f->pos >= f->used) { f->eof = 1; return EOF; }
    return f->buf[f->pos++];
}
static int yport_password_mode;
void yport_set_password(int hidden) { yport_password_mode = hidden; }
int getchar(void)
{
    /* Emulate a canonical terminal line: Yumnei's SYS_KEY is raw and does
       not echo. Collect a full line here so backspace editing works and so
       password prompts can suppress echo. The completed line (including
       '\n') is then handed back one character at a time to Y_. */
    static char line[1024];
    static unsigned len, pos;
    if (pos >= len) {
        len = 0; pos = 0;
        for (;;) {
            long key = ysys(SYS_KEY, 0, 0, 0);
            if (key < 0) return EOF;
            int c = (int)key;
            if (c == '\r') c = '\n';
            if (c == '\n') {
                if (len < sizeof(line)) line[len++] = '\n';
                y_write_all(1, "\n", 1);
                break;
            }
            if (c == '\b' || c == 127) {
                if (len && line[len - 1] != '\n') {
                    --len;
                    if (!yport_password_mode) y_write_all(1, "\b \b", 3);
                }
                continue;
            }
            if (c >= 32 && c < 127 && len + 1u < sizeof(line)) {
                line[len++] = (char)c;
                if (!yport_password_mode) y_write_all(1, (char[1]){(char)c}, 1);
            }
        }
    }
    return (unsigned char)line[pos++];
}
int fileno(YFILE *f) { return f ? f->fd : -1; }
char *fgets(char *s, int n, YFILE *f)
{
    if (!f || n <= 0) return 0;
    int i = 0;
    while (i + 1 < n) {
        int c = fgetc(f);
        if (c == EOF) break;
        s[i++] = (char)c;
        if (c == '\n') break;
    }
    if (!i) return 0;
    s[i] = 0;
    return s;
}
void perror(const char *s)
{
    if (s && *s) { fputs(s, stderr); fputs(": ", stderr); }
    fputs("I/O error\n", stderr);
}
int remove(const char *path) { return ysys(SYS_REMOVE, (long)path, 0, 0) == 0 ? 0 : -1; }
int rename(const char *o, const char *n)
{
    (void)o; (void)n;
    return -1; /* not needed by the Y_ interpreter */
}

/* ---------------- printf ---------------- */
struct PF { char *buf; size_t cap, len; };
static void pf_put(struct PF *p, char c)
{
    if (p->buf && p->len + 1 < p->cap) p->buf[p->len] = c;
    ++p->len;
}
static void pf_str(struct PF *p, const char *s, int width, int left, int precision)
{
    size_t n = strlen(s);
    if (precision >= 0 && (size_t)precision < n) n = precision;
    int pad = width > (int)n ? width - (int)n : 0;
    if (!left) while (pad-- > 0) pf_put(p, ' ');
    for (size_t i = 0; i < n; ++i) pf_put(p, s[i]);
    if (left) while (pad-- > 0) pf_put(p, ' ');
}
static void pf_uint(struct PF *p, unsigned long long v, int base, int upper, int width, int zero)
{
    char tmp[32]; int n = 0;
    const char *d = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (!v) tmp[n++] = '0';
    while (v) { tmp[n++] = d[v % base]; v /= base; }
    int pad = width > n ? width - n : 0;
    while (pad-- > 0) pf_put(p, zero ? '0' : ' ');
    while (n) pf_put(p, tmp[--n]);
}
static void pf_int(struct PF *p, long long v, int width, int zero)
{
    if (v < 0) { pf_put(p, '-'); pf_uint(p, (unsigned long long)(-v), 10, 0, width ? width - 1 : 0, zero); }
    else pf_uint(p, (unsigned long long)v, 10, 0, width, zero);
}
static void pf_float(struct PF *p, double x, int prec, int spec)
{
    char out[192];
    int at = 0;
    if (x != x) { pf_str(p, "nan", 0, 0, -1); return; }
    if (x > 1e300) { pf_str(p, "inf", 0, 0, -1); return; }
    if (x < -1e300) { pf_str(p, "-inf", 0, 0, -1); return; }
    int neg = x < 0; if (neg) x = -x;
    if (spec == 'g' && prec <= 0) prec = 1;
    if (spec == 'f' && prec < 0) prec = 6;
    if (spec == 'g') {
        double digits = x < 1 ? 1 : floor(log10(x)) + 1;
        int dec = prec - (int)digits;
        if (dec < 0) dec = 0;
        if (dec > 15) dec = 15;
        prec = dec;
    }
    double scale = 1;
    for (int i = 0; i < prec; ++i) scale *= 10;
    unsigned long long rounded = (unsigned long long)floor(x * scale + 0.5);
    unsigned long long integer = rounded / (unsigned long long)scale;
    unsigned long long frac = rounded % (unsigned long long)scale;
    char num[40]; int nn = 0;
    if (!integer) num[nn++] = '0';
    while (integer) { num[nn++] = (char)('0' + integer % 10); integer /= 10; }
    if (neg) out[at++] = '-';
    while (nn) out[at++] = num[--nn];
    if (prec) {
        char f[32]; int fn = 0;
        for (int i = 0; i < prec; ++i) { f[fn++] = (char)('0' + frac % 10); frac /= 10; }
        if (spec == 'g') {
            /* f[] is least-significant first: trailing zeros are at f[0]. */
            while (fn && f[0] == '0') {
                for (int i = 1; i < fn; ++i) f[i - 1] = f[i];
                --fn;
            }
        }
        if (fn) {
            out[at++] = '.';
            for (int i = fn - 1; i >= 0; --i) out[at++] = f[i];
        }
    }
    out[at] = 0;
    pf_str(p, out, 0, 0, -1);
}
int vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap)
{
    struct PF p = {buf, cap, 0};
    if (!cap) { p.buf = 0; p.cap = (size_t)-1; }
    while (*fmt) {
        if (*fmt != '%') { pf_put(&p, *fmt++); continue; }
        ++fmt;
        int left = 0, zero = 0, width = 0, precision = -1, lmod = 0;
        for (;;) {
            if (*fmt == '-') left = 1;
            else if (*fmt == '0') zero = 1;
            else break;
            ++fmt;
        }
        if (*fmt == '*') { width = va_arg(ap, int); ++fmt; }
        else while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        if (*fmt == '.') { ++fmt; precision = 0; if (*fmt == '*') { precision = va_arg(ap, int); ++fmt; } else while (*fmt >= '0' && *fmt <= '9') precision = precision * 10 + (*fmt++ - '0'); }
        while (*fmt == 'l' || *fmt == 'z' || *fmt == 'j' || *fmt == 't') { if (*fmt == 'l') ++lmod; ++fmt; }
        char spec = *fmt++;
        if (!spec) break;
        switch (spec) {
        case '%': pf_put(&p, '%'); break;
        case 'c': pf_put(&p, (char)va_arg(ap, int)); break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            if (precision >= 0 || width) pf_str(&p, s, width, left, precision);
            else while (*s) pf_put(&p, *s++);
            break;
        }
        case 'd': case 'i': pf_int(&p, va_arg(ap, long long), width, zero && !left); break;
        case 'u': pf_uint(&p, va_arg(ap, unsigned long long), 10, 0, width, zero); break;
        case 'x': pf_uint(&p, va_arg(ap, unsigned long long), 16, 0, width, zero); break;
        case 'X': pf_uint(&p, va_arg(ap, unsigned long long), 16, 1, width, zero); break;
        case 'f': case 'F': pf_float(&p, va_arg(ap, double), precision, 'f'); break;
        case 'g': case 'G': pf_float(&p, va_arg(ap, double), precision, 'g'); break;
        case 'p': pf_str(&p, "0x", 0, 0, -1); pf_uint(&p, (unsigned long long)(uintptr_t)va_arg(ap, void *), 16, 0, 0, 0); break;
        default: pf_put(&p, '%'); pf_put(&p, spec); break;
        }
    }
    if (cap) { if (p.len >= cap) buf[cap - 1] = 0; else buf[p.len] = 0; }
    return (int)p.len;
}
int snprintf(char *s, size_t n, const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); int r = vsnprintf(s, n, fmt, ap); va_end(ap); return r;
}
int vfprintf(YFILE *f, const char *fmt, va_list ap)
{
    static char out[8192];
    int n = vsnprintf(out, sizeof(out), fmt, ap);
    if (n > 0) {
        size_t w = (size_t)n < sizeof(out) ? (size_t)n : sizeof(out) - 1;
        if (f && f->fd >= 0) y_write_all(f->fd, out, w);
        else fwrite(out, 1, w, f);
    }
    return n;
}
int fprintf(YFILE *f, const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); int r = vfprintf(f, fmt, ap); va_end(ap); return r;
}
int printf(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); int r = vfprintf(stdout, fmt, ap); va_end(ap); return r;
}
int vprintf(const char *fmt, va_list ap) { return vfprintf(stdout, fmt, ap); }
int sprintf(char *s, const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); int r = vsnprintf(s, (size_t)-1 >> 1, fmt, ap); va_end(ap); return r;
}

/* Streaming helpers (used by the Yumnei gyy backend to copy the multi-MiB
   runtime image without holding it all in the heap). */
long yport_pread(const char *path, void *buf, long offset)
{
    return ysys(SYS_PREAD, (long)path, (long)buf, offset);
}
int yport_append(const char *path, const void *buf, size_t n)
{
    return ysys(SYS_APPEND, (long)path, (long)buf, (long)n) == (long)n ? 0 : -1;
}
int yport_truncate(const char *path)
{
    return ysys(SYS_SAVE, (long)path, (long)"", 0) == 0 ? 0 : -1;
}

/* ---------------- entry ---------------- */
#ifndef YPORT_GYY
extern unsigned char __yex_image_end;
int y_program_main(int argc, char **argv);
int y_program_run_sources(const char *const *sources, const char *const *paths,
                          size_t count, size_t entry_index);
void y_program_set_local_include(int enabled);
static uint32_t y_rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint16_t y_rd16(const unsigned char *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
/* A gyy-produced YEX carries its sources as the YEX data segment right
   after the ylang image: "YBND1\0" u16 count, u16 entry, then per file
   u32 pathlen, path bytes, u32 srclen, source bytes (little-endian). */
static int y_try_embedded_bundle(void)
{
    static const char *sources[128];
    static const char *paths[128];
    const unsigned char *p = &__yex_image_end;
    if (memcmp(p, "YBND1", 5) != 0 || p[5] != 0) return -1;
    unsigned count = y_rd16(p + 6), entry = y_rd16(p + 8);
    if (!count || count > 128 || entry >= count) return -1;
    p += 10;
    for (unsigned i = 0; i < count; ++i) {
        uint32_t plen = y_rd32(p); p += 4;
        if (!plen || plen > 400) return -1;
        char *path = malloc(plen + 1);
        if (!path) return -1;
        memcpy(path, p, plen); path[plen] = 0; p += plen;
        uint32_t slen = y_rd32(p); p += 4;
        char *src = malloc((size_t)slen + 1);
        if (!src) return -1;
        memcpy(src, p, slen); src[slen] = 0; p += slen;
        sources[i] = src; paths[i] = path;
    }
    y_program_set_local_include(0);
    return y_program_run_sources(sources, paths, count, entry);
}
#endif

#ifdef YPORT_GYY
int main(int argc, char **argv);
#else
int y_program_main(int argc, char **argv);
#endif
__attribute__((section(".text.start"), noreturn, force_align_arg_pointer)) void _start(void)
{
#ifndef YPORT_GYY
    {
        int brc = y_try_embedded_bundle();
        if (brc >= 0) { ysys(SYS_EXIT, brc, 0, 0); for (;;) {} }
    }
#endif
    static char arg_text[1024];
    static char *argv[80];
    long argc = ysys(SYS_ARGS, (long)arg_text, sizeof(arg_text), 0);
    if (argc < 0 || argc > 79) argc = 0;
    char *p = arg_text;
    for (long i = 0; i < argc; ++i) { argv[i] = p; p += strlen(p) + 1; }
#ifdef YPORT_GYY
    int rc = main((int)argc, argv);
#else
    int rc = y_program_main((int)argc, argv);
#endif
    ysys(SYS_EXIT, rc, 0, 0);
    for (;;) {}
}
