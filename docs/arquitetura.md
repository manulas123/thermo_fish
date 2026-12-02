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
    Ctrl+C (evento)►│ main.c                   │  (parada, novidade, teclado; pulso de 500 ms)
                    └──────────────────────────┘
```

- **Sem busy-wait:** a thread principal dorme em `WaitForMultipleObjects`. O tempo limite de 500 ms é o
  pulso do watchdog e da tela.
- **Watchdog:** sem `DATA` válido por 5 s a thread principal entra em SEM_SINAL. A leitora mede o mesmo
  prazo por conta própria, fecha a conexão e tenta reabrir.
- **Encerramento:** Ctrl+C → `SetConsoleCtrlHandler` → evento de parada → a leitura OVERLAPPED é
  cancelada → a thread termina → handles fechados. Ao fechar a janela, o tratador espera a limpeza
  (até 4,5 s) antes de devolver o controle ao Windows.
