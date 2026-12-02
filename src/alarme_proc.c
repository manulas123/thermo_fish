/* Lado pai do alarme: cria alarm.exe e fala com ele por um pipe anônimo. */
#include "alarme_proc.h"

#include <stdio.h>
#include <string.h>

#define ESPERA_SAIDA_MS 2000

/* Caminho de alarm.exe na mesma pasta deste executável. */
static DWORD caminho_filho(char *saida, size_t cap)
{
    char eu[MAX_PATH];
    /* GetModuleFileName: não depende da pasta atual, que pode ser qualquer uma. */
    DWORD n = GetModuleFileNameA(NULL, eu, sizeof eu);
    if (n == 0) return GetLastError();
    if (n == sizeof eu) return ERROR_INSUFFICIENT_BUFFER;
    char *barra = strrchr(eu, '\\');
    if (barra == NULL) return ERROR_PATH_NOT_FOUND;
    *barra = '\0';
    int k = snprintf(saida, cap, "%s\\alarm.exe", eu);
    return k > 0 && (size_t)k < cap ? 0 : ERROR_INSUFFICIENT_BUFFER;
}

static DWORD criar(AlarmeProc *a)
{
    char exe[MAX_PATH + 16];
    HANDLE leitura;
    HANDLE escrita;
    /* o filho precisa herdar a ponta de leitura; a de escrita é corrigida logo abaixo */
    SECURITY_ATTRIBUTES sa = { .nLength = sizeof sa, .bInheritHandle = TRUE };

    DWORD erro = caminho_filho(exe, sizeof exe);
    if (erro != 0) return erro;

    /* CreatePipe: canal de mão única pai -> filho, que será o stdin do filho. */
    if (!CreatePipe(&leitura, &escrita, &sa, 0)) {
        return GetLastError();
    }
    /* SetHandleInformation: se o filho herdasse a escrita, nunca veria o fim do pipe quando
     * o pai morresse, e ficaria órfão. */
    if (!SetHandleInformation(escrita, HANDLE_FLAG_INHERIT, 0)) {
        erro = GetLastError();
    } else {
        STARTUPINFOA si = { .cb = sizeof si, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = leitura };
        PROCESS_INFORMATION pi;
        /* CreateProcess com CREATE_NEW_CONSOLE: o alarme pisca em janela própria e, por ser
         * outro processo, uma trava no som nunca para o monitoramento. */
        if (!CreateProcessA(exe, NULL, NULL, NULL, TRUE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            erro = GetLastError();
        } else {
            CloseHandle(pi.hThread);
            a->processo = pi.hProcess;
        }
    }
    CloseHandle(leitura);
    if (erro != 0) {
        CloseHandle(escrita);
        return erro;
    }
    a->pipe = escrita;
    return 0;
}

static DWORD comandar(AlarmeProc *a, const char *linha)
{
    DWORD n;
    /* WriteFile no pipe anônimo: entrega o comando ao stdin do filho. As mensagens são
     * curtas e raras, cabem no buffer do pipe e não bloqueiam. */
    return WriteFile(a->pipe, linha, (DWORD)strlen(linha), &n, NULL) ? 0 : GetLastError();
}

bool alarme_vivo(const AlarmeProc *a)
{
    /* WaitForSingleObject com espera 0: o handle do processo é sinalizado quando ele termina. */
    return a->processo != NULL && WaitForSingleObject(a->processo, 0) == WAIT_TIMEOUT;
}

static void liberar(AlarmeProc *a)
{
    if (a->pipe != NULL) CloseHandle(a->pipe);
    if (a->processo != NULL) CloseHandle(a->processo);
    a->pipe = NULL;
    a->processo = NULL;
}

DWORD alarme_tocar(AlarmeProc *a, const char *motivo)
{
    char linha[128];
    if (!alarme_vivo(a)) {
        liberar(a);   /* o usuário pode ter fechado a janela do alarme: cria outra */
        DWORD erro = criar(a);
        if (erro != 0) return erro;
    }
    snprintf(linha, sizeof linha, "START,%.100s\n", motivo);
    return comandar(a, linha);
}

DWORD alarme_silenciar(AlarmeProc *a)
{
    return alarme_vivo(a) ? comandar(a, "STOP\n") : 0;
}

DWORD alarme_encerrar(AlarmeProc *a)
{
    DWORD erro = 0;
    if (alarme_vivo(a)) {
        erro = comandar(a, "QUIT\n");
        /* WaitForSingleObject no processo: espera o filho sair sozinho. */
        if (WaitForSingleObject(a->processo, ESPERA_SAIDA_MS) == WAIT_OBJECT_0) {
            erro = 0;
        } else if (!TerminateProcess(a->processo, 1)) {
            /* TerminateProcess: último recurso, só para o filho nunca ficar órfão. */
            erro = GetLastError();
        }
    }
    liberar(a);
    return erro;
}
