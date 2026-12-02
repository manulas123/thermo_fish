# Mapa das chamadas de sistema

As linhas apontam os usos no código (comentários não contam). O equivalente POSIX é aproximado.

## Dispositivo e IPC

| Chamada Win32 | Onde | Para quê | Equivalente POSIX |
|---|---|---|---|
| `CreateFileA` | `src/transport_serial.c:54` | abrir a porta COM com acesso exclusivo | `open` |
| `CreateFileA` | `src/transport_pipe.c:11` | abrir o Named Pipe do simulador | `open em FIFO / connect` |
| `GetCommState` | `src/transport_serial.c:10` | ler a configuração atual da porta | `tcgetattr` |
| `SetCommState` | `src/transport_serial.c:28` | fixar 9600 8N1 | `tcsetattr` |
| `SetCommTimeouts` | `src/transport_serial.c:40` | limitar a espera de leitura e escrita | `VMIN/VTIME (termios)` |
| `PurgeComm` | `src/transport_serial.c:44` | descartar restos da conexão anterior | `tcflush` |
| `ReadFile` | `src/transport.c:18` | leitura assíncrona (OVERLAPPED) | `read + O_NONBLOCK / aio_read` |
| `WriteFile` | `src/transport.c:94` | escrita com tempo limite | `write` |
| `GetOverlappedResult` | `src/transport.c:33, 104` | confirmar o fim da operação e o nº de bytes | `aio_return` |
| `CancelIoEx` | `src/transport.c:29, 99` | cancelar a leitura no encerramento ou tempo esgotado | `aio_cancel` |
| `CreateNamedPipeA` | `sim/sim.c:164` | criar o canal que faz o papel do cabo USB | `mkfifo / socket + bind` |
| `ConnectNamedPipe` | `sim/sim.c:175` | esperar o aplicativo conectar | `accept` |

## Threads e sincronização

| Chamada Win32 | Onde | Para quê | Equivalente POSIX |
|---|---|---|---|
| `CreateThread` | `src/monitor.c:103` | thread leitora | `pthread_create` |
| `CreateThread` | `src/alarm.c:97` | ler comandos enquanto o som toca | `pthread_create` |
| `CreateEventA` | `src/main.c:70, 71` | evento de parada, visto por todas as esperas | `eventfd / pthread_cond` |
| `CreateEventA` | `src/monitor.c:97` | avisar que há eventos na fila | `eventfd / pthread_cond` |
| `SetEvent` | `src/monitor.c:24` | acordar a thread principal | `pthread_cond_signal` |
| `WaitForMultipleObjects` | `src/app.c:390` | esperar parada, evento, tecla ou pulso | `poll / select` |
| `WaitForMultipleObjects` | `src/transport.c:24` | esperar dados ou cancelamento | `poll / select` |
| `WaitForSingleObject` | `src/monitor.c:67, 85, 146` | consultar o pedido de parada | `sem_trywait / poll com 0` |
| `InitializeCriticalSection` | `src/monitor.c:101` | criar a trava da fila | `pthread_mutex_init` |
| `EnterCriticalSection` | `src/monitor.c:12, 49, 116, 129, 137` | proteger a fila circular | `pthread_mutex_lock` |
| `EnterCriticalSection` | `src/transport.c:87, 117, 130` | não fechar o handle durante uma escrita | `pthread_mutex_lock` |

## Processos

| Chamada Win32 | Onde | Para quê | Equivalente POSIX |
|---|---|---|---|
| `CreatePipe` | `src/alarme_proc.c:36` | pipe anônimo para o stdin do alarme | `pipe` |
| `SetHandleInformation` | `src/alarme_proc.c:41` | o filho não herda a ponta de escrita | `fcntl FD_CLOEXEC` |
| `CreateProcessA` | `src/alarme_proc.c:48` | criar alarm.exe | `fork + dup2 + exec` |
| `WaitForSingleObject` | `src/alarme_proc.c:75, 109` | saber se o filho vive / esperar sua saída | `waitpid` |
| `TerminateProcess` | `src/alarme_proc.c:111` | último recurso contra órfão | `kill SIGKILL` |
| `GetModuleFileNameA` | `src/alarme_proc.c:14` | achar alarm.exe na pasta do programa | `readlink /proc/self/exe` |
| `ReadFile` | `src/alarm.c:41` | receber START/STOP/QUIT pelo stdin | `read` |
| `Beep` | `src/alarm.c:72` | som do alarme | `ioctl KIOCSOUND` |

## Arquivos e memória

| Chamada Win32 | Onde | Para quê | Equivalente POSIX |
|---|---|---|---|
| `CreateFileA` | `src/history.c:53, 269, 312` | mapear, truncar e acrescentar no log do dia | `open com O_APPEND` |
| `WriteFile` | `src/history.c:254` | gravar um registro | `write` |
| `FlushFileBuffers` | `src/history.c:254` | forçar o registro ao disco | `fsync` |
| `CreateFileMappingA` | `src/history.c:64` | mapear o log para verificar | `mmap` |
| `MapViewOfFile` | `src/history.c:68` | acessar o log como memória | `mmap` |
| `UnmapViewOfFile` | `src/history.c:82` | desfazer o mapeamento | `munmap` |
| `GetFileSizeEx` | `src/history.c:59` | tamanho do arquivo a mapear | `fstat` |
| `FindFirstFileA` | `src/history.c:148` | enumerar os arquivos do histórico | `opendir` |
| `FindNextFileA` | `src/history.c:164` | próximo arquivo | `readdir` |
| `DeleteFileA` | `src/history.c:228` | retenção de 4 dias | `unlink` |
| `SetEndOfFile` | `src/history.c:275` | descartar registro interrompido | `ftruncate` |
| `CreateDirectoryA` | `src/history.c:331` | criar a pasta do histórico | `mkdir` |
| `WriteFile` | `src/relatorio.c:144` | gravar relatorio.txt | `write` |

## Console, sinais, tempo e erros

| Chamada Win32 | Onde | Para quê | Equivalente POSIX |
|---|---|---|---|
| `SetConsoleCtrlHandler` | `src/main.c:77` | tratar Ctrl+C e fechamento da janela | `sigaction` |
| `SetConsoleMode` | `src/ui.c:31, 41, 58, 62` | cores VT e teclado sem eco | `tcsetattr` |
| `ReadConsoleInputW` | `src/ui.c:73` | ler teclas | `read do terminal` |
| `GetNumberOfConsoleInputEvents` | `src/ui.c:72` | não bloquear sem teclas | `poll / ioctl FIONREAD` |
| `WriteFile` | `src/ui.c:19` | desenhar a tela de uma vez | `write` |
| `GetSystemTime` | `src/tempo.c:12` | data e hora dos registros | `clock_gettime REALTIME` |
| `SystemTimeToTzSpecificLocalTime` | `src/tempo.c:13` | aplicar o fuso | `localtime_r` |
| `GetTickCount64` | `src/app.c:125, 184, 225, 227, 405, 451` | relógio monotônico do watchdog | `clock_gettime MONOTONIC` |
| `FormatMessageW` | `src/erro.c:14` | texto legível do erro | `strerror` |
