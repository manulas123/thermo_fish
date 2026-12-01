@echo off
rem ThermoFish - build sem make (precisa apenas do gcc do MinGW-w64 no PATH).
rem Uso: build.bat          -> compila build\thermofish.exe
rem      build.bat run      -> compila e executa
rem      build.bat clean    -> apaga build\
setlocal EnableDelayedExpansion

if /i "%~1"=="clean" (
    if exist build rmdir /s /q build
    echo build\ removido.
    exit /b 0
)

where gcc >nul 2>nul
if errorlevel 1 (
    echo ERRO: gcc nao encontrado no PATH. Instale o MSYS2 e adicione C:\msys64\ucrt64\bin ao PATH.
    exit /b 1
)

set "CFLAGS=-std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude -D_WIN32_WINNT=0x0A00"
set "SRCS="
for %%f in (src\*.c) do set "SRCS=!SRCS! %%f"

if not exist build mkdir build

gcc %CFLAGS% %SRCS% -o build\thermofish.exe
if errorlevel 1 (
    echo ERRO: falha na compilacao.
    exit /b 1
)
echo OK: build\thermofish.exe gerado.

if /i "%~1"=="run" build\thermofish.exe
exit /b %errorlevel%
