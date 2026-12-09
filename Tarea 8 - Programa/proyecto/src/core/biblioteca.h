/*
 * biblioteca.h - Repositorio y reglas de negocio.
 *
 * Esta es la capa que "sabe" de biblioteca: guarda las cuatro colecciones en
 * vectores dinamicos y aplica las reglas del enunciado (stock, limites,
 * duplicados, bajas protegidas). No conoce la interfaz ni el formato JSON, de
 * modo que se puede probar por completo sin abrir un terminal.
 *
 * Convencion de errores: las funciones que modifican datos devuelven 0 si la
 * operacion tuvo exito y -1 si se rechazo. En el segundo caso escriben el
 * motivo en "err" para que la interfaz lo muestre.
 */

#ifndef CORE_BIBLIOTECA_H
#define CORE_BIBLIOTECA_H

#include <stddef.h>

#include "core/modelo.h"
#include "util/vec.h"

/* Contenedor principal: las cuatro colecciones, la configuracion y los
   correlativos con los que se generan los identificadores. */
typedef struct {
    Vec libros;       /* Vec de Libro*      */
    Vec estudiantes;  /* Vec de Estudiante* */
    Vec empleados;    /* Vec de Empleado*   */
    Vec prestamos;    /* Vec de Prestamo*   */
    Config cfg;
    int sig_libro;    /* proximo numero para LIB-000X */
    int sig_est;
    int sig_emp;
    int sig_pre;
} Biblioteca;

/* Cifras agregadas que alimentan la cabecera y los reportes. */
typedef struct {
    int libros;
    int ejemplares;
    int disponibles;
    int estudiantes;
    int estudiantes_activos;
    int empleados;
    int empleados_activos;
    int prestamos_activos;
    int vencidos;
    int devueltos;
    double multa_pendiente; /* estimada de los prestamos vencidos */
    double multa_cobrada;   /* ya registrada en devoluciones */
} Resumen;

/* Crea el contenedor vacio con la configuracion por defecto. */
Biblioteca *bib_nueva(void);

/* Libera el contenedor y todas las entidades que contiene. */
void        bib_free(Biblioteca *b);

/* Cantidad de elementos de cada coleccion. */
size_t bib_n_libros(const Biblioteca *b);
size_t bib_n_estudiantes(const Biblioteca *b);
size_t bib_n_empleados(const Biblioteca *b);
size_t bib_n_prestamos(const Biblioteca *b);

/* Acceso por posicion (0..n-1). Devuelve NULL fuera de rango. */
Libro      *bib_libro(Biblioteca *b, size_t i);
Estudiante *bib_estudiante(Biblioteca *b, size_t i);
Empleado   *bib_empleado(Biblioteca *b, size_t i);
Prestamo   *bib_prestamo(Biblioteca *b, size_t i);

/* Busquedas por clave. Devuelven NULL si no existe. */
Libro      *bib_libro_por_id(Biblioteca *b, const char *id);
Libro      *bib_libro_por_isbn(Biblioteca *b, const char *isbn);
Estudiante *bib_est_por_id(Biblioteca *b, const char *id);
Estudiante *bib_est_por_matricula(Biblioteca *b, const char *matricula);
Empleado   *bib_emp_por_id(Biblioteca *b, const char *id);
Empleado   *bib_emp_por_codigo(Biblioteca *b, const char *codigo);
Prestamo   *bib_prest_por_id(Biblioteca *b, const char *id);

/*
 * Altas y ediciones. Si id_editar es NULL o "" se crea un registro nuevo; si
 * trae un id se modifica ese registro. Valida formato, unicidad y coherencia.
 */
int bib_libro_guardar(Biblioteca *b, const Libro *datos, const char *id_editar,
                      char *err, size_t n);
int bib_est_guardar(Biblioteca *b, const Estudiante *datos, const char *id_editar,
                    char *err, size_t n);
int bib_emp_guardar(Biblioteca *b, const Empleado *datos, const char *id_editar,
                    char *err, size_t n);

/* Bajas con proteccion de integridad referencial. */
int bib_libro_eliminar(Biblioteca *b, const char *id, char *err, size_t n);
int bib_est_eliminar(Biblioteca *b, const char *id, char *err, size_t n);
int bib_emp_eliminar(Biblioteca *b, const char *id, char *err, size_t n);

/*
 * Presta un ejemplar. Aplica todas las reglas: libro con stock, estudiante y
 * empleado activos, fecha no futura, limite de prestamos y no duplicidad.
 * Descuenta un ejemplar disponible si todo sale bien.
 */
int bib_prestar(Biblioteca *b, const char *libro_id, const char *est_id,
                const char *emp_id, Fecha hoy, char *err, size_t n);

/* Devuelve un prestamo: calcula retraso y multa, y repone el ejemplar. */
int bib_devolver(Biblioteca *b, const char *prest_id, Fecha hoy, char *err, size_t n);

/* Conteos usados por las pantallas y los reportes. */
int bib_prest_activos_libro(const Biblioteca *b, const char *libro_id);
int bib_prest_activos_est(const Biblioteca *b, const char *est_id);
int bib_prest_historial_libro(const Biblioteca *b, const char *libro_id);
int bib_prest_historial_est(const Biblioteca *b, const char *est_id);
int bib_prest_historial_emp(const Biblioteca *b, const char *emp_id);

/* 1 si ese estudiante ya tiene activo ese mismo libro. */
int bib_prest_duplicado(const Biblioteca *b, const char *libro_id, const char *est_id);

/* Calcula las cifras agregadas para la fecha indicada. */
void bib_resumen(Biblioteca *b, Fecha hoy, Resumen *r);

/*
 * Corrige los ejemplares disponibles a partir de los prestamos activos.
 * Se usa al cargar datos para recuperar la coherencia si un guardado quedo a
 * medias. Devuelve cuantos libros hubo que corregir.
 */
int  bib_recalcular_disponibles(Biblioteca *b);

/* Ajusta los correlativos al maximo id existente (tras cargar un archivo). */
void bib_actualizar_correlativos(Biblioteca *b);

#endif
