#pragma once

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

__attribute__((format (printf, 1, 0)))
int vprintf(char const *format, va_list args);

__attribute__((format (printf, 1, 2)))
int printf(char const *format, ...);

int puts(const char *s);

#ifdef __cplusplus
}
#endif
