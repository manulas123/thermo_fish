/* Transporte pelo Named Pipe do simulador (cliente). */
#include "transport.h"

#include <string.h>

static DWORD pipe_open(Transport *t)
{
    /* CreateFile também abre Named Pipes: para o app, o simulador é só outro "arquivo".
     * Se o pipe estiver ocupado ou ausente, quem chama tenta de novo mais tarde.
     * SECURITY_IDENTIFICATION: o servidor não pode agir em nome deste usuário. */
    HANDLE h = CreateFileA(t->caminho, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                           FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    transport_publicar(t, h);
    return 0;
}

DWORD transport_pipe_init(Transport *t, HANDLE cancelar)
{
    DWORD erro = transport_base_init(t, cancelar);
    if (erro == 0) {
        t->open = pipe_open;
        strcpy(t->caminho, PIPE_SIMULADOR);
    }
    return erro;
}
