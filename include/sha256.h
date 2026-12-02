#ifndef THERMOFISH_SHA256_H
#define THERMOFISH_SHA256_H

#include <stddef.h>

#define SHA256_HEX 64

/* SHA-256 (FIPS 180-4) em hexadecimal minúsculo, com '\0' no fim. */
void sha256_hex(const void *dados, size_t n, char saida[SHA256_HEX + 1]);

#endif
