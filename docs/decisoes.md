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
| 3 | Só `DATA` conta para o watchdog (não `PONG`/`ERR`) | Placa viva com sensor quebrado não pode parecer saudável. |
| 3 | Watchdog na thread principal, reconexão na leitora | O alarme dispara mesmo se a leitora travar. |
| 3 | Fila cheia descarta o evento mais antigo e conta | O estado mais novo é o que importa; `DATA` repete a informação de energia. |
| 3 | Opção `--duracao <s>` no app | Encerramento limpo em testes e demo. |
| 3 | Faixa exige `max - min >= 2` | Com histerese de 0,5 °C de cada lado, faixa menor não voltaria a NORMAL. |
| 4 | Contagem da tolerância só zera ao voltar a NORMAL (com histerese) | Oscilar no limite não pode adiar o alarme para sempre. |
| 4 | Prioridade QUEDA_ENERGIA > SEM_SINAL > térmico | A queda explica a causa mais provável da perda de sinal seguinte. |
| 4 | `alarm.exe` em console próprio | Pisca sem estragar a tela principal; som travado não para o monitor. |
| 4 | Mudança de estado cancela o silêncio | Um problema novo precisa soar. |
| 4 | QuickEdit desligado no console | Selecionar texto com o mouse congelaria o monitoramento. |
| 4 | Com saída redirecionada, o app imprime só as mudanças | Permite testes automáticos. |
| 4 | Teclas H, R e V entram na etapa 5 | Dependem do histórico. |
| 5 | Arquivos e horários em hora local (GetSystemTime + fuso) | O dia do arquivo é o dia da peixaria. |
| 5 | Apaga arquivos com idade maior que 4 dias; a listagem mostra hoje e os 3 dias anteriores | Cumpre o plano ao pé da letra e nunca apaga dados com menos de 96 h. |
| 5 | Segunda instância na mesma pasta é recusada | Dois gravadores embaralhariam a cadeia de hash. |
| 5 | Fragmento de linha (queda no meio da gravação) é descartado na abertura, com registro ERRO | Uma queda de energia não pode parecer adulteração para sempre. |
| 5 | Falha de disco avisa na tela, mas o monitoramento e o alarme continuam | A segurança dos produtos vem antes do log. |
| 5 | Tempo fora da faixa conta no máximo 120 s entre registros | Buraco sem leitura não é tempo medido. |
| 5 | Códigos de saída de `--verify`: 0 íntegro, 3 adulterado, 1 erro | Permite automatizar. |
| 5 | `--logs PASTA` | Testes e demo não misturam dados com o histórico real. |
| 5 | Limitação aceita: a cadeia não usa chave | Detecta edição, remoção e troca de linhas no meio do arquivo. Não detecta apagar as últimas linhas, apagar um arquivo inteiro ou recalcular todos os hashes. |
| 6 | Runner próprio (`tests/teste.h`), um executável | Sem dependências externas. |
| 6 | Testes de histórico em pasta temporária e com datas falsas passadas por parâmetro | Não mexem no relógio do Windows nem nos logs reais. |
| 6 | Demo usa `--duracao` e `logs\demo` | Encerra sozinha, sem matar processos, e não mistura com o histórico real. |
| 8 | Causas de alarme (energia, sinal, temperatura) separadas do estado mostrado | Um problema novo soa mesmo se outro já foi silenciado. |
| 8 | Faixa e alarme enviados ao dispositivo no primeiro `DATA` | Abrir a porta reinicia o Arduino, que perderia comandos no boot. |
| 8 | Recriar `alarm.exe` e registrar erro repetido têm intervalo mínimo | Uma falha permanente não pode encher o histórico. |
