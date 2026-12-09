/*
 * fecha.c - Aritmetica de fechas mediante dia juliano.
 *
 * Idea: toda fecha se traduce a un entero (fecha_jd) y toda operacion se hace
 * con enteros. Sumar un dia es sumar 1; la diferencia entre dos fechas es una
 * resta. Luego se traduce el entero de vuelta a (anio, mes, dia). Es el mismo
 * algoritmo que usan los calendarios y bibliotecas de fechas.
 */

#include "util/fecha.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

int fecha_es_bisiesto(int a)
{
    /* Divisible por 4, salvo los siglos, salvo los multiplos de 400. */
    return (a % 4 == 0 && a % 100 != 0) || (a % 400 == 0);
}

int fecha_dias_mes(int a, int m)
{
    static const int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (m < 1 || m > 12) {
        return 0;
    }
    if (m == 2 && fecha_es_bisiesto(a)) {
        return 29;
    }
    return dias[m - 1];
}

int fecha_valida(Fecha f)
{
    if (f.a < 1900 || f.a > 2999) {
        return 0; /* rango razonable para una biblioteca */
    }
    if (f.m < 1 || f.m > 12) {
        return 0;
    }
    if (f.d < 1 || f.d > fecha_dias_mes(f.a, f.m)) {
        return 0;
    }
    return 1;
}

static int es_digito(char c)
{
    return c >= '0' && c <= '9';
}

int fecha_parse(const char *s, Fecha *f)
{
    int i;

    if (s == NULL || f == NULL) {
        return 0;
    }
    /* Se exige exactamente el formato AAAA-MM-DD, sin variantes. */
    if (strlen(s) != 10) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (s[i] != '-') {
                return 0;
            }
        } else if (!es_digito(s[i])) {
            return 0;
        }
    }
    f->a = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
    f->m = (s[5] - '0') * 10 + (s[6] - '0');
    f->d = (s[8] - '0') * 10 + (s[9] - '0');
    return fecha_valida(*f);
}

void fecha_fmt(Fecha f, char *buf, size_t n)
{
    snprintf(buf, n, "%04d-%02d-%02d", f.a, f.m, f.d);
}

void fecha_fmt_larga(Fecha f, char *buf, size_t n)
{
    snprintf(buf, n, "%02d/%02d/%04d", f.d, f.m, f.a);
}

long fecha_jd(Fecha f)
{
    /* Algoritmo de conversion gregoriana a dia juliano. */
    long a = (14 - f.m) / 12;
    long y = f.a + 4800 - a;
    long m = f.m + 12 * a - 3;

    return f.d + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

Fecha fecha_de_jd(long jd)
{
    /* Operacion inversa: del dia juliano a la terna anio/mes/dia. */
    long a;
    long b;
    long c;
    long d;
    long e;
    long m;
    Fecha f;

    a = jd + 32044;
    b = (4 * a + 3) / 146097;
    c = a - (146097 * b) / 4;
    d = (4 * c + 3) / 1461;
    e = c - (1461 * d) / 4;
    m = (5 * e + 2) / 153;

    f.d = (int)(e - (153 * m + 2) / 5 + 1);
    f.m = (int)(m + 3 - 12 * (m / 10));
    f.a = (int)(100 * b + d - 4800 + m / 10);
    return f;
}

Fecha fecha_sumar(Fecha f, int dias)
{
    return fecha_de_jd(fecha_jd(f) + dias);
}

int fecha_dif(Fecha a, Fecha b)
{
    return (int)(fecha_jd(a) - fecha_jd(b));
}

Fecha fecha_hoy(void)
{
    time_t t = time(NULL);
    struct tm *tm_local = localtime(&t);
    Fecha f;

    if (tm_local == NULL) {
        /* Valor de respaldo si el sistema no da la hora. */
        f.a = 2000;
        f.m = 1;
        f.d = 1;
        return f;
    }
    f.a = tm_local->tm_year + 1900;
    f.m = tm_local->tm_mon + 1;
    f.d = tm_local->tm_mday;
    return f;
}

int fecha_dow(Fecha f)
{
    /* El dia juliano 0 fue lunes; con +1 el 0 pasa a ser domingo. */
    return (int)((fecha_jd(f) + 1) % 7);
}

const char *fecha_dow_nombre(int dow)
{
    static const char *nombres[7] = {
        "domingo", "lunes", "martes", "miercoles", "jueves", "viernes", "sabado"
    };

    if (dow < 0 || dow > 6) {
        return "";
    }
    return nombres[dow];
}

const char *fecha_dow_corto(int dow)
{
    static const char *cortos[7] = {"dom", "lun", "mar", "mie", "jue", "vie", "sab"};

    if (dow < 0 || dow > 6) {
        return "";
    }
    return cortos[dow];
}
