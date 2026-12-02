#include <string.h>

#include "sha256.h"
#include "teste.h"

static int confere(const char *texto, const char *esperado)
{
    char hash[SHA256_HEX + 1];
    sha256_hex(texto, strlen(texto), hash);
    return strcmp(hash, esperado) == 0;
}

/* Vetores oficiais (FIPS 180-4 / NIST). */
static void sha256_vazio(void)
{
    VERIFICAR(confere("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
}

static void sha256_abc(void)
{
    VERIFICAR(confere("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
}

/* 56 bytes: o preenchimento precisa de um segundo bloco. */
static void sha256_dois_blocos(void)
{
    VERIFICAR(confere("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
                      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
}

void testes_sha256(void)
{
    TESTE(sha256_vazio);
    TESTE(sha256_abc);
    TESTE(sha256_dois_blocos);
}
