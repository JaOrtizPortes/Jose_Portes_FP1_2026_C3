/*
 * test_render.c - Pruebas de la interfaz sin abrir una terminal real.
 *
 * La TUI dibuja en un bufer de celdas (Pantalla). Eso permite comprobar en la
 * suite que cada seccion produce el texto esperado, que los colores clave se
 * aplican y que las teclas cambian el estado de la aplicacion, sin depender del
 * sistema operativo ni de una consola interactiva.
 *
 * Estrategia:
 *   - Se crea una aplicacion sobre una carpeta temporal con la semilla.
 *   - Se renderiza en 120x35 (tamano recomendado) y en 80x24 (compacto).
 *   - Se convierte cada fila de celdas en texto para buscar etiquetas.
 *   - Se simulan teclas con app_tecla y se vuelve a renderizar.
 */

#include "runner.h"

#include <stdlib.h>
#include <time.h>

#include "tui/app.h"
#include "tui/estilo.h"
#include "tui/pantalla.h"
#include "tui/term.h"
#include "util/mem.h"

static char base[600];

/* Archivos que la aplicacion puede crear en la carpeta temporal. */
static const char *archivos[] = {
    "libros.json", "libros.json.bak", "libros.json.tmp",
    "estudiantes.json", "estudiantes.json.bak", "estudiantes.json.tmp",
    "empleados.json", "empleados.json.bak", "empleados.json.tmp",
    "prestamos.json", "prestamos.json.bak", "prestamos.json.tmp",
    "config.json", "config.json.bak", "config.json.tmp"
};

/* Prepara una carpeta unica dentro de TEMP para no tocar datos del usuario. */
static void preparar_base(void)
{
    const char *tmp = getenv("TEMP");

    if (tmp == NULL) {
        tmp = ".";
    }
    snprintf(base, sizeof(base), "%s/bib_render_%ld", tmp, (long)time(NULL));
}

/* Borra los archivos que la aplicacion pudo haber escrito. */
static void limpiar(void)
{
    char ruta[800];
    size_t i;

    for (i = 0; i < sizeof(archivos) / sizeof(archivos[0]); i++) {
        snprintf(ruta, sizeof(ruta), "%s/%s", base, archivos[i]);
        remove(ruta);
    }
}

/*
 * Convierte una fila de celdas en una cadena plana. Las celdas vacias se
 * representan con un espacio para que las palabras conserven su separacion.
 */
static void fila_texto(const Pantalla *p, int y, char *buf, size_t n)
{
    int x;
    size_t k = 0;

    if (buf == NULL || n == 0) {
        return;
    }
    for (x = 0; x < p->w && k + 1 < n; x++) {
        const Celda *c = &p->c[y * p->w + x];
        buf[k++] = (c->ch[0] == '\0') ? ' ' : c->ch[0];
    }
    buf[k] = '\0';
}

/* 1 si el texto aparece en cualquier fila de la pantalla. */
static int contiene(const Pantalla *p, const char *aguja)
{
    char fila[2048];
    int y;

    for (y = 0; y < p->h; y++) {
        fila_texto(p, y, fila, sizeof(fila));
        if (strstr(fila, aguja) != NULL) {
            return 1;
        }
    }
    return 0;
}

/* 1 si alguna celda usa el color de fondo indicado. */
static int usa_fondo(const Pantalla *p, Color fondo)
{
    int i;
    int total = p->w * p->h;

    for (i = 0; i < total; i++) {
        if (p->c[i].bg == (unsigned char)fondo) {
            return 1;
        }
    }
    return 0;
}

/* Simula una tecla de control (flechas, Enter, F10...). */
static void pulsar(App *a, int codigo)
{
    Tecla t;

    t.codigo = codigo;
    t.ch = 0;
    t.texto[0] = '\0';
    app_tecla(a, t);
}

/* Simula la escritura de una cadena ASCII, caracter por caracter. */
static void teclear(App *a, const char *texto)
{
    size_t i;

    for (i = 0; texto[i] != '\0'; i++) {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = (unsigned char)texto[i];
        t.texto[0] = texto[i];
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
}

/* ------------------------------------------------------------------ */
/* Pruebas                                                             */
/* ------------------------------------------------------------------ */

static void prueba_inicio(App *a, Pantalla *p)
{
    SUITE("render: pantalla de inicio");

    app_ir(a, SEC_INICIO);
    app_render(a, p);

    CHECK(contiene(p, "Inicio"));
    CHECK(contiene(p, "Bienvenido a la biblioteca"));
    CHECK(contiene(p, "Libros"));
    CHECK(contiene(p, "Estudiantes"));
    CHECK(contiene(p, "Prestamos"));
    CHECK(contiene(p, "Reportes"));
    CHECK(contiene(p, "Ayuda"));
    CHECK(contiene(p, "10 titulos"));
    CHECK(contiene(p, "6 estudiantes"));
    CHECK(contiene(p, "Alt+2"));
    CHECK(usa_fondo(p, COL_FONDO));
    CHECK(usa_fondo(p, COL_SEL));
    CHECK_EQ(p->c[0].bg, COL_FONDO);
}

static void prueba_secciones(App *a, Pantalla *p)
{
    SUITE("render: todas las secciones");

    app_ir(a, SEC_LIBROS);
    app_render(a, p);
    CHECK(contiene(p, "TITULO"));
    CHECK(contiene(p, "Cien anos de soledad"));
    CHECK(contiene(p, "Ficha del libro"));
    CHECK(contiene(p, "Gabriel Garcia Marquez"));
    CHECK(contiene(p, "N Nuevo"));
    CHECK(contiene(p, "PRESTAMOS DEL LIBRO"));

    app_ir(a, SEC_ESTUDIANTES);
    app_render(a, p);
    CHECK(contiene(p, "MATRICULA"));
    CHECK(contiene(p, "Ana Maria Pena Jimenez"));
    CHECK(contiene(p, "Ficha del estudiante"));
    CHECK(contiene(p, "Ingenieria de Software"));

    app_ir(a, SEC_EMPLEADOS);
    app_render(a, p);
    CHECK(contiene(p, "CODIGO"));
    CHECK(contiene(p, "Rosa Elena Martinez Cruz"));
    CHECK(contiene(p, "Ficha del empleado"));
    CHECK(contiene(p, "Bibliotecaria"));

    app_ir(a, SEC_PRESTAMOS);
    app_render(a, p);
    CHECK(contiene(p, "Prestamos"));
    CHECK(contiene(p, "ESTUDIANTE"));
    CHECK(contiene(p, "Detalle del prestamo"));
    CHECK(contiene(p, "R Devolver"));

    app_ir(a, SEC_AYUDA);
    app_render(a, p);
    CHECK(contiene(p, "ATAJOS DE TECLADO"));
    CHECK(contiene(p, "REGLAS DE NEGOCIO"));
    CHECK(contiene(p, "PERSISTENCIA"));
    CHECK(contiene(p, "Maximo 3 prestamos activos por estudiante."));
}

static void prueba_reportes(App *a, Pantalla *p)
{
    int tab;

    SUITE("render: reportes");

    app_ir(a, SEC_REPORTES);
    for (tab = 0; tab < 5; tab++) {
        {
            Tecla t;
            t.codigo = T_CHAR;
            t.ch = '1' + tab;
            t.texto[0] = (char)('1' + tab);
            t.texto[1] = '\0';
            app_tecla(a, t);
        }
        app_render(a, p);
        CHECK(contiene(p, "Reportes"));
    }
    CHECK(contiene(p, "MULTA"));
    CHECK(contiene(p, "ESTADO"));

    /* Vuelve al resumen para comprobar sus metricas. */
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = '1';
        t.texto[0] = '1';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, p);
    CHECK(contiene(p, "RESUMEN GENERAL"));
    CHECK(contiene(p, "Prestamos activos: 3"));
    CHECK(contiene(p, "Multa pendiente"));
}

static void prueba_navegacion(App *a, Pantalla *p)
{
    SUITE("render: navegacion con teclado");

    app_ir(a, SEC_INICIO);
    pulsar(a, T_ALT(2));
    app_render(a, p);
    CHECK(contiene(p, "Ficha del libro"));
    CHECK(contiene(p, "Cien anos de soledad"));

    /* Baja una fila: el detalle debe mostrar el segundo libro. */
    pulsar(a, T_DOWN);
    app_render(a, p);
    CHECK(contiene(p, "Rayuela"));
    CHECK(contiene(p, "Julio Cortazar"));

    /* Alt+3 lleva a estudiantes. */
    pulsar(a, T_ALT(3));
    app_render(a, p);
    CHECK(contiene(p, "Ficha del estudiante"));

    /* Esc vuelve al inicio cuando no hay busqueda activa. */
    pulsar(a, T_ESC);
    app_render(a, p);
    CHECK(contiene(p, "Bienvenido a la biblioteca"));
}

static void prueba_busqueda(App *a, Pantalla *p)
{
    SUITE("render: busqueda en listas");

    app_ir(a, SEC_LIBROS);
    app_render(a, p);

    pulsar(a, T_CHAR);
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = '/';
        t.texto[0] = '/';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    teclear(a, "ray");
    app_render(a, p);

    CHECK(contiene(p, "Buscar: ray"));
    CHECK(contiene(p, "1 de 10"));
    CHECK(contiene(p, "Rayuela"));

    /* Esc cancela la busqueda y restaura la lista completa. */
    pulsar(a, T_ESC);
    app_render(a, p);
    CHECK(contiene(p, "10 libros"));
}

static void prueba_formulario(App *a, Pantalla *p)
{
    SUITE("render: formularios y modales");

    app_ir(a, SEC_LIBROS);
    app_render(a, p);

    /* N abre el formulario de alta. */
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 'n';
        t.texto[0] = 'n';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, p);
    CHECK(contiene(p, "Nuevo libro"));
    CHECK(contiene(p, "ISBN (opcional)"));
    CHECK(contiene(p, "Ejemplares"));
    CHECK(contiene(p, "Tab cambia de campo"));

    /* Esc cierra el formulario sin guardar. */
    pulsar(a, T_ESC);
    app_render(a, p);
    CHECK(!contiene(p, "Nuevo libro"));

    /* D abre la confirmacion de borrado. */
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 'd';
        t.texto[0] = 'd';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, p);
    CHECK(contiene(p, "Eliminar libro"));
    CHECK(contiene(p, "Se eliminara"));

    pulsar(a, T_ESC);
    app_render(a, p);
    CHECK(!contiene(p, "Eliminar libro"));
}

static void prueba_prestamos_teclas(App *a, Pantalla *p)
{
    SUITE("render: filtros de prestamos");

    app_ir(a, SEC_PRESTAMOS);
    app_render(a, p);
    CHECK(contiene(p, "3 activos"));

    /* F rota entre activos, todos y devueltos. */
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 'f';
        t.texto[0] = 'f';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, p);
    CHECK(contiene(p, "5 totales"));

    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 'f';
        t.texto[0] = 'f';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, p);
    CHECK(contiene(p, "2 devueltos"));

    /* Vuelve al filtro de activos. */
    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 'f';
        t.texto[0] = 'f';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
}

static void prueba_compacto(void)
{
    Pantalla pc;
    App *a;
    char dir[700];

    SUITE("render: modo compacto");

    snprintf(dir, sizeof(dir), "%s/compacto", base);
    pan_init(&pc, 80, 24);
    a = app_nueva(dir);

    app_render(a, &pc);
    CHECK(contiene(&pc, "MODO COMPACTO"));
    CHECK(contiene(&pc, "Inicio"));
    CHECK(contiene(&pc, "Libros"));

    app_ir(a, SEC_LIBROS);
    app_render(a, &pc);
    CHECK(contiene(&pc, "Cien anos de soledad"));
    CHECK(contiene(&pc, "10 libros"));

    app_free(a);
    pan_free(&pc);
}

static void prueba_ascii(void)
{
    Pantalla p;
    App *a;
    char dir[700];

    SUITE("render: modo ASCII sin color");

    snprintf(dir, sizeof(dir), "%s/ascii", base);
    estilo_config(1, 0);
    CHECK_EQ(estilo_ascii(), 1);
    CHECK_EQ(estilo_color(), 0);

    pan_init(&p, 120, 35);
    a = app_nueva(dir);
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);

    CHECK(contiene(&p, "Cien anos de soledad"));
    CHECK(contiene(&p, "+"));

    app_free(a);
    pan_free(&p);

    /* Restaura el estilo normal para no afectar a otras pruebas. */
    estilo_config(0, 1);
    CHECK_EQ(estilo_ascii(), 0);
    CHECK_EQ(estilo_color(), 1);
}

static void prueba_salida(void)
{
    Pantalla p;
    App *a;
    char dir[700];

    SUITE("render: confirmacion de salida");

    snprintf(dir, sizeof(dir), "%s/salida", base);
    pan_init(&p, 120, 35);
    a = app_nueva(dir);
    CHECK_EQ(app_salir(a), 0);

    /* F10 abre el modal; 's' confirma la salida. */
    pulsar(a, T_F10);
    app_render(a, &p);
    CHECK(contiene(&p, "Salir de la aplicacion"));
    CHECK_EQ(app_salir(a), 0);

    {
        Tecla t;
        t.codigo = T_CHAR;
        t.ch = 's';
        t.texto[0] = 's';
        t.texto[1] = '\0';
        app_tecla(a, t);
    }
    CHECK_EQ(app_salir(a), 1);

    app_free(a);
    pan_free(&p);
}

static void prueba_e2e(void);

void test_render(void)
{
    Pantalla p;
    App *a;
    char dir[700];

    preparar_base();
    snprintf(dir, sizeof(dir), "%s/principal", base);
    estilo_config(0, 1);
    pan_init(&p, 120, 35);
    a = app_nueva(dir);

    prueba_inicio(a, &p);
    prueba_secciones(a, &p);
    prueba_reportes(a, &p);
    prueba_navegacion(a, &p);
    prueba_busqueda(a, &p);
    prueba_formulario(a, &p);
    prueba_prestamos_teclas(a, &p);

    app_free(a);
    pan_free(&p);

    prueba_compacto();
    prueba_ascii();
    prueba_salida();
    prueba_e2e();
    limpiar();
}

/*
 * Prueba de extremo a extremo sobre una carpeta temporal:
 *   1. alta de un libro por teclado
 *   2. alta de un prestamo por teclado
 *   3. devolucion con confirmacion
 *   4. persistencia: cerrar y reabrir conserva todo en los archivos JSON
 */
static void prueba_e2e(void)
{
    Pantalla p;
    App *a;
    char dir[700];
    char ruta[800];
    FILE *f;
    char buf[65536];
    size_t leidos;

    SUITE("e2e: alta, prestamo, devolucion y persistencia");

    snprintf(dir, sizeof(dir), "%s/e2e", base);
    pan_init(&p, 120, 35);
    a = app_nueva(dir);

    /* --- 1. alta de libro por formulario --- */
    app_ir(a, SEC_LIBROS);
    pulsar(a, T_CHAR); /* limpia avisos */
    {
        Tecla t; t.codigo = T_CHAR; t.ch = 'n'; t.texto[0] = 'n'; t.texto[1] = '\0';
        app_tecla(a, t);
    }
    pulsar(a, T_TAB);            /* ISBN -> Titulo */
    teclear(a, "Libro E2E");
    pulsar(a, T_TAB);            /* Titulo -> Autor */
    teclear(a, "Autor E2E");
    pulsar(a, T_F5);             /* guardar */
    app_render(a, &p);
    CHECK(contiene(&p, "Libro E2E"));
    CHECK(contiene(&p, "Libro guardado"));

    /* --- 2. alta de prestamo por formulario --- */
    app_ir(a, SEC_PRESTAMOS);
    pulsar(a, T_CHAR);
    {
        Tecla t; t.codigo = T_CHAR; t.ch = 'n'; t.texto[0] = 'n'; t.texto[1] = '\0';
        app_tecla(a, t);
    }
    /* campo 0 Libro(ID): escribir LIB-0004 */
    teclear(a, "LIB-0004");
    pulsar(a, T_TAB);
    teclear(a, "EST-0001");
    /* campo 2 Empleado(ID): ya viene precargado con el primer empleado activo */
    pulsar(a, T_TAB);
    /* campo 3 Fecha: ya tiene hoy por defecto; se deja intacto */
    pulsar(a, T_F5);             /* guardar */
    app_render(a, &p);
    CHECK(contiene(&p, "Prestamo registrado"));

    /* --- 3. devolucion de ese prestamo --- */
    app_ir(a, SEC_PRESTAMOS);
    pulsar(a, T_END);            /* seleccionar el ultimo (el recien creado) */
    {
        Tecla t; t.codigo = T_CHAR; t.ch = 'r'; t.texto[0] = 'r'; t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, &p);
    CHECK(contiene(&p, "Registrar devolucion"));
    {
        Tecla t; t.codigo = T_CHAR; t.ch = 's'; t.texto[0] = 's'; t.texto[1] = '\0';
        app_tecla(a, t);
    }
    app_render(a, &p);
    CHECK(contiene(&p, "Devolucion registrada"));

    /* --- 4. persistencia: cerrar, reabrir y releer JSON --- */
    app_free(a);
    a = app_nueva(dir);
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);
    CHECK(contiene(&p, "Libro E2E"));
    app_free(a);
    pan_free(&p);

    /* El archivo JSON en disco contiene el libro nuevo. */
    snprintf(ruta, sizeof(ruta), "%s/libros.json", dir);
    f = fopen(ruta, "rb");
    CHECK(f != NULL);
    if (f != NULL) {
        leidos = fread(buf, 1, sizeof(buf) - 1, f);
        buf[leidos] = '\0';
        fclose(f);
        CHECK(strstr(buf, "Libro E2E") != NULL);
    }

    /* El prestamo quedo marcado como devuelto en disco. */
    snprintf(ruta, sizeof(ruta), "%s/prestamos.json", dir);
    f = fopen(ruta, "rb");
    CHECK(f != NULL);
    if (f != NULL) {
        leidos = fread(buf, 1, sizeof(buf) - 1, f);
        buf[leidos] = '\0';
        fclose(f);
        CHECK(strstr(buf, "\"devuelto\": true") != NULL);
    }
}
