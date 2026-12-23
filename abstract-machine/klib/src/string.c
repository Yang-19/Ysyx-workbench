#include <klib.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
	size_t count = 0;
	size_t i =0;
	while (s[i] != '\0') {
	i+=1;
	count+=1;
	}
	return count;
}

char *strcpy(char *dst, const char *src) {
    size_t i = 0;

    while (src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }

    dst[i] = '\0';

    return dst;
}
char *strncpy(char *dst, const char *src, size_t n) {
    size_t i = 0;

    // Copy characters
    while (i < n && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }

    // Pad remaining bytes with null characters
    while (i < n) {
        dst[i] = '\0';
        i++;
    }

    return dst;
}


char *strcat(char *dst, const char *src) {
    size_t i = 0;
    size_t j = 0;

    // Find the end of dst
    while (dst[j] != '\0') {
        j++;
    }

    // Append src to dst
    while (src[i] != '\0') {
        dst[j] = src[i];
        i++;
        j++;
    }

    dst[j] = '\0';

    return dst;
}

int strcmp(const char *s1, const char *s2) {
    size_t i = 0;

    while (s1[i] != '\0' && s2[i] != '\0') {
        if (s1[i] != s2[i]) {
            return (unsigned char)s1[i] - (unsigned char)s2[i];
        }

        i++;
    }

    return (unsigned char)s1[i] - (unsigned char)s2[i];
}

int strncmp(const char *s1, const char *s2, size_t n) {
    size_t i = 0;

    while (i < n && s1[i] != '\0' && s2[i] != '\0') {
        if (s1[i] != s2[i]) {
            return (unsigned char)s1[i] - (unsigned char)s2[i];
        }

        i++;
    }

    if (i == n) {
        return 0;
    }

    return (unsigned char)s1[i] - (unsigned char)s2[i];
}
void *memset(void *s, int c, size_t n) {
    unsigned char *ptr = (unsigned char *)s;

    for (size_t i = 0; i < n; i++) {
        ptr[i] = (unsigned char)c;
    }

    return s;
}

void *memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;

    if (d == s || n == 0) {
        return dst;
    }

    if ((uintptr_t)d < (uintptr_t)s) {
        // Forward copy
        for (size_t i = 0; i < n; i++) {
            d[i] = s[i];
        }
    }
    else {
        // Backward copy
        for (size_t i = n; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }

    return dst;
}
void *memcpy(void *out, const void *in, size_t n) {
    unsigned char *dst = (unsigned char *)out;
    const unsigned char *src = (const unsigned char *)in;

    for (size_t i = 0; i < n; i++) {
        dst[i] = src[i];
    }

    return out;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;

    for (size_t i = 0; i < n; i++) {
        if (p1[i] != p2[i]) {
            return p1[i] - p2[i];
        }
    }

    return 0;
}
char *strchr(const char *s, int c) {
  do {
    if (*s == c) return (char *)s;
    if (*s == '\0') break;
    s ++;
  } while (1);
  return NULL;
}

char *strrchr(const char *s, int c) {
  const char *p = s + strlen(s);
  do {
    if (*p == c) return (char *)p;
    if (s == p) break;
    p --;
  } while (1);
  return NULL;
}

#endif
