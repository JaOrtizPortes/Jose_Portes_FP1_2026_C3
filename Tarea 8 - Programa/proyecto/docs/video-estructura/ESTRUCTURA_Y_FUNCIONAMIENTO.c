/*
 * ESTRUCTURA_Y_FUNCIONAMIENTO.c
 *
 * Copia SIMPLE para leer y exponer. No es otra app.
 * La app real completa vive en src/ del proyecto (../../src desde aqui).
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

/* =====================================================================
 * 1. ESTRUCTURA EN SIMPLE (una sola explicacion, pocos nombres)
 * =====================================================================
 *
 * Capas faciles:
 *
 *   1. memoria/fechas/texto       -> src/util/
 *      mem_alloc/mem_free, Vec, Fecha (dia juliano), UTF-8.
 *
 *   2. datos de la biblioteca     -> src/core/
 *      Biblioteca + Libro + Estudiante + Empleado + Prestamo + Config.
 *      Reglas: prestar, devolver, stock, multa, validar, ids LIB/EST/EMP/PRE-####.
 *
 *   3. guardar en disco           -> src/persist/
 *      5 JSON de texto: libros, estudiantes, empleados, prestamos, config.
 *      Guardado seguro: .tmp + .bak + luego archivo final; recuperar .bak.
 *
 *   4. pantalla comun             -> src/tui/
 *      Pantalla + Celda; app_render; app_tecla; app_clic; widgets; paleta pastel.
 *      Barra de aplicacion DIBUJADA por nosotros arriba; sin menu nativo.
 *      Esquinas redondeadas reales en GDI: array Deco + RoundRect.
 *
 *   5. ventana Windows            -> src/gui/   (solo Windows)
 *      WinMain + WndProc + GDI. Sin CMD/PowerShell. Sin barra de menu superior.
 *
 * App = todo el estado actual: seccion, seleccion, formulario, modal, busqueda...
 */

/* ------------------------- Tipos simples --------------------------- */

typedef struct { int anio, mes, dia; } FechaSimple;

typedef struct { char ch[5]; unsigned char fg, bg, attr; } CeldaSimple;
typedef struct { int x, y, ancho, alto, radio, tipo, fondo, borde; } DecoSimple;
typedef struct {
    int ancho, alto;
    CeldaSimple *celdas;
    DecoSimple decos[256]; /* rectangulos redondeados, sin malloc */
    int n_decos;
} PantallaSimple;

typedef struct {
    int x, y, ancho, alto;   /* rectangulo en celdas */
    int tipo;                /* que es: pestania, fila, boton, campo, modal... */
    int dato;                /* numero asociado: seccion, fila, indice... */
} ZonaClicable;

typedef struct App App;      /* estado completo; se crea con app_nueva */

/* ------------------------- API simple ------------------------------ */

App *app_nueva(const char *carpeta_datos);  /* cargar/crear datos */
void app_free(App *app);                    /* guardar + liberar memoria */
void app_render(App *app, PantallaSimple *p);/* dibujar + guardar zonas clicables */
void app_tecla(App *app, int tecla);        /* teclado -> accion */
void app_clic(App *app, int x, int y, int doble); /* mouse -> accion */
int app_guardar(App *app);                  /* guardar 5 JSON */
int app_salir(const App *app);              /* ya confirmo cerrar */

/* =====================================================================
 * 2. FUNCIONAMIENTO SIMPLE (orden de explicacion para exposicion)
 * ===================================================================== */

/* --- PASO 1: entrar sin consola -----------------------------------
 * `WinMain`, no `main`. Se compila sin consola. No se abre CMD/PowerShell.
 * Se leen opciones: --data, --ascii, --no-color, --help.
 * Se registra una ventana real de Windows y se entra en el bucle de mensajes.
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    MSG msg;
    HWND ventana;

    (void)hPrevInstance;
    (void)lpCmdLine;

    /* Registrar clase + CreateWindowExW... omitido para simplificar. */
    ventana = NULL; /* en el codigo real se crea la ventana aqui */

    ShowWindow(ventana, nCmdShow);
    UpdateWindow(ventana);

    /* Bucle simple: recibir eventos, procesarlos, volver a dibujar. */
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

/* --- PASO 2: recibir eventos de la ventana ------------------------
 * `WndProc` recibe teclado, mouse, pintado, tamano y cierre.
 * No hay barra de menu superior. Hay barra PROPIA dibujada dentro.
 * Los controles reales de Windows funcionan.
 */
LRESULT CALLBACK WndProcSimple(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {

    case WM_CREATE:
        /* crear app; cargar JSON; iniciar dibujo; NO crear menu. */
        return 0;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        /* tecla -> app_tecla(app, ...); luego app_render + repintar. */
        return 0;

    case WM_CHAR:
        /* letras/acentos escritos -> app_tecla(T_CHAR...); luego repintar. */
        return 0;

    case WM_LBUTTONDOWN:
        /* click -> convertir pixels a celda x/y -> app_clic(app,x,y,0). */
        return 0;

    case WM_LBUTTONDBLCLK:
        /* doble click -> app_clic(app,x,y,1); doble click suele editar. */
        return 0;

    case WM_SIZE:
        /* redimensionar/maximizar/restaurar -> recalcular Pantalla -> app_render. */
        return 0;

    case WM_PAINT:
        /* GDI 3 pasadas: fondo celdas; RoundRect esquinas; texto; doble buffer. */
        return 0;

    case WM_CLOSE:
        /* X -> preguntar "Salir?" -> guardar -> cerrar. NO cerrar directo. */
        return 0;

    case WM_DESTROY:
        /* app_free + liberar Pantalla + PostQuitMessage(0). */
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* --- PASO 3: dibujar todo -----------------------------------------
 * `app_render` dibuja en una Pantalla comun. NO pinta directo en Windows.
 * Primero se llenan celdas; despues se pintan en la ventana con GDI.
 */
void app_render_simple(App *app, PantallaSimple *p)
{
    (void)app; (void)p;

    /* 1. limpiar fondo pastel; reset n_decos. */
    /* 2. barra de titulo real de Windows (fuera); NO menu nativo. */
    /* 3. barra PROPIA dentro:
          fila 0 titulo + chips; fila 1 pestanas; fila 2 acciones;
          Buscar/Guardar/Ayuda/Salir + Nuevo/Editar/Borrar/Prestar/...; separador. */
    /* 4. dibujar seccion actual:
          Inicio, Libros, Estudiantes, Empleados, Prestamos, Reportes, Ayuda.
          Lista + ficha; botones; buscador; modal si hay. */
    /* 5. registrar zonas: pestania, tarjeta, fila, boton, accion, campo, modal. */
    /* 6. registrar DecoSimple redondeado para burbujas. */
    /* 7. pie: aviso + "guardado HH:MM". */
    /* 8. sin menu nativo; contenido empieza una fila mas abajo. */
}

/* --- PASO 4: hacer algo por teclado ------------------------------- */
void app_tecla_simple(App *app, int tecla)
{
    (void)app; (void)tecla;

    /* limpiar aviso;
       si hay modal -> cancelar/confirmar;
       F10/Ctrl+C -> preguntar salir;
       F1 ayuda; F5 guardar; Alt+1..7 seccion;
       flechas mover; Tab cambiar; Enter abrir/guardar; Esc cancelar;
       N nuevo; E editar; D eliminar; P prestar; R devolver; F filtro; / buscar;
       luego reglas de app + app_guardar. */
}

/* --- PASO 5: hacer algo por mouse --------------------------------- */
void app_clic_simple(App *app, int x, int y, int doble)
{
    (void)app; (void)x; (void)y; (void)doble;

    /* buscar zona clicable en x,y (la ultima dibujada gana);
       sin zona no cambia nada;
       pestania/tarjeta -> cambiar seccion;
       barra propia `accion` -> misma accion que tecla: Buscar/F5/F1/F10/n/e/d/p/r/f;
       fila -> seleccionar; doble -> editar;
       boton -> misma accion que tecla equivalente;
       campo -> poner foco; Guardar -> guardar; Cancelar -> cancelar;
       modal -> Cancelar/confirmar;
       NO clic a traves del modal. */
}

/* --- PASO 6: guardar y cerrar ------------------------------------- */
int app_guardar_simple(App *app)
{
    (void)app;

    /* Escribir 5 JSON en carpeta data/biblioteca (o --data).
       Formato simple texto UTF-8; esquema:1.
       Guardado atomico .tmp + .bak; no perder datos.
       Guardar automatico + F5 + antes de salir. */
    return 0;
}

void app_free_simple(App *app)
{
    /* guardar si no se confirmo salir; liberar todo; mem_vivas()==0. */
    (void)app;
}

/* =====================================================================
 * 3. FRASE PARA EXPONER (facil)
 * =====================================================================
 *
 * La app abre una ventana sola, dibuja pantallas pastel con un bufer simple,
 * el usuario usa teclado o mouse, todo llama a acciones comunes, los datos se
 * validan, se cambian en memoria y se guardan en JSON de forma segura; cerrar
 * pide confirmacion y guarda. Sin CMD/PowerShell, sin barra de menu superior;
 * hay barra propia dibujada + esquinas redondeadas “bubbly” + teclado/mouse.
 */
