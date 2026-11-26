#include "cliente.h"
#include "prestamo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cliente_buscar_indice(const char *identificacion)
{
    int i;
    if (!identificacion) return -1;
    for (i = 0; i < APP.numClientes; i++) {
        if (strcmp(APP.clientes[i].identificacion, identificacion) == 0) return i;
    }
    return -1;
}

Cliente *cliente_por_id(int id)
{
    int i;
    for (i = 0; i < APP.numClientes; i++) {
        if (APP.clientes[i].id == id) return &APP.clientes[i];
    }
    return NULL;
}

static void crecer_clientes(void)
{
    if (APP.numClientes >= APP.capClientes) {
        int nueva = APP.capClientes ? APP.capClientes * 2 : 8;
        APP.clientes = (Cliente *)realloc(APP.clientes, sizeof(Cliente) * (size_t)nueva);
        APP.capClientes = nueva;
    }
}

int cliente_agregar(const char *nombre, const char *identificacion, const char *telefono,
                    char *error, int n)
{
    Cliente *c;

    if (!nombre || nombre[0] == '\0') {
        snprintf(error, n, "El nombre es obligatorio.");
        return 0;
    }
    if (!identificacion || identificacion[0] == '\0') {
        snprintf(error, n, "La identificacion es obligatoria.");
        return 0;
    }
    if (cliente_buscar_indice(identificacion) >= 0) {
        snprintf(error, n, "Ya existe un cliente con esa identificacion.");
        return 0;
    }

    crecer_clientes();
    c = &APP.clientes[APP.numClientes];
    c->id = APP.nextClienteId++;
    snprintf(c->nombre, sizeof c->nombre, "%s", nombre);
    snprintf(c->identificacion, sizeof c->identificacion, "%s", identificacion);
    snprintf(c->telefono, sizeof c->telefono, "%s", telefono ? telefono : "");
    APP.numClientes++;
    return 1;
}

int cliente_modificar(int id, const char *nombre, const char *identificacion, const char *telefono,
                      char *error, int n)
{
    Cliente *c = cliente_por_id(id);
    int i;

    if (!c) {
        snprintf(error, n, "El cliente no existe.");
        return 0;
    }
    if (!nombre || nombre[0] == '\0') {
        snprintf(error, n, "El nombre es obligatorio.");
        return 0;
    }
    if (!identificacion || identificacion[0] == '\0') {
        snprintf(error, n, "La identificacion es obligatoria.");
        return 0;
    }

    i = cliente_buscar_indice(identificacion);
    if (i >= 0 && APP.clientes[i].id != id) {
        snprintf(error, n, "Ya existe otro cliente con esa identificacion.");
        return 0;
    }

    snprintf(c->nombre, sizeof c->nombre, "%s", nombre);
    snprintf(c->identificacion, sizeof c->identificacion, "%s", identificacion);
    snprintf(c->telefono, sizeof c->telefono, "%s", telefono ? telefono : "");
    return 1;
}

int cliente_eliminar(int id, char *error, int n)
{
    int i;
    Cliente *c = cliente_por_id(id);

    if (!c) {
        snprintf(error, n, "El cliente no existe.");
        return 0;
    }
    if (prestamo_cliente_tiene_prestamos(id)) {
        snprintf(error, n, "No se puede eliminar: el cliente tiene prestamos registrados.");
        return 0;
    }

    i = (int)(c - APP.clientes);
    for (; i < APP.numClientes - 1; i++) {
        APP.clientes[i] = APP.clientes[i + 1];
    }
    APP.numClientes--;
    return 1;
}
