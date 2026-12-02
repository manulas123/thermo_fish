/*
 * sim.exe - simula o dispositivo Arduino/ESP32 por um Named Pipe (docs/protocolo.md).
 * Uso: sim.exe [--scenario NOME] [--speed N] [--duracao SEGUNDOS]
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "erro.h"
#include "transport.h"

typedef enum { NORMAL, PORTA_ABERTA, FALHA_COMPRESSOR, QUEDA_ENERGIA, QUEDA_TOTAL, RUIDO_SERIAL } Cenario;

static const char *const nomes[] = {
    "normal", "porta-aberta", "falha-compressor", "queda-energia", "queda-total", "ruido-serial"
};

/* Momentos dos cenários, em segundos simulados. */
#define PORTA_INICIO     10.0
#define PORTA_FIM        70.0
#define FALHA_INICIO     10.0
#define ENERGIA_CAI      30.0
#define ENERGIA_VOLTA   150.0
#define SINAL_PARA       30.0
#define PERIODO_MIN_MS   100

typedef struct {
    Cenario cenario;
    double t;              /* segundos simulados */
    double temp, ruido;
    bool compressor, alarme, porta, energia;
    unsigned sorte;        /* estado do gerador pseudoaleatório */
} Simulacao;

static HANDLE ev_parar;
static ULONGLONG fim_ms;   /* 0 = sem limite */

/* SetConsoleCtrlHandler chama esta função em outra thread; ela só sinaliza o evento. */
static BOOL WINAPI ao_ctrl(DWORD tipo)
{
    (void)tipo;
    return SetEvent(ev_parar);
}

static double aleatorio(Simulacao *s)   /* -1 a 1 */
{
    s->sorte = s->sorte * 1103515245u + 12345u;
    return ((s->sorte >> 16) & 0x7fff) / 16383.5 - 1.0;
}

static bool mudo(const Simulacao *s)
{
    return s->cenario == QUEDA_TOTAL && s->t >= SINAL_PARA;
}

static void enviar(Transport *t, Simulacao *s, const char *corpo)
{
    if (mudo(s)) {
        return;
    }
    if (s->cenario == RUIDO_SERIAL && aleatorio(s) > 0.5) {
        /* Corrompe um byte depois de calcular o checksum. WriteFile direto porque
         * write_line sempre calcularia um checksum correto. */
        char linha[PROTO_TAM_LINHA + 8];
        DWORD escritos;
        OVERLAPPED ov = { .hEvent = t->ev_escrita };
        proto_montar(linha, sizeof linha, corpo);
        linha[1] = '#';
        if (!WriteFile(t->h, linha, (DWORD)strlen(linha), NULL, &ov) && GetLastError() != ERROR_IO_PENDING) {
            erro_mostrar("WriteFile (linha corrompida)", GetLastError());
        } else if (!GetOverlappedResult(t->h, &ov, &escritos, TRUE)) {
            erro_mostrar("GetOverlappedResult (linha corrompida)", GetLastError());
        }
        return;
    }
    DWORD erro = t->write_line(t, corpo);
    if (erro != 0 && erro != ERROR_NO_DATA && erro != ERROR_BROKEN_PIPE) {
        erro_mostrar("envio pelo pipe", erro);
    }
}

static void enviar_dados(Transport *t, Simulacao *s)
{
    char corpo[64];
    snprintf(corpo, sizeof corpo, "DATA,%.0f,%.2f,%d,%d,%d", s->t * 1000.0, s->temp + s->ruido,
             s->alarme, s->porta, s->energia);
    enviar(t, s, corpo);
}

/* Avança a física em 'dt' segundos simulados (dt <= 1). */
static void passo(Transport *t, Simulacao *s, double dt)
{
    s->t += dt;
    s->ruido += (aleatorio(s) * 0.05 - s->ruido) * 0.3;

    s->porta = s->cenario == PORTA_ABERTA && s->t >= PORTA_INICIO && s->t < PORTA_FIM;
    bool energia = !(s->cenario == QUEDA_ENERGIA && s->t >= ENERGIA_CAI && s->t < ENERGIA_VOLTA);
    bool quebrado = s->cenario == FALHA_COMPRESSOR && s->t >= FALHA_INICIO;

    if (energia != s->energia) {
        s->energia = energia;
        enviar(t, s, energia ? "PWR,OK" : "PWR,LOST");
    }

    /* Termostato: liga acima de -20 e desliga abaixo de -22. */
    if (s->temp > -20.0) s->compressor = true;
    if (s->temp < -22.0) s->compressor = false;

    if (s->porta) {
        s->temp += (-15.0 - s->temp) * 0.05 * dt;       /* tende a -15 °C */
    } else if (quebrado) {
        s->temp += 0.08 * dt;
    } else if (!s->energia) {
        s->temp += 0.02 * dt;
    } else if (s->compressor) {
        s->temp -= (s->temp > -19.0 ? 0.10 : 0.02) * dt;  /* resfria mais forte se quente */
    } else {
        s->temp += 0.02 * dt;
    }
    if (s->temp > 25.0) s->temp = 25.0;                  /* temperatura ambiente */
}

static void tratar(Transport *t, Simulacao *s, const char *linha)
{
    char corpo[PROTO_TAM_LINHA];
    Mensagem m;

    if (!proto_validar(linha, corpo, sizeof corpo)) {
        enviar(t, s, "ERR,CHECKSUM");
        return;
    }
    if (!proto_interpretar(corpo, &m)) {
        enviar(t, s, strncmp(corpo, "RANGE,", 6) == 0 ? "ERR,RANGE" : "ERR,CMD");
        return;
    }
    switch (m.tipo) {
    case MSG_GET:
        enviar_dados(t, s);
        break;
    case MSG_PING:
        enviar(t, s, "PONG");
        break;
    case MSG_ALARM_ON:
    case MSG_ALARM_OFF:
        s->alarme = m.tipo == MSG_ALARM_ON;
        enviar(t, s, "ACK,ALARM");
        break;
    case MSG_RANGE:
        enviar(t, s, "ACK,RANGE");
        break;
    default:
        enviar(t, s, "ERR,CMD");
        break;
    }
    printf("[sim] recebido: %s\n", corpo);
}

/* Abre o lado servidor e espera um cliente. */
static DWORD servidor_open(Transport *t)
{
    /* CreateNamedPipe: cria o canal bidirecional que faz o papel do cabo USB. Uma instância
     * só, como uma porta COM; PIPE_REJECT_REMOTE_CLIENTS impede acesso pela rede. */
    HANDLE h = CreateNamedPipeA(t->caminho, PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED |
                                FILE_FLAG_FIRST_PIPE_INSTANCE,
                                PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT |
                                PIPE_REJECT_REMOTE_CLIENTS, 1, 4096, 4096, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return GetLastError();
    }
    OVERLAPPED ov = { .hEvent = t->ev_leitura };
    DWORD n;
    DWORD erro = 0;
    /* ConnectNamedPipe OVERLAPPED: espera o cliente sem ignorar Ctrl+C nem --duracao. */
    if (!ConnectNamedPipe(h, &ov)) {
        erro = GetLastError();
        if (erro == ERROR_PIPE_CONNECTED) {
            erro = 0;
        } else if (erro == ERROR_IO_PENDING) {
            HANDLE esperas[2] = { t->cancelar, t->ev_leitura };
            ULONGLONG agora = GetTickCount64();
            DWORD limite = fim_ms == 0 ? INFINITE : agora >= fim_ms ? 0 : (DWORD)(fim_ms - agora);
            if (WaitForMultipleObjects(2, esperas, FALSE, limite) != WAIT_OBJECT_0 + 1) {
                CancelIoEx(h, &ov);
            }
            erro = GetOverlappedResult(h, &ov, &n, TRUE) ? 0 : GetLastError();
        }
    }
    if (erro != 0) {
        CloseHandle(h);
        return erro;
    }
    transport_publicar(t, h);
    return 0;
}

static bool acabou(void)
{
    /* WaitForSingleObject com espera 0: apenas consulta o evento. */
    return WaitForSingleObject(ev_parar, 0) == WAIT_OBJECT_0 ||
           (fim_ms != 0 && GetTickCount64() >= fim_ms);
}

/* Atende um cliente até ele sair ou o simulador acabar. */
static void atender(Transport *t, Simulacao *s, int velocidade, ULONGLONG inicio)
{
    DWORD periodo = 1000u / (DWORD)velocidade;
    if (periodo < PERIODO_MIN_MS) periodo = PERIODO_MIN_MS;
    ULONGLONG proximo = GetTickCount64();

    while (!acabou()) {
        ULONGLONG agora = GetTickCount64();
        if (agora >= proximo) {
            double alvo = (double)(agora - inicio) / 1000.0 * velocidade;
            while (s->t < alvo) {
                passo(t, s, fmin(1.0, alvo - s->t));
            }
            enviar_dados(t, s);
            proximo = agora + periodo;
            continue;
        }
        char linha[PROTO_TAM_LINHA];
        ResultadoLeitura r = t->read_line(t, linha, (DWORD)(proximo - agora));
        if (r == TR_LINHA) {
            tratar(t, s, linha);
        } else if (r == TR_ERRO) {
            if (t->erro != ERROR_BROKEN_PIPE) {
                erro_mostrar("leitura do pipe", t->erro);
            }
            return;
        }
    }
}

static int uso(void)
{
    printf("Uso: sim.exe [--scenario NOME] [--speed 1..100] [--duracao SEGUNDOS]\nCenários:");
    for (size_t i = 0; i < sizeof nomes / sizeof nomes[0]; i++) {
        printf(" %s", nomes[i]);
    }
    printf("\n");
    return 2;
}

int main(int argc, char **argv)
{
    Simulacao s = { .temp = -21.0, .compressor = true, .energia = true, .sorte = 42 };
    int velocidade = 1;
    int duracao = 0;

    /* SetConsoleOutputCP: console em UTF-8 para os acentos. */
    if (!SetConsoleOutputCP(CP_UTF8)) {
        erro_mostrar("SetConsoleOutputCP", GetLastError());
    }
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) return uso();
        if (strcmp(argv[i], "--scenario") == 0) {
            size_t c = 0;
            while (c < sizeof nomes / sizeof nomes[0] && strcmp(nomes[c], argv[i + 1]) != 0) c++;
            if (c == sizeof nomes / sizeof nomes[0]) return uso();
            s.cenario = (Cenario)c;
        } else if (strcmp(argv[i], "--speed") == 0) {
            velocidade = atoi(argv[i + 1]);
            if (velocidade < 1 || velocidade > 100) return uso();
        } else if (strcmp(argv[i], "--duracao") == 0) {
            duracao = atoi(argv[i + 1]);
            if (duracao < 1) return uso();
        } else {
            return uso();
        }
    }

    /* CreateEvent (reset manual): pedido de parada visto pelo laço e pelas esperas de I/O. */
    ev_parar = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (ev_parar == NULL) {
        erro_mostrar("CreateEvent", GetLastError());
        return 1;
    }
    if (!SetConsoleCtrlHandler(ao_ctrl, TRUE)) {
        erro_mostrar("SetConsoleCtrlHandler", GetLastError());
        return 1;
    }
    Transport t;
    DWORD erro = transport_pipe_init(&t, ev_parar);
    if (erro != 0) {
        erro_mostrar("inicialização do transporte", erro);
        return 1;
    }
    t.open = servidor_open;

    printf("[sim] cenário %s, velocidade %dx, pipe %s\n", nomes[s.cenario], velocidade, t.caminho);
    fflush(stdout);
    fim_ms = duracao == 0 ? 0 : GetTickCount64() + (ULONGLONG)duracao * 1000;
    ULONGLONG inicio = 0;
    int codigo = 0;

    while (!acabou()) {
        erro = t.open(&t);
        if (erro != 0) {
            if (!acabou()) {
                erro_mostrar("criação do Named Pipe", erro);
                codigo = 1;
                break;
            }
            continue;
        }
        if (inicio == 0) inicio = GetTickCount64();   /* o cenário começa no 1º cliente */
        printf("[sim] cliente conectado\n");
        fflush(stdout);
        atender(&t, &s, velocidade, inicio);
        t.close(&t);
    }
    transport_destruir(&t);
    CloseHandle(ev_parar);
    printf("[sim] encerrado\n");
    return codigo;
}
