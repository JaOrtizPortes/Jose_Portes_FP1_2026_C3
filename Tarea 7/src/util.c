#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>

static int es_digito(char c)
{
    return c >= '0' && c <= '9';
}

/* Acepta montos como 520000, 520,000, 520.000, 520,000.50 o 520.000,50.
   La coma o el punto se interpretan como miles cuando separan grupos de
   tres digitos; en caso contrario se toman como separador decimal. */
double parse_double(const char *s, int *ok)
{
    char tmp[128];
    char norm[128];
    char *ini;
    char *fin;
    char *p;
    char *ultimoPunto = NULL;
    char *ultimaComa = NULL;
    char sepDecimal = 0;
    char sepMiles = 0;
    int puntos = 0;
    int comas = 0;
    int j = 0;
    char *end = NULL;
    double v;

    if (ok) *ok = 0;
    if (!s) return 0.0;

    snprintf(tmp, sizeof tmp, "%s", s);

    ini = tmp;
    while (*ini == ' ' || *ini == '\t') ini++;
    fin = ini + strlen(ini);
    while (fin > ini && (fin[-1] == ' ' || fin[-1] == '\t')) fin--;
    *fin = '\0';
    if (ini != tmp) memmove(tmp, ini, (size_t)(fin - ini) + 1);
    if (tmp[0] == '\0') return 0.0;

    for (p = tmp; *p; p++) {
        if (*p == '.') {
            puntos++;
            ultimoPunto = p;
        } else if (*p == ',') {
            comas++;
            ultimaComa = p;
        }
    }

    if (puntos > 0 && comas > 0) {
        if (ultimoPunto > ultimaComa) {
            sepDecimal = '.';
            sepMiles = ',';
        } else {
            sepDecimal = ',';
            sepMiles = '.';
        }
    } else if (puntos == 1) {
        sepDecimal = '.';
    } else if (comas == 1) {
        sepDecimal = ',';
    } else if (puntos > 1) {
        sepMiles = '.';
    } else if (comas > 1) {
        sepMiles = ',';
    }

    if (sepDecimal && !sepMiles) {
        char *sep = (sepDecimal == '.') ? ultimoPunto : ultimaComa;
        char *q;
        int antes = 0;
        int despues = 0;
        int enteroCero;

        for (q = tmp; q < sep; q++) {
            if (es_digito(*q)) antes++;
        }
        for (q = sep + 1; *q; q++) {
            if (es_digito(*q)) despues++;
        }

        q = tmp;
        if (*q == '+' || *q == '-') q++;
        enteroCero = (antes == 1 && *q == '0');

        if (despues == 3 && antes > 0 && !enteroCero) {
            sepMiles = sepDecimal;
            sepDecimal = 0;
        }
    }

    for (p = tmp; *p; p++) {
        if (sepMiles && *p == sepMiles) continue;
        if (sepDecimal && *p == sepDecimal) norm[j++] = '.';
        else norm[j++] = *p;
    }
    norm[j] = '\0';

    v = strtod(norm, &end);
    if (end == norm) return 0.0;
    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return 0.0;

    if (ok) *ok = 1;
    return v;
}

int parse_int(const char *s, int *ok)
{
    if (ok) *ok = 0;
    if (!s) return 0;

    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (end == s) return 0;
    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return 0;

    if (ok) *ok = 1;
    return (int)v;
}

double redondear2(double v)
{
    return round(v * 100.0) / 100.0;
}

static void fmt_agrupado(double v, char *buf, int n, int conMoneda)
{
    char tmp[64];
    char ent[64];
    char dec[8];
    char out[160];
    int oi = 0;
    int i;
    int len;
    int start = 0;
    int neg = 0;

    snprintf(tmp, sizeof tmp, "%.2f", v);

    {
        char *punto = strchr(tmp, '.');
        if (punto) {
            int le = (int)(punto - tmp);
            memcpy(ent, tmp, (size_t)le);
            ent[le] = '\0';
            snprintf(dec, sizeof dec, "%s", punto);
        } else {
            snprintf(ent, sizeof ent, "%s", tmp);
            snprintf(dec, sizeof dec, ".00");
        }
    }

    if (ent[0] == '-') { neg = 1; start = 1; }
    len = (int)strlen(ent);

    if (neg) out[oi++] = '-';
    if (conMoneda) {
        out[oi++] = 'R';
        out[oi++] = 'D';
        out[oi++] = '$';
        out[oi++] = ' ';
    }

    for (i = start; i < len; i++) {
        int rest = len - i - 1;
        out[oi++] = ent[i];
        if (rest > 0 && (rest % 3) == 0) out[oi++] = ',';
    }
    out[oi] = '\0';

    strcat(out, dec);
    snprintf(buf, n, "%s", out);
}

void fmt_numero(double v, char *buf, int n)
{
    fmt_agrupado(v, buf, n, 0);
}

void fmt_moneda(double v, char *buf, int n)
{
    fmt_agrupado(v, buf, n, 1);
}

static int dias_mes(int mes, int anio)
{
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes < 1 || mes > 12) return 30;
    if (mes == 2 && ((anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0))) return 29;
    return d[mes - 1];
}

static int leer_fecha(const char *s, int *d, int *m, int *y)
{
    int i = 0;
    int k;
    int dd = 0, mm = 0, aa = 0;

    for (k = 0; k < 2; k++) { if (s[i] < '0' || s[i] > '9') return 0; dd = dd * 10 + (s[i] - '0'); i++; }
    if (s[i] != '/') return 0;
    i++;
    for (k = 0; k < 2; k++) { if (s[i] < '0' || s[i] > '9') return 0; mm = mm * 10 + (s[i] - '0'); i++; }
    if (s[i] != '/') return 0;
    i++;
    for (k = 0; k < 4; k++) { if (s[i] < '0' || s[i] > '9') return 0; aa = aa * 10 + (s[i] - '0'); i++; }
    if (s[i] != '\0') return 0;

    *d = dd; *m = mm; *y = aa;
    return 1;
}

int fecha_valida(const char *s)
{
    int d, m, y;
    if (!s) return 0;
    if (!leer_fecha(s, &d, &m, &y)) return 0;
    if (y < 1900 || y > 2200) return 0;
    if (m < 1 || m > 12) return 0;
    if (d < 1 || d > dias_mes(m, y)) return 0;
    return 1;
}

int fecha_sumar_meses(const char *s, int k, char *out, int n)
{
    int d, m, y;
    if (!fecha_valida(s)) return 0;

    /* extraer de nuevo (fecha_valida ya valido el formato) */
    {
        int i = 0, kk;
        int dd = 0, mm = 0, aa = 0;
        for (kk = 0; kk < 2; kk++) { dd = dd * 10 + (s[i] - '0'); i++; }
        i++;
        for (kk = 0; kk < 2; kk++) { mm = mm * 10 + (s[i] - '0'); i++; }
        i++;
        for (kk = 0; kk < 4; kk++) { aa = aa * 10 + (s[i] - '0'); i++; }
        d = dd; m = mm; y = aa;
    }

    m += k;
    while (m > 12) { m -= 12; y++; }
    if (d > dias_mes(m, y)) d = dias_mes(m, y);

    snprintf(out, n, "%02d/%02d/%04d", d, m, y);
    return 1;
}

void fecha_hoy(char *out, int n)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (tm) strftime(out, n, "%d/%m/%Y", tm);
    else snprintf(out, n, "01/01/2000");
}

void sb_init(StrBuf *sb)
{
    sb->cap = 256;
    sb->len = 0;
    sb->data = (char *)malloc(sb->cap);
    sb->data[0] = '\0';
}

static void sb_reserve(StrBuf *sb, size_t need)
{
    if (sb->len + need + 1 > sb->cap) {
        while (sb->len + need + 1 > sb->cap) sb->cap *= 2;
        sb->data = (char *)realloc(sb->data, sb->cap);
    }
}

void sb_appendf(StrBuf *sb, const char *fmt, ...)
{
    va_list ap, ap2;
    int need;

    va_start(ap, fmt);
    va_copy(ap2, ap);
    need = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);
    if (need < 0) { va_end(ap); return; }

    sb_reserve(sb, (size_t)need);
    vsnprintf(sb->data + sb->len, sb->cap - sb->len, fmt, ap);
    va_end(ap);
    sb->len += (size_t)need;
}

void sb_free(StrBuf *sb)
{
    free(sb->data);
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
}
