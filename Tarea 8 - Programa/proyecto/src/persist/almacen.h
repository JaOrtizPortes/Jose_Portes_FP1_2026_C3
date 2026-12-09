#ifndef PERSIST_ALMACEN_H
#define PERSIST_ALMACEN_H

#include <stddef.h>

#include "core/biblioteca.h"

/* Carga las cinco entidades desde el directorio. Devuelve la cantidad de
   archivos leidos correctamente. Si no hay ningun archivo, genera la semilla.
   "aviso" recibe un resumen de recuperaciones o correcciones (puede ir vacio). */
int almacen_cargar(const char *dir, Biblioteca *b, char *aviso, size_t n);

/* Guarda las cinco entidades con escritura atomica y respaldo .bak. */
int almacen_guardar(const char *dir, Biblioteca *b, char *err, size_t n);

/* Genera el conjunto de datos de ejemplo relativo a la fecha indicada. */
void almacen_semilla(Biblioteca *b, Fecha hoy);

int almacen_crear_directorio(const char *dir);

#endif
