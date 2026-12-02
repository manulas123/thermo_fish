#ifndef THERMOFISH_ALERTA_H
#define THERMOFISH_ALERTA_H

#include <stdbool.h>

#define ALERTA_HISTERESE 0.5

typedef enum { EST_NORMAL, EST_ATENCAO, EST_ALARME, EST_QUEDA_ENERGIA, EST_SEM_SINAL } Estado;

/* Máquina de estados (docs/alertas.md). O tempo é passado por quem chama, para ser testável. */
typedef struct {
    double min, max;
    unsigned long long tolerancia_ms;
    Estado termico;                  /* NORMAL, ATENCAO ou ALARME */
    unsigned long long fora_desde;   /* início do ATENCAO atual */
    bool sem_energia, sem_sinal;
} Alerta;

void alerta_iniciar(Alerta *a, double min, double max, int tolerancia_s);
void alerta_temperatura(Alerta *a, double temp, unsigned long long agora_ms);
bool alerta_fora(const Alerta *a, double temp);
Estado alerta_estado(const Alerta *a);

/* Causas de alarme presentes, inclusive as que o estado mostrado encobre (soma de bits). */
enum { CAUSA_ENERGIA = 1, CAUSA_SINAL = 2, CAUSA_TEMPERATURA = 4 };
unsigned alerta_causas(const Alerta *a);
bool alerta_soando(Estado e);
const char *alerta_nome(Estado e);

#endif
