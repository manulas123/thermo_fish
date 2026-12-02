#include <string.h>

#include "protocol.h"
#include "teste.h"

/* Alimenta o montador com um texto; devolve quantas linhas saíram (a última fica em 'linha'). */
static int alimentar(MontadorLinha *m, const char *s, char linha[PROTO_TAM_LINHA])
{
    int linhas = 0;
    char saida[PROTO_TAM_LINHA];
    for (; *s != '\0'; s++) {
        if (montador_byte(m, *s, saida)) {
            linhas++;
            strcpy(linha, saida);
        }
    }
    return linhas;
}

static void protocolo_checksum(void)
{
    char linha[PROTO_TAM_LINHA];
    char corpo[PROTO_TAM_LINHA];
    VERIFICAR(proto_checksum("PING", 4) == 0x10);   /* exemplo de docs/protocolo.md */
    VERIFICAR(proto_montar(linha, sizeof linha, "PING") && strcmp(linha, "PING*10\n") == 0);
    VERIFICAR(proto_validar("PING*10", corpo, sizeof corpo) && strcmp(corpo, "PING") == 0);
}

static void protocolo_linha_corrompida(void)
{
    char corpo[PROTO_TAM_LINHA];
    VERIFICAR(!proto_validar("PING*11", corpo, sizeof corpo));
    VERIFICAR(!proto_validar("PJNG*10", corpo, sizeof corpo));
    VERIFICAR(!proto_validar("PING*1G", corpo, sizeof corpo));
    VERIFICAR(!proto_validar("PING", corpo, sizeof corpo));
    VERIFICAR(!proto_validar("*00", corpo, sizeof corpo));
    VERIFICAR(!proto_validar("", corpo, sizeof corpo));
}

static void protocolo_linha_fragmentada(void)
{
    MontadorLinha m = { 0 };
    char linha[PROTO_TAM_LINHA];
    VERIFICAR(alimentar(&m, "PI", linha) == 0);
    VERIFICAR(alimentar(&m, "NG*1", linha) == 0);
    VERIFICAR(alimentar(&m, "0\r\nPO", linha) == 1 && strcmp(linha, "PING*10") == 0);
    VERIFICAR(alimentar(&m, "NG*16\n", linha) == 1 && strcmp(linha, "PONG*16") == 0);
    VERIFICAR(alimentar(&m, "\n\r\n", linha) == 0);
}

static void protocolo_linha_longa(void)
{
    MontadorLinha m = { 0 };
    char linha[PROTO_TAM_LINHA];
    char corpo[PROTO_TAM_LINHA];
    for (int i = 0; i < 300; i++) {
        VERIFICAR(!montador_byte(&m, 'A', linha));
    }
    VERIFICAR(montador_byte(&m, '\n', linha));
    VERIFICAR(!proto_validar(linha, corpo, sizeof corpo));
    VERIFICAR(alimentar(&m, "PING*10\n", linha) == 1 && strcmp(linha, "PING*10") == 0);
}

static void protocolo_data(void)
{
    Mensagem m;
    VERIFICAR(proto_interpretar("DATA,15000,-21.06,0,1,1", &m));
    VERIFICAR(m.tipo == MSG_DATA && m.ms == 15000 && m.temp == -21.06 && !m.alarme && m.porta && m.energia);
    VERIFICAR(!proto_interpretar("DATA,15000,nan,0,0,1", &m));
    VERIFICAR(!proto_interpretar("DATA,15000,-127.00,0,0,1", &m));
    VERIFICAR(!proto_interpretar("DATA,15000,-21.06,0,0", &m));
    VERIFICAR(!proto_interpretar("DATA,15000,-21.06,0,0,2", &m));
    VERIFICAR(!proto_interpretar("DATA,15000,-21.06,0,0,1,9", &m));
}

static void protocolo_outras_mensagens(void)
{
    Mensagem m;
    VERIFICAR(proto_interpretar("PWR,LOST", &m) && m.tipo == MSG_PWR_LOST);
    VERIFICAR(proto_interpretar("PWR,OK", &m) && m.tipo == MSG_PWR_OK);
    VERIFICAR(proto_interpretar("ACK,RANGE", &m) && m.tipo == MSG_ACK && strcmp(m.texto, "RANGE") == 0);
    VERIFICAR(proto_interpretar("ERR,SENSOR", &m) && m.tipo == MSG_ERR);
    VERIFICAR(proto_interpretar("RANGE,-24.00,-18.00", &m) && m.min == -24.0 && m.max == -18.0);
    VERIFICAR(!proto_interpretar("RANGE,-18,-24", &m));
    VERIFICAR(!proto_interpretar("PWR,TALVEZ", &m));
}

void testes_protocolo(void)
{
    TESTE(protocolo_checksum);
    TESTE(protocolo_linha_corrompida);
    TESTE(protocolo_linha_fragmentada);
    TESTE(protocolo_linha_longa);
    TESTE(protocolo_data);
    TESTE(protocolo_outras_mensagens);
}
