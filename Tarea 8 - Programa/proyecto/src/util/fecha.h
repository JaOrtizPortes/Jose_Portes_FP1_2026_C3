/*
 * fecha.h - Fechas civiles y aritmetica de dias.
 *
 * Las fechas se manejan como tres enteros (anio, mes, dia) en formato
 * ISO 8601 ("AAAA-MM-DD"), que es el que se guarda en el JSON. Para sumar o
 * restar dias se convierte a numero de dia juliano (un entero que cuenta los
 * dias transcurridos desde una fecha fija). Asi el 29 de febrero, el fin de
 * mes y el cambio de anio se resuelven sin casos especiales.
 *
 * No se usa time.h para la logica (solo para obtener la fecha de hoy) porque
 * depende de la zona horaria y complica las pruebas.
 */

#ifndef UTIL_FECHA_H
#define UTIL_FECHA_H

#include <stddef.h>

typedef struct {
    int a; /* anio, por ejemplo 2026 */
    int m; /* mes, 1..12 */
    int d; /* dia, 1..31 segun el mes */
} Fecha;

/* 1 si el anio es bisiesto (regla gregoriana). */
int    fecha_es_bisiesto(int a);

/* Dias que tiene el mes indicado (28, 29, 30 o 31). */
int    fecha_dias_mes(int a, int m);

/* 1 si la fecha existe realmente en el calendario. */
int    fecha_valida(Fecha f);

/* Interpreta "AAAA-MM-DD". Devuelve 1 si es valida. */
int    fecha_parse(const char *s, Fecha *f);

/* Escribe "AAAA-MM-DD" en buf. */
void   fecha_fmt(Fecha f, char *buf, size_t n);

/* Escribe "DD/MM/AAAA" (formato de lectura para el usuario). */
void   fecha_fmt_larga(Fecha f, char *buf, size_t n);

/* Numero de dia juliano: entero creciente, util para comparar y sumar. */
long   fecha_jd(Fecha f);

/* Convierte un dia juliano de vuelta a fecha civil. */
Fecha  fecha_de_jd(long jd);

/* Suma (o resta, con dias negativos) una cantidad de dias. */
Fecha  fecha_sumar(Fecha f, int dias);

/* Diferencia en dias: a - b. Positiva si "a" es posterior. */
int    fecha_dif(Fecha a, Fecha b);

/* Fecha actual del sistema. */
Fecha  fecha_hoy(void);

/* Dia de la semana: 0 = domingo ... 6 = sabado. */
int    fecha_dow(Fecha f);

/* Nombre completo y abreviado del dia de la semana. */
const char *fecha_dow_nombre(int dow);
const char *fecha_dow_corto(int dow);

#endif
