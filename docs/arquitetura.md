# Arquitetura

```
 sim.exe ──Named Pipe──┐
                       ├─► transport (open/read_line/write_line/close)
 Arduino ──COMx────────┘        │ bytes (I/O OVERLAPPED, cancelável)
                                ▼
                    ┌──────────────────────────┐
                    │ THREAD LEITORA           │  valida checksum, interpreta,
                    │ monitor.c                │  reconecta a cada 1 s
                    └───────────┬──────────────┘
              fila circular     │ CRITICAL_SECTION + evento "novidade"
                                ▼
                    ┌──────────────────────────┐
    teclado ───────►│ THREAD PRINCIPAL         │  WaitForMultipleObjects
    Ctrl+C (evento)►│ app.c                    │  (parada, novidade, teclado; pulso 250 ms)
                    └──────────────────────────┘
```

- **Sem busy-wait:** a thread principal dorme em `WaitForMultipleObjects`. O tempo limite de 250 ms é o
  pulso do watchdog e da tela.
- **Watchdog:** sem `DATA` válido por 5 s a thread principal entra em SEM_SINAL. A leitora mede o mesmo
  prazo por conta própria, fecha a conexão e tenta reabrir.
- **Encerramento:** Ctrl+C → `SetConsoleCtrlHandler` → evento de parada → a leitura OVERLAPPED é
  cancelada → a thread termina → handles fechados. Ao fechar a janela, o tratador espera a limpeza
  (até 4,5 s) antes de devolver o controle ao Windows.

## Módulos

| Arquivo | Papel |
|---|---|
| `main.c` / `opcoes.c` | argumentos, sinais do console, modos de consulta |
| `app.c` | laço principal: junta tudo |
| `monitor.c` | thread leitora e fila circular |
| `transport*.c` / `protocol.c` | serial e pipe / linhas, checksum e mensagens |
| `alerta.c` | máquina de estados (docs/alertas.md) |
| `alarme_proc.c` / `alarm.c` | processo de alarme: lado pai / `alarm.exe` |
| `ui.c` / `texto.c` | tela e teclado / texto formatado |
| `history.c` / `sha256.c` | arquivos diários encadeados, retenção, verificação |
| `relatorio.c` | estatísticas, listagem e `relatorio.txt` |
| `tempo.c` / `erro.c` | data e hora / mensagens de erro do Windows |

O histórico é gravado só pela thread principal, então não precisa de trava.
