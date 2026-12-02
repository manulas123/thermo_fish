/* Testes do histórico em uma pasta temporária própria, com datas falsas. */
#include <stdio.h>
#include <string.h>

#include "history.h"
#include "relatorio.h"
#include "teste.h"

static char pasta[MAX_PATH];

static SYSTEMTIME data(int dia, int hora, int minuto, int segundo)
{
    /* dias de dezembro de 2026; valores <= 0 caem em novembro (30 dias) */
    SYSTEMTIME st = { .wYear = 2026, .wMonth = (WORD)(dia > 0 ? 12 : 11), .wDay = (WORD)(dia > 0 ? dia : 30 + dia),
                      .wHour = (WORD)hora, .wMinute = (WORD)minuto, .wSecond = (WORD)segundo };
    return st;
}

static void nome_arquivo(char *nome, const SYSTEMTIME *d)
{
    snprintf(nome, MAX_PATH, "%.200s\\%04d-%02d-%02d.log", pasta, d->wYear, d->wMonth, d->wDay);
}

/* Apaga só o que os testes criam: arquivos .log datados e o relatório. */
static void limpar(void)
{
    SYSTEMTIME datas[HIST_MAX_ARQ];
    char nome[MAX_PATH];
    int n;
    VERIFICAR(hist_listar(pasta, datas, &n) == 0);
    for (int i = 0; i < n; i++) {
        nome_arquivo(nome, &datas[i]);
        VERIFICAR(DeleteFileA(nome));
    }
}

static void registrar(Historico *h, SYSTEMTIME quando, const char *evento, const char *dados)
{
    VERIFICAR(hist_registrar(h, &quando, evento, dados) == 0);
}

static void criar_log(SYSTEMTIME inicio)
{
    Historico h;
    VERIFICAR(hist_abrir(&h, pasta, &inicio) == 0);
    registrar(&h, inicio, "INICIO", "teste");
    for (int i = 1; i <= 5; i++) {
        inicio.wSecond++;
        registrar(&h, inicio, "AMOSTRA", "temp=-21.00;fora=0");
    }
    hist_fechar(&h);
}

static void tocar_byte(const SYSTEMTIME *d, long long pos, char novo)
{
    char nome[MAX_PATH];
    DWORD n;
    LARGE_INTEGER p = { .QuadPart = pos };
    nome_arquivo(nome, d);
    HANDLE f = CreateFileA(nome, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    VERIFICAR(f != INVALID_HANDLE_VALUE);
    VERIFICAR(SetFilePointerEx(f, p, NULL, pos < 0 ? FILE_END : FILE_BEGIN));
    VERIFICAR(WriteFile(f, &novo, 1, &n, NULL));
    CloseHandle(f);
}

static int existe(const SYSTEMTIME *d)
{
    char nome[MAX_PATH];
    nome_arquivo(nome, d);
    return GetFileAttributesA(nome) != INVALID_FILE_ATTRIBUTES;
}

static void historico_integro(void)
{
    Verificacao v;
    SYSTEMTIME d = data(2, 10, 0, 0);
    limpar();
    criar_log(d);
    criar_log(d);   /* reabrir no mesmo dia continua a cadeia */
    VERIFICAR(hist_verificar(pasta, &v) == 0);
    VERIFICAR(v.integro && v.linhas == 12 && v.arquivos == 1);
}

/* Altera cada byte do arquivo, um por vez: todos precisam ser detectados. */
static void historico_um_byte_alterado(void)
{
    SYSTEMTIME d = data(2, 10, 0, 0);
    Mapa m;
    Verificacao v;
    char original[4096];
    limpar();
    criar_log(d);
    VERIFICAR(hist_mapear(pasta, &d, &m) == 0);
    size_t n = m.n;
    VERIFICAR(n < sizeof original);
    memcpy(original, m.p, n);
    hist_desmapear(&m);

    int nao_detectados = 0;
    for (size_t i = 0; i < n; i++) {
        tocar_byte(&d, (long long)i, original[i] == 'X' ? 'Y' : 'X');
        VERIFICAR(hist_verificar(pasta, &v) == 0);
        if (v.integro) nao_detectados++;
        tocar_byte(&d, (long long)i, original[i]);
    }
    VERIFICAR(nao_detectados == 0);
    VERIFICAR(hist_verificar(pasta, &v) == 0 && v.integro);
}

static void historico_aponta_linha(void)
{
    SYSTEMTIME d = data(2, 10, 0, 0);
    Mapa m;
    Verificacao v;
    limpar();
    criar_log(d);
    VERIFICAR(hist_mapear(pasta, &d, &m) == 0);
    size_t pos = 0;
    const char *linha = NULL;
    size_t n;
    for (int i = 0; i < 4; i++) {
        VERIFICAR(hist_proxima_linha(&m, &pos, &linha, &n));
    }
    long long alvo = (long long)(strstr(linha, "-21.00") - m.p) + 1;
    hist_desmapear(&m);
    tocar_byte(&d, alvo, '1');   /* -21.00 vira -11.00 */
    VERIFICAR(hist_verificar(pasta, &v) == 0);
    VERIFICAR(!v.integro && v.linha == 4 && strcmp(v.arquivo, "2026-12-02.log") == 0);
}

static void historico_linha_interrompida(void)
{
    SYSTEMTIME d = data(2, 10, 0, 0);
    Verificacao v;
    Historico h;
    limpar();
    criar_log(d);
    char nome[MAX_PATH];
    DWORD n;
    nome_arquivo(nome, &d);
    HANDLE f = CreateFileA(nome, FILE_APPEND_DATA, 0, NULL, OPEN_EXISTING, 0, NULL);
    VERIFICAR(WriteFile(f, "7|2026-12-02T10:", 16, &n, NULL));
    CloseHandle(f);
    VERIFICAR(hist_verificar(pasta, &v) == 0 && !v.integro && v.linha == 7);
    VERIFICAR(hist_abrir(&h, pasta, &d) == 0);   /* descarta o fragmento e registra ERRO */
    hist_fechar(&h);
    VERIFICAR(hist_verificar(pasta, &v) == 0 && v.integro && v.linhas == 7);
}

static void historico_segunda_instancia(void)
{
    SYSTEMTIME d = data(2, 10, 0, 0);
    Historico a;
    Historico b;
    limpar();
    VERIFICAR(hist_abrir(&a, pasta, &d) == 0);
    VERIFICAR(hist_abrir(&b, pasta, &d) == ERROR_SHARING_VIOLATION);
    hist_fechar(&a);
}

static void retencao_quatro_dias(void)
{
    SYSTEMTIME hoje = data(5, 8, 0, 0);
    int apagados;
    limpar();
    for (int i = -2; i <= 5; i++) {
        criar_log(data(i, 23, 59, 0));   /* 28/11 a 05/12; abrir também aplica a retenção */
    }
    VERIFICAR(hist_reter(pasta, &hoje, &apagados) == 0);
    for (int i = -2; i <= 5; i++) {
        SYSTEMTIME d = data(i, 0, 0, 0);
        VERIFICAR(existe(&d) == (5 - i <= HIST_DIAS));
    }
}

/* Um arquivo antigo aberto em outro programa não pode impedir o histórico de abrir. */
static void retencao_arquivo_preso(void)
{
    SYSTEMTIME velho = data(-2, 10, 0, 0);
    SYSTEMTIME outro = data(-1, 10, 0, 0);
    SYSTEMTIME hoje = data(5, 8, 0, 0);
    char nome[MAX_PATH];
    Historico h;
    Verificacao v;
    limpar();
    criar_log(velho);
    criar_log(outro);
    nome_arquivo(nome, &velho);
    HANDLE preso = CreateFileA(nome, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    VERIFICAR(preso != INVALID_HANDLE_VALUE);
    VERIFICAR(hist_abrir(&h, pasta, &hoje) == 0);
    VERIFICAR(existe(&velho) && !existe(&outro) && h.seq == 1);   /* registrou o ERRO */
    hist_fechar(&h);
    CloseHandle(preso);
    VERIFICAR(hist_verificar(pasta, &v) == 0 && v.integro);
}

static void virada_do_dia(void)
{
    Historico h;
    Verificacao v;
    SYSTEMTIME antes = data(2, 23, 59, 59);
    SYSTEMTIME depois = data(3, 0, 0, 1);
    limpar();
    VERIFICAR(hist_abrir(&h, pasta, &antes) == 0);
    registrar(&h, antes, "AMOSTRA", "temp=-21.00;fora=0");
    registrar(&h, depois, "AMOSTRA", "temp=-21.00;fora=0");
    hist_fechar(&h);
    VERIFICAR(existe(&antes) && existe(&depois));
    VERIFICAR(hist_verificar(pasta, &v) == 0 && v.integro && v.arquivos == 2);
}

static void lacuna_detectada(void)
{
    SYSTEMTIME ultimo;
    SYSTEMTIME dia_seguinte = data(3, 10, 0, 5);
    SYSTEMTIME limite = data(2, 10, 2, 5);
    SYSTEMTIME passou = data(2, 10, 2, 6);
    limpar();
    VERIFICAR(!hist_ultimo(pasta, &ultimo));
    criar_log(data(2, 10, 0, 0));   /* último registro às 10:00:05 */
    VERIFICAR(hist_ultimo(pasta, &ultimo));
    VERIFICAR(hist_lacuna(&ultimo, &limite) == 0);
    VERIFICAR(hist_lacuna(&ultimo, &passou) == 121);
    VERIFICAR(hist_lacuna(&ultimo, &dia_seguinte) == 86400);
}

static void estatisticas_do_dia(void)
{
    SYSTEMTIME d = data(2, 10, 0, 0);
    Historico h;
    EstatisticaDia e;
    limpar();
    VERIFICAR(hist_abrir(&h, pasta, &d) == 0);
    registrar(&h, d, "AMOSTRA", "temp=-20.00;fora=0");
    registrar(&h, data(2, 10, 0, 30), "AMOSTRA", "temp=-16.00;fora=1");
    registrar(&h, data(2, 10, 1, 0), "MUDANCA_ESTADO", "de=ATENCAO;para=ALARME;temp=-15.00;fora=1");
    registrar(&h, data(2, 10, 1, 10), "AMOSTRA", "temp=-21.00;fora=0");
    registrar(&h, data(2, 10, 1, 20), "ENERGIA", "perdida");
    hist_fechar(&h);
    VERIFICAR(rel_dia(pasta, &d, &e, NULL) == 0);
    VERIFICAR(e.amostras == 3 && e.min == -21.0 && e.max == -15.0 && e.soma == -57.0);
    VERIFICAR(e.fora_s == 40 && e.alarmes == 1 && e.quedas == 1);
}

void testes_historico(void)
{
    char temp[MAX_PATH];
    DWORD n = GetTempPathA(sizeof temp, temp);
    if (n == 0 || n > 150) {
        teste_verificar(0, "GetTempPathA", __FILE__, __LINE__);
        return;
    }
    snprintf(pasta, sizeof pasta, "%.150sthermofish_teste_%lu", temp, GetCurrentProcessId());
    if (!CreateDirectoryA(pasta, NULL)) {
        printf("não foi possível criar %s (código %lu)\n", pasta, GetLastError());
    }
    TESTE(historico_integro);
    TESTE(historico_um_byte_alterado);
    TESTE(historico_aponta_linha);
    TESTE(historico_linha_interrompida);
    TESTE(historico_segunda_instancia);
    TESTE(retencao_quatro_dias);
    TESTE(retencao_arquivo_preso);
    TESTE(virada_do_dia);
    TESTE(lacuna_detectada);
    TESTE(estatisticas_do_dia);
    limpar();
    RemoveDirectoryA(pasta);
}
