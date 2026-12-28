#include <klib.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
	// RAND_MAX assumed to be 32767
	next = next * 1103515245 + 12345;
	return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
	next = seed;
}

int abs(int x) {
	return (x < 0 ? -x : x);
}

#define def_strtoXXX(type, name) \
	type name(const char *nptr, char **endptr, int base) { \
		type x = 0; \
		while (isspace(*nptr)) { nptr++; } \
		int sign = 1; \
		if (*nptr == '-') { \
			sign = -1; \
			nptr++; \
		} else if (*nptr == '+') { \
			nptr++; \
		} \
		if (base == 0) { \
			base = (nptr[0] != '0') ? 10 : (tolower(nptr[1]) == 'x' ? 16 : 8); \
		} \
		if ((base == 16) && (nptr[0] == '0' && tolower(nptr[1]) == 'x')) { \
			nptr += 2; \
		} \
		while (isalnum(*nptr)) { \
			int d = isalpha(*nptr) ? tolower(*nptr) - 'a' + 10 : *nptr - '0'; \
			if (d >= base) break; \
			x = x * base + d; \
			nptr++; \
		} \
		if (endptr) { \
			*(const char **)endptr = nptr; \
		} \
		return sign == -1 ? -x : x; \
	}
	def_strtoXXX(long, strtol)
	def_strtoXXX(unsigned long, strtoul)
	def_strtoXXX(long long, strtoll)
  def_strtoXXX(unsigned long long, strtoull)

	int atoi(const char* nptr) {
		return strtol(nptr, NULL, 10);
	}

void *malloc(size_t size) {
	// On native, malloc() will be called during initializaion of C runtime.
	// Therefore do not call panic() here, else it will yield a dead recursion:
	//   panic() -> putchar() -> (glibc) -> malloc() -> panic()
#if !(defined(__ISA_NATIVE__) && defined(__NATIVE_USE_KLIB__))
	panic("Not implemented");
#endif
	static uintptr_t addr = 0;

	if (addr == 0) {
		addr = (uintptr_t)heap.start;
	}

	// Align the address to 8 bytes
	addr = (addr + 7) & ~(uintptr_t)7;

	// Check available memory
	if (addr > (uintptr_t)heap.end ||
			size > (uintptr_t)heap.end - addr) {
		return NULL;
	}

	void *ret = (void *)addr;

	addr += size;

	return ret;
}

void *calloc(size_t nmemb, size_t size) {
	size *= nmemb;
	void *ret = malloc(size);
	memset(ret, 0, size);
	return ret;
}

void *realloc(void *ptr, size_t size) {
	if (ptr == NULL) return malloc(size);
	if (size == 0) {
		free(ptr);
		return NULL;
	}
	void *ret = malloc(size);
	memcpy(ret, ptr, size);
	free(ptr);
	return ret;
}

void free(void *ptr) {
	(void) ptr;
}

void exit(int status) {
	halt(status);
}

#endif
