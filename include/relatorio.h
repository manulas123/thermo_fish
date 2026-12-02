#ifndef THERMOFISH_RELATORIO_H
#define THERMOFISH_RELATORIO_H

#include <stdbool.h>
#include <windows.h>

#include "texto.h"

typedef struct {
    long amostras;
    bool tem_temp;
    double min, max, soma;
    long long fora_s;        /* tempo fora da faixa */
    int alarmes, quedas, lacunas;
} EstatisticaDia;

/* Estatísticas de um dia. Se 'ocorrencias' não for NULL, acrescenta alarmes, quedas e lacunas. */
DWORD rel_dia(const char *dir, const SYSTEMTIME *dia, EstatisticaDia *e, Texto *ocorrencias);

/* Tabela dos 4 últimos dias. */
DWORD rel_historico(const char *dir, const SYSTEMTIME *agora, Texto *t);

/* Resultado da verificação; *integro diz se tudo confere. */
DWORD rel_verificacao(const char *dir, Texto *t, bool *integro);

/* Grava <dir>\relatorio.txt. */
DWORD rel_gerar(const char *dir, const SYSTEMTIME *agora);

#endif
