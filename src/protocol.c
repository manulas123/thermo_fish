/* Protocolo serial (docs/protocolo.md). Código puro: não faz chamadas de sistema. */
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t proto_checksum(const char *corpo, size_t n)
{
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= (uint8_t)corpo[i];
    }
    return x;
}

bool proto_montar(char *saida, size_t cap, const char *corpo)
{
    int n = snprintf(saida, cap, "%s*%02X\n", corpo, (unsigned)proto_checksum(corpo, strlen(corpo)));
    return n > 0 && (size_t)n < cap && n <= PROTO_TAM_LINHA;
}

static int valor_hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool proto_validar(const char *linha, char *corpo, size_t cap)
{
    size_t n = strlen(linha);
    if (n < 4 || linha[n - 3] != '*' || n - 3 >= cap) {
        return false;
    }
    int alto = valor_hex(linha[n - 2]);
    int baixo = valor_hex(linha[n - 1]);
    if (alto < 0 || baixo < 0 || proto_checksum(linha, n - 3) != (alto << 4 | baixo)) {
        return false;
    }
    memcpy(corpo, linha, n - 3);
    corpo[n - 3] = '\0';
    return true;
}

/* Lê um decimal simples (sem inf, nan, hexadecimal ou expoente) e avança o cursor. */
static bool ler_decimal(const char **p, double *v)
{
    const char *s = *p;
    if (*s == '-') s++;
    if (*s < '0' || *s > '9') return false;
    while (*s >= '0' && *s <= '9') s++;
    if (*s == '.') {
        s++;
        if (*s < '0' || *s > '9') return false;
        while (*s >= '0' && *s <= '9') s++;
    }
    *v = strtod(*p, NULL);
    *p = s;
    return true;
}

static bool ler_bit(const char **p, bool *v)
{
    if ((*p)[0] != ',' || ((*p)[1] != '0' && (*p)[1] != '1')) return false;
    *v = (*p)[1] == '1';
    *p += 2;
    return true;
}

bool proto_ler_faixa(const char *s, double *min, double *max)
{
    if (!ler_decimal(&s, min) || (*s != ',' && *s != ' ')) return false;
    s++;
    return ler_decimal(&s, max) && *s == '\0';
}

static bool interpretar_data(const char *p, Mensagem *m)
{
    double ms;
    if (*p == '-' || !ler_decimal(&p, &ms) || ms > 4294967295.0 || *p++ != ',') return false;
    m->ms = (unsigned long)ms;
    if (!ler_decimal(&p, &m->temp) || m->temp < -55.0 || m->temp > 125.0) return false;
    return ler_bit(&p, &m->alarme) && ler_bit(&p, &m->porta) && ler_bit(&p, &m->energia) && *p == '\0';
}

bool proto_interpretar(const char *corpo, Mensagem *m)
{
    static const struct { const char *corpo; TipoMsg tipo; } fixas[] = {
        {"PWR,LOST", MSG_PWR_LOST}, {"PWR,OK", MSG_PWR_OK}, {"PONG", MSG_PONG},
        {"GET", MSG_GET}, {"PING", MSG_PING},
        {"ALARM,ON", MSG_ALARM_ON}, {"ALARM,OFF", MSG_ALARM_OFF},
    };

    memset(m, 0, sizeof *m);
    for (size_t i = 0; i < sizeof fixas / sizeof fixas[0]; i++) {
        if (strcmp(corpo, fixas[i].corpo) == 0) {
            m->tipo = fixas[i].tipo;
            return true;
        }
    }
    if (strncmp(corpo, "DATA,", 5) == 0) {
        m->tipo = MSG_DATA;
        return interpretar_data(corpo + 5, m);
    }
    if (strncmp(corpo, "RANGE,", 6) == 0) {
        m->tipo = MSG_RANGE;
        return proto_ler_faixa(corpo + 6, &m->min, &m->max) && m->min < m->max;
    }
    if (strncmp(corpo, "ACK,", 4) == 0 || strncmp(corpo, "ERR,", 4) == 0) {
        m->tipo = corpo[0] == 'A' ? MSG_ACK : MSG_ERR;
        snprintf(m->texto, sizeof m->texto, "%.31s", corpo + 4);
        return corpo[4] != '\0';
    }
    return false;
}

bool montador_byte(MontadorLinha *m, char c, char linha[PROTO_TAM_LINHA])
{
    if (c == '\n') {
        bool completa = m->n > 0 || m->estourou;
        if (m->estourou) {
            strcpy(linha, "!");
        } else {
            memcpy(linha, m->buf, m->n);
            linha[m->n] = '\0';
        }
        m->n = 0;
        m->estourou = false;
        return completa;
    }
    if (c == '\r') {
        return false;
    }
    if (m->n < PROTO_TAM_LINHA - 1) {
        /* byte nulo truncaria a string; troca por algo que falha no checksum */
        m->buf[m->n++] = c != '\0' ? c : '?';
    } else {
        m->estourou = true;
    }
    return false;
}
