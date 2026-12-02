# ThermoFish - Makefile para mingw32-make (MSYS2 UCRT64 / MinGW-w64).
# Uso: mingw32-make        -> compila todos os executaveis em build/
#      mingw32-make run    -> compila e executa o aplicativo
#      mingw32-make test   -> compila e executa os testes
#      mingw32-make clean  -> apaga build/

# Forca o cmd.exe para que mkdir/rmdir funcionem igual em qualquer terminal do Windows.
SHELL       := cmd.exe
.SHELLFLAGS := /c

CC     := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude -D_WIN32_WINNT=0x0A00

# Modulos com main() proprio ficam fora da parte comum.
PROGRAMAS := src/main.c src/alarm.c
COMUM     := $(patsubst %.c,build/obj/%.o,$(filter-out $(PROGRAMAS),$(wildcard src/*.c)))
EXES      := build/thermofish.exe build/sim.exe build/cliente_min.exe

# alarm.exe e testes.exe existem a partir das etapas 4 e 5.
ifneq ($(wildcard src/alarm.c),)
EXES += build/alarm.exe
endif
TESTES := $(patsubst %.c,build/obj/%.o,$(wildcard tests/test_*.c))

.PHONY: all run test clean

all: $(EXES)

build/thermofish.exe: build/obj/src/main.o $(COMUM)
	$(CC) $^ -o $@

build/alarm.exe: build/obj/src/alarm.o $(COMUM)
	$(CC) $^ -o $@

build/sim.exe: build/obj/sim/sim.o $(COMUM)
	$(CC) $^ -o $@

build/cliente_min.exe: build/obj/tests/cliente_min.o $(COMUM)
	$(CC) $^ -o $@

build/testes.exe: $(TESTES) $(COMUM)
	$(CC) $^ -o $@

build/obj/%.o: %.c
	@if not exist "$(subst /,\,$(@D))" mkdir "$(subst /,\,$(@D))"
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

run: all
	build\thermofish.exe --sim

test: all build/testes.exe
	build\testes.exe

clean:
	if exist build rmdir /s /q build

-include $(wildcard build/obj/*/*.d)
