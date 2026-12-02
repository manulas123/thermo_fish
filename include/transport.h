#ifndef THERMOFISH_TRANSPORT_H
#define THERMOFISH_TRANSPORT_H

#include <stdbool.h>
#include <windows.h>

#include "protocol.h"

#define PIPE_SIMULADOR "\\\\.\\pipe\\thermofish_sim"

typedef enum { TR_LINHA, TR_TIMEOUT, TR_CANCELADO, TR_ERRO } ResultadoLeitura;

/* Interface comum: quem usa não sabe se fala com uma COM real ou com o simulador.
 * open, read_line e close são chamadas por uma única thread; write_line, por qualquer uma. */
typedef struct Transport Transport;
struct Transport {
    DWORD (*open)(Transport *t);              /* 0 ou o código de GetLastError */
    ResultadoLeitura (*read_line)(Transport *t, char linha[PROTO_TAM_LINHA], DWORD timeout_ms);
    DWORD (*write_line)(Transport *t, const char *corpo); /* acrescenta o checksum; 0 ou erro */
    void (*close)(Transport *t);

    char caminho[64];
    HANDLE cancelar;        /* evento de reset manual do chamador: interrompe as leituras */
    DWORD erro;             /* código da última falha de leitura */

    HANDLE h;               /* protegido por trava */
    CRITICAL_SECTION trava;
    HANDLE ev_leitura;      /* eventos de conclusão do I/O OVERLAPPED */
    HANDLE ev_escrita;
    MontadorLinha montador;
    char bytes[256];        /* bytes lidos e ainda não consumidos */
    DWORD n_bytes, i_bytes;
};

/* Preparam a estrutura; devolvem 0 ou o código de erro. */
DWORD transport_serial_init(Transport *t, const char *porta, HANDLE cancelar);
DWORD transport_pipe_init(Transport *t, HANDLE cancelar);
void transport_destruir(Transport *t);

/* Partes comuns às implementações (src/transport.c). */
DWORD transport_base_init(Transport *t, HANDLE cancelar);
void transport_publicar(Transport *t, HANDLE h);

#endif
