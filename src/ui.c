/* Interface de console: tela VT/ANSI redesenhada no lugar e leitura de teclas. */
#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "erro.h"
#include "texto.h"

#define ALTURA_GRAFICO 8
#define FIM_LINHA "\x1b[K\r\n"   /* apaga o resto da linha anterior */

static void escrever(const Ui *ui, const char *s, size_t n)
{
    DWORD escritos;
    /* WriteFile com o quadro inteiro de uma vez: evita cintilação. Uma falha aqui não tem
     * onde ser mostrada e não deve parar o monitoramento. */
    WriteFile(ui->saida, s, (DWORD)n, &escritos, NULL);
}

void ui_iniciar(Ui *ui)
{
    memset(ui, 0, sizeof *ui);
    ui->saida = GetStdHandle(STD_OUTPUT_HANDLE);
    ui->entrada = GetStdHandle(STD_INPUT_HANDLE);

    /* GetConsoleMode só funciona em console: assim se detecta saída redirecionada.
     * SetConsoleMode liga as sequências VT (cores e posicionamento do cursor). */
    if (GetConsoleMode(ui->saida, &ui->modo_saida)) {
        if (SetConsoleMode(ui->saida, ui->modo_saida | ENABLE_PROCESSED_OUTPUT |
                           ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
            ui->tela = true;
        } else {
            erro_mostrar("SetConsoleMode (saída)", GetLastError());
        }
    }
    /* Entrada: tecla a tecla e sem eco. QuickEdit desligado, porque selecionar texto com o
     * mouse congelaria o programa inteiro. ENABLE_PROCESSED_INPUT mantém o Ctrl+C. */
    if (GetConsoleMode(ui->entrada, &ui->modo_entrada)) {
        if (SetConsoleMode(ui->entrada, ENABLE_EXTENDED_FLAGS | ENABLE_PROCESSED_INPUT)) {
            ui->teclado = true;
        } else {
            erro_mostrar("SetConsoleMode (entrada)", GetLastError());
        }
    }
    if (ui->tela) {
        static const char s[] = "\x1b[?1049h\x1b[?25l\x1b[2J";   /* tela alternativa, sem cursor */
        escrever(ui, s, sizeof s - 1);
    }
}

void ui_encerrar(Ui *ui)
{
    if (ui->tela) {
        static const char s[] = "\x1b[0m\x1b[?25h\x1b[?1049l";
        escrever(ui, s, sizeof s - 1);
        if (!SetConsoleMode(ui->saida, ui->modo_saida)) {
            erro_mostrar("SetConsoleMode (restaurar saída)", GetLastError());
        }
    }
    if (ui->teclado && !SetConsoleMode(ui->entrada, ui->modo_entrada | ENABLE_EXTENDED_FLAGS)) {
        erro_mostrar("SetConsoleMode (restaurar entrada)", GetLastError());
    }
}

char ui_tecla(const Ui *ui)
{
    INPUT_RECORD r;
    DWORD n;
    /* GetNumberOfConsoleInputEvents antes de ReadConsoleInput: a leitura bloquearia sem eventos. */
    while (ui->teclado && GetNumberOfConsoleInputEvents(ui->entrada, &n) && n > 0) {
        if (!ReadConsoleInputW(ui->entrada, &r, 1, &n)) {
            return 0;
        }
        if (r.EventType == KEY_EVENT && r.Event.KeyEvent.bKeyDown) {
            wchar_t c = r.Event.KeyEvent.uChar.UnicodeChar;
            if (c > 0 && c < 128) return (char)c;
        }
    }
    return 0;
}

static const char *cor_estado(Estado e)
{
    switch (e) {
    case EST_NORMAL:        return "\x1b[1;32m";
    case EST_ATENCAO:       return "\x1b[1;33m";
    case EST_ALARME:        return "\x1b[1;97;41m";
    case EST_QUEDA_ENERGIA: return "\x1b[1;97;45m";
    case EST_SEM_SINAL:     return "\x1b[1;97;41m";
    }
    return "";
}

static void temperatura_grande(Texto *t, const UiDados *d)
{
    static const char simbolos[] = "0123456789-.";
    static const char *const glifos[][5] = {
        {"#####", "#   #", "#   #", "#   #", "#####"}, {"  #  ", " ##  ", "  #  ", "  #  ", "#####"},
        {"#####", "    #", "#####", "#    ", "#####"}, {"#####", "    #", " ####", "    #", "#####"},
        {"#   #", "#   #", "#####", "    #", "    #"}, {"#####", "#    ", "#####", "    #", "#####"},
        {"#####", "#    ", "#####", "#   #", "#####"}, {"#####", "    #", "   # ", "  #  ", "  #  "},
        {"#####", "#   #", "#####", "#   #", "#####"}, {"#####", "#   #", "#####", "    #", "#####"},
        {"     ", "     ", "#####", "     ", "     "}, {"  ", "  ", "  ", "  ", "##"},
    };
    char valor[16];
    snprintf(valor, sizeof valor, "%.1f", d->temp);
    /* quem chama zera tem_dado sem sinal: leitura antiga não vale como atual */
    if (!d->tem_dado) strcpy(valor, "--.-");

    for (int linha = 0; linha < 5; linha++) {
        texto_f(t, "   %s", d->estado == EST_NORMAL ? "\x1b[1;36m" : "\x1b[1;93m");
        for (const char *c = valor; *c != '\0'; c++) {
            const char *p = strchr(simbolos, *c);
            texto_f(t, "%s  ", glifos[p - simbolos][linha]);
        }
        texto_f(t, "%s\x1b[0m" FIM_LINHA, linha == 0 ? "°C" : "");
    }
}

static void grafico(Texto *t, const UiDados *d)
{
    double menor = d->min_faixa - 1.0;
    double maior = d->max_faixa + 1.0;
    for (int i = 0; i < UI_GRAFICO; i++) {
        if (isnan(d->grafico[i])) continue;
        menor = fmin(menor, d->grafico[i]);
        maior = fmax(maior, d->grafico[i]);
    }
    double passo = (maior - menor) / (ALTURA_GRAFICO - 1);

    texto_f(t, " Últimos 60 s (* dentro, ! fora da faixa, - limites)" FIM_LINHA);
    for (int linha = 0; linha < ALTURA_GRAFICO; linha++) {
        double centro = maior - linha * passo;
        bool limite = fabs(d->min_faixa - centro) <= passo / 2 || fabs(d->max_faixa - centro) <= passo / 2;
        texto_f(t, " %6.1f |", centro);
        for (int i = 0; i < UI_GRAFICO; i++) {
            double v = d->grafico[i];
            if (!isnan(v) && fabs(v - centro) <= passo / 2) {
                texto_f(t, v < d->min_faixa || v > d->max_faixa ? "!" : "*");
            } else {
                texto_f(t, limite ? "-" : " ");
            }
        }
        texto_f(t, FIM_LINHA);
    }
}

static void pagina(Texto *t, const char *s)
{
    while (*s != '\0') {
        size_t n = strcspn(s, "\n");
        texto_f(t, " %.*s" FIM_LINHA, (int)n, s);
        s += n + (s[n] == '\n');
    }
    texto_f(t, FIM_LINHA " [qualquer tecla para voltar]" FIM_LINHA);
}

void ui_desenhar(const Ui *ui, const UiDados *d)
{
    char quadro[16384];
    Texto t;
    if (!ui->tela) {
        return;
    }
    texto_iniciar(&t, quadro, sizeof quadro);
    unsigned long long s = d->uptime_s;
    texto_f(&t, "\x1b[H\x1b[0;1;44;97m ThermoFish - Atacarejo do Peixe \x1b[0m  %s (%s)" FIM_LINHA FIM_LINHA,
            d->origem, d->conectado ? "conectado" : "desconectado");
    temperatura_grande(&t, d);
    texto_f(&t, FIM_LINHA " Estado: %s %s \x1b[0m", cor_estado(d->estado),
            d->tem_dado || d->estado != EST_NORMAL ? alerta_nome(d->estado) : "AGUARDANDO DADOS");
    if (d->silenciado) texto_f(&t, " [alarme silenciado]");
    if (d->alarme_em_s >= 0) texto_f(&t, " alarme em %d s", d->alarme_em_s);
    texto_f(&t, FIM_LINHA " Faixa ideal: %.1f a %.1f °C", d->min_faixa, d->max_faixa);
    if (d->tem_dia) {
        texto_f(&t, "   Hoje: mín %.2f  máx %.2f", d->min_dia, d->max_dia);
    }
    if (d->tem_dado) {
        texto_f(&t, FIM_LINHA " Energia: %s   Porta: %s", d->energia ? "presente" : "\x1b[1;91mAUSENTE\x1b[0m",
                d->porta ? "\x1b[1;93mABERTA\x1b[0m" : "fechada");
    } else {
        texto_f(&t, FIM_LINHA " Energia: --   Porta: --");
    }
    texto_f(&t, "   Linhas inválidas: %lu   Uptime: %02llu:%02llu:%02llu" FIM_LINHA, d->invalidas,
            s / 3600, s / 60 % 60, s % 60);
    texto_f(&t, "\x1b[1;91m %s\x1b[0m" FIM_LINHA, d->alerta_lacuna);
    if (d->pagina != NULL) {
        pagina(&t, d->pagina);
    } else {
        grafico(&t, d);
        texto_f(&t, FIM_LINHA " F faixa  A silenciar  H histórico  R relatório  V verificar  Q sair" FIM_LINHA);
    }
    if (d->digitando != NULL) {
        texto_f(&t, " Nova faixa (mín máx, Enter confirma, Esc cancela): %s_" FIM_LINHA, d->digitando);
    } else {
        texto_f(&t, " %s" FIM_LINHA, d->aviso);
    }
    texto_f(&t, "\x1b[J");
    escrever(ui, t.buf, t.n);
}
