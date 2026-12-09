/*
 * runner.c - Contadores globales de pruebas.
 * t_total cuenta los CHECK ejecutados; t_fallos cuenta los que fallaron.
 * runner_resumen imprime el resultado y da el codigo de salida.
 */
#include "runner.h"

int t_total = 0;
int t_fallos = 0;

int runner_resumen(void)
{
    printf("\n----------------------------------------\n");
    printf("%d pruebas ejecutadas, %d fallos\n", t_total, t_fallos);
    return t_fallos == 0 ? 0 : 1;
}
