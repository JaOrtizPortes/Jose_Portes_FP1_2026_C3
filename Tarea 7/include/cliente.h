#ifndef CLIENTE_H
#define CLIENTE_H

#include "modelo.h"

/* Devuelve el indice del cliente con esa identificacion, o -1. */
int cliente_buscar_indice(const char *identificacion);
Cliente *cliente_por_id(int id);

int cliente_agregar(const char *nombre, const char *identificacion, const char *telefono,
                    char *error, int n);
int cliente_modificar(int id, const char *nombre, const char *identificacion, const char *telefono,
                      char *error, int n);
int cliente_eliminar(int id, char *error, int n);

#endif
