# CLAUDE.md — ThermoFish

Instruções permanentes para o assistente (Claude Code) neste repositório.

## Contexto do projeto

- **Disciplina:** Sistemas Operacionais — AED2: Programação com Chamadas de Sistema.
- **Dupla:** Emanuel Filipy e Matheus Caetano. **Entrega:** 03/12/2026.
- **Repositório:** https://github.com/manulas123/thermo_fish (branch `main`, remote `origin`).
- **Uso de IA:** permitido pela professora desde que os artefatos sejam mostrados →
  todo prompt é registrado em `docs/prompts.md`.
- **Produto:** sistema de segurança que monitora a temperatura de freezers e câmaras frias
  da peixaria *Atacarejo do Peixe*.
  - Faixa ideal: **-24 °C a -18 °C**.
  - Mostra a temperatura atual; dispara alarme se sair da faixa ou se houver queda de energia.
  - Guarda o histórico dos **últimos 4 dias**. O histórico de 4 dias com **hash SHA-256 encadeado
    É requisito** (Etapa 5 de `docs/plano.md`).
  - Dispositivo: Arduino/ESP32 ligado por **USB Serial**. O hardware é **simulado** (não temos
    a placa), mas o firmware real também é entregue em `firmware/`.

## Ambiente e compilação

- Linguagem **C11** (`-std=c11`), alvo **Windows**.
- Compilador **gcc do MinGW-w64 / MSYS2 (UCRT64)**. Antes de compilar, confira `gcc --version`.
  Se faltar, instalar o MSYS2 (https://www.msys2.org), abrir o terminal *MSYS2 UCRT64* e rodar:
  `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make`,
  depois colocar `C:\msys64\ucrt64\bin` no `PATH`.
- Dois caminhos de build, sempre mantidos equivalentes:
  - `mingw32-make` (usa o `Makefile`);
  - `build.bat` (só precisa do `gcc` no `PATH`).
- Compilar sem nenhum warning: `-Wall -Wextra -Wpedantic -Werror`.

## Regras de código

1. **Win32 API diretamente** — são as chamadas de sistema do Windows. Usar:
   - Dispositivo serial: `CreateFile`, `ReadFile`, `WriteFile`, `SetCommState`, `SetCommTimeouts`.
   - Concorrência/sincronização: `CreateThread`, `CreateEvent`, `WaitForMultipleObjects`.
   - Processos e IPC: `CreateProcess`, `CreatePipe`, `CreateFileMapping` / `MapViewOfFile`.
   - Sinais/encerramento: `SetConsoleCtrlHandler`.
   - Arquivos/log: `CreateFile`, `WriteFile`, `FlushFileBuffers`, `FindFirstFile` / `DeleteFile`.
   - Tempo: `GetSystemTime`.
2. **Nada de `fopen`/stdio** para dispositivo ou log. `printf` só na camada de interface (console).
3. **Comentários em português** dizendo **qual** chamada de sistema é usada e **por quê**.
4. **Todo erro tratado:** checar o retorno de cada chamada, obter `GetLastError()` e mostrar
   mensagem legível (via `FormatMessage`), nunca ignorar falha silenciosamente.
5. **Sem dependências externas** (só Win32 + libc do MinGW). **Sem código morto.**
6. **Organização:** módulos em `src/`, headers correspondentes em `include/`.

## Estrutura de pastas

| Pasta       | Conteúdo                                                     |
|-------------|--------------------------------------------------------------|
| `src/`      | Código-fonte C do programa de monitoramento                  |
| `include/`  | Headers dos módulos de `src/`                                |
| `firmware/` | Firmware real do Arduino/ESP32                               |
| `sim/`      | Simulador do dispositivo (substitui a placa)                 |
| `tests/`    | Testes                                                       |
| `docs/`     | Documentação e registro de prompts (`docs/prompts.md`)       |
| `demo/`     | Roteiros/material de demonstração                            |
| `logs/`     | Logs e histórico gerados em execução (ignorados pelo git)    |
| `build/`    | Saída da compilação (ignorada pelo git)                      |

## Registro de prompts

A cada prompt, acrescentar uma entrada em `docs/prompts.md` no formato:

```
## Prompt N — título | data | responsável | ferramenta: Claude Code (<modelo realmente usado>)
**Prompt:** ...
**Resultado:** ...
**O que revisamos e corrigimos:** ...
```

Fazer **só o que o prompt pede** — não criar arquivos ou funcionalidades além do solicitado.
