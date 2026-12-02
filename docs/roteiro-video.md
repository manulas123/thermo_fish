# Roteiro do vídeo (5 minutos)

Os dois aparecem. Onde está "integrante 1/2", a dupla decide quem fala.

| Tempo | Quem | O que mostrar e dizer |
|---|---|---|
| 0:00–0:40 | Emanuel | O problema real da peixaria, com as próprias palavras. Faixa de -24 a -18 °C. |
| 0:40–2:40 | os dois | `.\demo\demo.bat` (cerca de 92 s). Enquanto roda, comentar cada cena: normal; porta aberta não alarma; falha do compressor alarma após a tolerância; queda de energia alarma na hora; queda total vira SEM_SINAL em 5 s. Mostrar o `--verify` final. |
| 2:40–3:25 | integrante 1 | `src/monitor.c` e `src/transport.c`: thread leitora (`CreateThread`), leitura `OVERLAPPED` cancelável, fila com `CRITICAL_SECTION`; `src/app.c`: `WaitForMultipleObjects` sem busy-wait. |
| 3:25–4:10 | integrante 2 | `src/alarme_proc.c`: `CreateProcess` + `CreatePipe` e por que o filho não fica órfão; `src/history.c`: `FILE_APPEND_DATA`, `FlushFileBuffers`, `MapViewOfFile` e SHA-256 encadeado, com o limite do hash. |
| 4:10–5:00 | os dois | `.\build.bat test`; uso de IA (`docs/prompts.md`); limitações: firmware sem placa física, só Windows; conclusão. |

Antes de gravar: compilar, conferir o volume (o alarme toca som) e apagar `logs\demo` se quiser começar do zero.
