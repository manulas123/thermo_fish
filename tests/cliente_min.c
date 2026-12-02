/* Cliente mínimo: imprime as linhas recebidas do simulador (valida o transporte).
 * Uso: cliente_min.exe [segundos] */
#include <stdio.h>
#include <stdlib.h>

#include "erro.h"
#include "transport.h"

int main(int argc, char **argv)
{
    int segundos = argc > 1 ? atoi(argv[1]) : 5;
    /* CreateEvent: a interface exige um evento de cancelamento; aqui ele nunca é sinalizado. */
    HANDLE cancelar = CreateEventA(NULL, TRUE, FALSE, NULL);
    Transport t;
    DWORD erro = cancelar == NULL ? GetLastError() : transport_pipe_init(&t, cancelar);
    if (erro == 0) {
        erro = t.open(&t);
    }
    if (erro == 0) {
        erro = t.write_line(&t, "PING");
    }
    if (erro != 0) {
        erro_mostrar("conexão com o simulador", erro);
        return 1;
    }

    ULONGLONG fim = GetTickCount64() + (ULONGLONG)segundos * 1000;
    int validas = 0;
    int invalidas = 0;
    while (GetTickCount64() < fim) {
        char linha[PROTO_TAM_LINHA];
        char corpo[PROTO_TAM_LINHA];
        ResultadoLeitura r = t.read_line(&t, linha, 500);
        if (r == TR_ERRO) {
            erro_mostrar("leitura", t.erro);
            break;
        }
        if (r == TR_LINHA) {
            bool ok = proto_validar(linha, corpo, sizeof corpo);
            printf("%s %s\n", ok ? "OK " : "RUIM", linha);
            if (ok) validas++; else invalidas++;
        }
    }
    printf("validas=%d invalidas=%d\n", validas, invalidas);
    transport_destruir(&t);
    CloseHandle(cancelar);
    return 0;
}
