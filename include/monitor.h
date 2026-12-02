#ifndef THERMOFISH_MONITOR_H
#define THERMOFISH_MONITOR_H

#include <stdbool.h>
#include <windows.h>

#include "protocol.h"
#include "transport.h"

#define MONITOR_CAPACIDADE  128
#define MONITOR_WATCHDOG_MS 5000

typedef enum { EV_MENSAGEM, EV_CONECTADO, EV_DESCONECTADO } TipoEvento;

typedef struct {
    TipoEvento tipo;
    Mensagem msg;    /* EV_MENSAGEM */
    DWORD erro;      /* EV_DESCONECTADO: 0 quando foi por falta de dados */
} Evento;

/* Thread leitora + fila circular que a liga à thread principal. */
typedef struct {
    Transport *transporte;
    HANDLE parar;          /* evento de reset manual, do chamador */
    HANDLE novidade;       /* sinalizado enquanto há eventos na fila */
    HANDLE thread;
    CRITICAL_SECTION trava;
    Evento fila[MONITOR_CAPACIDADE];   /* campos abaixo protegidos por trava */
    size_t inicio, quantos;
    unsigned long invalidas;           /* linhas com checksum ou corpo inválido */
    unsigned long descartados;         /* eventos perdidos por fila cheia */
} Monitor;

DWORD monitor_iniciar(Monitor *m, Transport *t, HANDLE parar);
bool monitor_retirar(Monitor *m, Evento *e);
unsigned long monitor_invalidas(Monitor *m);
unsigned long monitor_descartados(Monitor *m);

/* Espera a thread terminar ('parar' já deve estar sinalizado) e libera tudo. */
DWORD monitor_encerrar(Monitor *m);

#endif
