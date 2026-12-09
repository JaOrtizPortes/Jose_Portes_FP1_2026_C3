/*
 * test_main.c - Punto de entrada de la suite de pruebas.
 *
 * Ejecuta todos los modulos (fechas, JSON, validacion, dominio, persistencia
 * y render) y al final verifica que no queden asignaciones de memoria vivas
 * (mem_vivas() == 0). Devuelve 0 si no hubo fallos.
 */
#include "runner.h"

#include "util/mem.h"

int main(void)
{
    printf("Suite de pruebas - Sistema de Biblioteca\n");
    test_fecha();
    test_json();
    test_validacion();
    test_biblioteca();
    test_persistencia();
    test_render();
    test_zonas();
    printf("\nAsignaciones vivas al final: %lu\n", (unsigned long)mem_vivas());
    CHECK_EQ(mem_vivas(), 0);
    return runner_resumen();
}
