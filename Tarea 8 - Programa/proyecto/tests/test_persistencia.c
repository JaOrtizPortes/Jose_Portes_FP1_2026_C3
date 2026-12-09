/*
 * test_persistencia.c - Pruebas de persist/almacen.
 * Ida y vuelta contra una carpeta temporal, archivo ausente, JSON truncado,
 * respaldo .bak, esquema superior, prestamos huerfanos, primer arranque con
 * semilla, y round-trip de acentos y comillas. Siempre se limpian los archivos.
 */
#include "runner.h"

#include <stdlib.h>
#include <time.h>

#include "persist/almacen.h"
#include "util/mem.h"
#include "util/str.h"

static const char *archivos[] = {
    "libros.json", "libros.json.bak", "libros.json.tmp",
    "estudiantes.json", "estudiantes.json.bak", "estudiantes.json.tmp",
    "empleados.json", "empleados.json.bak", "empleados.json.tmp",
    "prestamos.json", "prestamos.json.bak", "prestamos.json.tmp",
    "config.json", "config.json.bak", "config.json.tmp"
};

static char base[512];

static void preparar_base(void)
{
    const char *tmp = getenv("TEMP");

    if (tmp == NULL) {
        tmp = ".";
    }
    snprintf(base, sizeof(base), "%s/bib_pruebas_%ld", tmp, (long)time(NULL));
}

static void unir(char *dst, size_t n, const char *dir, const char *nombre)
{
    snprintf(dst, n, "%s/%s", dir, nombre);
}

static void limpiar(const char *dir)
{
    char ruta[700];
    size_t i;

    for (i = 0; i < sizeof(archivos) / sizeof(archivos[0]); i++) {
        unir(ruta, sizeof(ruta), dir, archivos[i]);
        remove(ruta);
    }
}

static void escribir_texto(const char *dir, const char *nombre, const char *texto)
{
    char ruta[700];
    FILE *f;

    unir(ruta, sizeof(ruta), dir, nombre);
    f = fopen(ruta, "wb");
    if (f != NULL) {
        fputs(texto, f);
        fclose(f);
    }
}

static void sembrar_y_guardar(const char *dir)
{
    Biblioteca *b = bib_nueva();
    char err[300];

    almacen_semilla(b, fecha_hoy());
    CHECK_EQ(almacen_guardar(dir, b, err, sizeof(err)), 0);
    CHECK_EQ(almacen_guardar(dir, b, err, sizeof(err)), 0);
    bib_free(b);
}

static void prueba_ida_y_vuelta(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];
    int leidos;

    SUITE("persistencia: ida y vuelta");
    snprintf(dir, sizeof(dir), "%s/ida", base);
    limpiar(dir);
    sembrar_y_guardar(dir);

    leidos = almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(leidos, 5);
    CHECK_STR(aviso, "");
    CHECK_EQ(bib_n_libros(b), 10);
    CHECK_EQ(bib_n_estudiantes(b), 6);
    CHECK_EQ(bib_n_empleados(b), 3);
    CHECK_EQ(bib_n_prestamos(b), 5);
    CHECK_STR(bib_libro(b, 0)->titulo, "Cien anos de soledad");
    CHECK_EQ(bib_libro(b, 0)->disponibles, 1);
    CHECK_EQ(bib_est_por_id(b, "EST-0006")->activo, 0);
    CHECK_EQ(b->cfg.dias_prestamo, 7);
    CHECK_NEAR(b->cfg.multa_por_dia, 25.0, 0.01);
    CHECK_STR(b->cfg.moneda, "RD$");
    CHECK_EQ(bib_prestamo(b, 0)->devuelto, 0);
    CHECK_EQ(bib_prestamo(b, 1)->devuelto, 1);
    CHECK_NEAR(bib_prestamo(b, 3)->multa, 75.0, 0.01);
    CHECK_EQ(b->sig_libro, 11);

    bib_free(b);
    limpiar(dir);
}

static void prueba_respaldo(void)
{
    char dir[600];
    char ruta[700];
    FILE *f;

    SUITE("persistencia: respaldo .bak");
    snprintf(dir, sizeof(dir), "%s/bak", base);
    limpiar(dir);
    sembrar_y_guardar(dir);
    unir(ruta, sizeof(ruta), dir, "libros.json.bak");
    f = fopen(ruta, "rb");
    CHECK(f != NULL);
    if (f != NULL) {
        fclose(f);
    }
    limpiar(dir);
}

static void prueba_corrupto(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];
    int leidos;

    SUITE("persistencia: archivo corrupto usa respaldo");
    snprintf(dir, sizeof(dir), "%s/corrupto", base);
    limpiar(dir);
    sembrar_y_guardar(dir);
    escribir_texto(dir, "libros.json", "{ esto no es json valido");

    leidos = almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(leidos, 5);
    CHECK_EQ(bib_n_libros(b), 10);
    CHECK(strstr(aviso, "libros.json") != NULL);
    CHECK(strstr(aviso, "respaldo") != NULL);

    bib_free(b);
    limpiar(dir);
}

static void prueba_corrupto_sin_respaldo(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];

    SUITE("persistencia: corrupto sin respaldo");
    snprintf(dir, sizeof(dir), "%s/sinbak", base);
    limpiar(dir);
    sembrar_y_guardar(dir);
    escribir_texto(dir, "libros.json", "###");
    {
        char ruta[700];
        unir(ruta, sizeof(ruta), dir, "libros.json.bak");
        remove(ruta);
    }

    (void)almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(bib_n_libros(b), 0);
    CHECK(strstr(aviso, "sin respaldo") != NULL);

    bib_free(b);
    limpiar(dir);
}

static void prueba_esquema(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];
    int leidos;

    SUITE("persistencia: esquema no soportado");
    snprintf(dir, sizeof(dir), "%s/esquema", base);
    limpiar(dir);
    sembrar_y_guardar(dir);
    escribir_texto(dir, "libros.json", "{\"esquema\": 99, \"items\": []}");

    leidos = almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(leidos, 4);
    CHECK_EQ(bib_n_libros(b), 0);
    CHECK(strstr(aviso, "esquema 99") != NULL);

    bib_free(b);
    limpiar(dir);
}

static void prueba_huerfano(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];

    SUITE("persistencia: prestamo huerfano");
    snprintf(dir, sizeof(dir), "%s/huerfano", base);
    limpiar(dir);
    sembrar_y_guardar(dir);
    escribir_texto(dir, "prestamos.json",
                   "{\"esquema\": 1, \"items\": ["
                   "{\"id\": \"PRE-9000\", \"libro_id\": \"LIB-9999\", "
                   "\"estudiante_id\": \"EST-0001\", \"empleado_id\": \"EMP-0001\", "
                   "\"f_prestamo\": \"2026-01-01\", \"f_limite\": \"2026-01-08\", "
                   "\"devuelto\": false, \"multa\": 0, \"obs\": \"\"}]}");

    (void)almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(bib_n_prestamos(b), 0);
    CHECK(strstr(aviso, "huerfanos") != NULL);

    bib_free(b);
    limpiar(dir);
}

static void prueba_directorio_nuevo(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    char aviso[400];

    SUITE("persistencia: primer arranque");
    snprintf(dir, sizeof(dir), "%s/nuevo", base);
    limpiar(dir);
    (void)almacen_cargar(dir, b, aviso, sizeof(aviso));
    CHECK_EQ(bib_n_libros(b), 10);
    CHECK_EQ(bib_n_prestamos(b), 5);
    CHECK(strstr(aviso, "ejemplo") != NULL);

    bib_free(b);
    limpiar(dir);
}

static void prueba_acentos(void)
{
    char dir[600];
    Biblioteca *b = bib_nueva();
    Biblioteca *b2 = bib_nueva();
    char aviso[400];
    char err[300];
    Libro *l = libro_nuevo();

    SUITE("persistencia: acentos y comillas");
    snprintf(dir, sizeof(dir), "%s/acentos", base);
    limpiar(dir);
    almacen_semilla(b, fecha_hoy());
    mem_free(l->titulo);
    l->titulo = str_dup("Pe\xC3\xB1" "a y \xC3\xB1" "andu \"raro\"");
    mem_free(l->autor);
    l->autor = str_dup("Jos\xC3\xA9 N\xC3\xBA\xC3\xB1" "ez");
    mem_free(l->isbn);
    l->isbn = str_dup("9781234567897");
    l->ejemplares = 1;
    CHECK_EQ(bib_libro_guardar(b, l, NULL, err, sizeof(err)), 0);
    libro_free(l);

    CHECK_EQ(almacen_guardar(dir, b, err, sizeof(err)), 0);
    (void)almacen_cargar(dir, b2, aviso, sizeof(aviso));
    CHECK_EQ(bib_n_libros(b2), 11);
    CHECK_STR(bib_libro(b2, 10)->titulo, "Pe\xC3\xB1" "a y \xC3\xB1" "andu \"raro\"");
    CHECK_STR(bib_libro(b2, 10)->autor, "Jos\xC3\xA9 N\xC3\xBA\xC3\xB1" "ez");

    bib_free(b);
    bib_free(b2);
    limpiar(dir);
}

void test_persistencia(void)
{
    preparar_base();
    prueba_ida_y_vuelta();
    prueba_respaldo();
    prueba_corrupto();
    prueba_corrupto_sin_respaldo();
    prueba_esquema();
    prueba_huerfano();
    prueba_directorio_nuevo();
    prueba_acentos();
}
