/* Laço principal: junta monitor, alertas, processo de alarme e interface. */
#include "app.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "alarme_proc.h"
#include "alerta.h"
#include "erro.h"
#include "history.h"
#include "monitor.h"
#include "relatorio.h"
#include "tempo.h"
#include "texto.h"
#include "transport.h"
#include "ui.h"

#define PULSO_MS 250
#define PERIODO_AMOSTRA_MS 30000
#define PERIODO_ERRO_MS    30000   /* entre registros de erro repetido do dispositivo */
#define ESPERA_ALARME_MS   5000    /* entre tentativas de recriar alarm.exe */

typedef struct {
    const Opcoes *o;
    HANDLE parar;
    Transport transporte;
    Monitor monitor;
    Alerta alerta;
    AlarmeProc alarme;
    Historico historico;
    Ui ui;

    bool conectado, tem_dado, silenciado, sair;
    Estado estado;
    Mensagem ultima;                 /* último DATA */
    unsigned causas;                 /* causas de alarme presentes */
    bool sincronizar;                /* falta mandar faixa e alarme ao dispositivo */
    DWORD erro_alarme;               /* última falha ao acionar alarm.exe */
    unsigned long descartados;       /* eventos perdidos já registrados */
    ULONGLONG inicio, ultimo_dado, proximo_ponto, proxima_amostra, proximo_alarme, proximo_erro;
    double grafico[UI_GRAFICO];
    bool tem_dia;
    SYSTEMTIME dia;
    double min_dia, max_dia;
    char aviso[256];
    bool editando;
    char edicao[24];
    char lacuna[160];
    bool paginando;
    char pagina[2048];
} App;

/* Última mensagem para o usuário: linha de rodapé na tela, ou linha solta sem console. */
__attribute__((format(printf, 2, 3))) static void avisar(App *a, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(a->aviso, sizeof a->aviso, fmt, args);
    va_end(args);
    if (!a->ui.tela) {
        printf("%s\n", a->aviso);
        fflush(stdout);
    }
}

static void avisar_erro(App *a, const char *contexto, DWORD codigo)
{
    char texto[640];
    erro_texto(contexto, codigo, texto, sizeof texto);
    avisar(a, "ERRO em %.240s", texto);
}

/* Grava no histórico. Falha de disco é avisada, mas não para o monitoramento. */
__attribute__((format(printf, 3, 4)))
static void registrar(App *a, const char *evento, const char *fmt, ...)
{
    char dados[200];
    va_list args;
    SYSTEMTIME agora = tempo_agora();
    va_start(args, fmt);
    vsnprintf(dados, sizeof dados, fmt, args);
    va_end(args);
    DWORD erro = hist_registrar(&a->historico, &agora, evento, dados);
    if (erro != 0) avisar_erro(a, "gravação do histórico", erro);
}

/* Avisa e também registra um erro. */
static void erro_registrado(App *a, const char *contexto, DWORD codigo)
{
    avisar_erro(a, contexto, codigo);
    registrar(a, "ERRO", "%s (codigo %lu)", contexto, codigo);
}

static void comandar(App *a, const char *corpo)
{
    DWORD erro = a->transporte.write_line(&a->transporte, corpo);
    if (erro != 0 && a->conectado) {
        erro_registrado(a, corpo, erro);
    }
}

static void enviar_faixa(App *a)
{
    char corpo[48];
    snprintf(corpo, sizeof corpo, "RANGE,%.2f,%.2f", a->alerta.min, a->alerta.max);
    comandar(a, corpo);
}

static void tocar(App *a)
{
    char motivo[112];
    Texto t;
    texto_iniciar(&t, motivo, sizeof motivo);
    if (a->causas & CAUSA_ENERGIA) texto_f(&t, "Queda de energia no freezer. ");
    if (a->causas & CAUSA_SINAL) texto_f(&t, "Sem sinal do dispositivo. ");
    if (a->causas & CAUSA_TEMPERATURA) texto_f(&t, "Temperatura fora da faixa: %.2f °C.", a->ultima.temp);

    DWORD erro = alarme_tocar(&a->alarme, motivo);
    /* registra só quando o motivo da falha muda, para não encher o histórico */
    if (erro != 0 && erro != a->erro_alarme) erro_registrado(a, "alarm.exe", erro);
    a->erro_alarme = erro;
    a->proximo_alarme = GetTickCount64() + ESPERA_ALARME_MS;
    comandar(a, "ALARM,ON");
}

static void aplicar_estado(App *a)
{
    Estado novo = alerta_estado(&a->alerta);
    unsigned causas = alerta_causas(&a->alerta);
    /* uma causa nova precisa soar mesmo que o estado mostrado não mude (ex.: o sinal some
     * durante uma queda de energia já silenciada) */
    bool causa_nova = (causas & ~a->causas) != 0;
    a->causas = causas;
    if (novo == a->estado && !causa_nova) {
        return;
    }
    avisar(a, "Estado: %s -> %s%s", alerta_nome(a->estado), alerta_nome(novo),
           novo == a->estado ? " (nova causa de alarme)" : "");
    if (a->tem_dado && !a->alerta.sem_sinal) {
        registrar(a, "MUDANCA_ESTADO", "de=%s;para=%s;temp=%.2f;fora=%d", alerta_nome(a->estado),
                  alerta_nome(novo), a->ultima.temp, alerta_fora(&a->alerta, a->ultima.temp));
    } else {
        registrar(a, "MUDANCA_ESTADO", "de=%s;para=%s", alerta_nome(a->estado), alerta_nome(novo));
    }
    bool soava = alerta_soando(a->estado);
    a->estado = novo;
    a->silenciado = false;   /* um motivo novo sempre volta a soar */
    if (alerta_soando(novo)) {
        tocar(a);
    } else if (soava) {
        DWORD erro = alarme_encerrar(&a->alarme);
        if (erro != 0) erro_registrado(a, "encerramento de alarm.exe", erro);
        comandar(a, "ALARM,OFF");
    }
}

static void atualizar_dia(App *a, double temp)
{
    SYSTEMTIME agora = tempo_agora();
    if (!a->tem_dia || tempo_dias(&a->dia, &agora) != 0) {
        a->tem_dia = true;
        a->dia = agora;
        a->min_dia = a->max_dia = temp;
    }
    a->min_dia = fmin(a->min_dia, temp);
    a->max_dia = fmax(a->max_dia, temp);
}

static void definir_energia(App *a, bool presente)
{
    if (a->alerta.sem_energia == presente) {
        registrar(a, "ENERGIA", "%s", presente ? "voltou" : "perdida");
    }
    a->alerta.sem_energia = !presente;
}

static void tratar_dado(App *a, const Mensagem *m)
{
    a->ultima = *m;
    a->tem_dado = true;
    a->ultimo_dado = GetTickCount64();
    a->alerta.sem_sinal = false;
    definir_energia(a, m->energia);
    alerta_temperatura(&a->alerta, m->temp, a->ultimo_dado);
    atualizar_dia(a, m->temp);
    if (a->ultimo_dado >= a->proxima_amostra) {
        registrar(a, "AMOSTRA", "temp=%.2f;estado=%s;porta=%d;energia=%d;fora=%d", m->temp,
                  alerta_nome(alerta_estado(&a->alerta)), m->porta, m->energia, alerta_fora(&a->alerta, m->temp));
        a->proxima_amostra = a->ultimo_dado + PERIODO_AMOSTRA_MS;
    }
}

/* Deixa o dispositivo igual ao app. Feito no primeiro DATA, e não na conexão: abrir a porta
 * reinicia o Arduino (DTR), que perderia comandos enviados durante o boot. */
static void sincronizar(App *a)
{
    a->sincronizar = false;
    enviar_faixa(a);
    comandar(a, alerta_soando(a->estado) && !a->silenciado ? "ALARM,ON" : "ALARM,OFF");
}

static void tratar_evento(App *a, const Evento *e)
{
    switch (e->tipo) {
    case EV_CONECTADO:
        a->conectado = true;
        a->sincronizar = true;
        avisar(a, "Conectado");
        break;
    case EV_DESCONECTADO:
        a->conectado = false;
        if (e->erro != 0) erro_registrado(a, "conexão", e->erro);
        else avisar(a, "Sem dados; reconectando");
        break;
    case EV_MENSAGEM:
        if (e->msg.tipo == MSG_DATA) {
            tratar_dado(a, &e->msg);
        } else if (e->msg.tipo == MSG_PWR_LOST || e->msg.tipo == MSG_PWR_OK) {
            definir_energia(a, e->msg.tipo == MSG_PWR_OK);
        } else if (e->msg.tipo == MSG_ERR) {
            avisar(a, "Dispositivo: erro %s", e->msg.texto);
            if (GetTickCount64() >= a->proximo_erro) {   /* sensor em falha repete a cada 1 s */
                registrar(a, "ERRO", "dispositivo: %s", e->msg.texto);
                a->proximo_erro = GetTickCount64() + PERIODO_ERRO_MS;
            }
        }
        break;
    }
    aplicar_estado(a);
    if (a->sincronizar && e->tipo == EV_MENSAGEM && e->msg.tipo == MSG_DATA) {
        sincronizar(a);
    }
}

static void concluir_faixa(App *a)
{
    double min;
    double max;
    a->editando = false;
    if (!proto_ler_faixa(a->edicao, &min, &max) || !opcoes_faixa_ok(min, max)) {
        avisar(a, "Faixa recusada: use por exemplo -24 -18 (diferença mínima de 2 °C)");
        return;
    }
    a->alerta.min = min;
    a->alerta.max = max;
    enviar_faixa(a);
    avisar(a, "Faixa alterada para %.1f a %.1f °C", min, max);
    registrar(a, "COMANDO", "faixa %.2f a %.2f", min, max);
}

static void tecla_edicao(App *a, char c)
{
    size_t n = strlen(a->edicao);
    if (c == '\r') {
        concluir_faixa(a);
    } else if (c == 27) {
        a->editando = false;
    } else if (c == '\b' && n > 0) {
        a->edicao[n - 1] = '\0';
    } else if (strchr("0123456789-., ", c) != NULL && n < sizeof a->edicao - 1) {
        a->edicao[n] = c;
        a->edicao[n + 1] = '\0';
    }
}

static void silenciar(App *a)
{
    if (!alerta_soando(a->estado) || a->silenciado) {
        return;
    }
    a->silenciado = true;
    DWORD erro = alarme_silenciar(&a->alarme);
    if (erro != 0) erro_registrado(a, "STOP para alarm.exe", erro);
    comandar(a, "ALARM,OFF");
    avisar(a, "Alarme silenciado");
    registrar(a, "COMANDO", "alarme silenciado");
}

static void abrir_pagina(App *a, char qual)
{
    Texto t;
    bool integro;
    SYSTEMTIME agora = tempo_agora();
    texto_iniciar(&t, a->pagina, sizeof a->pagina);
    DWORD erro;
    if (qual == 'H') {
        erro = rel_historico(a->o->logs, &agora, &t);
    } else if (qual == 'V') {
        erro = rel_verificacao(a->o->logs, &t, &integro);
        registrar(a, "COMANDO", "verificacao %s", erro == 0 && integro ? "ok" : "com falha");
    } else {
        erro = rel_gerar(a->o->logs, &agora);
        texto_f(&t, "Relatório gravado em %s\\relatorio.txt\n", a->o->logs);
        registrar(a, "COMANDO", "relatorio");
    }
    if (erro != 0) {
        erro_registrado(a, "consulta ao histórico", erro);
        return;
    }
    a->paginando = true;
    if (!a->ui.tela) avisar(a, "%s", a->pagina);
}

static void tratar_tecla(App *a, char c)
{
    if (a->editando) {
        tecla_edicao(a, c);
        return;
    }
    if (a->paginando) {
        a->paginando = false;
        return;
    }
    switch (toupper((unsigned char)c)) {
    case 'F':
        a->editando = true;
        a->edicao[0] = '\0';
        break;
    case 'A':
        silenciar(a);
        break;
    case 'H':
    case 'R':
    case 'V':
        abrir_pagina(a, (char)toupper((unsigned char)c));
        break;
    case 'Q':
        a->sair = true;
        break;
    default:
        break;
    }
}

/* Chamado a cada volta do laço: watchdog, gráfico e vida do processo de alarme. */
static void pulso(App *a, ULONGLONG agora)
{
    if (agora - a->ultimo_dado > MONITOR_WATCHDOG_MS) {
        a->alerta.sem_sinal = true;
    }
    aplicar_estado(a);
    if (alerta_soando(a->estado) && !a->silenciado && agora >= a->proximo_alarme &&
        !alarme_vivo(&a->alarme)) {
        tocar(a);
    }
    unsigned long descartados = monitor_descartados(&a->monitor);
    if (descartados != a->descartados) {
        a->descartados = descartados;
        registrar(a, "ERRO", "fila cheia: %lu eventos descartados", descartados);
    }
    if (agora >= a->proximo_ponto) {
        memmove(a->grafico, a->grafico + 1, sizeof a->grafico - sizeof a->grafico[0]);
        a->grafico[UI_GRAFICO - 1] = a->tem_dado && !a->alerta.sem_sinal ? a->ultima.temp : NAN;
        a->proximo_ponto = agora + 1000;
    }
}

static void desenhar(App *a, ULONGLONG agora)
{
    bool valido = a->tem_dado && !a->alerta.sem_sinal;
    UiDados d = {
        .estado = a->estado, .tem_dado = valido, .conectado = a->conectado, .silenciado = a->silenciado,
        .porta = a->ultima.porta, .energia = !a->alerta.sem_energia, .temp = a->ultima.temp,
        .min_faixa = a->alerta.min, .max_faixa = a->alerta.max,
        .tem_dia = a->tem_dia, .min_dia = a->min_dia, .max_dia = a->max_dia,
        .invalidas = monitor_invalidas(&a->monitor), .uptime_s = (agora - a->inicio) / 1000,
        .alarme_em_s = -1, .origem = a->transporte.caminho, .aviso = a->aviso, .alerta_lacuna = a->lacuna,
        .digitando = a->editando ? a->edicao : NULL,
        .pagina = a->paginando ? a->pagina : NULL,
    };
    if (a->estado == EST_ATENCAO) {
        ULONGLONG fim = a->alerta.fora_desde + a->alerta.tolerancia_ms;
        d.alarme_em_s = fim > agora ? (int)((fim - agora + 999) / 1000) : 0;
    }
    memcpy(d.grafico, a->grafico, sizeof d.grafico);
    ui_desenhar(&a->ui, &d);
}

static DWORD laco(App *a)
{
    HANDLE esperas[3] = { a->parar, a->monitor.novidade, a->ui.entrada };
    DWORD n = a->ui.teclado ? 3 : 2;

    while (!a->sair) {
        /* WaitForMultipleObjects: dorme até haver parada, evento da leitora, tecla ou o pulso
         * periódico do watchdog e da tela. Sem busy-wait. */
        DWORD r = WaitForMultipleObjects(n, esperas, FALSE, PULSO_MS);
        if (r == WAIT_OBJECT_0) {
            break;
        }
        if (r == WAIT_FAILED) {
            return GetLastError();
        }
        Evento e;
        while (monitor_retirar(&a->monitor, &e)) {
            tratar_evento(a, &e);
        }
        char c;
        while ((c = ui_tecla(&a->ui)) != 0) {
            tratar_tecla(a, c);
        }
        ULONGLONG agora = GetTickCount64();
        pulso(a, agora);
        desenhar(a, agora);
        if (a->o->duracao_s != 0 && agora - a->inicio >= (ULONGLONG)a->o->duracao_s * 1000) {
            break;
        }
    }
    return 0;
}

/* Abre o histórico, registra o início e acusa uma eventual lacuna de monitoramento. */
static DWORD iniciar_historico(App *a)
{
    SYSTEMTIME agora = tempo_agora();
    SYSTEMTIME ultimo;
    /* antes de abrir: a própria abertura pode gravar um registro */
    bool havia = hist_ultimo(a->o->logs, &ultimo);
    DWORD erro = hist_abrir(&a->historico, a->o->logs, &agora);
    /* Só o uso indevido impede de rodar: outra instância na mesma pasta ou nome longo demais.
     * Nas outras falhas (disco, permissão) o monitoramento segue, e registrar() tenta de novo. */
    if (erro == ERROR_SHARING_VIOLATION || erro == ERROR_FILENAME_EXCED_RANGE) return erro;
    registrar(a, "INICIO", "faixa=%.2f a %.2f;tolerancia=%d;origem=%s", a->o->min, a->o->max,
              a->o->tolerancia_s, a->transporte.caminho);
    long long s = havia ? hist_lacuna(&ultimo, &agora) : 0;
    if (s > 0) {
        registrar(a, "LACUNA", "%lld s sem monitorar", s);
        snprintf(a->lacuna, sizeof a->lacuna,
                 "Sistema ficou %lld min sem monitorar — verifique os produtos", s / 60);
    } else if (havia && tempo_segundos(&ultimo, &agora) < 0) {
        registrar(a, "ERRO", "relogio do sistema esta atras do ultimo registro");
    }
    EstatisticaDia e;
    if (rel_dia(a->o->logs, &agora, &e, NULL) == 0 && e.tem_temp) {
        a->tem_dia = true;   /* mín/máx do dia continuam de onde pararam */
        a->dia = agora;
        a->min_dia = e.min;
        a->max_dia = e.max;
    }
    return 0;
}

DWORD app_executar(const Opcoes *o, HANDLE parar)
{
    static App a;   /* grande demais para a pilha */
    a.o = o;
    a.parar = parar;
    a.inicio = a.ultimo_dado = GetTickCount64();
    for (int i = 0; i < UI_GRAFICO; i++) {
        a.grafico[i] = NAN;
    }
    alerta_iniciar(&a.alerta, o->min, o->max, o->tolerancia_s);

    DWORD erro = o->sim ? transport_pipe_init(&a.transporte, parar)
                        : transport_serial_init(&a.transporte, o->porta, parar);
    if (erro != 0) {
        return erro;
    }
    a.historico.arquivo = INVALID_HANDLE_VALUE;
    erro = iniciar_historico(&a);
    if (erro == 0) erro = monitor_iniciar(&a.monitor, &a.transporte, parar);
    if (erro == 0) {
        ui_iniciar(&a.ui);
        if (!a.ui.tela && a.lacuna[0] != '\0') {
            printf("%s\n", a.lacuna);
        }
        erro = laco(&a);

        /* Encerramento: desliga os alarmes, para a leitora e só então libera os handles. */
        if (alerta_soando(a.estado)) comandar(&a, "ALARM,OFF");
        DWORD erro_alarme = alarme_encerrar(&a.alarme);
        if (!SetEvent(parar) && erro == 0) erro = GetLastError();
        DWORD erro_monitor = monitor_encerrar(&a.monitor);
        registrar(&a, "FIM", "codigo=%lu", erro);
        ui_encerrar(&a.ui);
        if (erro == 0) erro = erro_alarme != 0 ? erro_alarme : erro_monitor;
    }
    hist_fechar(&a.historico);
    transport_destruir(&a.transporte);
    return erro;
}
