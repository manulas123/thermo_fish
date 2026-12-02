/* ThermoFish - ponto de entrada: argumentos, console e sinais. */
#include <stdio.h>

#include "app.h"
#include "erro.h"
#include "opcoes.h"
#include "relatorio.h"
#include "tempo.h"

static HANDLE ev_parar;
static HANDLE ev_terminou;

/* Registrada com SetConsoleCtrlHandler: o Windows a chama em outra thread no Ctrl+C ou ao
 * fechar a janela. Pede a parada e, no fechamento, segura o processo até a limpeza acabar. */
static BOOL WINAPI ao_ctrl(DWORD tipo)
{
    SetEvent(ev_parar);
    if (tipo == CTRL_CLOSE_EVENT || tipo == CTRL_LOGOFF_EVENT || tipo == CTRL_SHUTDOWN_EVENT) {
        WaitForSingleObject(ev_terminou, 4500);
    }
    return TRUE;
}

/* Modos --history, --verify e --report: só consultam o histórico. */
static int consultar(const Opcoes *o)
{
    char buf[4096];
    Texto t;
    bool integro = true;
    SYSTEMTIME agora = tempo_agora();
    DWORD erro;

    texto_iniciar(&t, buf, sizeof buf);
    if (o->modo == MODO_HISTORICO) {
        erro = rel_historico(o->logs, &agora, &t);
    } else if (o->modo == MODO_VERIFICAR) {
        erro = rel_verificacao(o->logs, &t, &integro);
    } else {
        erro = rel_gerar(o->logs, &agora);
        texto_f(&t, "Relatório gravado em %s\\relatorio.txt\n", o->logs);
    }
    if (erro != 0) {
        erro_mostrar("consulta ao histórico", erro);
        return 1;
    }
    printf("%s", buf);
    return integro ? 0 : 3;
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
               "                    [--tolerancia SEGUNDOS] [--duracao SEGUNDOS] [--logs PASTA]\n"
               "     thermofish.exe --history | --verify | --report [--logs PASTA]\n", motivo);
        return 2;
    }
    if (o.modo != MODO_MONITORAR) {
        return consultar(&o);
    }
    /* CreateEvent (reset manual): uma vez sinalizado, todas as esperas o enxergam. */
    ev_parar = CreateEventA(NULL, TRUE, FALSE, NULL);
    ev_terminou = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (ev_parar == NULL || ev_terminou == NULL) {
        erro_mostrar("CreateEvent", GetLastError());
        return 1;
    }
    /* O NULL/FALSE desfaz um "ignorar Ctrl+C" que pode ter sido herdado de quem nos iniciou. */
    if (!SetConsoleCtrlHandler(NULL, FALSE) || !SetConsoleCtrlHandler(ao_ctrl, TRUE)) {
        erro_mostrar("SetConsoleCtrlHandler", GetLastError());
        return 1;
    }
    DWORD erro = app_executar(&o, ev_parar);
    if (erro != 0) {
        erro_mostrar("execução do monitoramento", erro);
    }
    printf("ThermoFish encerrado.\n");
    fflush(stdout);
    /* Os eventos ficam abertos: ao_ctrl ainda pode usá-los; o fim do processo os fecha. */
    SetEvent(ev_terminou);
    return erro == 0 ? 0 : 1;
}
