/*
 * Standard I/O (output goes to the kernel console via sys_print)
 */

#include <stdint.h>
#include "stdio.h"
#include "syscall.h"

static char buf[100];
static unsigned buf_len;

static void flush(void)
{
    syscall3(1, (unsigned long)buf, buf_len);
    buf_len = 0;
}

static void putc(int c)
{
    buf[buf_len++] = (char)c;

    if (c == '\n' || buf_len == sizeof(buf))
        flush();
}

static void print_number(uint64_t val, unsigned base, unsigned width, int sign, int alt, int zero)
{
    char buffer[24], *ptr = buffer + sizeof(buffer);
    int neg = sign && (int64_t)val < 0;

    if (neg)
        val = -val;

    do {
        *--ptr = "0123456789abcdef"[val % base];
    } while (val /= base);

    if (neg)
        *--ptr = '-';

    unsigned count = (unsigned)(buffer + sizeof(buffer) - ptr);
    unsigned n = count + (alt ? 2 : 0);

    if (!zero)
        while (n++ < width)
            putc(' ');
    if (alt) {
        putc('0');
        putc('x');
    }
    if (zero)
        while (n++ < width)
            putc('0');

    while (count--)
        putc(*ptr++);
}

int vprintf(char const *format, va_list args)
{
    for (; *format; format++) {

        if (*format != '%') {
            putc(*format);
            continue;
        }

        unsigned width = 0, len = 0;
        int alt = 0, zero = 0;
        uint64_t u;

        format++;
        if (*format == '#') {
            alt = 1;
            format++;
        }
        if (*format == '0') {
            zero = 1;
            format++;
        }
        while (*format >= '0' && *format <= '9')
            width = width * 10 + (unsigned)(*format++ - '0');
        while (*format == 'l') {
            len++;
            format++;
        }

        switch (*format) {
            case 'c':
                putc(va_arg(args, int));
                break;
            case 's': {
                char const *s = va_arg(args, char const *);
                unsigned n = 0;
                for (s = s ? s : "(null)"; *s; n++)
                    putc(*s++);
                while (n++ < width)
                    putc(' ');
                break;
            }
            case 'd':
                u = len ? (uint64_t)va_arg(args, long) : (uint64_t)va_arg(args, int);
                print_number(u, 10, width, 1, 0, zero);
                break;
            case 'u':
            case 'x':
                u = len ? va_arg(args, unsigned long) : va_arg(args, unsigned);
                print_number(u, *format == 'x' ? 16 : 10, width, 0, alt, zero);
                break;
            case 'p':
                print_number((uintptr_t)va_arg(args, void *), 16, width, 0, 1, zero);
                break;
            case 0:
                format--;
                break;
            default:
                putc(*format);
                break;
        }
    }
    return 0;
}

int printf(char const *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    return 0;
}

int puts(const char *s)
{
    return printf("%s\n", s);
}
