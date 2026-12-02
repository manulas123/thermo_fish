# ThermoFish

Monitor de temperatura de freezers e câmaras frias para a peixaria **Atacarejo do Peixe**.

> Trabalho de **Sistemas Operacionais — AED2: Programação com Chamadas de Sistema**
> Dupla: **Emanuel Filipy** e **Matheus Caetano** · Entrega: **03/12/2026**
> Repositório: <https://github.com/manulas123/thermo_fish>

## O problema

Peixe congelado precisa ficar entre **-24 °C e -18 °C**. Se o compressor falha, a porta fica aberta ou a
energia cai, o produto pode se perder sem ninguém perceber. Também é preciso saber, depois, o que
aconteceu e se o registro é confiável.

## Funcionalidades

- Temperatura atual, estado, energia, porta, mín/máx do dia e gráfico dos últimos 60 s.
- **Alarme com tolerância** (padrão 300 s) quando a temperatura sai da faixa; abrir a porta por pouco
  tempo não alarma.
- **Alarme imediato** na queda de energia e na perda de sinal (5 s sem leitura válida).
- Alarme em **processo separado** (som e janela piscando), que nunca fica órfão.
- **Histórico de 4 dias** em arquivos diários com **SHA-256 encadeado**, estatísticas, relatório e
  verificação de integridade.
- **Detecção de lacuna**: avisa se o sistema ficou mais de 2 minutos sem monitorar.
- Reconexão automática. Hardware **simulado** por `sim.exe`, com 6 cenários; firmware real em `firmware/`.

## Arquitetura

```
 sim.exe ──Named Pipe──┐
                       ├─► transporte ─► THREAD LEITORA ─► fila circular ─► THREAD PRINCIPAL
 Arduino ──USB/COMx────┘   (OVERLAPPED)  (valida linhas)  (CRITICAL_SECTION)  │   │   │
                                                                             tela │ histórico
                                                                                  ▼ (SHA-256)
                                                                  alarm.exe (CreateProcess + pipe)
```

Todo o acesso ao sistema operacional é feito pela **Win32 API**. Detalhes:
[arquitetura](docs/arquitetura.md) · [mapa das chamadas de sistema](docs/mapa-syscalls.md) ·
[alertas](docs/alertas.md) · [protocolo serial](docs/protocolo.md) · [decisões](docs/decisoes.md) · [auditoria](docs/auditoria.md) ·
[testes](docs/testes.md)

## Como compilar

Requisitos: Windows 10/11 e gcc do **MSYS2 UCRT64**. Instale o [MSYS2](https://www.msys2.org), abra o
terminal *MSYS2 UCRT64* e rode:

```
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make
```

Coloque `C:\msys64\ucrt64\bin` no `PATH` e confira com `gcc --version`. Depois, no PowerShell:

```
git clone https://github.com/manulas123/thermo_fish.git
cd thermo_fish
.\build.bat            # ou: mingw32-make
.\build.bat test       # ou: mingw32-make test
```

Os executáveis saem em `build\`. `.\build.bat clean` (ou `mingw32-make clean`) apaga a pasta.

## Como rodar

**Demonstração automática** (menos de 2 minutos; abre janelas e toca som):

```
.\demo\demo.bat
```

**Simulado**, em dois terminais:

```
.\build\sim.exe --scenario falha-compressor --speed 10
.\build\thermofish.exe --sim --tolerancia 10
```

Cenários: `normal`, `porta-aberta`, `falha-compressor`, `queda-energia`, `queda-total`, `ruido-serial`.

**Com a placa real** (troque pela porta mostrada no Gerenciador de Dispositivos):

```
.\build\thermofish.exe --port COM3
```

| Opção | Padrão | Para quê |
|---|---|---|
| `--sim` ou `--port COMx` | — | simulador ou porta serial (obrigatório um dos dois) |
| `--min` / `--max` | -24 / -18 | faixa ideal em °C (diferença mínima de 2) |
| `--tolerancia` | 300 | segundos fora da faixa antes de alarmar |
| `--logs` | `logs` | pasta do histórico |
| `--duracao` | sem limite | encerra sozinho após N segundos |
| `--history`, `--verify`, `--report` | — | consultam o histórico e saem (não precisam de `--sim`) |

`--verify` sai com 0 (íntegro), 3 (adulterado) ou 1 (erro).

Teclas: **F** muda a faixa · **A** silencia · **H** histórico · **R** relatório (`logs\relatorio.txt`) ·
**V** verifica · **Q** sai.

## Firmware

`firmware/thermofish/thermofish.ino`, para Arduino Uno/Nano ou ESP32. Bibliotecas: OneWire e
DallasTemperature.

| Componente | Pino | Ligação |
|---|---|---|
| Sensor DS18B20 | 4 | dados, com resistor de 4,7 kΩ para VDD |
| Buzzer ativo | 5 | e GND |
| LED | 13 | resistor de 330 Ω e GND |
| Energia da tomada | 18 (A4 no Uno) | coletor do optoacoplador PC817, emissor no GND; LED do opto alimentado por fonte 5 V na tomada do freezer, com 470 Ω |
| Porta (reed switch) | 19 (A5 no Uno) | e GND |

A placa é alimentada por bateria/powerbank, para continuar avisando durante a queda. Fio rompido na
entrada de energia também é visto como queda.

## Estrutura de pastas

```
src/       aplicativo e alarm.exe      include/   headers
sim/       simulador                   firmware/  Arduino/ESP32
tests/     testes e cliente mínimo     demo/      demonstração
docs/      documentação e prompts      logs/      histórico (fora do git)
apresentacao/  slides (HTML e PDF)
```

## Divisão de tarefas

- **Emanuel Filipy:** ideia do projeto; programou, com ferramentas de IA, as etapas 0 a 5; produziu os
  slides; publicou no GitHub.
- **Matheus Caetano:** programou e rodou as etapas 6 a 8; testou e corrigiu erros; fez o relatório e o
  README.

O código e os textos foram gerados com Claude Code: veja [uso de IA](docs/uso-de-ia.md).

## Limitações

**Não testado**

- Firmware em placa física: foi apenas compilado, para Arduino Uno e ESP32.
- Porta COM real: `transport_serial.c` foi compilado, e só o caso de porta inexistente foi executado.
- Som do alarme: nenhuma pessoa o ouviu durante os testes automáticos.
- Virada do dia com o aplicativo aberto: só em teste unitário, com datas falsas.

**Limite do hash encadeado**

- Detecta alteração, remoção ou troca de linhas **no meio** do arquivo.
- **Não** detecta truncamento do final, exclusão de um arquivo inteiro nem recálculo de todos os hashes,
  porque não há chave secreta.
- Melhoria futura: HMAC com chave e/ou guardar o último hash fora da máquina.

**Outras**

- Só funciona no Windows.
- Um dispositivo por execução; cada instância precisa da sua pasta `--logs`.
- Se a queda de energia desligar também o computador, o alarme do PC para. O firmware aciona o buzzer
  local, e o PC registra a lacuna ao voltar. Use nobreak ou notebook.
- O intervalo sem leitura enquanto o aplicativo está fechado não pode ser reconstruído.

## Apresentação e relatório

- [apresentacao/slides.html](apresentacao/slides.html): baixe e abra no navegador. Setas avançam, F é tela
  cheia. [Versão em PDF](apresentacao/slides.pdf), sem interação.
- [apresentacao/slides-video.html](apresentacao/slides-video.html): versão de 9 slides para o vídeo de até 5 minutos
  ([PDF](apresentacao/slides-video.pdf), [roteiro](docs/roteiro-video.md)).
- [docs/relatorio.md](docs/relatorio.md)

## Uso de IA

Permitido pela professora com a condição de mostrar os artefatos: [docs/uso-de-ia.md](docs/uso-de-ia.md) e
[docs/prompts.md](docs/prompts.md).
