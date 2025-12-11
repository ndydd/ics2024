#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static int putc(char *out, size_t n, int pos, char c) {
    if (out && pos < n) out[pos] = c;
    return 1;
}

void pputch(char ch){
    putch(ch);
}

static int print_int(char *out, size_t n, int pos, long long num, int base, int is_signed, int width, char pad) {
    char buf[32];
    int i = 0, neg = 0;
    unsigned long long u;

    if (is_signed && num < 0) {
        neg = 1;
        u = -num;
    } else {
        u = num;
    }

    do {
        int d = u % base;
        buf[i++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
        u /= base;
    } while (u);

    if (neg) buf[i++] = '-';

    int total = 0;
    for (int j = i; j < width; j++) total += putc(out, n, pos + total, pad);

    while (i--) total += putc(out, n, pos + total, buf[i]);

    return total;
}

int printf(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    for (int i = 0; i < len; i++) {
        putch(buf[i]);
    }
    return len;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
    return vsnprintf(out, (size_t)-1, fmt, ap);
}

int sprintf(char *out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(out, (size_t)-1, fmt, ap); // 不限制长度
    va_end(ap);
    return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(out, n, fmt, ap);
    va_end(ap);
    return ret;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
    int pos = 0;
    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            pos += putc(out, n, pos, *fmt);
            continue;
        }
        fmt++; // 跳过 %
        char pad = ' ';
        int width = 0;

        // 简单处理宽度和0填充
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        switch (*fmt) {
            case 'd':
            case 'i':
                pos += print_int(out, n, pos, va_arg(ap, int), 10, 1, width, pad);
                break;
            case 'u':
                pos += print_int(out, n, pos, va_arg(ap, unsigned int), 10, 0, width, pad);
                break;
            case 'x':
                pos += print_int(out, n, pos, va_arg(ap, unsigned int), 16, 0, width, pad);
                break;
            case 'c':
                pos += putc(out, n, pos, va_arg(ap, int));
                break;
            case 's': {
                char *s = va_arg(ap, char*);
                if (!s) s = "(null)";
                while (*s) pos += putc(out, n, pos, *s++);
                break;
            }
            case '%':
                pos += putc(out, n, pos, '%');
                break;
            default:
                pos += putc(out, n, pos, '%');
                pos += putc(out, n, pos, *fmt);
        }
    }
    if (out && (n == 0 || pos < n)) out[pos] = '\0';
    else if (out && n > 0) out[n - 1] = '\0';
    return pos;
}

#endif
