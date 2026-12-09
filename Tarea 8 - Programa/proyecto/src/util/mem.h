/*
 * mem.h - Gestor de memoria dinamica con contabilidad.
 *
 * Todas las reservas del programa pasan por estas funciones en lugar de
 * llamar a malloc/realloc/free directamente. La razon es doble:
 *
 *   1. Si el sistema se queda sin memoria, se avisa y se termina de forma
 *      controlada en un solo lugar (no hay que comprobar NULL en cada sitio).
 *   2. Se lleva la cuenta de cuantas reservas siguen vivas. Las pruebas
 *      comprueban al final que ese contador sea 0, de modo que una fuga de
 *      memoria se convierte automaticamente en un fallo de prueba.
 *
 * Cada bloque reservado lleva una cabecera oculta con su tamano, necesaria
 * para poder descontar los bytes al liberar.
 */

#ifndef UTIL_MEM_H
#define UTIL_MEM_H

#include <stddef.h>

/* Reserva "n" bytes. Nunca devuelve NULL: si no hay memoria, aborta. */
void *mem_alloc(size_t n);

/* Reserva "n" elementos de "tam" bytes y los deja a cero. */
void *mem_calloc(size_t n, size_t tam);

/* Cambia el tamano de un bloque. Con p == NULL equivale a mem_alloc. */
void *mem_realloc(void *p, size_t n);

/* Libera un bloque. Acepta NULL sin hacer nada (comodo al limpiar). */
void  mem_free(void *p);

/* Duplica una cadena en memoria dinamica. Con NULL devuelve NULL. */
char *mem_strdup(const char *s);

/* --- Estadisticas usadas por las pruebas --- */

/* Numero de reservas que siguen sin liberarse. */
size_t mem_vivas(void);

/* Bytes actualmente reservados. */
size_t mem_bytes(void);

/* Maximo de bytes reservados al mismo tiempo (pico historico). */
size_t mem_pico(void);

/* Pone los contadores a cero (solo para pruebas). */
void   mem_reiniciar(void);

#endif
