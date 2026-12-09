/*
 * vec.h - Vector dinamico generico de punteros.
 *
 * Es la estructura que demuestra el uso de memoria dinamica del proyecto:
 * crece sola cuando se llena (duplicando su capacidad) y guarda punteros,
 * no valores. Guardar punteros tiene una ventaja importante para la interfaz:
 * cuando el vector se realoca, las referencias a los libros, estudiantes o
 * prestamos siguen siendo validas porque los objetos no se mueven.
 */

#ifndef UTIL_VEC_H
#define UTIL_VEC_H

#include <stddef.h>

typedef struct {
    void **it;   /* bloque de punteros reservado dinamicamente */
    size_t len;  /* cuantos elementos hay realmente */
    size_t cap;  /* cuantos caben sin volver a reservar */
} Vec;

/* Deja el vector listo para usarse (vacio y sin memoria reservada). */
void   vec_init(Vec *v);

/* Agrega un puntero al final. Devuelve 0 si todo fue bien. */
int    vec_push(Vec *v, void *p);

/* Inserta en la posicion i, desplazando el resto a la derecha. */
int    vec_insert(Vec *v, size_t i, void *p);

/* Devuelve el elemento i, o NULL si el indice esta fuera de rango. */
void  *vec_at(const Vec *v, size_t i);

/* Cantidad de elementos. */
size_t vec_len(const Vec *v);

/* Quita y devuelve el ultimo elemento. */
void  *vec_pop(Vec *v);

/* Elimina el elemento i desplazando los siguientes a la izquierda. */
int    vec_erase(Vec *v, size_t i);

/* Libera el bloque interno (no libera los objetos apuntados). */
void   vec_free(Vec *v);

#endif
