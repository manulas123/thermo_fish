@echo off
rem ThermoFish - demonstracao automatica (menos de 2 minutos).
rem Abre o simulador e o aplicativo em janelas separadas, um cenario por vez.
setlocal
cd /d "%~dp0.."
if not exist build\thermofish.exe (
    echo Compile antes: build.bat ou mingw32-make
    exit /b 1
)
echo === DEMO THERMOFISH ===  faixa -24 a -18 C, tempo 10x, tolerancia 10 s
echo.

call :cena normal 10 "1/5 NORMAL: temperatura oscila dentro da faixa. Nenhum alarme."
call :cena porta-aberta 17 "2/5 PORTA ABERTA: sobe e vira ATENCAO, mas volta antes da tolerancia. NAO alarma."
call :cena falha-compressor 20 "3/5 FALHA DO COMPRESSOR: sobe sem parar. ATENCAO e, apos 10 s, ALARME com som."
call :cena queda-energia 18 "4/5 QUEDA DE ENERGIA: alarme IMEDIATO aos 3 s; a energia volta aos 15 s."
call :cena queda-total 15 "5/5 QUEDA TOTAL: o dispositivo se cala; apos 5 s, SEM_SINAL e alarme."

echo.
build\thermofish.exe --history --logs logs\demo
build\thermofish.exe --verify --logs logs\demo
exit /b %errorlevel%

rem :cena <cenario> <segundos> <mensagem> - os dois programas encerram sozinhos por --duracao
:cena
echo %~3
if not exist logs mkdir logs
set /a TEMPO_SIM=%2+1
start "ThermoFish SIM" /min build\sim.exe --scenario %1 --speed 10 --duracao %TEMPO_SIM%
start "ThermoFish" /wait build\thermofish.exe --sim --tolerancia 10 --duracao %2 --logs logs\demo
rem espera o simulador fechar (ping = pausa que funciona ate sem teclado)
ping -n 3 127.0.0.1 >nul
exit /b 0
