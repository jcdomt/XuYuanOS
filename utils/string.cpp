#include <utils/string.h>

// freestanding 环境下编译器仍可能生成 memset/memcpy 调用，需自行提供

extern "C" void *memset(void *dest, int c, size_t n)
{
    unsigned char *d = static_cast<unsigned char *>(dest);
    for (size_t i = 0; i < n; ++i) {
        d[i] = static_cast<unsigned char>(c);
    }
    return dest;
}

extern "C" void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d = static_cast<unsigned char *>(dest);
    const unsigned char *s = static_cast<const unsigned char *>(src);
    for (size_t i = 0; i < n; ++i) {
        d[i] = s[i];
    }
    return dest;
}

extern "C" char *strcpy(char *dest, const char *src)
{
    char *d = dest;
    while ((*d++ = *src++)) {
    }
    return dest;
}

extern "C" int memcmp(const void *s1, const void *s2, size_t n)
{
    const unsigned char *p1 = static_cast<const unsigned char *>(s1);
    const unsigned char *p2 = static_cast<const unsigned char *>(s2);
    for (size_t i = 0; i < n; ++i) {
        if (p1[i] != p2[i]) {
            return p1[i] - p2[i];
        }
    }
    return 0;
}

extern "C" int strcmp(const char *s1, const char *s2)
{
    while (*s1 != '\0' && *s1 == *s2) {
        ++s1;
        ++s2;
    }

    return static_cast<unsigned char>(*s1)
         - static_cast<unsigned char>(*s2);
}