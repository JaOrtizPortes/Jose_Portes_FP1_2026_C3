#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

/* Utilidades de texto, numeros y fechas. */

/* Acepta 520000, 520,000, 520.000, 520,000.50 y 520.000,50. */
double parse_double(const char *s, int *ok);
int parse_int(const char *s, int *ok);
double redondear2(double v);

void fmt_moneda(double v, char *buf, int n);
void fmt_numero(double v, char *buf, int n);

int fecha_valida(const char *ddmmyyyy);
int fecha_sumar_meses(const char *ddmmyyyy, int k, char *out, int n);
void fecha_hoy(char *out, int n);

/* Buffer de texto dinamico para armar reportes. */
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

void sb_init(StrBuf *sb);
void sb_appendf(StrBuf *sb, const char *fmt, ...);
void sb_free(StrBuf *sb);

#endif
