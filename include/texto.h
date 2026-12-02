#ifndef THERMOFISH_TEXTO_H
#define THERMOFISH_TEXTO_H

#include <stddef.h>

/* Montagem de texto em memória; o que não couber é cortado. */
typedef struct {
    char *buf;
    size_t cap, n;
} Texto;

void texto_iniciar(Texto *t, char *buf, size_t cap);
__attribute__((format(printf, 2, 3))) void texto_f(Texto *t, const char *fmt, ...);

#endif
