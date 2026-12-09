/*
 * str.c - Utilidades de cadena y manejo basico de UTF-8.
 *
 * No se usan funciones del estandar como strdup (no es C11 puro) ni
 * strcasestr (no es portable), por eso se implementan aqui.
 */

#include "util/str.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "util/mem.h"

char *str_dup(const char *s)
{
    return mem_strdup(s);
}

void str_recortar(char *s)
{
    size_t n;
    size_t i = 0;
    size_t j;

    if (s == NULL) {
        return;
    }
    n = strlen(s);

    /* Desplazar el contenido a la izquierda para eliminar el espacio inicial. */
    while (i < n && (unsigned char)s[i] <= ' ') {
        i++;
    }
    if (i > 0) {
        memmove(s, s + i, n - i + 1);
        n -= i;
    }

    /* Recortar el espacio final. */
    while (n > 0 && (unsigned char)s[n - 1] <= ' ') {
        n--;
    }
    s[n] = '\0';

    /* Un salto de linea o tabulador dentro del texto se vuelve un espacio. */
    for (j = 0; j < n; j++) {
        if (s[j] == '\r' || s[j] == '\n' || s[j] == '\t') {
            s[j] = ' ';
        }
    }
}

void str_copiar(char *dst, size_t n, const char *src)
{
    size_t i;

    if (dst == NULL || n == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (i = 0; i + 1 < n && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

/* Version minima de tolower para ASCII, sin depender del locale. */
static int bajar(int c)
{
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 'a';
    }
    return c;
}

int str_ieq(const char *a, const char *b)
{
    if (a == NULL || b == NULL) {
        return a == b;
    }
    while (*a != '\0' && *b != '\0') {
        if (bajar((unsigned char)*a) != bajar((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int str_contiene(const char *pajar, const char *aguja)
{
    size_t n;

    if (aguja == NULL || aguja[0] == '\0') {
        return 1; /* buscar vacio siempre coincide */
    }
    if (pajar == NULL) {
        return 0;
    }
    n = strlen(aguja);

    /* Comparacion ingenua: probar cada posicion de inicio del pajar. */
    while (*pajar != '\0') {
        size_t i = 0;
        while (i < n && pajar[i] != '\0' &&
               bajar((unsigned char)pajar[i]) == bajar((unsigned char)aguja[i])) {
            i++;
        }
        if (i == n) {
            return 1;
        }
        pajar++;
    }
    return 0;
}

char *str_fmt(const char *fmt, ...)
{
    va_list ap;
    va_list ap2;
    int n;
    char *buf;

    /* Primera pasada: medir cuanto ocupa el resultado. */
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return str_dup("");
    }
    /* Segunda pasada: escribir en el bloque del tamano exacto. */
    buf = (char *)mem_alloc((size_t)n + 1);
    vsnprintf(buf, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return buf;
}

int utf8_bytes(const char *s)
{
    unsigned char c;

    if (s == NULL || s[0] == '\0') {
        return 0;
    }
    c = (unsigned char)s[0];
    if (c < 0x80) {
        return 1; /* ASCII: un solo byte */
    }
    /* Los bits altos indican cuantos bytes de continuacion siguen. */
    if ((c & 0xE0) == 0xC0 && s[1] != '\0') {
        return 2;
    }
    if ((c & 0xF0) == 0xE0 && s[1] != '\0' && s[2] != '\0') {
        return 3;
    }
    if ((c & 0xF8) == 0xF0 && s[1] != '\0' && s[2] != '\0' && s[3] != '\0') {
        return 4;
    }
    return 1; /* secuencia invalida: se avanza uno para no bloquearse */
}

size_t utf8_len(const char *s)
{
    size_t n = 0;
    int b;

    if (s == NULL) {
        return 0;
    }
    while ((b = utf8_bytes(s)) > 0) {
        s += b;
        n++;
    }
    return n;
}

int utf8_copiar_ancho(char *dst, size_t n, const char *src, int ancho)
{
    size_t usado = 0;
    int b;
    int col = 0;

    if (dst == NULL || n == 0) {
        return 0;
    }
    /* Se copia caracter completo: nunca se parte una secuencia UTF-8. */
    while (col < ancho && (b = utf8_bytes(src)) > 0) {
        if (usado + (size_t)b + 1 > n) {
            break;
        }
        memcpy(dst + usado, src, (size_t)b);
        usado += (size_t)b;
        src += b;
        col++;
    }
    dst[usado] = '\0';
    return col;
}
