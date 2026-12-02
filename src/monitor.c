/* Thread leitora: lê o transporte, valida as linhas e publica eventos na fila circular. */
#include "monitor.h"

#include <string.h>

#define ESPERA_RECONEXAO_MS 1000
#define ESPERA_LINHA_MS      500

static void publicar(Monitor *m, const Evento *e)
{
    /* EnterCriticalSection: exclusão mútua entre leitora (produz) e principal (consome). */
    EnterCriticalSection(&m->trava);
    if (m->quantos == MONITOR_CAPACIDADE) {
        /* fila cheia: descarta o mais antigo, o estado mais novo é o que importa */
        m->inicio = (m->inicio + 1) % MONITOR_CAPACIDADE;
        m->quantos--;
        m->descartados++;
    }
    m->fila[(m->inicio + m->quantos) % MONITOR_CAPACIDADE] = *e;
    m->quantos++;
    LeaveCriticalSection(&m->trava);
    /* SetEvent: acorda a thread principal, que dorme em WaitForMultipleObjects. O evento é
     * válido durante toda a vida da thread, por isso a chamada não tem como falhar. */
    SetEvent(m->novidade);
}

/* Lê até cair a conexão, faltar DATA por 5 s ou vir o pedido de parada. */
static DWORD ler_ate_cair(Monitor *m)
{
    Transport *t = m->transporte;
    ULONGLONG ultimo_dado = GetTickCount64();

    for (;;) {
        char linha[PROTO_TAM_LINHA];
        char corpo[PROTO_TAM_LINHA];
        ResultadoLeitura r = t->read_line(t, linha, ESPERA_LINHA_MS);
        if (r == TR_CANCELADO) {
            return 0;
        }
        if (r == TR_ERRO) {
            return t->erro;
        }
        if (r == TR_LINHA) {
            Evento e = { .tipo = EV_MENSAGEM };
            if (proto_validar(linha, corpo, sizeof corpo) && proto_interpretar(corpo, &e.msg)) {
                if (e.msg.tipo == MSG_DATA) ultimo_dado = GetTickCount64();
                publicar(m, &e);
            } else {
                EnterCriticalSection(&m->trava);
                m->invalidas++;
                LeaveCriticalSection(&m->trava);
            }
        }
        if (GetTickCount64() - ultimo_dado > MONITOR_WATCHDOG_MS) {
            return 0;
        }
    }
}

static DWORD WINAPI leitora(LPVOID arg)
{
    Monitor *m = arg;
    Transport *t = m->transporte;
    DWORD erro_anterior = 0;

    /* WaitForSingleObject com espera 0: só consulta o pedido de parada. */
    while (WaitForSingleObject(m->parar, 0) != WAIT_OBJECT_0) {
        DWORD erro = t->open(t);
        if (erro == 0) {
            Evento e = { .tipo = EV_CONECTADO };
            publicar(m, &e);
            erro = ler_ate_cair(m);
            t->close(t);
            e.tipo = EV_DESCONECTADO;
            e.erro = erro;
            publicar(m, &e);
            erro_anterior = 0;
        } else if (erro != erro_anterior) {
            /* só avisa quando o motivo muda, para não repetir a cada tentativa */
            Evento e = { .tipo = EV_DESCONECTADO, .erro = erro };
            publicar(m, &e);
            erro_anterior = erro;
        }
        /* Espera antes de reconectar; acorda na hora se for para encerrar. */
        WaitForSingleObject(m->parar, ESPERA_RECONEXAO_MS);
    }
    return 0;
}

DWORD monitor_iniciar(Monitor *m, Transport *t, HANDLE parar)
{
    memset(m, 0, sizeof *m);
    m->transporte = t;
    m->parar = parar;
    /* CreateEvent de reset automático: cada SetEvent acorda a principal uma vez, e ela
     * então esvazia a fila inteira. */
    m->novidade = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (m->novidade == NULL) {
        return GetLastError();
    }
    InitializeCriticalSection(&m->trava);
    /* CreateThread: a leitura bloqueante fica fora da thread da interface e do alarme. */
    m->thread = CreateThread(NULL, 0, leitora, m, 0, NULL);
    if (m->thread == NULL) {
        DWORD erro = GetLastError();
        DeleteCriticalSection(&m->trava);
        CloseHandle(m->novidade);
        return erro;
    }
    return 0;
}

bool monitor_retirar(Monitor *m, Evento *e)
{
    bool tem = false;
    EnterCriticalSection(&m->trava);
    if (m->quantos > 0) {
        *e = m->fila[m->inicio];
        m->inicio = (m->inicio + 1) % MONITOR_CAPACIDADE;
        m->quantos--;
        tem = true;
    }
    LeaveCriticalSection(&m->trava);
    return tem;
}

unsigned long monitor_invalidas(Monitor *m)
{
    EnterCriticalSection(&m->trava);
    unsigned long n = m->invalidas;
    LeaveCriticalSection(&m->trava);
    return n;
}

unsigned long monitor_descartados(Monitor *m)
{
    EnterCriticalSection(&m->trava);
    unsigned long n = m->descartados;
    LeaveCriticalSection(&m->trava);
    return n;
}

DWORD monitor_encerrar(Monitor *m)
{
    /* WaitForSingleObject na thread: só depois que ela termina é seguro liberar a fila. */
    if (WaitForSingleObject(m->thread, INFINITE) == WAIT_FAILED) {
        return GetLastError();
    }
    CloseHandle(m->thread);
    CloseHandle(m->novidade);
    DeleteCriticalSection(&m->trava);
    return 0;
}
