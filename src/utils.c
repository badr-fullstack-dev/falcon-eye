#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

void die(const char *format, ...)
{

    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);

    exit(EXIT_FAILURE);
}

void *xmalloc(size_t size)
{
    void *p = malloc(size);
    if (p == NULL) {

        die("Echec d'allocation memoire (xmalloc de %zu octets).", size);
    }
    return p;
}

void *xcalloc(size_t nmemb, size_t size)
{
    void *p = calloc(nmemb, size);
    if (p == NULL) {
        die("Echec d'allocation memoire (xcalloc de %zu x %zu octets).",
            nmemb, size);
    }
    return p;
}

void *xrealloc(void *ptr, size_t size)
{
    void *p = realloc(ptr, size);
    if (p == NULL) {

        die("Echec de reallocation memoire (xrealloc de %zu octets).", size);
    }
    return p;
}
