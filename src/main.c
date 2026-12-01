/*
 * ThermoFish — programa "hello" inicial (Prompt 0).
 * Serve só para validar a cadeia de compilação (gcc MinGW-w64 + Makefile/build.bat)
 * já escrevendo no console por chamada de sistema, como o resto do projeto fará.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Mostra na saída de erro qual chamada falhou e a descrição do código de erro do SO. */
static void reportar_erro(const char *chamada, DWORD codigo)
{
    char texto[512];
    char linha[640];

    /* FormatMessageA: pede ao próprio Windows a descrição legível do código de erro. */
    if (FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                       NULL, codigo, 0, texto, (DWORD)sizeof texto, NULL) == 0) {
        lstrcpynA(texto, "(sem descrição disponível)\r\n", (int)sizeof texto);
    }
    int n = wsprintfA(linha, "ERRO em %s (código %lu): %s", chamada, (unsigned long)codigo, texto);

    /* GetStdHandle + WriteFile na saída de erro: mesmo mecanismo de E/S do resto do sistema. */
    HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
    if (err != INVALID_HANDLE_VALUE && err != NULL) {
        DWORD escritos;
        WriteFile(err, linha, (DWORD)n, &escritos, NULL);
    }
}

int main(void)
{
    static const char msg[] = "ThermoFish: ambiente de compilação OK.\r\n";

    /* SetConsoleOutputCP: define a página de código do console como UTF-8 para os acentos.
     * Falha aqui não impede a execução (ex.: saída redirecionada), então só avisa. */
    if (!SetConsoleOutputCP(CP_UTF8)) {
        reportar_erro("SetConsoleOutputCP", GetLastError());
    }

    /* GetStdHandle: obtém o HANDLE da saída padrão que o SO entregou ao processo. */
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out == INVALID_HANDLE_VALUE || out == NULL) {
        DWORD codigo = GetLastError();
        reportar_erro("GetStdHandle", codigo);
        return (int)codigo;
    }

    /* WriteFile: chamada de escrita genérica do Windows — a mesma que será usada
     * para a porta serial e para o log; aqui escreve no console. */
    DWORD escritos = 0;
    if (!WriteFile(out, msg, (DWORD)(sizeof msg - 1), &escritos, NULL)) {
        DWORD codigo = GetLastError();
        reportar_erro("WriteFile", codigo);
        return (int)codigo;
    }

    return 0;
}
