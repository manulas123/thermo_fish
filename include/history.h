#ifndef THERMOFISH_HISTORY_H
#define THERMOFISH_HISTORY_H

#include <stdbool.h>
#include <windows.h>

#include "sha256.h"

#define HIST_DIAS       4
#define HIST_LACUNA_S   120
#define HIST_MAX_ARQ    64

/* Histórico em arquivos <dir>\AAAA-MM-DD.log, uma linha por registro:
 *   <seq>|<data ISO>|<evento>|<dados>|<hash anterior>|<hash da linha>
 * Todas as funções recebem "agora" de quem chama, para serem testáveis com datas falsas. */
typedef struct {
    char dir[200];
    HANDLE arquivo;                  /* INVALID_HANDLE_VALUE se fechado */
    SYSTEMTIME dia;
    unsigned long seq;               /* último número gravado */
    char hash[SHA256_HEX + 1];       /* hash da última linha */
} Historico;

typedef struct {
    unsigned long seq;
    SYSTEMTIME quando;
    char evento[24];
    char dados[256];
    char anterior[SHA256_HEX + 1];
    char hash[SHA256_HEX + 1];
    size_t assinado;                 /* bytes cobertos pelo hash da linha */
} Registro;

/* Arquivo mapeado em memória, somente leitura. */
typedef struct {
    HANDLE arquivo, mapa;
    const char *p;
    size_t n;
} Mapa;

typedef struct {
    int arquivos;
    unsigned long linhas;
    bool integro;
    char arquivo[16];                /* primeira falha: arquivo, linha e motivo */
    unsigned long linha;
    const char *motivo;
} Verificacao;

DWORD hist_abrir(Historico *h, const char *dir, const SYSTEMTIME *agora);
DWORD hist_registrar(Historico *h, const SYSTEMTIME *agora, const char *evento, const char *dados);
void hist_fechar(Historico *h);

/* Apaga arquivos com mais de HIST_DIAS dias. */
DWORD hist_reter(const char *dir, const SYSTEMTIME *agora, int *apagados);

/* Datas dos arquivos existentes, em ordem crescente. */
DWORD hist_listar(const char *dir, SYSTEMTIME datas[HIST_MAX_ARQ], int *n);

/* Instante do último registro completo; false se não houver nenhum. */
bool hist_ultimo(const char *dir, SYSTEMTIME *quando);

/* Segundos sem monitorar, ou 0 se a diferença não passa de HIST_LACUNA_S. */
long long hist_lacuna(const SYSTEMTIME *ultimo, const SYSTEMTIME *agora);

DWORD hist_verificar(const char *dir, Verificacao *v);

/* Leitura linha a linha. */
DWORD hist_mapear(const char *dir, const SYSTEMTIME *dia, Mapa *m);
void hist_desmapear(Mapa *m);
bool hist_proxima_linha(const Mapa *m, size_t *pos, const char **linha, size_t *n);
bool hist_ler_registro(const char *linha, size_t n, Registro *r);

#endif
