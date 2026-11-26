#ifndef MODELO_H
#define MODELO_H

/* Estructuras de datos y estado global de la aplicacion. */

typedef struct {
    int id;
    char nombre[120];
    char identificacion[40];
    char telefono[40];
} Cliente;

typedef struct {
    int mes;                /* numero de cuota (1..meses) */
    char fecha[12];         /* DD/MM/YYYY */
    double cuota;           /* cuota mensual */
    double capital;         /* abono a capital */
    double interes;         /* interes del mes */
    double saldo;           /* saldo pendiente despues del pago */
} Pago;

typedef struct {
    int id;
    int clienteId;
    char vehiculo[120];
    double valorVehiculo;   /* valor informativo del vehiculo */
    double precio;          /* precio de venta (base del prestamo) */
    double avance;          /* pago inicial del cliente */
    int meses;              /* plazo en meses */
    double tasaAnual;       /* porcentaje de interes anual */
    char fechaInicio[12];   /* DD/MM/YYYY */
    Pago *plan;             /* arreglo de cuotas calculadas */
    int numPagos;
} Prestamo;

typedef struct {
    Cliente *clientes;
    int numClientes;
    int capClientes;

    Prestamo *prestamos;
    int numPrestamos;
    int capPrestamos;

    int nextClienteId;
    int nextPrestamoId;
} App;

extern App APP;

void app_init(void);

#endif
