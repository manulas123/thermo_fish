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
#include "monitor.h"
#include "tempo.h"
#include "transport.h"
#include "ui.h"

#define PULSO_MS 250

typedef struct {
    const Opcoes *o;
    HANDLE parar;
    Transport transporte;
    Monitor monitor;
    Alerta alerta;
    AlarmeProc alarme;
    Ui ui;

    bool conectado, tem_dado, silenciado, sair;
    Estado estado;
    Mensagem ultima;                 /* último DATA */
    ULONGLONG inicio, ultimo_dado, proximo_ponto;
    double grafico[UI_GRAFICO];
    bool tem_dia;
    SYSTEMTIME dia;
    double min_dia, max_dia;
    char aviso[256];
    bool editando;
    char edicao[24];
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

static void comandar(App *a, const char *corpo)
{
    DWORD erro = a->transporte.write_line(&a->transporte, corpo);
    if (erro != 0 && a->conectado) {
        avisar_erro(a, corpo, erro);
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
    char motivo[96];
    switch (a->estado) {
    case EST_QUEDA_ENERGIA:
        strcpy(motivo, "Queda de energia no freezer");
        break;
    case EST_SEM_SINAL:
        strcpy(motivo, "Sem sinal do dispositivo");
        break;
    default:
        snprintf(motivo, sizeof motivo, "Temperatura fora da faixa: %.2f °C", a->ultima.temp);
        break;
    }
    DWORD erro = alarme_tocar(&a->alarme, motivo);
    if (erro != 0) avisar_erro(a, "alarm.exe", erro);
    comandar(a, "ALARM,ON");
}

static void aplicar_estado(App *a)
{
    Estado novo = alerta_estado(&a->alerta);
    if (novo == a->estado) {
        return;
    }
    avisar(a, "Estado: %s -> %s", alerta_nome(a->estado), alerta_nome(novo));
    bool soava = alerta_soando(a->estado);
    a->estado = novo;
    a->silenciado = false;   /* um motivo novo sempre volta a soar */
    if (alerta_soando(novo)) {
        tocar(a);
    } else if (soava) {
        DWORD erro = alarme_encerrar(&a->alarme);
        if (erro != 0) avisar_erro(a, "encerramento de alarm.exe", erro);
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
}

static void tratar_evento(App *a, const Evento *e)
{
    switch (e->tipo) {
    case EV_CONECTADO:
        a->conectado = true;
        avisar(a, "Conectado");
        enviar_faixa(a);
        comandar(a, "PING");
        if (alerta_soando(a->estado) && !a->silenciado) comandar(a, "ALARM,ON");
        break;
    case EV_DESCONECTADO:
        a->conectado = false;
        if (e->erro != 0) avisar_erro(a, "conexão", e->erro);
        else avisar(a, "Sem dados; reconectando");
        break;
    case EV_MENSAGEM:
        if (e->msg.tipo == MSG_DATA) {
            tratar_dado(a, &e->msg);
        } else if (e->msg.tipo == MSG_PWR_LOST || e->msg.tipo == MSG_PWR_OK) {
            definir_energia(a, e->msg.tipo == MSG_PWR_OK);
        } else if (e->msg.tipo == MSG_ERR) {
            avisar(a, "Dispositivo: erro %s", e->msg.texto);
        }
        break;
    }
    aplicar_estado(a);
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
    if (erro != 0) avisar_erro(a, "STOP para alarm.exe", erro);
    comandar(a, "ALARM,OFF");
    avisar(a, "Alarme silenciado");
}

static void tratar_tecla(App *a, char c)
{
    if (a->editando) {
        tecla_edicao(a, c);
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
    if (alerta_soando(a->estado) && !a->silenciado && !alarme_vivo(&a->alarme)) {
        tocar(a);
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
        .alarme_em_s = -1, .origem = a->transporte.caminho, .aviso = a->aviso, .alerta_lacuna = "",
        .digitando = a->editando ? a->edicao : NULL,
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
    erro = monitor_iniciar(&a.monitor, &a.transporte, parar);
    if (erro == 0) {
        ui_iniciar(&a.ui);
        erro = laco(&a);

        /* Encerramento: desliga os alarmes, para a leitora e só então libera os handles. */
        if (alerta_soando(a.estado)) comandar(&a, "ALARM,OFF");
        DWORD erro_alarme = alarme_encerrar(&a.alarme);
        if (!SetEvent(parar) && erro == 0) erro = GetLastError();
        DWORD erro_monitor = monitor_encerrar(&a.monitor);
        ui_encerrar(&a.ui);
        if (erro == 0) erro = erro_alarme != 0 ? erro_alarme : erro_monitor;
    }
    transport_destruir(&a.transporte);
    return erro;
}
