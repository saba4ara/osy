#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *d, void const *s, size_t n);
void *memset(void *d, int c, size_t n);
int strcmp(char const *s1, char const *s2);
size_t strlen(char const *s);

#ifdef __cplusplus
}
#endif
