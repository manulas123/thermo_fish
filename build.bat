@echo off
rem ThermoFish - build sem make (precisa apenas do gcc do MinGW-w64 no PATH).
rem Uso: build.bat          -> compila todos os executaveis em build\
rem      build.bat run      -> compila e executa o aplicativo
rem      build.bat test     -> compila e executa os testes
rem      build.bat clean    -> apaga build\
setlocal EnableDelayedExpansion
cd /d "%~dp0"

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
rem Modulos com main() proprio ficam fora da parte comum.
set "COMUM="
for %%f in (src\*.c) do if /i not "%%~nf"=="main" if /i not "%%~nf"=="alarm" set "COMUM=!COMUM! %%f"

if not exist build mkdir build

call :compilar thermofish src\main.c || exit /b 1
if exist src\alarm.c call :compilar alarm src\alarm.c || exit /b 1
call :compilar sim sim\sim.c || exit /b 1
call :compilar cliente_min tests\cliente_min.c || exit /b 1

if /i "%~1"=="run" (
    build\thermofish.exe --sim
    exit /b !errorlevel!
)
if /i "%~1"=="test" (
    set "TESTES="
    for %%f in (tests\test_*.c) do set "TESTES=!TESTES! %%f"
    call :compilar testes !TESTES! || exit /b 1
    build\testes.exe
    exit /b !errorlevel!
)
exit /b 0

:compilar
set "SAIDA=%~1"
set "FONTES="
:proximo
shift
if "%~1"=="" goto compila
set "FONTES=%FONTES% %~1"
goto proximo
:compila
gcc %CFLAGS% %FONTES% %COMUM% -o build\%SAIDA%.exe
if errorlevel 1 (
    echo ERRO: falha ao compilar %SAIDA%.
    exit /b 1
)
echo OK: build\%SAIDA%.exe
exit /b 0
