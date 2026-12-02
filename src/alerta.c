/* Máquina de estados dos alertas. Código puro: não faz chamadas de sistema. */
#include "alerta.h"

void alerta_iniciar(Alerta *a, double min, double max, int tolerancia_s)
{
    *a = (Alerta){ .min = min, .max = max, .tolerancia_ms = (unsigned long long)tolerancia_s * 1000 };
}

bool alerta_fora(const Alerta *a, double temp)
{
    return temp < a->min || temp > a->max;
}

void alerta_temperatura(Alerta *a, double temp, unsigned long long agora_ms)
{
    if (!alerta_fora(a, temp)) {
        /* a histerese evita que a temperatura oscilando no limite fique zerando a contagem */
        if (temp >= a->min + ALERTA_HISTERESE && temp <= a->max - ALERTA_HISTERESE) {
            a->termico = EST_NORMAL;
        }
        return;
    }
    if (a->termico == EST_NORMAL) {
        a->termico = EST_ATENCAO;
        a->fora_desde = agora_ms;
    }
    if (a->termico == EST_ATENCAO && agora_ms - a->fora_desde > a->tolerancia_ms) {
        a->termico = EST_ALARME;
    }
}

Estado alerta_estado(const Alerta *a)
{
    if (a->sem_energia) return EST_QUEDA_ENERGIA;
    if (a->sem_sinal) return EST_SEM_SINAL;
    return a->termico;
}

unsigned alerta_causas(const Alerta *a)
{
    return (a->sem_energia ? CAUSA_ENERGIA : 0u) | (a->sem_sinal ? CAUSA_SINAL : 0u) |
           (a->termico == EST_ALARME ? CAUSA_TEMPERATURA : 0u);
}

bool alerta_soando(Estado e)
{
    return e == EST_ALARME || e == EST_QUEDA_ENERGIA || e == EST_SEM_SINAL;
}

const char *alerta_nome(Estado e)
{
    static const char *const nomes[] = { "NORMAL", "ATENCAO", "ALARME", "QUEDA_ENERGIA", "SEM_SINAL" };
    return nomes[e];
}
