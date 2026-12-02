#ifndef THERMOFISH_OPCOES_H
#define THERMOFISH_OPCOES_H

#include <stdbool.h>

typedef enum { MODO_MONITORAR, MODO_HISTORICO, MODO_VERIFICAR, MODO_RELATORIO } Modo;

typedef struct {
    bool sim;
    const char *porta;      /* COMx, quando não é simulador */
    double min, max;
    int tolerancia_s;
    int duracao_s;          /* 0 = até o usuário sair */
    const char *logs;       /* pasta do histórico */
    Modo modo;
} Opcoes;

/* Interpreta os argumentos; em caso de erro devolve false e aponta o motivo. */
bool opcoes_ler(int argc, char **argv, Opcoes *o, const char **motivo);
bool opcoes_faixa_ok(double min, double max);

#endif
