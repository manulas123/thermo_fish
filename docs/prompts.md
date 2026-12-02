# Registro de prompts — ThermoFish

Registro de todos os prompts usados com IA no projeto, conforme exigido pela professora.
Formato de cada entrada: título, data, responsável, ferramenta, o prompt, o resultado
e o que a dupla revisou e corrigiu.

---

## Prompt 0 — Estrutura inicial, regras e build | 01/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> Projeto "ThermoFish" — disciplina de Sistemas Operacionais, AED2: Programação com Chamadas de
> Sistema. Dupla: Emanuel Filipy e Matheus Caetano. Entrega 03/12/2026. A professora permite IA
> desde que os artefatos sejam mostrados.
>
> DESCRIÇÃO: sistema de segurança que monitora a temperatura de freezers e câmaras frias de uma
> peixaria (Atacarejo do Peixe). Faixa ideal: -18 °C a -24 °C. O sistema mostra a temperatura
> atual, dispara alarme se sair da faixa ou se houver queda de energia, e guarda o histórico dos
> últimos 4 dias. O dispositivo é um Arduino/ESP32 conectado por USB Serial; o hardware é simulado
> (não temos a placa), mas o firmware real também será entregue.
>
> Crie um CLAUDE.md com estas regras:
> - C11, Windows, gcc do MinGW-w64/MSYS2 (verifique `gcc --version`; se faltar, explique a
>   instalação). Makefile e build.bat.
> - Usar diretamente a Win32 API (as chamadas de sistema do Windows): CreateFile, ReadFile,
>   WriteFile, SetCommState, SetCommTimeouts, CreateThread, CreateEvent, WaitForMultipleObjects,
>   CreateProcess, CreatePipe, SetConsoleCtrlHandler, FlushFileBuffers,
>   CreateFileMapping/MapViewOfFile, FindFirstFile/DeleteFile, GetSystemTime. Nada de fopen/stdio
>   para dispositivo ou log; printf só na interface.
> - Comentários em português dizendo QUAL chamada de sistema é usada e POR QUÊ. Todo erro tratado
>   com GetLastError e mensagem legível. Sem dependências externas, sem código morto.
> - Módulos em src/ com headers em include/.
>
> Crie: estrutura src/, include/, firmware/, sim/, tests/, docs/, demo/, logs/ (.gitignore para
> binários e logs); Makefile + build.bat compilando um "hello"; README.md inicial; docs/prompts.md
> no formato "## Prompt N — título | data | responsável | ferramenta: Claude Code (Fable 5.2) |
> prompt | resultado | o que revisamos e corrigimos". Registre este Prompt 0 (responsável: Matheus).
> Rode o build e confirme. Não crie mais nada.

**Resultado:**

- Ambiente verificado: `gcc 16.2.0` (MSYS2 UCRT64) já instalado; faltava o `make`, instalado com
  `pacman -S mingw-w64-ucrt-x86_64-make` (fornece `mingw32-make`).
- `CLAUDE.md` com contexto do projeto, ambiente, regras de código e formato deste registro.
- Pastas `src/`, `include/`, `firmware/`, `sim/`, `tests/`, `docs/`, `demo/`, `logs/`
  (as vazias com `.gitkeep`) e `.gitignore` ignorando `build/`, executáveis, objetos e logs.
- `src/main.c`: "hello" que escreve no console com `GetStdHandle` + `WriteFile`, trata erros com
  `GetLastError` + `FormatMessage`.
- `Makefile` (`all`, `run`, `clean`) e `build.bat` (`run`, `clean`), ambos com
  `-std=c11 -Wall -Wextra -Wpedantic -Werror`, saída em `build/thermofish.exe`.
- `README.md` inicial.
- Build pelos dois caminhos compilou sem warnings e o executável imprimiu
  `ThermoFish: ambiente de compilação OK.`

**O que revisamos e corrigimos:**

- _(a preencher pela dupla)_

> Correção factual: o prompt pedia o rótulo "Fable 5.2", mas a sessão rodou no modelo Opus 5.5
> (`claude-opus-5-5`); o título acima foi corrigido em 02/12/2026.
>
> Responsável: o prompt original indicava Matheus; em 02/12/2026 a dupla informou que as etapas 0 a 5
> são do Emanuel, e o título foi atualizado.

---

## Prompt 1 — Git e publicação no GitHub | 01/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> O repositório remoto é https://github.com/manulas123/thermo_fish (vazio). Na pasta do projeto:
> confirme que o git está inicializado e com o commit inicial, renomeie a branch para main,
> adicione o remote origin com essa URL e faça git push -u origin main. Se o push pedir login, me
> diga o que fazer. Depois atualize o README.md e o CLAUDE.md com o link do repositório e faça
> commit e push dessa mudança.

**Resultado:** repositório publicado na branch `main`; link adicionado ao README.md e ao CLAUDE.md.

**Verificação automática:**

- `git` não existia na máquina: instalado o Git for Windows 2.56.1 (`winget install Git.Git`).
- Pasta ainda não era repositório: `git init -b main` e commit inicial `ad05bb2`.
- 1º push falhou (sem login interativo); refeito no terminal, com login feito pelo usuário no navegador.
- 2º push recusado (`fetch first`): o remoto não estava vazio, tinha um "Initial commit" (`fb377c3`)
  com README de 2 linhas. Resolvido com `git merge --allow-unrelated-histories -X ours` (`fad8a11`),
  sem forçar o push. 3º push aceito.

**Revisão da dupla:** (preencher pela dupla)

---

## Prompt 2 — Pasta oficial e execução autônoma das etapas 1 a 6 | 02/12/2026 | Emanuel Filipy (etapas 1 a 5) e Matheus Caetano (etapa 6) | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> Esta pasta (Documentos\Thermofish) passa a ser a pasta oficial do projeto. Ela contém apenas o
> arquivo plano.md.
>
> PARTE 1 — Preparar:
> 1. Traga o repositório https://github.com/manulas123/thermo_fish para esta pasta (como ela não
>    está vazia, use: git init, git remote add origin, git fetch, git checkout main). Use a mesma
>    identidade git de antes (Emanuel Filipy).
> 2. Mova plano.md para docs/plano.md.
> 3. Confirme que compila (build.bat ou mingw32-make).
> 4. Adicione ao CLAUDE.md: o histórico de 4 dias com hash SHA-256 encadeado É requisito (Etapa 5 do plano).
> 5. Registre em docs/prompts.md o passo anterior de git/push (instalação do Git, merge com o
>    "Initial commit" do GitHub) e esta preparação.
> 6. Commit "organiza projeto e plano de execução" e push.
>
> PARTE 2 — Executar as etapas 1 a 6 do docs/plano.md de forma AUTÔNOMA, uma após a outra, sem me
> fazer perguntas. Temos prazo curto.
> - Em decisões de projeto, escolha a opção mais simples e robusta e registre em docs/decisoes.md
>   (etapa, decisão, motivo).
> - Ao fim de cada etapa: compile com -Wall -Wextra -Werror, rode os testes e corrija até passar.
>   Não avance com build quebrado.
> - Ao fim de cada etapa: git commit ("etapa N: ...") e git push.
> - Em docs/prompts.md, para cada etapa: o prompt usado, "Verificação automática" (comandos realmente
>   executados, resultados, problemas e correções — só fatos) e "Revisão da dupla: (preencher pela
>   dupla)". Registre o modelo que você realmente é.
> - Só pare se faltar ferramenta que você não consiga instalar ou houver bloqueio total; explique em 3 linhas.
>
> No fim: resumo curto, comandos para eu testar a demo e quantos testes passaram.

**Resultado (Parte 1):** repositório ligado a esta pasta, plano em `docs/plano.md`, requisito do hash
no CLAUDE.md, `.gitattributes` (fim de linha correto do `build.bat` em qualquer clone).

**Verificação automática (Parte 1):**

- A pasta já continha cópias dos arquivos do projeto, então `git checkout main` recusaria sobrescrever
  arquivos não rastreados. Usado `git reset --mixed origin/main`, que não altera arquivos;
  `git status` mostrou só `plano.md` como novo, isto é, cópias idênticas ao remoto.
- `mingw32-make` e `.\build.bat run`: compilaram sem warnings e imprimiram a mensagem esperada.

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 1 — Protocolo e firmware | 02/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 1" de [plano.md](plano.md).

**Resultado:** `docs/protocolo.md`, `firmware/thermofish/thermofish.ino`, `docs/decisoes.md`.

**Verificação automática:**

- `winget install ArduinoSA.CLI` parou no pedido de administrador (UAC) e foi cancelado; usada a versão
  portátil do `arduino-cli`, fora do projeto.
- `arduino-cli compile --warnings all -b arduino:avr:uno firmware/thermofish`: compilou, 11026 bytes (34%)
  de flash e 511 bytes (24%) de RAM. Avisos vistos no fim da saída: só no núcleo do Arduino (`new.cpp`).
- Não compilado para ESP32 e não executado em placa física.

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 2 — Transporte e simulador | 02/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 2" de [plano.md](plano.md).

**Resultado:** `transport*.c`, `protocol.c`, `erro.c`, `sim/sim.c`, `tests/cliente_min.c`, Makefile e build.bat.

**Verificação automática:**

- `mingw32-make` e `.\build.bat`: sem warnings (`-Wall -Wextra -Wpedantic -Werror`).
- `sim.exe --scenario X --speed 10` com `cliente_min.exe`: normal 48 linhas válidas e 0 inválidas;
  queda-energia 49 válidas, 0 inválidas, com `PWR,LOST` recebido; ruido-serial 36 válidas e 12 inválidas.
- Correção: o código que corrompia linhas no simulador foi simplificado e testado de novo
  (25 válidas, 5 inválidas em 3 s).
- `transport_serial.c` foi apenas compilado: não há porta COM disponível.

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 3 — Núcleo do aplicativo | 02/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 3" de [plano.md](plano.md).

**Resultado:** `main.c`, `monitor.c`, `opcoes.c`, `docs/arquitetura.md`.

**Verificação automática:**

- Build sem warnings.
- `sim --scenario queda-total --speed 10` + `thermofish --sim`: SEM_SINAL após a parada dos dados;
  ao iniciar outro simulador (ruido-serial) o app reconectou, mostrou "SINAL DE VOLTA" e contou
  7 linhas inválidas.
- `thermofish --port COM77` (porta inexistente): erro legível do Windows e SEM_SINAL, sem travar.
- Ctrl+C enviado com `GenerateConsoleCtrlEvent`: .

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 4 — Alertas, processo de alarme e interface | 02/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 4" de [plano.md](plano.md).

**Resultado:** `alerta.c`, `alarme_proc.c`, `alarm.c`, `ui.c`, `app.c`, `tempo.c`, `texto.c`, `docs/alertas.md`.

**Verificação automática:**

- Build sem warnings. Cenários com `sim --speed 10` + `thermofish --sim`:
  - porta-aberta (tolerância 10 s): NORMAL → ATENCAO → NORMAL, nenhum `ALARM,ON`.
    Um teste anterior, de 10 s, era curto demais para ver a volta a NORMAL e foi refeito com 15 s.
  - falha-compressor (tolerância 8 s): NORMAL → ATENCAO → ALARME, `ALARM,ON` recebido pelo simulador.
  - queda-energia: QUEDA_ENERGIA e volta a NORMAL. queda-total: SEM_SINAL.
- Tela capturada de um console real; teclas A, F e Q enviadas por utilitário descartável e conferidas.
- `thermofish.exe` morto à força com alarme ativo: `alarm.exe` 1 antes, 0 depois (sem órfão).
- O som do `Beep` não foi ouvido: a verificação foi automática.

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 5 — Histórico de 4 dias com integridade | 02/12/2026 | Emanuel Filipy | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 5" de [plano.md](plano.md).

**Resultado:** `history.c`, `sha256.c`, `relatorio.c`, teclas H/R/V, `--history`, `--verify`, `--report`,
`--logs` e testes de SHA-256 e histórico.

**Verificação automática:**

- Durante a integração a compilação quebrou (barras invertidas perdidas em uma edição por script em
  `main.c` e um `endif` sobrando no Makefile); corrigido antes de prosseguir.
- `mingw32-make test` e `.\build.bat test`: 12 testes, 12 passaram, sem warnings.
- O teste de adulteração altera cada byte do log, um por vez: todos detectados.
- Execução real: teclas H, V e R conferidas na tela; `--verify` deu "OK (10 linhas)", código 0.
- Cópia do log real com uma temperatura alterada: "ADULTERADO ... linha 2", código 3.
- Segunda instância na mesma pasta: recusada com o erro 32 do Windows.

**Revisão da dupla:** (preencher pela dupla)

---

## Etapa 6 — Testes e demo | 02/12/2026 | Matheus Caetano | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 2 acima, com o texto da seção "Etapa 6" de [plano.md](plano.md).

**Resultado:** testes de protocolo e máquina de estados, `demo/demo.bat`, `docs/testes.md`.

**Verificação automática:**

- `mingw32-make test`: 27 testes, 27 passaram, sem warnings.
- `demo\demo.bat`: 92 s; os cinco cenários deram os estados esperados (conferidos no log) e o
  `--verify` final deu íntegro, 24 linhas.
- Lacuna real: app reaberto 181 s depois mostrou o alerta e gravou LACUNA.
- Ctrl+C com alarme ativo: código 0, FIM gravado, nenhum `alarm.exe` restante.
- O que não foi testado está listado em [testes.md](testes.md).

**Revisão da dupla:** (preencher pela dupla)

---

## Prompt 3 — Etapas 7 e 8 | 02/12/2026 | Matheus Caetano | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> Execute as etapas 7 e 8 do docs/plano.md com as mesmas regras de autonomia, commit e push.
>
> Informações para a documentação:
> - Divisão real da dupla: Emanuel Filipy — [o que o Emanuel fez de verdade, ex.: definiu requisitos da
>   peixaria, conduziu a execução das etapas, testou os cenários]. Matheus Caetano — [o que o Matheus fez
>   de verdade, ex.: revisou o código, testou a demo, montou slides e vídeo]. Use isso no README e nos
>   campos "responsável" do docs/prompts.md. Não atribua tarefas além dessas.
> - Limite do hash: documente no README e em docs/alertas.md (ou arquivo do histórico) que o encadeamento
>   detecta alteração, remoção ou troca de linhas no meio do arquivo, mas não detecta truncamento do
>   final, apagar um arquivo inteiro nem recálculo de todos os hashes, por não haver chave secreta. Cite
>   como melhoria futura HMAC com chave e/ou guardar o último hash fora da máquina.
> - Na Etapa 8, use também a lista "Não testado" que você me passou e confirme que a seção de Limitações
>   do README está completa.

## Etapa 7 — Documentação | 02/12/2026 | Matheus Caetano | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 3 acima, com o texto da seção "Etapa 7" de [plano.md](plano.md).

**Resultado:** README.md completo, `mapa-syscalls.md`, `uso-de-ia.md`, `roteiro-video.md`, `slides.md` e o
limite do hash em `alertas.md`.

**Verificação automática:**

- Linhas de `mapa-syscalls.md` geradas por busca no código, não à mão.
- A divisão da dupla veio no prompt como modelo entre colchetes, com exemplos, sem as tarefas reais.
  Para não inventar autoria, README e campos "responsável" ficaram "(preencher pela dupla)".

**Revisão da dupla:** (preencher pela dupla)

## Etapa 8 — Auditoria final | 02/12/2026 | Matheus Caetano | ferramenta: Claude Code (Opus 5.5)

**Prompt:** Prompt 3 acima, com o texto da seção "Etapa 8" de [plano.md](plano.md).

**Resultado:** [auditoria.md](auditoria.md), correções no código e dois testes novos.

**Verificação automática:**

- Defeitos reproduzidos antes de corrigir: 18 registros ERRO em cerca de 4 s sem `alarm.exe`; aplicativo
  recusando iniciar (erro 32) com um log antigo aberto em outro programa.
- Depois das correções: 1 registro de `alarm.exe`; aplicativo iniciou com o log preso; monitorou com a pasta
  de histórico inválida; voltou a soar com causa nova após o silêncio.
- Handles: 67, 67 e 67 em 60 s com 10 conexões.
- `mingw32-make test`: 29 testes, 29 passaram, sem warnings. `demo\demo.bat` repetida: os mesmos estados,
  24 linhas íntegras.
- Firmware compilado para ESP32 (304305 bytes, 23%); avisos vistos no fim da saída: só na biblioteca OneWire.
- `mapa-syscalls.md` regenerado depois das correções.
- Clone novo do GitHub, seguindo o README: `build.bat` e `mingw32-make` sem warnings, 29 de 29
  testes nos dois, simulador + aplicativo e `--verify` OK, nenhum link quebrado no README. Feito nesta mesma
  máquina, com gcc e make já instalados; a instalação do MSYS2 do zero não foi repetida.

**Revisão da dupla:** (preencher pela dupla)

---

## Prompt 4 — Slides, relatório e divisão da dupla | 02/12/2026 | Emanuel Filipy (slides) e Matheus Caetano (relatório) | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> Emanuel Filipy: Ideia do projeto; programou utilizando ferrementas de IA as etapas 0 a 5; produziu os
> slides; publicou no git hub. Matheus Caetano: programou e rodou as etapas 6 a 8; Testou e Corrigiu erros;
> fez o relatório e o README.
>
> agora produza os slides de apresentação, mostre os trechos de codigo mais importantes, faça um slide
> dinamico e bem elaborado. produza o relatorio que irei transcrever para manuscrito depois. publique no
> git hub na pasta thermofish

**Resultado:** `apresentacao/slides.html` (19 slides interativos), `apresentacao/slides.pdf`,
`docs/relatorio.md` e divisão preenchida.

**Verificação automática:**

- Trechos de código extraídos dos arquivos de `src/` por script, com os números de linha reais.
- Slides renderizados no Edge: na 1ª versão o destaque de linhas usava sempre o primeiro código e dois
  trechos passavam da altura; corrigido, e a checagem de transbordamento ficou vazia.
- SHA-256 do slide conferido com os vetores oficiais ("abc" e vazio); adulteração apontada na linha certa.

**Revisão da dupla:** (preencher pela dupla)

---

## Prompt 5 — Roteiro do vídeo e slides resumidos | 02/12/2026 | Emanuel Filipy (slides) | ferramenta: Claude Code (Opus 5.5)

**Prompt:**

> a apresentação é em ate 5 minutos de video, preciso que monte um roteiro de apresentação que caiba nesse
> video. pensei na apresentação da ideia, mostrar os freezers e camara fria e o matheus apresentar a parte do
> codigo e funcionamento. depois quero que resuma os slides para caber neses tempo

**Resultado:** `docs/roteiro-video.md` refeito (4:50) e `apresentacao/slides-video.html` + PDF (9 slides).

**Verificação automática:**

- Falas contadas por script: 437 palavras em 290 s (cerca de 90 por minuto). Não foram cronometradas em voz alta.
- Demonstração ensaiada com `--speed 5`: energia caiu aos 6 s e voltou aos 30 s; a tecla V deu integridade OK.
- Slides renderizados no Edge, sem transbordamento.

**Revisão da dupla:** (preencher pela dupla)
