# Registro de prompts — ThermoFish

Registro de todos os prompts usados com IA no projeto, conforme exigido pela professora.
Formato de cada entrada: título, data, responsável, ferramenta, o prompt, o resultado
e o que a dupla revisou e corrigiu.

---

## Prompt 0 — Estrutura inicial, regras e build | 01/12/2026 | Matheus Caetano | ferramenta: Claude Code (Fable 5.2)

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
