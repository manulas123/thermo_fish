# Decisões de projeto

| Etapa | Decisão | Motivo |
|---|---|---|
| 0 | `.gitattributes` com `*.bat eol=crlf` e `*.log -text` | O `build.bat` precisa de CRLF em qualquer clone; logs não podem ter bytes alterados pelo git. |
| 1 | `ACK` devolve só o nome do comando (`ALARM`, `RANGE`) | Formato curto, sem vírgulas extras para analisar. |
| 1 | Sensor em falha envia `ERR,SENSOR` no lugar de `DATA` | Não publicar temperatura antiga como se fosse atual. |
| 1 | Entrada de energia por optoacoplador com pull-up (LOW = energia presente) | Falha segura: fio rompido é visto como queda. |
| 1 | O firmware liga o buzzer sozinho na queda de energia | Avisa no local mesmo se o PC também desligar. |
| 1 | Firmware compilado com `arduino-cli` (alvo Uno) | Sem placa, compilar é a única verificação possível; não substitui o teste físico. |
| 2 | Leitura/escrita OVERLAPPED em `src/transport.c`, comum a serial e pipe | Só a abertura difere; evita código duplicado. |
| 2 | Simulador reaproveita `protocol.c` e `transport.c` | Garante que os dois lados falam o mesmo protocolo. |
| 2 | Período de envio = 1 s ÷ speed, mínimo de 100 ms | Acelera a física sem inundar o pipe. |
| 2 | Opção `--duracao <s>` no simulador | Encerramento limpo em testes e demo, sem matar processo. |
| 2 | Cenário começa a contar no primeiro cliente conectado | A demo não depende da ordem em que as janelas abrem. |
