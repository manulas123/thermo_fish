#ifndef THERMOFISH_TEMPO_H
#define THERMOFISH_TEMPO_H

#include <windows.h>

/* Hora local atual. */
SYSTEMTIME tempo_agora(void);

/* Dias de calendário entre duas datas (b - a), ignorando a hora. */
int tempo_dias(const SYSTEMTIME *a, const SYSTEMTIME *b);

/* Segundos entre dois instantes (b - a). */
long long tempo_segundos(const SYSTEMTIME *a, const SYSTEMTIME *b);

#endif
