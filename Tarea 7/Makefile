CC      = gcc
RC      = windres
CFLAGS  = -std=c99 -O2 -Wall -Wextra -mwindows -D_WIN32_WINNT=0x0A00 -Iinclude
LDFLAGS = "-specs=recursos/no-default-manifest.spec" -lcomctl32 -luxtheme -lgdi32 -luser32 -lkernel32 -lm

SRCS = src/main.c src/util.c src/cliente.c src/prestamo.c src/almacenamiento.c src/interfaz.c src/cJSON.c
OBJS = $(patsubst src/%.c,build/%.o,$(SRCS)) build/app.res
TARGET = GestorPrestamos.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/app.res: recursos/app.rc recursos/app.manifest | build
	cd recursos && $(RC) app.rc -O coff -o ..\build\app.res

build:
	if not exist build mkdir build

clean:
	if exist build\*.o del /Q build\*.o
	if exist build\app.res del /Q build\app.res
	if exist $(TARGET) del /Q $(TARGET)

.PHONY: all clean
