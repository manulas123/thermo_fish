# ThermoFish — Makefile para mingw32-make (MSYS2 UCRT64 / MinGW-w64).
# Uso: mingw32-make        -> compila build/thermofish.exe
#      mingw32-make run    -> compila e executa
#      mingw32-make clean  -> apaga build/

# Força o cmd.exe para que mkdir/rmdir funcionem igual em qualquer terminal do Windows.
SHELL       := cmd.exe
.SHELLFLAGS := /c

CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude -D_WIN32_WINNT=0x0A00
LDFLAGS :=

SRC_DIR := src
OBJ_DIR := build/obj
BIN     := build/thermofish.exe

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all run clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR):
	if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"

run: $(BIN)
	"$(subst /,\,$(BIN))"

clean:
	if exist build rmdir /s /q build

-include $(OBJS:.o=.d)
