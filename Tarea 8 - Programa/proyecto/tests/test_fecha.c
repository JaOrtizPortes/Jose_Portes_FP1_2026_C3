/*
 * test_fecha.c - Pruebas de util/fecha.
 * Cubren fechas invalidas, bisiestos, fin de mes, cambio de ano, aritmetica,
 * diferencias, formato, nombre del dia y "hoy". Cada CHECK debe poder fallar.
 */
#include "runner.h"

#include "util/fecha.h"

static void prueba_parse(void)
{
    Fecha f;

    SUITE("fecha: interpretacion");
    CHECK(fecha_parse("2026-11-29", &f));
    CHECK_EQ(f.a, 2026);
    CHECK_EQ(f.m, 11);
    CHECK_EQ(f.d, 29);
    CHECK(!fecha_parse("2026-13-01", &f));
    CHECK(!fecha_parse("2026-02-30", &f));
    CHECK(!fecha_parse("2026-1-1", &f));
    CHECK(!fecha_parse("29/11/2026", &f));
    CHECK(!fecha_parse("", &f));
    CHECK(!fecha_parse("2026-11-32", &f));
    CHECK(fecha_parse("2024-02-29", &f));
    CHECK(!fecha_parse("2025-02-29", &f));
}

static void prueba_bisiesto(void)
{
    SUITE("fecha: bisiestos");
    CHECK(fecha_es_bisiesto(2024));
    CHECK(fecha_es_bisiesto(2000));
    CHECK(!fecha_es_bisiesto(1900));
    CHECK(!fecha_es_bisiesto(2025));
    CHECK_EQ(fecha_dias_mes(2024, 2), 29);
    CHECK_EQ(fecha_dias_mes(2025, 2), 28);
    CHECK_EQ(fecha_dias_mes(2026, 4), 30);
    CHECK_EQ(fecha_dias_mes(2026, 12), 31);
}

static void prueba_suma(void)
{
    Fecha f;

    SUITE("fecha: aritmetica");
    CHECK(fecha_parse("2026-11-29", &f));
    f = fecha_sumar(f, 7);
    CHECK_EQ(f.d, 6);
    CHECK_EQ(f.m, 12);
    CHECK_EQ(f.a, 2026);

    CHECK(fecha_parse("2024-02-28", &f));
    f = fecha_sumar(f, 1);
    CHECK_EQ(f.d, 29);
    CHECK_EQ(f.m, 2);

    CHECK(fecha_parse("2025-02-28", &f));
    f = fecha_sumar(f, 1);
    CHECK_EQ(f.d, 1);
    CHECK_EQ(f.m, 3);

    CHECK(fecha_parse("2026-12-31", &f));
    f = fecha_sumar(f, 1);
    CHECK_EQ(f.a, 2027);
    CHECK_EQ(f.m, 1);
    CHECK_EQ(f.d, 1);

    CHECK(fecha_parse("2026-03-01", &f));
    f = fecha_sumar(f, -1);
    CHECK_EQ(f.d, 28);
    CHECK_EQ(f.m, 2);
}

static void prueba_diferencia(void)
{
    Fecha a;
    Fecha b;

    SUITE("fecha: diferencias");
    CHECK(fecha_parse("2026-11-29", &a));
    CHECK(fecha_parse("2026-11-20", &b));
    CHECK_EQ(fecha_dif(a, b), 9);
    CHECK_EQ(fecha_dif(b, a), -9);
    CHECK_EQ(fecha_dif(a, a), 0);

    CHECK(fecha_parse("2027-01-01", &a));
    CHECK(fecha_parse("2026-12-31", &b));
    CHECK_EQ(fecha_dif(a, b), 1);

    CHECK(fecha_parse("2024-03-01", &a));
    CHECK(fecha_parse("2024-02-01", &b));
    CHECK_EQ(fecha_dif(a, b), 29);
}

static void prueba_formato(void)
{
    Fecha f;
    char buf[32];

    SUITE("fecha: formato");
    CHECK(fecha_parse("2026-01-05", &f));
    fecha_fmt(f, buf, sizeof(buf));
    CHECK_STR(buf, "2026-01-05");
    fecha_fmt_larga(f, buf, sizeof(buf));
    CHECK_STR(buf, "05/01/2026");
}

static void prueba_hoy(void)
{
    Fecha h = fecha_hoy();

    SUITE("fecha: hoy");
    CHECK(fecha_valida(h));
    CHECK(h.a >= 2024);
    CHECK(fecha_dow(h) >= 0 && fecha_dow(h) <= 6);
}

void test_fecha(void)
{
    prueba_parse();
    prueba_bisiesto();
    prueba_suma();
    prueba_diferencia();
    prueba_formato();
    prueba_hoy();
}
