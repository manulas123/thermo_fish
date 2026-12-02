#ifndef THERMOFISH_PROTOCOL_H
#define THERMOFISH_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Maior linha aceita, já contando o terminador '\0'. */
#define PROTO_TAM_LINHA 96

typedef enum {
    MSG_DATA, MSG_PWR_LOST, MSG_PWR_OK, MSG_PONG, MSG_ACK, MSG_ERR,   /* dispositivo -> PC */
    MSG_GET, MSG_PING, MSG_ALARM_ON, MSG_ALARM_OFF, MSG_RANGE         /* PC -> dispositivo */
} TipoMsg;

typedef struct {
    TipoMsg tipo;
    unsigned long ms;            /* DATA */
    double temp;                 /* DATA */
    bool alarme, porta, energia; /* DATA */
    double min, max;             /* RANGE */
    char texto[32];              /* ACK e ERR */
} Mensagem;

/* Junta bytes que chegam em pedaços até formar uma linha completa. */
typedef struct {
    char buf[PROTO_TAM_LINHA];
    size_t n;
    bool estourou;
} MontadorLinha;

uint8_t proto_checksum(const char *corpo, size_t n);
bool proto_montar(char *saida, size_t cap, const char *corpo);

/* Verifica o checksum e copia o corpo (sem "*HH"). */
bool proto_validar(const char *linha, char *corpo, size_t cap);
bool proto_interpretar(const char *corpo, Mensagem *m);

/* Consome um byte; devolve true quando 'linha' recebeu uma linha completa.
 * Linha longa demais sai como "!", que nunca passa na validação (e assim é contada). */
bool montador_byte(MontadorLinha *m, char c, char linha[PROTO_TAM_LINHA]);

/* Lê "<min>,<max>" ou "<min> <max>". */
bool proto_ler_faixa(const char *s, double *min, double *max);

#endif
