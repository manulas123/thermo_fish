/* Transporte pela porta serial real (Arduino/ESP32 em COMx). */
#include "transport.h"

#include <stdio.h>

static DWORD configurar(HANDLE h)
{
    DCB dcb = { .DCBlength = sizeof dcb };
    /* GetCommState/SetCommState: parte da configuração atual do driver e fixa 9600 8N1. */
    if (!GetCommState(h, &dcb)) {
        return GetLastError();
    }
    dcb.BaudRate = CBR_9600;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fNull = FALSE;
    dcb.fAbortOnError = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    if (!SetCommState(h, &dcb)) {
        return GetLastError();
    }

    /* SetCommTimeouts: a leitura retorna assim que houver bytes, ou vazia após 200 ms;
     * a escrita desiste em 500 ms. */
    COMMTIMEOUTS tempos = {
        .ReadIntervalTimeout = MAXDWORD,
        .ReadTotalTimeoutMultiplier = MAXDWORD,
        .ReadTotalTimeoutConstant = 200,
        .WriteTotalTimeoutConstant = 500,
    };
    if (!SetCommTimeouts(h, &tempos)) {
        return GetLastError();
    }
    /* PurgeComm: descarta restos de uma conexão anterior. */
    if (!PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR)) {
        return GetLastError();
    }
    return 0;
}

static DWORD serial_open(Transport *t)
{
    /* CreateFile abre o dispositivo como arquivo: acesso exclusivo e FILE_FLAG_OVERLAPPED
     * para que a leitura possa ser cancelada por evento. */
    HANDLE h = CreateFileA(t->caminho, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                           FILE_FLAG_OVERLAPPED, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    DWORD erro = configurar(h);
    if (erro != 0) {
        CloseHandle(h);
        return erro;
    }
    transport_publicar(t, h);
    return 0;
}

DWORD transport_serial_init(Transport *t, const char *porta, HANDLE cancelar)
{
    DWORD erro = transport_base_init(t, cancelar);
    if (erro == 0) {
        t->open = serial_open;
        /* o prefixo \\.\ é necessário para COM10 em diante */
        snprintf(t->caminho, sizeof t->caminho, "\\\\.\\%.50s", porta);
    }
    return erro;
}
