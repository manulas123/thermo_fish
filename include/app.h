#ifndef THERMOFISH_APP_H
#define THERMOFISH_APP_H

#include <windows.h>

#include "opcoes.h"

/* Executa o monitoramento até 'parar' ser sinalizado, a tecla Q ou --duracao.
 * Devolve 0 ou o código de erro que impediu a execução. */
DWORD app_executar(const Opcoes *o, HANDLE parar);

#endif
