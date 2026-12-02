/* ThermoFish - aplicativo de monitoramento: thread principal. */
#include <stdio.h>

#include "erro.h"
#include "monitor.h"
#include "opcoes.h"
#include "transport.h"

#define PULSO_MS 500

static HANDLE ev_parar;
static HANDLE ev_terminou;

/* SetConsoleCtrlHandler: o Windows chama esta função em outra thread no Ctrl+C ou ao fechar
 * a janela. Ela pede a parada e, no fechamento, segura o processo até a limpeza acabar. */
static BOOL WINAPI ao_ctrl(DWORD tipo)
{
    SetEvent(ev_parar);
    if (tipo == CTRL_CLOSE_EVENT || tipo == CTRL_LOGOFF_EVENT || tipo == CTRL_SHUTDOWN_EVENT) {
        WaitForSingleObject(ev_terminou, 4500);
    }
    return TRUE;
}

static void tratar_evento(const Evento *e, ULONGLONG *ultimo_dado, bool *sem_sinal)
{
    char texto[640];
    switch (e->tipo) {
    case EV_CONECTADO:
        printf("conectado\n");
        break;
    case EV_DESCONECTADO:
        if (e->erro != 0) {
            erro_texto("conexão", e->erro, texto, sizeof texto);
            printf("%s\n", texto);
        } else {
            printf("sem dados; reconectando\n");
        }
        break;
    case EV_MENSAGEM:
        if (e->msg.tipo == MSG_DATA) {
            *ultimo_dado = GetTickCount64();
            if (*sem_sinal) printf("SINAL DE VOLTA\n");
            *sem_sinal = false;
            printf("%.2f °C porta=%d energia=%d\n", e->msg.temp, e->msg.porta, e->msg.energia);
        } else if (e->msg.tipo == MSG_PWR_LOST || e->msg.tipo == MSG_PWR_OK) {
            printf("energia %s\n", e->msg.tipo == MSG_PWR_OK ? "voltou" : "caiu");
        }
        break;
    }
}

static void executar(Monitor *m, int duracao_s)
{
    HANDLE esperas[2] = { ev_parar, m->novidade };
    ULONGLONG inicio = GetTickCount64();
    ULONGLONG ultimo_dado = inicio;
    bool sem_sinal = false;

    for (;;) {
        /* WaitForMultipleObjects: dorme até haver parada, evento novo ou o pulso do watchdog. */
        DWORD r = WaitForMultipleObjects(2, esperas, FALSE, PULSO_MS);
        if (r == WAIT_OBJECT_0) {
            return;
        }
        if (r == WAIT_FAILED) {
            erro_mostrar("WaitForMultipleObjects", GetLastError());
            return;
        }
        Evento e;
        while (monitor_retirar(m, &e)) {
            tratar_evento(&e, &ultimo_dado, &sem_sinal);
        }
        ULONGLONG agora = GetTickCount64();
        if (!sem_sinal && agora - ultimo_dado > MONITOR_WATCHDOG_MS) {
            sem_sinal = true;
            printf("SEM_SINAL\n");
        }
        fflush(stdout);
        if (duracao_s != 0 && agora - inicio >= (ULONGLONG)duracao_s * 1000) {
            return;
        }
    }
}

static DWORD iniciar_e_executar(const Opcoes *o)
{
    Transport t;
    Monitor m;
    DWORD erro = o->sim ? transport_pipe_init(&t, ev_parar) : transport_serial_init(&t, o->porta, ev_parar);
    if (erro != 0) {
        return erro;
    }
    erro = monitor_iniciar(&m, &t, ev_parar);
    if (erro == 0) {
        executar(&m, o->duracao_s);
        SetEvent(ev_parar);
        printf("linhas inválidas: %lu\n", monitor_invalidas(&m));
        erro = monitor_encerrar(&m);
    }
    transport_destruir(&t);
    return erro;
}

int main(int argc, char **argv)
{
    Opcoes o;
    const char *motivo = "";

    /* SetConsoleOutputCP: console em UTF-8 para os acentos. */
    if (!SetConsoleOutputCP(CP_UTF8)) {
        erro_mostrar("SetConsoleOutputCP", GetLastError());
    }
    if (!opcoes_ler(argc, argv, &o, &motivo)) {
        printf("Argumento inválido: %s\n"
               "Uso: thermofish.exe --sim | --port COMx [--min -24] [--max -18]\n"
               "                    [--tolerancia SEGUNDOS] [--duracao SEGUNDOS]\n", motivo);
        return 2;
    }
    /* CreateEvent (reset manual): uma vez sinalizado, todas as esperas o enxergam. */
    ev_parar = CreateEventA(NULL, TRUE, FALSE, NULL);
    ev_terminou = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (ev_parar == NULL || ev_terminou == NULL) {
        erro_mostrar("CreateEvent", GetLastError());
        return 1;
    }
    if (!SetConsoleCtrlHandler(ao_ctrl, TRUE)) {
        erro_mostrar("SetConsoleCtrlHandler", GetLastError());
        return 1;
    }
    DWORD erro = iniciar_e_executar(&o);
    if (erro != 0) {
        erro_mostrar("execução", erro);
    }
    printf("encerrado\n");
    fflush(stdout);
    SetEvent(ev_terminou);
    return erro == 0 ? 0 : 1;
}
