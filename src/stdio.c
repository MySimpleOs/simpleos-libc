#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

/* Minimal printf family. Supports %c %s %% %d %i %u %x %X %p, zero-pad and
 * field width flags. Writes are buffered into a stack frame; every printf
 * call flushes once via a single write(1, ...). */

#define BUFSIZE 256

struct sink {
    char  *buf;     /* target memory (for sn/vsn) or stack buffer (for printf) */
    size_t cap;     /* capacity (may be 0 for printf flush-on-full)            */
    size_t len;     /* bytes written so far                                    */
    int    to_fd;   /* -1 = pure memory sink; otherwise flush when full        */
};

static void sink_flush(struct sink *s) {
    if (s->to_fd >= 0 && s->len > 0) {
        write(s->to_fd, s->buf, s->len);
        s->len = 0;
    }
}

static void sink_putc(struct sink *s, char c) {
    if (s->to_fd >= 0) {
        if (s->len == s->cap) sink_flush(s);
        s->buf[s->len++] = c;
    } else {
        if (s->len + 1 < s->cap) {
            s->buf[s->len] = c;
        }
        s->len++;
    }
}

static void sink_puts(struct sink *s, const char *str) {
    while (*str) sink_putc(s, *str++);
}

static void sink_pad(struct sink *s, size_t len, int width, char pad) {
    while ((int) len < width) {
        sink_putc(s, pad);
        width--;
    }
}

static void utoa_base(uint64_t v, unsigned base, int upper, char *out) {
    static const char *lo = "0123456789abcdef";
    static const char *hi = "0123456789ABCDEF";
    const char *d = upper ? hi : lo;

    char tmp[32];
    size_t i = 0;
    if (v == 0) tmp[i++] = '0';
    while (v) { tmp[i++] = d[v % base]; v /= base; }

    size_t j = 0;
    while (i) out[j++] = tmp[--i];
    out[j] = 0;
}

static void itoa_signed(int64_t v, char *out) {
    if (v < 0) {
        *out++ = '-';
        utoa_base((uint64_t) -v, 10, 0, out);
    } else {
        utoa_base((uint64_t) v, 10, 0, out);
    }
}

static int format_into(struct sink *s, const char *fmt, va_list ap) {
    char num[32];
    while (*fmt) {
        if (*fmt != '%') { sink_putc(s, *fmt++); continue; }
        fmt++;

        char pad = ' ';
        int  width = 0;
        int  lmod = 0;  /* 0 = int, 1 = long/size_t */
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }
        if (*fmt == 'l' || *fmt == 'z') { lmod = 1; fmt++; }

        switch (*fmt) {
            case 'c': sink_putc(s, (char) va_arg(ap, int)); break;
            case 's': {
                const char *t = va_arg(ap, const char *);
                if (!t) t = "(null)";
                size_t len = strlen(t);
                sink_pad(s, len, width, pad);
                sink_puts(s, t);
                break;
            }
            case 'd': case 'i': {
                int64_t v = lmod ? (int64_t) va_arg(ap, long) : (int64_t) va_arg(ap, int);
                itoa_signed(v, num);
                sink_pad(s, strlen(num), width, pad);
                sink_puts(s, num);
                break;
            }
            case 'u': { uint64_t v = lmod ? (uint64_t) va_arg(ap, unsigned long) : (uint64_t) va_arg(ap, unsigned);
                utoa_base(v, 10, 0, num);
                sink_pad(s, strlen(num), width, pad); sink_puts(s, num); break; }
            case 'x': { uint64_t v = lmod ? (uint64_t) va_arg(ap, unsigned long) : (uint64_t) va_arg(ap, unsigned);
                utoa_base(v, 16, 0, num);
                sink_pad(s, strlen(num), width, pad); sink_puts(s, num); break; }
            case 'X': { uint64_t v = lmod ? (uint64_t) va_arg(ap, unsigned long) : (uint64_t) va_arg(ap, unsigned);
                utoa_base(v, 16, 1, num);
                sink_pad(s, strlen(num), width, pad); sink_puts(s, num); break; }
            case 'p': {
                uintptr_t v = (uintptr_t) va_arg(ap, void *);
                sink_puts(s, "0x");
                utoa_base(v, 16, 0, num);
                sink_pad(s, strlen(num), 16, '0');
                sink_puts(s, num);
                break;
            }
            case '%': sink_putc(s, '%'); break;
            case '\0': return (int) s->len;
            default:
                sink_putc(s, '%');
                sink_putc(s, *fmt);
                break;
        }
        fmt++;
    }
    return (int) s->len;
}

int vprintf(const char *fmt, va_list ap) {
    char tmp[BUFSIZE];
    struct sink s = { .buf = tmp, .cap = sizeof(tmp), .len = 0, .to_fd = 1 };
    int ret = format_into(&s, fmt, ap);
    sink_flush(&s);
    return ret;
}

int printf(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}

int putchar(int c) {
    unsigned char ch = (unsigned char) c;
    return write(1, &ch, 1) == 1 ? c : -1;
}

int puts(const char *s) {
    size_t len = strlen(s);
    ssize_t a = write(1, s,   len);
    ssize_t b = write(1, "\n", 1);
    return (a == (ssize_t) len && b == 1) ? (int) (len + 1) : -1;
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap) {
    struct sink s = { .buf = buf, .cap = size, .len = 0, .to_fd = -1 };
    int ret = format_into(&s, fmt, ap);
    if (size > 0) {
        size_t term = s.len < size ? s.len : size - 1;
        buf[term] = 0;
    }
    return ret;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int r = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return r;
}
