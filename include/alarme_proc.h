#ifndef THERMOFISH_ALARME_PROC_H
#define THERMOFISH_ALARME_PROC_H

#include <stdbool.h>
#include <windows.h>

/* Processo filho alarm.exe, comandado por um pipe anônimo. */
typedef struct {
    HANDLE processo;   /* NULL quando não há filho */
    HANDLE pipe;       /* ponta de escrita */
} AlarmeProc;

/* Faz soar, criando o filho se preciso. Devolve 0 ou o código de erro. */
DWORD alarme_tocar(AlarmeProc *a, const char *motivo);
DWORD alarme_silenciar(AlarmeProc *a);

/* true se o filho existe e ainda está rodando. */
bool alarme_vivo(const AlarmeProc *a);

/* Encerra o filho: QUIT e, se ele não sair em 2 s, TerminateProcess. */
DWORD alarme_encerrar(AlarmeProc *a);

#endif
