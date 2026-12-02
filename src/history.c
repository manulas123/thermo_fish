/* Histórico em arquivos diários, com registros encadeados por SHA-256. */
#include "history.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tempo.h"

#define TAM_LINHA 640

static void caminho(char *saida, size_t cap, const char *dir, const SYSTEMTIME *d)
{
    snprintf(saida, cap, "%s\\%04d-%02d-%02d.log", dir, d->wYear, d->wMonth, d->wDay);
}

static bool so_digitos(const char *s, const char *modelo)
{
    for (; *modelo != '\0'; s++, modelo++) {
        if (*modelo == '9' ? (*s < '0' || *s > '9') : *s != *modelo) return false;
    }
    return true;
}

/* Lê "AAAA-MM-DD" e, se com_hora, "THH:MM:SS". Não avança além do modelo. */
static bool ler_data(const char *s, bool com_hora, SYSTEMTIME *st)
{
    FILETIME ft;
    if (!so_digitos(s, com_hora ? "9999-99-99T99:99:99" : "9999-99-99")) return false;
    memset(st, 0, sizeof *st);
    st->wYear = (WORD)atoi(s);
    st->wMonth = (WORD)atoi(s + 5);
    st->wDay = (WORD)atoi(s + 8);
    if (com_hora) {
        st->wHour = (WORD)atoi(s + 11);
        st->wMinute = (WORD)atoi(s + 14);
        st->wSecond = (WORD)atoi(s + 17);
    }
    /* SystemTimeToFileTime recusa datas impossíveis, como 31 de fevereiro. */
    return SystemTimeToFileTime(st, &ft);
}

/* ---------- leitura ---------- */

DWORD hist_mapear(const char *dir, const SYSTEMTIME *dia, Mapa *m)
{
    char nome[MAX_PATH];
    LARGE_INTEGER tam;
    caminho(nome, sizeof nome, dir, dia);
    memset(m, 0, sizeof *m);

    /* CreateFile só leitura; FILE_SHARE_WRITE porque o próprio app pode estar gravando. */
    m->arquivo = CreateFileA(nome, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (m->arquivo == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    DWORD erro = 0;
    if (!GetFileSizeEx(m->arquivo, &tam)) {
        erro = GetLastError();
    } else if (tam.QuadPart > 0) {   /* arquivo vazio não pode ser mapeado */
        /* CreateFileMapping + MapViewOfFile: o arquivo vira memória e o kernel carrega as
         * páginas sob demanda, sem laço de leitura nem buffer. */
        m->mapa = CreateFileMappingA(m->arquivo, NULL, PAGE_READONLY, 0, 0, NULL);
        if (m->mapa == NULL) {
            erro = GetLastError();
        } else {
            m->p = MapViewOfFile(m->mapa, FILE_MAP_READ, 0, 0, (SIZE_T)tam.QuadPart);
            if (m->p == NULL) erro = GetLastError();
            m->n = (size_t)tam.QuadPart;
        }
    }
    if (erro != 0) {
        hist_desmapear(m);
    }
    return erro;
}

void hist_desmapear(Mapa *m)
{
    /* UnmapViewOfFile e CloseHandle: enquanto o mapa existe o arquivo não pode ser truncado. */
    if (m->p != NULL) UnmapViewOfFile(m->p);
    if (m->mapa != NULL) CloseHandle(m->mapa);
    CloseHandle(m->arquivo);
    memset(m, 0, sizeof *m);
}

bool hist_proxima_linha(const Mapa *m, size_t *pos, const char **linha, size_t *n)
{
    if (*pos >= m->n) return false;
    const char *inicio = m->p + *pos;
    const char *fim = memchr(inicio, '\n', m->n - *pos);
    if (fim == NULL) return false;   /* fragmento: ainda não é um registro */
    *linha = inicio;
    *n = (size_t)(fim - inicio);
    *pos += *n + 1;
    return true;
}

bool hist_ler_registro(const char *linha, size_t n, Registro *r)
{
    char copia[TAM_LINHA];
    char *campo[6];
    if (n >= sizeof copia || memchr(linha, '\0', n) != NULL) return false;
    memcpy(copia, linha, n);
    copia[n] = '\0';

    char *p = copia;
    for (int i = 0; i < 6; i++) {
        campo[i] = p;
        p = strchr(p, '|');
        if (i < 5) {
            if (p == NULL) return false;
            *p++ = '\0';
        } else if (p != NULL) {
            return false;
        }
    }
    char *fim;
    r->seq = strtoul(campo[0], &fim, 10);
    if (fim == campo[0] || *fim != '\0' || strlen(campo[1]) != 19 || !ler_data(campo[1], true, &r->quando) ||
        strlen(campo[2]) >= sizeof r->evento || strlen(campo[3]) >= sizeof r->dados ||
        strlen(campo[4]) != SHA256_HEX || strlen(campo[5]) != SHA256_HEX) {
        return false;
    }
    strcpy(r->evento, campo[2]);
    strcpy(r->dados, campo[3]);
    strcpy(r->anterior, campo[4]);
    strcpy(r->hash, campo[5]);
    r->assinado = n - SHA256_HEX - 1;   /* tudo, menos "|<hash>" */
    return true;
}

static int comparar_datas(const void *a, const void *b)
{
    long long s = tempo_segundos(b, a);
    return s < 0 ? -1 : s > 0;
}

DWORD hist_listar(const char *dir, SYSTEMTIME datas[HIST_MAX_ARQ], int *n)
{
    char padrao[MAX_PATH];
    WIN32_FIND_DATAA achado;
    *n = 0;
    snprintf(padrao, sizeof padrao, "%s\\*.log", dir);

    /* FindFirstFile/FindNextFile: enumera a pasta; só interessam nomes AAAA-MM-DD.log. */
    HANDLE busca = FindFirstFileA(padrao, &achado);
    if (busca == INVALID_HANDLE_VALUE) {
        DWORD erro = GetLastError();
        return erro == ERROR_FILE_NOT_FOUND ? 0 : erro;
    }
    DWORD erro = 0;
    do {
        SYSTEMTIME d;
        if (strlen(achado.cFileName) == 14 && so_digitos(achado.cFileName, "9999-99-99.log") &&
            ler_data(achado.cFileName, false, &d)) {
            if (*n == HIST_MAX_ARQ) {
                erro = ERROR_TOO_MANY_NAMES;
                break;
            }
            datas[(*n)++] = d;
        }
    } while (FindNextFileA(busca, &achado));
    if (erro == 0 && GetLastError() != ERROR_NO_MORE_FILES) {
        erro = GetLastError();
    }
    FindClose(busca);
    qsort(datas, (size_t)*n, sizeof datas[0], comparar_datas);
    return erro;
}

/* Último registro completo e legível do arquivo; devolve também onde termina a última linha. */
static bool ultimo_registro(const Mapa *m, Registro *r, size_t *fim)
{
    Registro atual;
    const char *linha;
    size_t n;
    bool achou = false;
    *fim = 0;
    while (hist_proxima_linha(m, fim, &linha, &n)) {
        if (hist_ler_registro(linha, n, &atual)) {
            *r = atual;
            achou = true;
        }
    }
    return achou;
}

bool hist_ultimo(const char *dir, SYSTEMTIME *quando)
{
    SYSTEMTIME datas[HIST_MAX_ARQ];
    int n;
    bool achou = false;
    if (hist_listar(dir, datas, &n) != 0) return false;
    while (!achou && n > 0) {
        Mapa m;
        Registro r;
        size_t fim;
        if (hist_mapear(dir, &datas[--n], &m) == 0) {
            achou = ultimo_registro(&m, &r, &fim);
            if (achou) *quando = r.quando;
            hist_desmapear(&m);
        }
    }
    return achou;
}

long long hist_lacuna(const SYSTEMTIME *ultimo, const SYSTEMTIME *agora)
{
    long long s = tempo_segundos(ultimo, agora);
    return s > HIST_LACUNA_S ? s : 0;
}

/* ---------- gravação ---------- */

DWORD hist_reter(const char *dir, const SYSTEMTIME *agora, int *apagados)
{
    SYSTEMTIME datas[HIST_MAX_ARQ];
    int n;
    *apagados = 0;
    DWORD erro = hist_listar(dir, datas, &n);
    for (int i = 0; i < n; i++) {
        if (tempo_dias(&datas[i], agora) > HIST_DIAS) {
            char nome[MAX_PATH];
            caminho(nome, sizeof nome, dir, &datas[i]);
            /* DeleteFile: aplica a retenção de 4 dias. Um arquivo preso não impede os outros. */
            if (DeleteFileA(nome)) (*apagados)++;
            else erro = GetLastError();
        }
    }
    return erro;
}

static DWORD gravar(Historico *h, const SYSTEMTIME *agora, const char *evento, const char *dados)
{
    char linha[TAM_LINHA];
    char hash[SHA256_HEX + 1];
    char limpos[200];
    DWORD escritos;

    snprintf(limpos, sizeof limpos, "%s", dados);
    for (char *c = limpos; *c != '\0'; c++) {
        if (*c == '|' || (unsigned char)*c < ' ') *c = '/';   /* não quebrar o formato */
    }
    int n = snprintf(linha, sizeof linha, "%lu|%04d-%02d-%02dT%02d:%02d:%02d|%s|%s|%s", h->seq + 1,
                     agora->wYear, agora->wMonth, agora->wDay, agora->wHour, agora->wMinute,
                     agora->wSecond, evento, limpos, h->hash);
    sha256_hex(linha, (size_t)n, hash);
    n += snprintf(linha + n, sizeof linha - (size_t)n, "|%s\n", hash);

    /* WriteFile com FILE_APPEND_DATA: o kernel sempre escreve no fim do arquivo.
     * FlushFileBuffers força a ida ao disco: o registro sobrevive a uma queda de energia. */
    if (!WriteFile(h->arquivo, linha, (DWORD)n, &escritos, NULL) || !FlushFileBuffers(h->arquivo)) {
        DWORD erro = GetLastError();
        hist_fechar(h);   /* reabre no próximo registro, descartando um eventual fragmento */
        return erro;
    }
    h->seq++;
    strcpy(h->hash, hash);
    return 0;
}

/* Corta bytes após a última quebra de linha (registro interrompido por queda de energia). */
static DWORD truncar(const char *nome, size_t tamanho)
{
    LARGE_INTEGER pos = { .QuadPart = (LONGLONG)tamanho };
    DWORD erro = 0;
    HANDLE f = CreateFileA(nome, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    /* SetFilePointerEx + SetEndOfFile: define o novo fim do arquivo. */
    if (!SetFilePointerEx(f, pos, NULL, FILE_BEGIN) || !SetEndOfFile(f)) {
        erro = GetLastError();
    }
    CloseHandle(f);
    return erro;
}

static DWORD abrir_dia(Historico *h, const SYSTEMTIME *agora)
{
    char nome[MAX_PATH];
    Mapa m;
    size_t sobra = 0;
    caminho(nome, sizeof nome, h->dir, agora);
    h->seq = 0;
    memset(h->hash, '0', SHA256_HEX);
    h->hash[SHA256_HEX] = '\0';

    /* Continua a cadeia de um arquivo já existente do mesmo dia. */
    DWORD erro = hist_mapear(h->dir, agora, &m);
    if (erro == 0) {
        Registro r;
        size_t fim;
        if (ultimo_registro(&m, &r, &fim)) {
            h->seq = r.seq;
            strcpy(h->hash, r.hash);
        }
        sobra = m.n - fim;
        hist_desmapear(&m);
        if (sobra > 0) erro = truncar(nome, fim);
    } else if (erro == ERROR_FILE_NOT_FOUND) {
        erro = 0;
    }
    if (erro != 0) {
        return erro;
    }
    /* CreateFile: FILE_APPEND_DATA só permite acrescentar; FILE_SHARE_READ deixa outros lerem,
     * mas impede uma segunda instância de gravar e embaralhar a cadeia. */
    h->arquivo = CreateFileA(nome, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    if (h->arquivo == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    h->dia = *agora;
    if (sobra > 0) {
        char texto[64];
        snprintf(texto, sizeof texto, "registro incompleto descartado (%zu bytes)", sobra);
        return gravar(h, agora, "ERRO", texto);
    }
    return 0;
}

/* Garante a pasta, aplica a retenção e abre o arquivo do dia. */
static DWORD preparar_dia(Historico *h, const SYSTEMTIME *agora)
{
    int apagados;
    /* CreateDirectory: a pasta pode não existir na primeira execução. */
    if (!CreateDirectoryA(h->dir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        return GetLastError();
    }
    DWORD erro_retencao = hist_reter(h->dir, agora, &apagados);
    DWORD erro = abrir_dia(h, agora);
    if (erro == 0 && erro_retencao != 0) {
        /* arquivo antigo preso por outro programa: não impede de gravar, só fica registrado */
        char texto[64];
        snprintf(texto, sizeof texto, "retencao falhou (codigo %lu)", erro_retencao);
        erro = gravar(h, agora, "ERRO", texto);
    }
    return erro;
}

DWORD hist_abrir(Historico *h, const char *dir, const SYSTEMTIME *agora)
{
    memset(h, 0, sizeof *h);
    h->arquivo = INVALID_HANDLE_VALUE;
    if (snprintf(h->dir, sizeof h->dir, "%s", dir) >= (int)sizeof h->dir) {
        return ERROR_FILENAME_EXCED_RANGE;
    }
    return preparar_dia(h, agora);
}

DWORD hist_registrar(Historico *h, const SYSTEMTIME *agora, const char *evento, const char *dados)
{
    DWORD erro = 0;
    if (h->arquivo != INVALID_HANDLE_VALUE && tempo_dias(&h->dia, agora) != 0) {
        hist_fechar(h);   /* virada do dia */
    }
    if (h->arquivo == INVALID_HANDLE_VALUE) {
        erro = preparar_dia(h, agora);
    }
    return erro != 0 ? erro : gravar(h, agora, evento, dados);
}

void hist_fechar(Historico *h)
{
    if (h->arquivo != INVALID_HANDLE_VALUE) {
        CloseHandle(h->arquivo);
        h->arquivo = INVALID_HANDLE_VALUE;
    }
}

/* ---------- integridade ---------- */

/* Devolve NULL se o arquivo está íntegro, ou o motivo da primeira falha. */
static const char *verificar_arquivo(const Mapa *m, const SYSTEMTIME *dia, unsigned long *linhas)
{
    char anterior[SHA256_HEX + 1];
    char calculado[SHA256_HEX + 1];
    const char *linha;
    size_t n;
    size_t pos = 0;
    memset(anterior, '0', SHA256_HEX);
    anterior[SHA256_HEX] = '\0';
    *linhas = 0;

    while (hist_proxima_linha(m, &pos, &linha, &n)) {
        Registro r;
        (*linhas)++;
        if (!hist_ler_registro(linha, n, &r)) return "formato inválido";
        sha256_hex(linha, r.assinado, calculado);
        if (strcmp(calculado, r.hash) != 0) return "hash da linha não confere";
        if (strcmp(anterior, r.anterior) != 0) return "cadeia rompida (linha removida ou trocada)";
        if (r.seq != *linhas) return "número de sequência fora de ordem";
        if (tempo_dias(dia, &r.quando) != 0) return "data diferente da do arquivo";
        strcpy(anterior, r.hash);
    }
    if (pos < m->n) {
        (*linhas)++;
        return "última linha incompleta";
    }
    return NULL;
}

DWORD hist_verificar(const char *dir, Verificacao *v)
{
    SYSTEMTIME datas[HIST_MAX_ARQ];
    int n;
    memset(v, 0, sizeof *v);
    v->integro = true;
    DWORD erro = hist_listar(dir, datas, &n);
    for (int i = 0; erro == 0 && v->integro && i < n; i++) {
        Mapa m;
        unsigned long linhas;
        erro = hist_mapear(dir, &datas[i], &m);
        if (erro != 0) break;
        v->motivo = verificar_arquivo(&m, &datas[i], &linhas);
        hist_desmapear(&m);
        v->arquivos++;
        v->linhas += linhas;
        if (v->motivo != NULL) {
            v->integro = false;
            v->linha = linhas;
            snprintf(v->arquivo, sizeof v->arquivo, "%04d-%02d-%02d.log",
                     datas[i].wYear % 10000, datas[i].wMonth % 100, datas[i].wDay % 100);
        }
    }
    return erro;
}
