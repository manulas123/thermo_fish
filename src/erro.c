/* Mensagens legíveis para os códigos de erro da Win32 API. */
#include "erro.h"

#include <stdio.h>
#include <string.h>

void erro_texto(const char *contexto, DWORD codigo, char *saida, size_t cap)
{
    wchar_t larga[256];
    char texto[512];

    /* FormatMessageW: o próprio Windows descreve o código devolvido por GetLastError.
     * Versão W para depois converter em UTF-8, a codificação usada no console. */
    DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS |
                             FORMAT_MESSAGE_MAX_WIDTH_MASK, NULL, codigo, 0, larga, 256, NULL);
    int bytes = n == 0 ? 0 : WideCharToMultiByte(CP_UTF8, 0, larga, -1, texto, sizeof texto, NULL, NULL);
    if (bytes == 0) {
        strcpy(texto, "erro sem descrição ");
    }
    snprintf(saida, cap, "%s: %s(código %lu)", contexto, texto, codigo);
}

void erro_mostrar(const char *contexto, DWORD codigo)
{
    char texto[640];
    char linha[660];
    DWORD escritos;

    erro_texto(contexto, codigo, texto, sizeof texto);
    int n = snprintf(linha, sizeof linha, "ERRO em %s\r\n", texto);

    /* WriteFile na saída de erro: se falhar não há outro canal para avisar. */
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), linha, (DWORD)n, &escritos, NULL);
}
