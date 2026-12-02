/* Acumulador de texto formatado usado pela interface e pelos relatórios. */
#include "texto.h"

#include <stdarg.h>
#include <stdio.h>

void texto_iniciar(Texto *t, char *buf, size_t cap)
{
    t->buf = buf;
    t->cap = cap;
    t->n = 0;
    buf[0] = '\0';
}

void texto_f(Texto *t, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(t->buf + t->n, t->cap - t->n, fmt, args);
    va_end(args);
    if (n > 0) {
        t->n += (size_t)n;
        if (t->n >= t->cap) t->n = t->cap - 1;
    }
}
