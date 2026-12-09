#include "string.h"

void *memcpy(void *d, void const *s, size_t n)
{
    char *dst = d;
    char const *src = s;
    while (n--)
        *dst++ = *src++;
    return d;
}

void *memset(void *d, int c, size_t n)
{
    char *dst = d;
    while (n--)
        *dst++ = (char)c;
    return d;
}

int strcmp(char const *s1, char const *s2)
{
    while (*s1 && *s1 == *s2)
        s1++, s2++;
    return (unsigned char)*s1 - (unsigned char)*s2;
}

size_t strlen(char const *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}
