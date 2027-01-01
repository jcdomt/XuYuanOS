#pragma once

#include <stddef.h>

extern "C" void *memset(void *dest, int c, size_t n);
extern "C" void *memcpy(void *dest, const void *src, size_t n);
extern "C" char *strcpy(char *dest, const char *src);
extern "C" int memcmp(const void *s1, const void *s2, size_t n);
extern "C" int strcmp(const char *s1, const char *s2);