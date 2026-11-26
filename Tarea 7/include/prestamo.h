#ifndef PRESTAMO_H
#define PRESTAMO_H

#include "modelo.h"

int prestamo_cliente_tiene_prestamos(int clienteId);
Prestamo *prestamo_por_id(int id);
double prestamo_cuota(const Prestamo *p);
double prestamo_monto_financiado(const Prestamo *p);

/* Calcula el plan de pagos (cuota fija con amortizacion). */
Pago *calcular_plan(double precio, double avance, int meses, double tasaAnual,
                    const char *fechaInicio, int *outN);

/* Valida y crea el prestamo. Devuelve el puntero al prestamo o NULL. */
Prestamo *prestamo_crear(int clienteId, const char *vehiculo, double valorVehiculo,
                         double precio, double avance, int meses, double tasaAnual,
                         const char *fechaInicio, char *error, int n);

int prestamo_eliminar(int id, char *error, int n);

#endif
