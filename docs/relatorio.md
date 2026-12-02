# ThermoFish: monitor de temperatura para freezers de peixaria

**Disciplina:** Sistemas Operacionais. AED2: Programação com Chamadas de Sistema
**Dupla:** Emanuel Filipy e Matheus Caetano
**Data:** 03/12/2026
**Repositório:** github.com/manulas123/thermo_fish

## 1. Introdução

O pescado congelado do Atacarejo do Peixe deve ficar entre -24 °C e -18 °C. Uma falha do compressor, uma
porta esquecida aberta ou uma queda de energia pode estragar o produto sem que ninguém perceba. O
ThermoFish é um sistema de segurança que mostra a temperatura, dispara alarmes e guarda um histórico de
4 dias que permite saber o que aconteceu.

## 2. Objetivos

O objetivo geral é aplicar chamadas de sistema do Windows em um problema real. Os objetivos específicos são:

1. ler um dispositivo serial sem travar o programa;
2. usar threads, sincronização e comunicação entre processos;
3. alarmar com critério, evitando alarmes falsos;
4. gravar um histórico cuja adulteração possa ser detectada.

## 3. Ferramentas

Linguagem C11, compilador gcc 16.2.0 (MSYS2), Windows 11 e Win32 API, sem bibliotecas externas. O hardware
foi simulado por um programa próprio, pois não tínhamos a placa. O firmware para Arduino e ESP32 também foi
escrito e compila para os dois, mas não foi testado em placa.

## 4. Arquitetura

    Simulador ou Arduino -> Thread leitora -> Fila -> Thread principal
                                                       |          |
                                                   alarm.exe   Histórico

**Dispositivo.** A porta serial é aberta com CreateFile e configurada com SetCommState. O simulador usa um
Named Pipe. Para o restante do programa os dois são iguais, pois seguem a mesma interface. Cada mensagem
termina com um checksum XOR, e linhas corrompidas são descartadas e contadas.

**Thread leitora.** Criada com CreateThread, faz leitura assíncrona (OVERLAPPED). Assim, ela espera ao mesmo
tempo por dados e por um pedido de parada, e a leitura pode ser cancelada com CancelIoEx.

**Fila.** É circular e protegida por CRITICAL_SECTION, que garante exclusão mútua entre produtor e
consumidor. Um evento avisa a thread principal de que há novidade.

**Thread principal.** Dorme em WaitForMultipleObjects até haver dado, tecla, pedido de parada ou passarem
250 ms. Não há espera ocupada.

**Processo de alarme.** É criado com CreateProcess e recebe comandos por um pipe anônimo (CreatePipe). Por
ser outro processo, uma trava no som não para o monitoramento. Se o programa principal morre, o pipe se
rompe e o alarme termina sozinho, sem virar órfão.

**Encerramento.** SetConsoleCtrlHandler trata o Ctrl+C e o fechamento da janela: as threads terminam, os
handles são fechados e o registro final é gravado.

## 5. Alarmes

O estado começa em NORMAL. Fora da faixa vira ATENCAO e, se passar de 300 segundos, ALARME. Só volta a
NORMAL quando a temperatura entra 0,5 °C na faixa (histerese), o que evita oscilação. Queda de energia e
5 segundos sem leitura válida alarmam imediatamente. O alarme pode ser silenciado, mas uma causa nova volta
a soar.

A queda de energia é detectada por um optoacoplador ligado a uma fonte na mesma tomada do freezer. A placa
usa bateria e continua avisando.

## 6. Histórico com integridade

Há um arquivo por dia. Cada registro é gravado com WriteFile e FlushFileBuffers, para chegar ao disco antes
de o programa seguir. Arquivos com mais de 4 dias são apagados com FindFirstFile e DeleteFile.

Cada linha contém o hash SHA-256 da linha anterior e o seu próprio, formando uma cadeia. A verificação lê o
arquivo com CreateFileMapping e MapViewOfFile e aponta a primeira linha adulterada. Ao iniciar, o sistema
avisa se ficou mais de 2 minutos sem monitorar.

**Limite:** a cadeia detecta alteração, remoção ou troca de linhas no meio do arquivo. Não detecta corte do
final, exclusão do arquivo inteiro nem recálculo de todos os hashes, pois não há chave secreta.

## 7. Testes e resultados

Os 29 testes automáticos passaram e a compilação não gerou avisos com -Wall -Wextra -Werror. Nos cenários
simulados:

- porta aberta: ATENCAO e volta a NORMAL, sem alarme;
- falha do compressor: ALARME após a tolerância de 10 s usada no teste;
- queda de energia: alarme imediato;
- queda total do sinal: alarme 5 s depois do silêncio;
- programa morto à força: nenhum processo de alarme restante.

Em 60 segundos, com 10 conexões, o número de handles ficou em 67, sem vazamento.

## 8. Dificuldades e correções

- Cancelar uma leitura exige esperar sua conclusão, pois o kernel ainda usa o buffer.
- Silenciar a queda de energia escondia alarmes seguintes. As causas passaram a ser separadas do estado.
- Um log antigo aberto em outro programa impedia o sistema de iniciar. A falha passou a ser só registrada.
- Sem o alarm.exe, o histórico se enchia de erros repetidos. Foi criado um intervalo entre tentativas.
- Abrir a porta reinicia o Arduino, que perderia comandos. A faixa passou a ser enviada no primeiro dado.

## 9. Uso de inteligência artificial e divisão de tarefas

A professora permitiu o uso de IA com apresentação dos artefatos. Usamos o Claude Code (modelo Opus 5.5),
que gerou o código e os textos a partir dos nossos prompts. Prompts, decisões e verificações estão na pasta
docs do repositório.

**Emanuel Filipy:** ideia do projeto, programação das etapas 0 a 5 com ferramentas de IA, slides e
publicação no GitHub.

**Matheus Caetano:** programação e execução das etapas 6 a 8, testes e correção de erros, relatório e README.

## 10. Limitações e trabalhos futuros

Não foram testados: o firmware em placa física, uma porta COM real, o som do alarme ouvido por uma pessoa e
a virada do dia com o programa aberto. O sistema só funciona no Windows e monitora um dispositivo por
execução. Se o computador desligar, o alarme dele para, restando o buzzer da placa. Como melhorias, propomos
HMAC com chave, guardar o último hash fora da máquina e testar com a placa.

## 11. Conclusão

O ThermoFish mostrou como as chamadas de sistema resolvem um problema concreto: arquivos para o dispositivo
e o histórico, threads para não perder leituras, sincronização para compartilhar dados, um processo
separado para o alarme e memória mapeada para a verificação. Nos cenários simulados, o sistema alarmou
quando devia e não alarmou na abertura rápida da porta.

## Referências

MICROSOFT. Documentação da Win32 API. learn.microsoft.com/windows/win32.
NIST. FIPS 180-4: Secure Hash Standard.
