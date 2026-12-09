/*
 * modelo.h - Entidades del dominio de la biblioteca.
 *
 * Aqui se declaran las cuatro entidades del sistema (libro, estudiante,
 * empleado y prestamo) y la configuracion. Todas usan cadenas reservadas
 * dinamicamente (char *), por eso cada entidad tiene su funcion _free y su
 * funcion _clonar.
 *
 * Regla de propiedad de memoria: quien crea con *_nuevo es responsable de
 * llamar a *_free. Las funciones que reciben un puntero prestado nunca lo
 * liberan.
 *
 * Nota de diseno: el estado "vencido" NO se guarda. Se deduce comparando la
 * fecha limite con la fecha de consulta, de modo que abrir la aplicacion
 * cualquier dia muestra el estado correcto sin tareas de mantenimiento.
 */

#ifndef CORE_MODELO_H
#define CORE_MODELO_H

#include <stddef.h>

#include "util/fecha.h"

/* Version del formato de los archivos JSON. */
#define ESQUEMA_ACTUAL 1

/* Parametros configurables que viven en config.json. */
typedef struct {
    char *nombre;        /* nombre de la biblioteca para la cabecera */
    char *moneda;        /* simbolo de moneda, por ejemplo "RD$" */
    int dias_prestamo;   /* dias de plazo por defecto (7) */
    int max_prestamos;   /* prestamos activos permitidos por estudiante (3) */
    double multa_por_dia;/* tarifa diaria de retraso */
} Config;

/* Un titulo del catalogo. "ejemplares" es el total y "disponibles" el stock. */
typedef struct {
    char *id;         /* LIB-0001, generado por el sistema */
    char *isbn;
    char *titulo;
    char *autor;
    char *editorial;
    char *categoria;
    char *ubicacion;  /* estante fisico, por ejemplo A-01 */
    int anio;         /* anio de publicacion */
    int ejemplares;   /* total de copias */
    int disponibles;  /* copias que no estan prestadas */
} Libro;

/* Persona que puede pedir prestamos. */
typedef struct {
    char *id;         /* EST-0001 */
    char *matricula;  /* unica en el padron */
    char *nombres;
    char *apellidos;
    char *carrera;
    int semestre;     /* 1..12 */
    char *email;
    char *telefono;
    int activo;       /* 0 = no puede pedir prestamos */
} Estudiante;

/* Personal de la biblioteca que autoriza los prestamos. */
typedef struct {
    char *id;         /* EMP-0001 */
    char *codigo;     /* unico, por ejemplo BIB-001 */
    char *nombres;
    char *apellidos;
    char *cargo;
    char *area;
    char *email;
    char *telefono;
    int activo;
} Empleado;

/* Un prestamo de un ejemplar a un estudiante, registrado por un empleado. */
typedef struct {
    char *id;             /* PRE-0001 */
    char *libro_id;
    char *estudiante_id;
    char *empleado_id;
    Fecha f_prestamo;     /* fecha en que sale el ejemplar */
    Fecha f_limite;       /* fecha en que debe volver */
    int devuelto;         /* 0 = activo, 1 = devuelto */
    Fecha f_devolucion;   /* valida solo si devuelto == 1 */
    double multa;         /* calculada al devolver */
    char *obs;            /* observaciones libres */
} Prestamo;

/* --- Ciclo de vida de las entidades --- */

/* Inicializa la configuracion con los valores por defecto del sistema. */
void cfg_init(Config *c);
void cfg_free(Config *c);

/* Crean una entidad vacia (campos de texto en "" y valores razonables). */
Libro      *libro_nuevo(void);
Estudiante *est_nuevo(void);
Empleado   *emp_nuevo(void);
Prestamo   *prest_nuevo(void);

/* Copian una entidad completa, incluidos todos sus textos. */
Libro      *libro_clonar(const Libro *l);
Estudiante *est_clonar(const Estudiante *e);
Empleado   *emp_clonar(const Empleado *e);

/* Liberan la entidad y todas sus cadenas. Aceptan NULL. */
void libro_free(Libro *l);
void est_free(Estudiante *e);
void emp_free(Empleado *e);
void prest_free(Prestamo *p);

/* --- Consultas derivadas del prestamo --- */

/* 1 si el prestamo sigue abierto. */
int    prest_activo(const Prestamo *p);

/* 1 si esta activo y la fecha limite ya paso. */
int    prest_vencido(const Prestamo *p, Fecha hoy);

/* Dias de retraso: contra hoy si sigue activo, contra la devolucion si cerro. */
int    prest_dias_retraso(const Prestamo *p, Fecha hoy);

/* Multa: la guardada si ya se devolvio, o la estimada si sigue vencido. */
double prest_multa(const Prestamo *p, Fecha hoy, double tarifa);

/* Texto del estado para mostrar en pantalla: ACTIVO, VENCIDO o DEVUELTO. */
const char *prest_estado(const Prestamo *p, Fecha hoy);

#endif
