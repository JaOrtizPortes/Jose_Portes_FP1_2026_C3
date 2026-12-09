# Makefile - Atajos simples sobre gcc (Windows: usar mingw32-make).
#
#   make / make all     compila el ejecutable biblioteca(.exe)
#                       Windows: ventana GUI sin consola (-mwindows); no-Windows: terminal
#   make test           compila y ejecuta la suite de pruebas
#   make run            compila y abre la app con datos en data/biblioteca
#   make clean          borra artefactos
#
# En Windows se usa mingw32-make. En sistemas con make estandar, solo make.

CC       = gcc
CFLAGS   ?= -std=c11 -Wall -Wextra -Werror -Isrc -Itests

ifeq ($(OS),Windows_NT)
    EXE   = .exe
    RM    = del /q
    MAIN_SRC = src/gui/main_win.c src/gui/pintor.c
    GUI_FLAGS = -mwindows -luser32 -lgdi32 -lshell32 -lcomctl32
else
    EXE   =
    RM    = rm -f
    MAIN_SRC = src/main.c
    GUI_FLAGS =
endif

CORE_SRC = src/util/mem.c src/util/str.c src/util/vec.c src/util/fecha.c \
           src/core/entidades.c src/core/validacion.c src/core/biblioteca.c \
           src/persist/json.c src/persist/almacen.c

TUI_SRC  = src/tui/estilo.c src/tui/pantalla.c src/tui/term.c src/tui/teclas.c \
           src/tui/zonas.c src/tui/widgets.c src/tui/app.c src/tui/app_vista.c

TEST_SRC = tests/runner.c tests/test_main.c tests/test_fecha.c tests/test_json.c \
           tests/test_validacion.c tests/test_biblioteca.c tests/test_persistencia.c \
           tests/test_render.c tests/test_zonas.c

TARGET   = biblioteca$(EXE)
TESTS    = build_test$(EXE)
BUILD    = build

.PHONY: all test run clean

all: $(TARGET)

$(TARGET): $(MAIN_SRC) $(CORE_SRC) $(TUI_SRC)
	$(CC) $(CFLAGS) -o $@ $(MAIN_SRC) $(CORE_SRC) $(TUI_SRC) $(GUI_FLAGS)

test: $(CORE_SRC) $(TUI_SRC) $(TEST_SRC)
	$(CC) $(CFLAGS) -o $(TESTS) $(CORE_SRC) $(TUI_SRC) $(TEST_SRC)
	./$(TESTS)

run: $(TARGET)
	./$(TARGET) --data data/biblioteca

clean:
	-$(RM) $(TARGET) $(TESTS)
	-$(RM) build_app.o build_vista.o build_main.o
