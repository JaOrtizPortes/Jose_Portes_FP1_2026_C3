/*
 * mem.c - Implementacion del gestor de memoria contabilizada.
 *
 * Truco central: antes de cada bloque visible se guarda una "Cabecera" con
 * el tamano pedido. Al liberar se retrocede un elemento para leerla y poder
 * restar los bytes exactos. La cabecera es una union con tipos de alineacion
 * grande (long double, puntero, long long) para que el puntero devuelto al
 * usuario quede correctamente alineado para cualquier tipo de dato.
 */

#include "util/mem.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Cabecera oculta que precede a cada bloque entregado al programa. */
typedef union {
    size_t n;        /* tamano util del bloque */
    long double ld;  /* fuerza la alineacion maxima */
    void *p;
    long long ll;
} Cabecera;

static size_t s_vivas = 0; /* reservas activas */
static size_t s_bytes = 0; /* bytes activos */
static size_t s_pico = 0;  /* maximo historico de bytes */

/* Mensaje unico de fallo: sin memoria no hay forma segura de continuar. */
static void fatal(void)
{
    fputs("Error fatal: no hay memoria disponible.\n", stderr);
    exit(1);
}

void *mem_alloc(size_t n)
{
    Cabecera *c;

    /* Un bloque de 0 bytes se normaliza a 1 para que el puntero sea unico. */
    if (n == 0) {
        n = 1;
    }
    c = (Cabecera *)malloc(sizeof(Cabecera) + n);
    if (c == NULL) {
        fatal();
    }
    c->n = n;
    s_vivas++;
    s_bytes += n;
    if (s_bytes > s_pico) {
        s_pico = s_bytes;
    }
    /* Se devuelve la direccion justo despues de la cabecera. */
    return (void *)(c + 1);
}

void *mem_calloc(size_t n, size_t tam)
{
    size_t total = n * tam;
    void *p = mem_alloc(total);

    memset(p, 0, total);
    return p;
}

void *mem_realloc(void *p, size_t n)
{
    Cabecera *c;
    Cabecera *nc;
    size_t viejo;

    if (p == NULL) {
        return mem_alloc(n);
    }
    if (n == 0) {
        n = 1;
    }
    c = ((Cabecera *)p) - 1; /* recuperar la cabecera */
    viejo = c->n;
    nc = (Cabecera *)realloc(c, sizeof(Cabecera) + n);
    if (nc == NULL) {
        fatal();
    }
    nc->n = n;
    /* Se ajusta el total sin arriesgar desbordamiento al restar. */
    s_bytes = s_bytes - viejo + n;
    if (s_bytes > s_pico) {
        s_pico = s_bytes;
    }
    return (void *)(nc + 1);
}

void mem_free(void *p)
{
    Cabecera *c;

    if (p == NULL) {
        return;
    }
    c = ((Cabecera *)p) - 1;
    if (s_vivas > 0) {
        s_vivas--;
    }
    if (s_bytes >= c->n) {
        s_bytes -= c->n;
    } else {
        s_bytes = 0;
    }
    free(c);
}

char *mem_strdup(const char *s)
{
    size_t n;
    char *d;

    if (s == NULL) {
        return NULL;
    }
    n = strlen(s) + 1; /* incluye el terminador '\0' */
    d = (char *)mem_alloc(n);
    memcpy(d, s, n);
    return d;
}

size_t mem_vivas(void)
{
    return s_vivas;
}

size_t mem_bytes(void)
{
    return s_bytes;
}

size_t mem_pico(void)
{
    return s_pico;
}

void mem_reiniciar(void)
{
    s_vivas = 0;
    s_bytes = 0;
    s_pico = 0;
}
