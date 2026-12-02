/* Leitura e escrita OVERLAPPED comuns à porta serial e ao Named Pipe. */
#include "transport.h"

#include <string.h>

#define TIMEOUT_ESCRITA_MS 500

/* Lê o que estiver disponível, esperando até timeout_ms. */
static ResultadoLeitura ler_bytes(Transport *t, DWORD timeout_ms)
{
    OVERLAPPED ov = { .hEvent = t->ev_leitura };
    HANDLE esperas[2] = { t->cancelar, t->ev_leitura };
    DWORD n = 0;
    DWORD motivo = WAIT_OBJECT_0 + 1;

    /* ReadFile com OVERLAPPED: a leitura começa e a thread pode esperar, ao mesmo tempo,
     * pelos dados e pelo evento de cancelamento. */
    if (!ReadFile(t->h, t->bytes, sizeof t->bytes, NULL, &ov)) {
        t->erro = GetLastError();
        if (t->erro != ERROR_IO_PENDING) {
            return TR_ERRO;
        }
        /* WaitForMultipleObjects: dorme até chegar dado, cancelamento ou tempo esgotado. */
        motivo = WaitForMultipleObjects(2, esperas, FALSE, timeout_ms);
        if (motivo != WAIT_OBJECT_0 + 1) {
            /* CancelIoEx: o kernel ainda usa o buffer e o OVERLAPPED desta função; é preciso
             * cancelar e esperar a conclusão antes de retornar. Falha aqui significa só que
             * a operação já terminou, e GetOverlappedResult abaixo cobre esse caso. */
            CancelIoEx(t->h, &ov);
        }
    }
    /* GetOverlappedResult: confirma o fim da operação e quantos bytes chegaram. */
    if (!GetOverlappedResult(t->h, &ov, &n, TRUE)) {
        t->erro = GetLastError();
        if (t->erro != ERROR_OPERATION_ABORTED) {
            return TR_ERRO;
        }
        n = 0;
    }
    t->n_bytes = n;
    t->i_bytes = 0;
    if (motivo == WAIT_OBJECT_0) {
        return TR_CANCELADO;
    }
    if (motivo == WAIT_FAILED) {
        t->erro = ERROR_INVALID_HANDLE;
        return TR_ERRO;
    }
    return TR_TIMEOUT;
}

static ResultadoLeitura base_read_line(Transport *t, char linha[PROTO_TAM_LINHA], DWORD timeout_ms)
{
    /* GetTickCount64: relógio monotônico, imune a ajustes da hora do Windows. */
    ULONGLONG limite = GetTickCount64() + timeout_ms;

    for (;;) {
        while (t->i_bytes < t->n_bytes) {
            if (montador_byte(&t->montador, t->bytes[t->i_bytes++], linha)) {
                return TR_LINHA;
            }
        }
        ULONGLONG agora = GetTickCount64();
        if (agora >= limite && timeout_ms != 0) {
            return TR_TIMEOUT;
        }
        ResultadoLeitura r = ler_bytes(t, agora >= limite ? 0 : (DWORD)(limite - agora));
        if (r != TR_TIMEOUT) {
            return r;
        }
        if (t->n_bytes == 0 && GetTickCount64() >= limite) {
            return TR_TIMEOUT;
        }
    }
}

static DWORD base_write_line(Transport *t, const char *corpo)
{
    char linha[PROTO_TAM_LINHA + 8];
    if (!proto_montar(linha, sizeof linha, corpo)) {
        return ERROR_INVALID_PARAMETER;
    }
    DWORD tam = (DWORD)strlen(linha);
    DWORD erro = 0;

    /* CRITICAL_SECTION: impede que a thread leitora feche o handle durante a escrita. */
    EnterCriticalSection(&t->trava);
    if (t->h == INVALID_HANDLE_VALUE) {
        erro = ERROR_NOT_CONNECTED;
    } else {
        OVERLAPPED ov = { .hEvent = t->ev_escrita };
        DWORD n = 0;
        /* WriteFile OVERLAPPED com espera limitada: um dispositivo travado não congela o app. */
        if (!WriteFile(t->h, linha, tam, NULL, &ov)) {
            erro = GetLastError();
            if (erro == ERROR_IO_PENDING) {
                erro = 0;
                if (WaitForSingleObject(t->ev_escrita, TIMEOUT_ESCRITA_MS) != WAIT_OBJECT_0) {
                    CancelIoEx(t->h, &ov);
                }
            }
        }
        if (erro == 0) {
            if (!GetOverlappedResult(t->h, &ov, &n, TRUE)) {
                erro = GetLastError();
            } else if (n != tam) {
                erro = ERROR_WRITE_FAULT;
            }
        }
    }
    LeaveCriticalSection(&t->trava);
    return erro;
}

static void base_close(Transport *t)
{
    EnterCriticalSection(&t->trava);
    if (t->h != INVALID_HANDLE_VALUE) {
        /* CloseHandle: devolve a porta/pipe ao sistema; sem isso não dá para reconectar. */
        CloseHandle(t->h);
        t->h = INVALID_HANDLE_VALUE;
    }
    LeaveCriticalSection(&t->trava);
}

void transport_publicar(Transport *t, HANDLE h)
{
    memset(&t->montador, 0, sizeof t->montador);
    t->n_bytes = t->i_bytes = 0;
    EnterCriticalSection(&t->trava);
    t->h = h;
    LeaveCriticalSection(&t->trava);
}

DWORD transport_base_init(Transport *t, HANDLE cancelar)
{
    memset(t, 0, sizeof *t);
    t->h = INVALID_HANDLE_VALUE;
    t->cancelar = cancelar;
    t->read_line = base_read_line;
    t->write_line = base_write_line;
    t->close = base_close;
    /* CreateEvent (reset manual): exigido pelo I/O OVERLAPPED para sinalizar a conclusão. */
    t->ev_leitura = CreateEventA(NULL, TRUE, FALSE, NULL);
    t->ev_escrita = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (t->ev_leitura == NULL || t->ev_escrita == NULL) {
        DWORD erro = GetLastError();
        if (t->ev_leitura != NULL) CloseHandle(t->ev_leitura);
        if (t->ev_escrita != NULL) CloseHandle(t->ev_escrita);
        return erro;
    }
    InitializeCriticalSection(&t->trava);
    return 0;
}

void transport_destruir(Transport *t)
{
    t->close(t);
    CloseHandle(t->ev_leitura);
    CloseHandle(t->ev_escrita);
    DeleteCriticalSection(&t->trava);
}
