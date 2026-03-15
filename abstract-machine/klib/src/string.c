#include <klib-macros.h>
#include <klib.h>
#include <stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  size_t len = 0;
  for (; *(s + len); len++)
    ;
  return len;
}

static size_t strnlen(const char *s, size_t maxlen) {
  size_t len = 0;
  for (; *(s + len); len++)
    if (len == maxlen)
      return maxlen;
  return len;
}

char *stpcpy(char *dst, const char *src) {
  char *p;
  p = mempcpy(dst, src, strlen(src));
  *p = '\0';
  return p;
}

char *strcpy(char *dst, const char *src) {
  stpcpy(dst, src);
  return dst;
}

char *strncpy(char *dst, const char *src, size_t dsize) {
  stpncpy(dst, src, dsize);
  return dst;
}

char *stpncpy(char *dst, const char *src, size_t dsize) {
  size_t dlen;
  dlen = strnlen(src, dsize);
  return memset(mempcpy(dst, src, dlen), 0, dsize - dlen);
}

char *strcat(char *dst, const char *src) {
  stpcpy(dst + strlen(dst), src);
  return dst;
}

int strcmp(const char *s1, const char *s2) {
  while (*s1 && *s2 && *s1 == *s2) {
    s1++;
    s2++;
  }
  return *(unsigned char *)s1 - *(unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
  size_t i = 0;
  while (i < n && *s1 && *s2 && *s1 == *s2) {
    s1++;
    s2++;
    i++;
  }
  if (i == n)
    return 0;
  return *(unsigned char *)s1 - *(unsigned char *)s2;
}

void *memset(void *s, int c, size_t n) {
  for (size_t i = 0; i < n; i++) {
    *((char *)s + i) = (char)c;
  }
  return s;
}

void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = (unsigned char *)dst;
  const unsigned char *s = (const unsigned char *)src;
  if (d == s || n == 0)
    return dst;
  if (d < s) {
    for (size_t i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else {
    for (size_t i = n; i > 0; i--) {
      d[i - 1] = s[i - 1];
    }
  }
  return dst;
}

void *memcpy(void *out, const void *in, size_t n) {
  for (size_t i = 0; i < n; i++) {
    *((char *)out + i) = *((char *)in + i);
  }
  return out;
}

void *mempcpy(void *out, const void *in, size_t n) {
  for (size_t i = 0; i < n; i++) {
    *((char *)out + i) = *((char *)in + i);
  }
  return (char *)out + n;
}

int memcmp(const void *s1, const void *s2, size_t n) {
  size_t i = 0;
  const unsigned char *c1 = s1;
  const unsigned char *c2 = s2;
  while (i < n && *c1 == *c2) {
    c1++;
    c2++;
    i++;
  }
  if (i == n)
    return 0;
  return *(unsigned char *)c1 - *(unsigned char *)c2;
}

#endif
