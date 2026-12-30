/* Preloaded into cgcomp: it writes past the end of its own memory blocks on long programs and then stops or stores rubbish; roomier, cleared blocks make its output correct and repeatable. */
#define _GNU_SOURCE
#include <stddef.h>
#include <string.h>
void *__libc_malloc(size_t); void *__libc_calloc(size_t, size_t); void *__libc_realloc(void *, size_t);
void *malloc(size_t n) { void *p = __libc_malloc(n + 65536); if (p) memset(p, 0, n + 65536); return p; }
void *calloc(size_t a, size_t b) { return __libc_calloc(1, a * b + 65536); }
void *realloc(void *p, size_t n) { return __libc_realloc(p, n + 65536); }
