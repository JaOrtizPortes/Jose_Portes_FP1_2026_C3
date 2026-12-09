/*
 * vec.c - Vector dinamico de punteros.
 *
 * Estrategia de crecimiento: cuando hace falta un elemento y no queda
 * capacidad, se reserva el doble de lo actual (8, 16, 32...). Duplicar en
 * lugar de sumar uno mantiene el costo promedio de agregar en O(1).
 */

#include "util/vec.h"

#include <string.h>

#include "util/mem.h"

/* Vacio sin memoria reservada. */
/* Vacio sin memoria reservada. */
void vec_init(Vec *v)
{
    v->it = NULL;
    v->len = 0;
    v->cap = 0;
}

/* Asegura que quepan "necesarios" elementos, reservando si hace falta. */
static int reservar(Vec *v, size_t necesarios)
{
    size_t nueva;
    void **p;

    if (necesarios <= v->cap) {
        return 0;
    }
    nueva = v->cap == 0 ? 8 : v->cap * 2;
    while (nueva < necesarios) {
        nueva *= 2;
    }
    p = (void **)mem_realloc(v->it, nueva * sizeof(void *));
    if (p == NULL) {
        return -1;
    }
    v->it = p;
    v->cap = nueva;
    return 0;
}

/* Agrega al final; 0 ok, -1 sin memoria. No toma posesion de p. */
/* Agrega al final; 0 ok, -1 sin memoria. No toma posesion de p. */
int vec_push(Vec *v, void *p)
{
    if (reservar(v, v->len + 1) != 0) {
        return -1;
    }
    v->it[v->len++] = p;
    return 0;
}

/* Inserta en i moviendo el resto; 0 ok. */
/* Inserta en i moviendo el resto; 0 ok. */
int vec_insert(Vec *v, size_t i, void *p)
{
    if (i > v->len) {
        return -1;
    }
    if (reservar(v, v->len + 1) != 0) {
        return -1;
    }
    /* Abrir un hueco en la posicion i y colocar el puntero. */
    memmove(&v->it[i + 1], &v->it[i], (v->len - i) * sizeof(void *));
    v->it[i] = p;
    v->len++;
    return 0;
}

/* Elemento i o NULL si fuera de rango. */
/* Elemento i o NULL si fuera de rango. */
void *vec_at(const Vec *v, size_t i)
{
    if (i >= v->len) {
        return NULL;
    }
    return v->it[i];
}

/* Cantidad de elementos. */
/* Cantidad de elementos. */
size_t vec_len(const Vec *v)
{
    return v->len;
}

/* Quita y devuelve el ultimo; NULL si vacio. */
/* Quita y devuelve el ultimo; NULL si vacio. */
void *vec_pop(Vec *v)
{
    if (v->len == 0) {
        return NULL;
    }
    return v->it[--v->len];
}

/* Quita el i moviendo el resto; NO libera el puntero. */
/* Quita el i moviendo el resto; NO libera el puntero. */
int vec_erase(Vec *v, size_t i)
{
    if (i >= v->len) {
        return -1;
    }
    /* Cerrar el hueco: todo lo que sigue se corre una posicion. */
    memmove(&v->it[i], &v->it[i + 1], (v->len - i - 1) * sizeof(void *));
    v->len--;
    return 0;
}

/* Libera solo el arreglo interno; NO libera los elementos. */
/* Libera solo el arreglo interno; NO libera los elementos. */
void vec_free(Vec *v)
{
    mem_free(v->it);
    v->it = NULL;
    v->len = 0;
    v->cap = 0;
}
