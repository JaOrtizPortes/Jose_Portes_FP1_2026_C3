/*
 * test_validacion.c - Pruebas de core/validacion.
 * Texto requerido, correo, telefono, entero con rango, ISBN, matricula y
 * normalizacion. Los mensajes de error no se imprimen en espanol aqui; se
 * comprueba el retorno booleano.
 */
#include "runner.h"

#include "core/validacion.h"
#include "util/mem.h"

static void prueba_email(void)
{
    char err[128];

    SUITE("validacion: correo");
    CHECK(val_email("ana.pena@correo.edu.do", err, sizeof(err)));
    CHECK(val_email("a@b.co", err, sizeof(err)));
    CHECK(!val_email("sin-arroba.com", err, sizeof(err)));
    CHECK(!val_email("@dominio.com", err, sizeof(err)));
    CHECK(!val_email("usuario@", err, sizeof(err)));
    CHECK(!val_email("usuario@dominio", err, sizeof(err)));
    CHECK(!val_email("dos@arrobas@x.com", err, sizeof(err)));
    CHECK(!val_email("con espacio@x.com", err, sizeof(err)));
    CHECK(!val_email("", err, sizeof(err)));
}

static void prueba_telefono(void)
{
    char err[128];

    SUITE("validacion: telefono");
    CHECK(val_telefono("809-555-0101", err, sizeof(err)));
    CHECK(val_telefono("+1 (809) 555 0101", err, sizeof(err)));
    CHECK(!val_telefono("123", err, sizeof(err)));
    CHECK(!val_telefono("809-555-ABCD", err, sizeof(err)));
    CHECK(!val_telefono("", err, sizeof(err)));
    CHECK(!val_telefono("1234567890123456", err, sizeof(err)));
}

static void prueba_entero(void)
{
    int v = 0;
    char err[128];

    SUITE("validacion: entero");
    CHECK(val_entero("7", 1, 30, &v, err, sizeof(err)));
    CHECK_EQ(v, 7);
    CHECK(!val_entero("0", 1, 30, &v, err, sizeof(err)));
    CHECK(!val_entero("31", 1, 30, &v, err, sizeof(err)));
    CHECK(!val_entero("7a", 1, 30, &v, err, sizeof(err)));
    CHECK(!val_entero("", 1, 30, &v, err, sizeof(err)));
    CHECK(!val_entero("3.5", 1, 30, &v, err, sizeof(err)));
}

static void prueba_isbn(void)
{
    char err[128];
    char *n;

    SUITE("validacion: ISBN");
    CHECK(val_isbn("978-84-376-0494-7", err, sizeof(err)));
    CHECK(val_isbn("9788437604947", err, sizeof(err)));
    CHECK(val_isbn("84-376-0494-X", err, sizeof(err)));
    CHECK(!val_isbn("123", err, sizeof(err)));
    CHECK(!val_isbn("978-84-376-0494-A", err, sizeof(err)));
    CHECK(!val_isbn("", err, sizeof(err)));

    n = isbn_normalizar("978-84-376-0494-7");
    CHECK_STR(n, "9788437604947");
    mem_free(n);
    n = isbn_normalizar("84 376 0494 x");
    CHECK_STR(n, "843760494X");
    mem_free(n);
}

static void prueba_matricula(void)
{
    char err[128];

    SUITE("validacion: matricula");
    CHECK(val_matricula("2023-0451", err, sizeof(err)));
    CHECK(!val_matricula("12", err, sizeof(err)));
    CHECK(!val_matricula("2023 0451", err, sizeof(err)));
    CHECK(!val_matricula("", err, sizeof(err)));
}

static void prueba_requerido(void)
{
    char err[128];

    SUITE("validacion: requerido");
    CHECK(val_requerido("algo", "El titulo", err, sizeof(err)));
    CHECK(!val_requerido("", "El titulo", err, sizeof(err)));
    CHECK(strstr(err, "titulo") != NULL);
}

void test_validacion(void)
{
    prueba_email();
    prueba_telefono();
    prueba_entero();
    prueba_isbn();
    prueba_matricula();
    prueba_requerido();
}
