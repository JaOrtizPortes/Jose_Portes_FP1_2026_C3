/*
 * zonas.c - Implementacion del registro de zonas clicables.
 */
#include "tui/zonas.h"

#include <stddef.h>

int zona_contiene(const Zona *z, int x, int y)
{
    if (z == NULL) {
        return 0;
    }
    if (z->w <= 0 || z->h <= 0) {
        return 0;
    }
    return x >= z->x && x < z->x + z->w && y >= z->y && y < z->y + z->h;
}
