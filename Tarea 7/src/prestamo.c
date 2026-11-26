#include "prestamo.h"
#include "cliente.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int prestamo_cliente_tiene_prestamos(int clienteId)
{
    int i;
    for (i = 0; i < APP.numPrestamos; i++) {
        if (APP.prestamos[i].clienteId == clienteId) return 1;
    }
    return 0;
}

Prestamo *prestamo_por_id(int id)
{
    int i;
    for (i = 0; i < APP.numPrestamos; i++) {
        if (APP.prestamos[i].id == id) return &APP.prestamos[i];
    }
    return NULL;
}

double prestamo_monto_financiado(const Prestamo *p)
{
    return redondear2(p->precio - p->avance);
}

double prestamo_cuota(const Prestamo *p)
{
    if (!p || p->numPagos <= 0 || !p->plan) return 0.0;
    return p->plan[0].cuota;
}

Pago *calcular_plan(double precio, double avance, int meses, double tasaAnual,
                    const char *fechaInicio, int *outN)
{
    double monto = redondear2(precio - avance);
    double i = tasaAnual / 100.0 / 12.0;
    double cuota;
    double saldo;
    Pago *plan;
    int k;

    if (meses <= 0) return NULL;
    if (monto < 0) monto = 0;

    if (i == 0.0) {
        cuota = monto / (double)meses;
    } else {
        cuota = monto * i / (1.0 - pow(1.0 + i, (double)(-meses)));
    }
    cuota = redondear2(cuota);

    plan = (Pago *)malloc(sizeof(Pago) * (size_t)meses);
    if (!plan) return NULL;

    saldo = monto;
    for (k = 0; k < meses; k++) {
        char fecha[12];
        double interes, capital;

        if (!fecha_sumar_meses(fechaInicio, k + 1, fecha, sizeof fecha)) {
            snprintf(fecha, sizeof fecha, "%s", fechaInicio);
        }

        interes = redondear2(saldo * i);

        if (k == meses - 1) {
            /* la ultima cuota absorbe el residuo de redondeo */
            capital = redondear2(saldo);
            cuota = redondear2(capital + interes);
            saldo = 0.0;
        } else {
            capital = redondear2(cuota - interes);
            if (capital < 0) capital = 0;
            saldo = redondear2(saldo - capital);
            if (saldo < 0) saldo = 0;
        }

        plan[k].mes = k + 1;
        snprintf(plan[k].fecha, sizeof plan[k].fecha, "%s", fecha);
        plan[k].cuota = cuota;
        plan[k].capital = capital;
        plan[k].interes = interes;
        plan[k].saldo = saldo;
    }

    *outN = meses;
    return plan;
}

static void crecer_prestamos(void)
{
    if (APP.numPrestamos >= APP.capPrestamos) {
        int nueva = APP.capPrestamos ? APP.capPrestamos * 2 : 8;
        APP.prestamos = (Prestamo *)realloc(APP.prestamos, sizeof(Prestamo) * (size_t)nueva);
        APP.capPrestamos = nueva;
    }
}

Prestamo *prestamo_crear(int clienteId, const char *vehiculo, double valorVehiculo,
                         double precio, double avance, int meses, double tasaAnual,
                         const char *fechaInicio, char *error, int n)
{
    Prestamo *p;
    int numPagos = 0;
    Pago *plan;

    if (!cliente_por_id(clienteId)) {
        snprintf(error, n, "El cliente seleccionado no existe.");
        return NULL;
    }
    if (!vehiculo || vehiculo[0] == '\0') {
        snprintf(error, n, "El vehiculo es obligatorio.");
        return NULL;
    }
    if (!(precio > 0.0)) {
        snprintf(error, n, "El precio debe ser mayor que cero.");
        return NULL;
    }
    if (avance < 0.0) {
        snprintf(error, n, "El avance no puede ser negativo.");
        return NULL;
    }
    if (avance >= precio) {
        snprintf(error, n, "El avance debe ser menor que el precio.");
        return NULL;
    }
    if (meses < 1) {
        snprintf(error, n, "La cantidad de meses debe ser al menos 1.");
        return NULL;
    }
    if (tasaAnual < 0.0) {
        snprintf(error, n, "El interes anual no puede ser negativo.");
        return NULL;
    }
    if (!fecha_valida(fechaInicio)) {
        snprintf(error, n, "La fecha de inicio debe tener el formato DD/MM/AAAA.");
        return NULL;
    }

    plan = calcular_plan(precio, avance, meses, tasaAnual, fechaInicio, &numPagos);
    if (!plan) {
        snprintf(error, n, "No se pudo calcular el plan de pagos.");
        return NULL;
    }

    crecer_prestamos();
    p = &APP.prestamos[APP.numPrestamos];
    p->id = APP.nextPrestamoId++;
    p->clienteId = clienteId;
    snprintf(p->vehiculo, sizeof p->vehiculo, "%s", vehiculo);
    p->valorVehiculo = valorVehiculo;
    p->precio = precio;
    p->avance = avance;
    p->meses = meses;
    p->tasaAnual = tasaAnual;
    snprintf(p->fechaInicio, sizeof p->fechaInicio, "%s", fechaInicio);
    p->plan = plan;
    p->numPagos = numPagos;
    APP.numPrestamos++;
    return p;
}

int prestamo_eliminar(int id, char *error, int n)
{
    int i;
    Prestamo *p = prestamo_por_id(id);

    if (!p) {
        snprintf(error, n, "El prestamo no existe.");
        return 0;
    }

    free(p->plan);
    i = (int)(p - APP.prestamos);
    for (; i < APP.numPrestamos - 1; i++) {
        APP.prestamos[i] = APP.prestamos[i + 1];
    }
    APP.numPrestamos--;
    return 1;
}
