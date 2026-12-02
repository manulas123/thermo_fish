# Plano de execução — ThermoFish

Requisitos fixos do projeto (valem para todas as etapas):
- Faixa ideal de temperatura: -18 °C a -24 °C.
- Alarme quando sair da faixa (com tolerância para porta aberta) e imediatamente na queda de energia ou perda de sinal.
- Histórico dos últimos 4 dias, com integridade protegida por hash SHA-256 encadeado (requisito confirmado).
- Windows, C11, Win32 API, sem dependências externas. Hardware simulado; firmware real entregue sem teste em placa.

---

## Etapa 1 — Protocolo e firmware

PROTOCOLO (docs/protocolo.md): ASCII, linhas com \n, 9600 baud 8N1, toda mensagem termina com checksum XOR hex: "<corpo>*HH". Linhas com checksum inválido são descartadas e contadas.
Dispositivo → PC:
- "DATA,<ms>,<temp_c 2 casas>,<alarme 0|1>,<porta 0|1>,<energia 0|1>" a cada 1 s
- "PWR,LOST" e "PWR,OK" imediatamente quando a energia da tomada do freezer cai/volta
- "PONG", "ACK,<cmd>", "ERR,<motivo>"
PC → dispositivo: "GET", "PING", "ALARM,ON", "ALARM,OFF", "RANGE,<min>,<max>"

FIRMWARE firmware/thermofish/thermofish.ino (Arduino/ESP32): sensor DS18B20 (OneWire + DallasTemperature, adequado para -55 °C), buzzer, LED, reed switch da porta (INPUT_PULLUP), detecção de energia da tomada por pino digital ligado a um divisor/optoacoplador vindo de uma fonte 5 V plugada na mesma tomada do freezer; a placa é alimentada por bateria/powerbank para continuar funcionando na queda. Sem delay() bloqueante (millis()). Pinos como constantes; esquema de ligação no cabeçalho.

No resumo final da etapa, explique em 5 linhas como o checksum é calculado e como a queda de energia é detectada.

---

## Etapa 2 — Transporte e simulador

1. include/transport.h + src/transport_serial.c + src/transport_pipe.c: interface comum (struct com ponteiros open/read_line/write_line/close):
   a) Serial real: CreateFile("\\\\.\\COMx"), SetCommState 9600 8N1, SetCommTimeouts, I/O OVERLAPPED com evento de cancelamento.
   b) Named Pipe cliente "\\\\.\\pipe\\thermofish_sim".
   src/protocol.c: monta linhas a partir de bytes parciais e valida checksum.
2. sim/sim.c (sim.exe): cria o Named Pipe servidor e fala exatamente docs/protocolo.md. Temperatura base -21 °C com ruído suave e ciclo realista do compressor. Cenários por argumento:
   --scenario normal | porta-aberta (sobe a ~-15 °C por 1 min e volta) | falha-compressor (sobe sem parar) | queda-energia (envia PWR,LOST, energia=0 e a temperatura sobe; depois PWR,OK) | queda-total (para de enviar qualquer coisa) | ruido-serial (corrompe checksums de propósito).
   Opção --speed N para acelerar o tempo na demo.

Valide com um cliente mínimo que imprime as linhas recebidas.

---

## Etapa 3 — Núcleo do aplicativo

src/main.c + src/monitor.c:
- Thread leitora: lê o transporte, valida e publica amostras numa fila circular protegida por CRITICAL_SECTION.
- Thread principal: WaitForMultipleObjects (nova amostra, entrada de teclado, parada). Sem busy-wait.
- SetConsoleCtrlHandler para Ctrl+C: encerramento limpo (evento de parada, espera threads, fecha handles, flush do log).
- Argumentos: --sim | --port COMx, --min -24, --max -18, --tolerancia <segundos> (padrão 300).
- Watchdog: se nenhuma linha válida chegar por 5 s → estado SEM_SINAL e reconexão automática.
Documente a arquitetura com diagrama ASCII em docs/arquitetura.md. Valide rodando sim.exe + app.

---

## Etapa 4 — Alertas, processo de alarme e interface

MÁQUINA DE ESTADOS (docs/alertas.md com diagrama): NORMAL (entre -24 e -18) → ATENCAO (fora da faixa) → ALARME (fora da faixa por mais que a tolerância) → volta a NORMAL só com histerese de 0,5 °C dentro da faixa. Estados imediatos, sem tolerância: QUEDA_ENERGIA (PWR,LOST ou energia=0) e SEM_SINAL (watchdog). Os dois disparam alarme na hora.

PROCESSO DE ALARME: ao alarmar, CreateProcess de alarm.exe (src/alarm.c) ligado por pipe anônimo (CreatePipe + stdin redirecionado). O pai envia START/STOP/QUIT; o filho faz Beep() e pisca o console com o motivo. Também envia ALARM,ON ao dispositivo. O filho nunca pode ficar órfão (WaitForSingleObject, TerminateProcess como último recurso).

INTERFACE (VT/ANSI via SetConsoleMode), atualizada no lugar: temperatura atual grande, faixa ideal, estado colorido, status da energia e da porta, mín/máx do dia, gráfico ASCII dos últimos 60 s, contador de checksums inválidos, uptime. Teclas: F (alterar faixa), A (silenciar alarme), H (histórico), R (relatório), V (verificar integridade), Q (sair).

Valide: porta-aberta NÃO alarma; falha-compressor, queda-energia e queda-total alarmam.

---

## Etapa 5 — Histórico de 4 dias com integridade

src/history.c, src/sha256.c:
- Um arquivo por dia: logs/AAAA-MM-DD.log, aberto com CreateFile (FILE_APPEND_DATA, FILE_SHARE_READ) + FlushFileBuffers a cada registro. Na virada do dia troca de arquivo.
- Retenção de 4 dias: ao iniciar e na virada do dia, FindFirstFile/FindNextFile em logs/ e DeleteFile nos arquivos com mais de 4 dias.
- Cada linha: "<seq>|<timestamp ISO>|<evento>|<dados>|<hash_anterior>|<hash_linha>", hash = SHA-256 da linha sem o último campo (encadeamento por arquivo; primeira linha com hash anterior zerada). SHA-256 feito do zero, validado com os vetores oficiais ("abc" e vazio) em tests/.
- Eventos: INICIO, AMOSTRA (a cada 30 s), MUDANCA_ESTADO, ENERGIA, COMANDO, ERRO, FIM.
- DETECÇÃO DE LACUNA: ao iniciar, ler o último registro do histórico; se a diferença até agora for maior que 2 minutos, registrar evento LACUNA e mostrar alerta "Sistema ficou X min sem monitorar — verifique os produtos".
- H / --history: lista os 4 dias com mín/máx/média e tempo fora da faixa por dia.
- V / --verify: percorre os arquivos com CreateFileMapping + MapViewOfFile e aponta a primeira linha adulterada.
- R / --report: gera logs/relatorio.txt (período, estatísticas, alarmes, quedas de energia, lacunas, integridade).
- Teste: gera log, altera 1 byte, confirma que a verificação detecta.

---

## Etapa 6 — Testes e demo

1. tests/: protocolo (checksum, linha fragmentada, linha corrompida), SHA-256, máquina de estados, retenção de 4 dias (com datas falsas) e detecção de lacuna. Runner simples + `make test` (e equivalente no build.bat).
2. demo/demo.bat: abre sim.exe e o app em janelas separadas e roda em sequência normal → porta-aberta → falha-compressor → queda-energia → queda-total, com mensagens explicando o que observar. Máximo 2 minutos (--speed e --tolerancia curtos).
3. docs/testes.md: tabela caso | entrada | esperado | obtido (obtido = resultado real da execução).

---

## Etapa 7 — Documentação

Baseada apenas no que existe no código e nos testes (não invente resultados):
1. README.md: problema, funcionalidades, arquitetura, como compilar e rodar (simulado e com COM real), esquema do firmware, estrutura de pastas, divisão de tarefas da dupla, LIMITAÇÕES (firmware não testado em placa física; Windows-only).
2. docs/mapa-syscalls.md: Chamada Win32 | arquivo:linha | para quê | equivalente POSIX.
3. docs/uso-de-ia.md: ferramenta e modelo realmente usados, como a dupla usou, o que foi verificado e corrigido (links para prompts.md e decisoes.md).
4. docs/roteiro-video.md: 5 min, os dois aparecem (0:00–0:40 Emanuel conta o problema real da peixaria; 0:40–2:40 demo; 2:40–4:10 cada um explica uma parte do código; 4:10–5:00 testes, IA e conclusão).
5. docs/slides.md: 8 slides (título, problema, solução, arquitetura, syscalls, alarmes e queda de energia, histórico com integridade, conclusão).

---

## Etapa 8 — Auditoria final

Revise o projeto inteiro como a professora de Sistemas Operacionais corrigindo a AED2: (1) clona, compila e roda do zero só com o README; (2) vazamento de handles, condições de corrida, erros não tratados; (3) chamadas de sistema claras e centrais; (4) documentação consistente com o código; (5) compila sem warnings com -Wall -Wextra -Werror. Liste os problemas por gravidade e corrija os seguros.
