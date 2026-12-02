/* Estatísticas, listagem e relatório a partir do histórico. */
#include "relatorio.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "history.h"
#include "tempo.h"

/* Entre duas leituras conta-se no máximo isto: um buraco maior não é tempo medido. */
#define MAX_INTERVALO_S 120

/* Acrescenta uma ocorrência relevante e atualiza os contadores. */
static void contar(const Registro *r, EstatisticaDia *e, Texto *t)
{
    bool relevante = true;
    if (strcmp(r->evento, "MUDANCA_ESTADO") == 0 &&
        (strstr(r->dados, "para=ALARME") != NULL || strstr(r->dados, "para=QUEDA_ENERGIA") != NULL ||
         strstr(r->dados, "para=SEM_SINAL") != NULL)) {
        e->alarmes++;
    } else if (strcmp(r->evento, "ENERGIA") == 0) {
        if (strcmp(r->dados, "perdida") == 0) e->quedas++;
    } else if (strcmp(r->evento, "LACUNA") == 0) {
        e->lacunas++;
    } else {
        relevante = false;
    }
    if (relevante && t != NULL) {
        texto_f(t, "  %04d-%02d-%02d %02d:%02d:%02d  %-15s %s\r\n", r->quando.wYear, r->quando.wMonth,
                r->quando.wDay, r->quando.wHour, r->quando.wMinute, r->quando.wSecond, r->evento, r->dados);
    }
}

DWORD rel_dia(const char *dir, const SYSTEMTIME *dia, EstatisticaDia *e, Texto *ocorrencias)
{
    Mapa m;
    memset(e, 0, sizeof *e);
    DWORD erro = hist_mapear(dir, dia, &m);
    if (erro != 0) {
        return erro == ERROR_FILE_NOT_FOUND ? 0 : erro;
    }
    const char *linha;
    size_t n;
    size_t pos = 0;
    Registro r;
    bool fora = false;          /* a leitura anterior estava fora da faixa */
    SYSTEMTIME desde = { 0 };   /* instante da leitura anterior */

    while (hist_proxima_linha(&m, &pos, &linha, &n)) {
        if (!hist_ler_registro(linha, n, &r)) continue;   /* a verificação é que acusa */
        contar(&r, e, ocorrencias);

        const char *temp = strstr(r.dados, "temp=");
        bool mudanca = strcmp(r.evento, "MUDANCA_ESTADO") == 0;
        bool limite = mudanca || strcmp(r.evento, "INICIO") == 0 || strcmp(r.evento, "FIM") == 0;
        if (temp == NULL && !limite) continue;
        if (fora) {
            long long s = tempo_segundos(&desde, &r.quando);
            if (s > 0) e->fora_s += s < MAX_INTERVALO_S ? s : MAX_INTERVALO_S;
        }
        fora = temp != NULL && strstr(r.dados, "fora=1") != NULL;
        desde = r.quando;
        if (temp != NULL) {
            double v = strtod(temp + 5, NULL);
            e->min = e->tem_temp ? fmin(e->min, v) : v;
            e->max = e->tem_temp ? fmax(e->max, v) : v;
            e->tem_temp = true;
            if (strcmp(r.evento, "AMOSTRA") == 0) {
                e->amostras++;
                e->soma += v;
            }
        }
    }
    hist_desmapear(&m);
    return 0;
}

/* Data de 'dias' dias antes de 'agora'. */
static SYSTEMTIME dias_atras(const SYSTEMTIME *agora, int dias)
{
    FILETIME ft;
    SYSTEMTIME st = *agora;
    /* SystemTimeToFileTime/FileTimeToSystemTime: aritmética de datas sem tratar meses à mão.
     * Só falhariam com data inválida, e 'agora' vem do próprio Windows. */
    if (SystemTimeToFileTime(agora, &ft)) {
        ULONGLONG v = (ULONGLONG)ft.dwHighDateTime << 32 | ft.dwLowDateTime;
        v -= (ULONGLONG)dias * 864000000000u;
        ft.dwHighDateTime = (DWORD)(v >> 32);
        ft.dwLowDateTime = (DWORD)v;
        FileTimeToSystemTime(&ft, &st);
    }
    return st;
}

DWORD rel_historico(const char *dir, const SYSTEMTIME *agora, Texto *t)
{
    texto_f(t, "Histórico dos últimos %d dias\n", HIST_DIAS);
    texto_f(t, "dia         amostras     mín     máx   média   fora da faixa  alarmes\n");
    for (int i = HIST_DIAS - 1; i >= 0; i--) {
        SYSTEMTIME d = dias_atras(agora, i);
        EstatisticaDia e;
        DWORD erro = rel_dia(dir, &d, &e, NULL);
        if (erro != 0) return erro;
        texto_f(t, "%04d-%02d-%02d  %8ld ", d.wYear, d.wMonth, d.wDay, e.amostras);
        if (!e.tem_temp) {
            texto_f(t, "  sem dados\n");
            continue;
        }
        texto_f(t, "%7.2f %7.2f ", e.min, e.max);
        if (e.amostras > 0) texto_f(t, "%7.2f ", e.soma / (double)e.amostras);
        else texto_f(t, "     -- ");
        texto_f(t, "  %3lld min %02lld s  %7d\n", e.fora_s / 60, e.fora_s % 60, e.alarmes);
    }
    return 0;
}

DWORD rel_verificacao(const char *dir, Texto *t, bool *integro)
{
    Verificacao v;
    *integro = false;
    DWORD erro = hist_verificar(dir, &v);
    if (erro != 0) return erro;
    *integro = v.integro;
    if (v.integro) {
        texto_f(t, "Integridade: OK (%d arquivo(s), %lu linha(s))\n", v.arquivos, v.linhas);
    } else {
        texto_f(t, "Integridade: ADULTERADO em %s, linha %lu: %s\n", v.arquivo, v.linha, v.motivo);
    }
    return 0;
}

static DWORD gravar_arquivo(const char *nome, const Texto *t)
{
    DWORD escritos;
    DWORD erro = 0;
    /* CreateFile com CREATE_ALWAYS: cada relatório substitui o anterior. */
    HANDLE f = CreateFileA(nome, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    /* WriteFile + FlushFileBuffers: o relatório está no disco quando avisamos que terminou. */
    if (!WriteFile(f, t->buf, (DWORD)t->n, &escritos, NULL) || !FlushFileBuffers(f)) {
        erro = GetLastError();
    }
    CloseHandle(f);
    return erro;
}

DWORD rel_gerar(const char *dir, const SYSTEMTIME *agora)
{
    static char buf[131072];
    static char buf_ocorrencias[98304];
    char nome[MAX_PATH];
    Texto t;
    Texto oc;
    bool integro;
    int alarmes = 0;
    int quedas = 0;
    int lacunas = 0;
    texto_iniciar(&t, buf, sizeof buf);
    texto_iniciar(&oc, buf_ocorrencias, sizeof buf_ocorrencias);

    SYSTEMTIME de = dias_atras(agora, HIST_DIAS - 1);
    texto_f(&t, "ThermoFish - relatório gerado em %04d-%02d-%02d %02d:%02d:%02d\n", agora->wYear,
            agora->wMonth, agora->wDay, agora->wHour, agora->wMinute, agora->wSecond);
    texto_f(&t, "Período: %04d-%02d-%02d a %04d-%02d-%02d\n\n", de.wYear, de.wMonth, de.wDay,
            agora->wYear, agora->wMonth, agora->wDay);
    DWORD erro = rel_historico(dir, agora, &t);
    for (int i = HIST_DIAS - 1; erro == 0 && i >= 0; i--) {
        SYSTEMTIME d = dias_atras(agora, i);
        EstatisticaDia e;
        erro = rel_dia(dir, &d, &e, &oc);
        alarmes += e.alarmes;
        quedas += e.quedas;
        lacunas += e.lacunas;
    }
    if (erro != 0) return erro;
    texto_f(&t, "\nAlarmes: %d   Quedas de energia: %d   Lacunas: %d\n", alarmes, quedas, lacunas);
    erro = rel_verificacao(dir, &t, &integro);
    if (erro != 0) return erro;
    texto_f(&t, "\nOcorrências:\n%s", oc.n > 0 ? oc.buf : "  nenhuma\n");
    if (snprintf(nome, sizeof nome, "%s\\relatorio.txt", dir) >= (int)sizeof nome) {
        return ERROR_FILENAME_EXCED_RANGE;
    }
    return gravar_arquivo(nome, &t);
}
