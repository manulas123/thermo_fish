/*
 * alarm.exe - processo filho que toca o alarme. Recebe do pai, pelo stdin (pipe anônimo):
 *   START,<motivo>   STOP   QUIT
 * Se o pai morrer, o pipe se rompe e o alarme termina sozinho.
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "erro.h"

static CRITICAL_SECTION trava;
static char motivo[112];           /* protegido por trava */
static HANDLE ev_tocar;            /* reset manual: ligado enquanto deve soar */
static HANDLE ev_sair;

static void tratar(const char *linha)
{
    if (strncmp(linha, "START,", 6) == 0) {
        EnterCriticalSection(&trava);
        snprintf(motivo, sizeof motivo, "%.100s", linha + 6);
        LeaveCriticalSection(&trava);
        SetEvent(ev_tocar);
    } else if (strcmp(linha, "STOP") == 0) {
        ResetEvent(ev_tocar);
    } else if (strcmp(linha, "QUIT") == 0) {
        SetEvent(ev_sair);
    }
}

/* Thread que lê comandos; o laço principal fica livre para tocar e piscar. */
static DWORD WINAPI ler_comandos(LPVOID arg)
{
    HANDLE entrada = arg;
    char linha[128];
    size_t n = 0;
    char c;
    DWORD lidos;

    /* ReadFile no stdin: bloqueia até o pai escrever; falha (pipe rompido) se o pai morrer. */
    while (ReadFile(entrada, &c, 1, &lidos, NULL) && lidos == 1) {
        if (c == '\n') {
            linha[n] = '\0';
            tratar(linha);
            n = 0;
        } else if (n < sizeof linha - 1) {
            linha[n++] = c;
        }
    }
    SetEvent(ev_sair);
    return 0;
}

static void escrever(HANDLE tela, const char *s)
{
    DWORD n;
    /* WriteFile no console próprio; se falhar ainda resta o som, por isso só avisa. */
    if (!WriteFile(tela, s, (DWORD)strlen(s), &n, NULL)) {
        erro_mostrar("WriteFile (console do alarme)", GetLastError());
    }
}

static void tocar(HANDLE tela, bool claro)
{
    char quadro[256];
    EnterCriticalSection(&trava);
    snprintf(quadro, sizeof quadro, "\x1b[%sm\x1b[2J\x1b[3;3H*** ALARME THERMOFISH ***\x1b[5;3H%s",
             claro ? "41;97" : "40;91", motivo);
    LeaveCriticalSection(&trava);
    escrever(tela, quadro);
    /* Beep: som pelo sistema, sem arquivos. Síncrono, e por isso num processo à parte. */
    if (!Beep(claro ? 1200 : 800, 250)) {
        Sleep(250);   /* máquina sem som: mantém o ritmo do pisca */
    }
}

int main(void)
{
    /* CreateFile em CONOUT$: o console novo deste processo (a saída padrão não é dele). */
    HANDLE tela = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_EXISTING, 0, NULL);
    DWORD modo;
    if (tela == INVALID_HANDLE_VALUE) {
        return (int)GetLastError();
    }
    /* SetStdHandle: manda as mensagens de erro para este console, já que o pai só dá o stdin.
     * SetConsoleMode: liga as sequências VT (cores). */
    if (!SetStdHandle(STD_ERROR_HANDLE, tela) || !SetConsoleOutputCP(CP_UTF8) || !SetConsoleTitleA("ThermoFish - ALARME") ||
        !GetConsoleMode(tela, &modo) || !SetConsoleMode(tela, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        erro_mostrar("configuração do console do alarme", GetLastError());
    }
    InitializeCriticalSection(&trava);
    /* CreateEvent e CreateThread: leitura bloqueante do pipe em paralelo com o som. */
    ev_tocar = CreateEventA(NULL, TRUE, FALSE, NULL);
    ev_sair = CreateEventA(NULL, TRUE, FALSE, NULL);
    HANDLE leitora = ev_tocar == NULL || ev_sair == NULL ? NULL
                   : CreateThread(NULL, 0, ler_comandos, GetStdHandle(STD_INPUT_HANDLE), 0, NULL);
    if (leitora == NULL) {
        DWORD erro = GetLastError();
        erro_mostrar("preparação do alarme", erro);
        return (int)erro;
    }
    CloseHandle(leitora);   /* a thread continua; só o handle não é mais necessário */

    HANDLE esperas[2] = { ev_sair, ev_tocar };
    bool claro = false;
    bool tocava = false;
    for (;;) {
        /* WaitForMultipleObjects: sair tem prioridade (índice 0). Com ev_tocar ligado a espera
         * retorna na hora; o limite de 200 ms só serve para notar o STOP. */
        DWORD r = WaitForMultipleObjects(2, esperas, FALSE, tocava ? 200 : INFINITE);
        if (r == WAIT_OBJECT_0 + 1) {
            claro = !claro;
            tocava = true;
            tocar(tela, claro);
        } else if (r == WAIT_TIMEOUT) {
            tocava = false;
            escrever(tela, "\x1b[40;37m\x1b[2J\x1b[3;3HAlarme silenciado.");
        } else {
            break;
        }
    }
    /* O fim do processo fecha os handles e encerra a thread leitora, talvez parada no ReadFile. */
    return 0;
}
