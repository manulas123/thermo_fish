/* Argumentos da linha de comando do thermofish.exe. */
#include "opcoes.h"

#include <stdlib.h>
#include <string.h>

/* A faixa precisa de mais que o dobro da histerese (0,5 °C), senão nunca voltaria a NORMAL. */
bool opcoes_faixa_ok(double min, double max)
{
    return min >= -55.0 && max <= 125.0 && max - min >= 2.0;
}

static bool numero(const char *s, double *v)
{
    char *fim;
    *v = strtod(s, &fim);
    return fim != s && *fim == '\0';
}

static bool inteiro(const char *s, int menor, int *v)
{
    char *fim;
    long n = strtol(s, &fim, 10);
    if (fim == s || *fim != '\0' || n < menor || n > 86400) return false;
    *v = (int)n;
    return true;
}

bool opcoes_ler(int argc, char **argv, Opcoes *o, const char **motivo)
{
    *o = (Opcoes){ .min = -24.0, .max = -18.0, .tolerancia_s = 300, .logs = "logs" };

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sim") == 0) {
            o->sim = true;
            continue;
        }
        if (strcmp(argv[i], "--history") == 0) {
            o->modo = MODO_HISTORICO;
            continue;
        }
        if (strcmp(argv[i], "--verify") == 0) {
            o->modo = MODO_VERIFICAR;
            continue;
        }
        if (strcmp(argv[i], "--report") == 0) {
            o->modo = MODO_RELATORIO;
            continue;
        }
        const char *valor = i + 1 < argc ? argv[i + 1] : NULL;
        bool ok = valor != NULL;
        *motivo = argv[i];
        if (strcmp(argv[i], "--port") == 0) {
            o->porta = valor;
        } else if (strcmp(argv[i], "--logs") == 0) {
            o->logs = valor;
        } else if (strcmp(argv[i], "--min") == 0) {
            ok = ok && numero(valor, &o->min);
        } else if (strcmp(argv[i], "--max") == 0) {
            ok = ok && numero(valor, &o->max);
        } else if (strcmp(argv[i], "--tolerancia") == 0) {
            ok = ok && inteiro(valor, 0, &o->tolerancia_s);
        } else if (strcmp(argv[i], "--duracao") == 0) {
            ok = ok && inteiro(valor, 1, &o->duracao_s);
        } else {
            ok = false;
        }
        if (!ok) return false;
        i++;
    }
    if (o->modo != MODO_MONITORAR) {
        return true;
    }
    if (o->sim == (o->porta != NULL)) {
        *motivo = "escolha --sim ou --port COMx";
        return false;
    }
    if (!opcoes_faixa_ok(o->min, o->max)) {
        *motivo = "faixa: -55 a 125 e max - min >= 2";
        return false;
    }
    return true;
}
