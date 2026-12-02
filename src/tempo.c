/* Data e hora pela Win32 API. */
#include "tempo.h"

#include "erro.h"

SYSTEMTIME tempo_agora(void)
{
    SYSTEMTIME utc;
    SYSTEMTIME local;
    /* GetSystemTime: hora do sistema em UTC; SystemTimeToTzSpecificLocalTime aplica o fuso,
     * para que o arquivo "do dia" vire à meia-noite da peixaria. */
    GetSystemTime(&utc);
    if (!SystemTimeToTzSpecificLocalTime(NULL, &utc, &local)) {
        erro_mostrar("SystemTimeToTzSpecificLocalTime", GetLastError());
        return utc;
    }
    return local;
}

static long long em_segundos(const SYSTEMTIME *st)
{
    FILETIME ft;
    /* SystemTimeToFileTime: converte para um contador linear, que dá para subtrair.
     * Só falha com data inválida; quem lê datas de arquivo as valida antes. */
    if (!SystemTimeToFileTime(st, &ft)) {
        return 0;
    }
    return (long long)(((unsigned long long)ft.dwHighDateTime << 32 | ft.dwLowDateTime) / 10000000u);
}

int tempo_dias(const SYSTEMTIME *a, const SYSTEMTIME *b)
{
    return (int)(em_segundos(b) / 86400 - em_segundos(a) / 86400);
}

long long tempo_segundos(const SYSTEMTIME *a, const SYSTEMTIME *b)
{
    return em_segundos(b) - em_segundos(a);
}
