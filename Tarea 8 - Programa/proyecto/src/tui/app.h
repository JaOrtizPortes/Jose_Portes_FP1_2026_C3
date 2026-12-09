/*
 * app.h - Estado y ciclo de vida de la aplicacion de biblioteca.
 *
 * La interfaz completa vive detras de esta estructura opaca. El host (terminal
 * `main.c` o ventana GUI `gui/main_win.c`) solo necesita crear la aplicacion,
 * pedirle que se dibuje en una Pantalla, enviarle teclas (`app_tecla`) y clics
 * (`app_clic`), y liberarla. Esa separacion permite probar pantallas completas
 * sin abrir un terminal ni una ventana: las pruebas crean una Pantalla, llaman a
 * app_render y revisan celdas, colores y zonas clicables.
 */

#ifndef TUI_APP_H
#define TUI_APP_H

#include "tui/pantalla.h"
#include "tui/term.h"

/* Secciones de primer nivel. El orden coincide con Alt+1..Alt+7. */
typedef enum {
    SEC_INICIO = 0,
    SEC_LIBROS,
    SEC_ESTUDIANTES,
    SEC_EMPLEADOS,
    SEC_PRESTAMOS,
    SEC_REPORTES,
    SEC_AYUDA,
    SEC_N
} Seccion;

typedef struct App App;

/*
 * Crea la aplicacion y carga los datos del directorio indicado. Si el
 * directorio no existe o esta vacio, genera el conjunto de ejemplo y lo guarda.
 * Los modos --ascii y --no-color se configuran aparte con estilo_config().
 */
App *app_nueva(const char *dir);

/* Libera la aplicacion, guarda si hace falta y libera todas las entidades. */
void app_free(App *a);

/* Dibuja la pantalla actual en el bufer recibido. */
void app_render(App *a, Pantalla *p);

/* Procesa una tecla: navegacion, formularios, busqueda o confirmaciones. */
void app_tecla(App *a, Tecla t);

/*
 * Procesa un clic de raton en coordenadas de celda (x,y). Usa las zonas
 * registradas en el ultimo app_render. `doble` indica doble clic. No duplica
 * reglas: reutiliza app_tecla/app_ir/acciones existentes.
 */
void app_clic(App *a, int x, int y, int doble);

/* 1 cuando el operador confirmo la salida. */
int app_salir(const App *a);

/* Cambia de seccion (util para pruebas y para Alt+1..Alt+7). */
void app_ir(App *a, Seccion s);

#endif
