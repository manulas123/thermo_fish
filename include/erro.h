#ifndef THERMOFISH_ERRO_H
#define THERMOFISH_ERRO_H

#include <windows.h>

/* Monta "<contexto>: <descrição do Windows> (código N)" em UTF-8, sem quebra de linha. */
void erro_texto(const char *contexto, DWORD codigo, char *saida, size_t cap);

/* Mostra o erro na saída de erro padrão. */
void erro_mostrar(const char *contexto, DWORD codigo);

#endif
