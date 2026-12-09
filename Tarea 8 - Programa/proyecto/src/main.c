/*
 * main.c - Punto de entrada del sistema de biblioteca.
 *
 * Su unica responsabilidad es conectar tres piezas que ya estan probadas por
 * separado:
 *
 *   1. La terminal (term_*): teclado en modo crudo y presentacion de fotogramas.
 *   2. La pantalla (pan_*): bufer de celdas con color, independiente del sistema.
 *   3. La aplicacion (app_*): estado, reglas de negocio y dibujo de la interfaz.
 *
 * El bucle principal sigue el ciclo clasico de una TUI:
 *
 *   dibujar -> presentar -> esperar tecla -> procesar tecla -> repetir
 *
 * Opciones de linea de comandos:
 *   --data DIR    carpeta donde viven los cinco archivos JSON
 *   --ascii       usa + - | en lugar de marcos y simbolos Unicode
 *   --no-color    desactiva los colores ANSI (util en consolas antiguas)
 *   --help        muestra esta ayuda y termina
 */

#include <stdio.h>
#include <string.h>

#include "core/biblioteca.h"
#include "tui/app.h"
#include "tui/estilo.h"
#include "tui/pantalla.h"
#include "tui/term.h"

/* Tamano de respaldo cuando la terminal no informa sus dimensiones. */
#define ANCHO_MIN 60
#define ALTO_MIN 20
#define ANCHO_DEF 120
#define ALTO_DEF 35

/* Imprime la ayuda de uso en la salida estandar. */
static void mostrar_ayuda(const char *programa)
{
    printf("Uso: %s [opciones]\n\n", programa);
    printf("Opciones:\n");
    printf("  --data DIR   carpeta de datos JSON (por defecto data/biblioteca)\n");
    printf("  --ascii      marcos ASCII en lugar de Unicode\n");
    printf("  --no-color   sin colores ANSI\n");
    printf("  --help       muestra esta ayuda\n\n");
    printf("Teclas: Alt+1..7 secciones, flechas mover, Enter abrir,\n");
    printf("        N/E/D nuevo/editar/eliminar, P/R prestar/devolver,\n");
    printf("        / buscar, F5 guardar, F1 ayuda, F10 salir.\n");
}

/*
 * Reajusta el bufer de pantalla al tamano actual de la terminal.
 * Se llama al arrancar y cada vez que llega una tecla T_RESIZE.
 */
static void ajustar_pantalla(Pantalla *p)
{
    int w = ANCHO_DEF;
    int h = ALTO_DEF;

    term_tamano(&w, &h);
    if (w < ANCHO_MIN) {
        w = ANCHO_MIN;
    }
    if (h < ALTO_MIN) {
        h = ALTO_MIN;
    }
    pan_free(p);
    pan_init(p, w, h);
}

int main(int argc, char **argv)
{
    const char *dir = "data/biblioteca";
    int ascii = 0;
    int color = 1;
    int i;
    App *app;
    Pantalla pantalla;
    int ejecutando = 1;

    /* --- Lectura de argumentos --- */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            mostrar_ayuda(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "--ascii") == 0) {
            ascii = 1;
        } else if (strcmp(argv[i], "--no-color") == 0) {
            color = 0;
        } else if (strcmp(argv[i], "--data") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el directorio despues de --data\n");
                return 2;
            }
            dir = argv[++i];
        } else {
            fprintf(stderr, "Opcion desconocida: %s\n", argv[i]);
            mostrar_ayuda(argv[0]);
            return 2;
        }
    }

    /* El estilo global debe configurarse antes de dibujar la primera celda. */
    estilo_config(ascii, color);
    estilo_redondo_set(0); /* terminal fallback: no GDI RoundRect */

    /*
     * Si la terminal no se puede poner en modo crudo (por ejemplo, cuando la
     * salida esta redirigida a un archivo), se avisa y se termina sin dejar la
     * consola en un estado inconsistente.
     */
    if (term_iniciar() != 0) {
        fprintf(stderr,
                "No se pudo iniciar la terminal interactiva.\n"
                "Ejecute el programa directamente en una consola.\n");
        return 1;
    }

    pan_init(&pantalla, ANCHO_DEF, ALTO_DEF);
    ajustar_pantalla(&pantalla);

    app = app_nueva(dir);

    while (ejecutando) {
        Tecla tecla;

        app_render(app, &pantalla);
        term_presentar(&pantalla);

        tecla.codigo = T_NINGUNA;
        tecla.ch = 0;
        tecla.texto[0] = '\0';

        if (!term_leer(&tecla)) {
            continue;
        }
        if (tecla.codigo == T_RESIZE) {
            ajustar_pantalla(&pantalla);
            continue;
        }
        app_tecla(app, tecla);
        if (app_salir(app)) {
            ejecutando = 0;
        }
    }

    /* Cierre ordenado: primero los datos, luego la pantalla y la terminal. */
    pan_free(&pantalla);
    app_free(app);
    term_restaurar();
    term_limpiar();
    return 0;
}
