# ThermoFish 🐟❄️

Monitor de temperatura de freezers e câmaras frias para a peixaria **Atacarejo do Peixe**.

> Trabalho de **Sistemas Operacionais — AED2: Programação com Chamadas de Sistema**
> Dupla: **Emanuel Filipy** e **Matheus Caetano** · Entrega: **03/12/2026**
> Repositório: <https://github.com/manulas123/thermo_fish>

## O que o sistema faz

- Lê a temperatura de um Arduino/ESP32 ligado por **USB Serial**.
- Mostra a temperatura atual; a faixa ideal é **-24 °C a -18 °C**.
- Dispara **alarme** se a temperatura sair da faixa ou se houver **queda de energia**.
- Guarda o **histórico dos últimos 4 dias**.

O hardware é **simulado** (`sim/`), pois não temos a placa; o **firmware real** fica em `firmware/`.
Todo o acesso ao SO é feito diretamente pela **Win32 API** (as chamadas de sistema do Windows).

## Requisitos

- Windows 10/11
- gcc do **MinGW-w64 via MSYS2 (UCRT64)** e `mingw32-make`:

  ```
  pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make
  ```

  com `C:\msys64\ucrt64\bin` no `PATH`. Confira com `gcc --version`.

## Compilar e executar

Com make:

```
mingw32-make          # compila build\thermofish.exe
mingw32-make run      # compila e executa
mingw32-make clean    # apaga build\
```

Sem make:

```
build.bat             # compila build\thermofish.exe
build.bat run         # compila e executa
build.bat clean       # apaga build\
```

## Estrutura

```
src/        código-fonte C          include/   headers dos módulos
firmware/   firmware Arduino/ESP32  sim/       simulador do dispositivo
tests/      testes                  docs/      documentação e prompts
demo/       material de demonstração
logs/       logs/histórico gerados em execução (fora do git)
```

## Uso de IA

O uso de IA foi permitido pela professora com a condição de mostrar os artefatos.
Cada prompt usado, seu resultado e o que a dupla revisou estão em [docs/prompts.md](docs/prompts.md).
