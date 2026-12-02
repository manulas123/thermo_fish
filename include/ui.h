#ifndef THERMOFISH_UI_H
#define THERMOFISH_UI_H

#include <stdbool.h>
#include <windows.h>

#include "alerta.h"

#define UI_GRAFICO 60   /* segundos mostrados no gráfico */

typedef struct {
    HANDLE saida, entrada;
    DWORD modo_saida, modo_entrada;   /* para restaurar ao sair */
    bool tela;       /* a saída é um console: desenha a tela completa */
    bool teclado;    /* a entrada é um console: aceita teclas */
} Ui;

typedef struct {
    Estado estado;
    bool tem_dado, conectado, silenciado, porta, energia;
    double temp, min_faixa, max_faixa;
    bool tem_dia;
    double min_dia, max_dia;
    double grafico[UI_GRAFICO];       /* NAN onde não havia sinal; o mais novo é o último */
    unsigned long invalidas;
    unsigned long long uptime_s;
    int alarme_em_s;                  /* contagem em ATENCAO; -1 se não se aplica */
    const char *origem;
    const char *aviso;                /* última mensagem; "" se não houver */
    const char *alerta_lacuna;        /* "" se não houver */
    const char *pagina;               /* NULL, ou texto que substitui o gráfico */
    const char *digitando;            /* NULL, ou a nova faixa em edição */
} UiDados;

void ui_iniciar(Ui *ui);
void ui_desenhar(const Ui *ui, const UiDados *d);

/* Devolve a próxima tecla já digitada, ou 0. */
char ui_tecla(const Ui *ui);
void ui_encerrar(Ui *ui);

#endif
