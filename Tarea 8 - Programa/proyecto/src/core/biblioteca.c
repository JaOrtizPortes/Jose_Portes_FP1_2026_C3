/*
 * biblioteca.c - Repositorio en memoria y reglas de negocio.
 *
 * Orden de las comprobaciones en cada operacion: primero la existencia de los
 * registros, luego los estados (activo/inactivo), despues la disponibilidad y
 * por ultimo las reglas que dependen de otros prestamos. Ese orden hace que el
 * mensaje de error sea siempre el mas util para el operador.
 */

#include "core/biblioteca.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/validacion.h"
#include "util/mem.h"
#include "util/str.h"

/* Reemplaza un campo de texto reservando una copia nueva. */
static void poner(char **dst, const char *src)
{
    mem_free(*dst);
    *dst = (src == NULL) ? NULL : str_dup(src);
}

/* Copia un mensaje de error al buffer del llamador (si lo hay). */
static void error(char *err, size_t n, const char *msg)
{
    if (err != NULL && n > 0) {
        snprintf(err, n, "%s", msg);
    }
}

Biblioteca *bib_nueva(void)
{
    Biblioteca *b = (Biblioteca *)mem_calloc(1, sizeof(Biblioteca));

    vec_init(&b->libros);
    vec_init(&b->estudiantes);
    vec_init(&b->empleados);
    vec_init(&b->prestamos);
    cfg_init(&b->cfg);
    /* Los identificadores empiezan en 1: LIB-0001, EST-0001, ... */
    b->sig_libro = 1;
    b->sig_est = 1;
    b->sig_emp = 1;
    b->sig_pre = 1;
    return b;
}

void bib_free(Biblioteca *b)
{
    size_t i;

    if (b == NULL) {
        return;
    }
    /* Primero se liberan los objetos y despues el arreglo que los apunta. */
    for (i = 0; i < vec_len(&b->libros); i++) {
        libro_free((Libro *)vec_at(&b->libros, i));
    }
    for (i = 0; i < vec_len(&b->estudiantes); i++) {
        est_free((Estudiante *)vec_at(&b->estudiantes, i));
    }
    for (i = 0; i < vec_len(&b->empleados); i++) {
        emp_free((Empleado *)vec_at(&b->empleados, i));
    }
    for (i = 0; i < vec_len(&b->prestamos); i++) {
        prest_free((Prestamo *)vec_at(&b->prestamos, i));
    }
    vec_free(&b->libros);
    vec_free(&b->estudiantes);
    vec_free(&b->empleados);
    vec_free(&b->prestamos);
    cfg_free(&b->cfg);
    mem_free(b);
}

size_t bib_n_libros(const Biblioteca *b) { return vec_len(&b->libros); }
size_t bib_n_estudiantes(const Biblioteca *b) { return vec_len(&b->estudiantes); }
size_t bib_n_empleados(const Biblioteca *b) { return vec_len(&b->empleados); }
size_t bib_n_prestamos(const Biblioteca *b) { return vec_len(&b->prestamos); }

Libro *bib_libro(Biblioteca *b, size_t i) { return (Libro *)vec_at(&b->libros, i); }
Estudiante *bib_estudiante(Biblioteca *b, size_t i) { return (Estudiante *)vec_at(&b->estudiantes, i); }
Empleado *bib_empleado(Biblioteca *b, size_t i) { return (Empleado *)vec_at(&b->empleados, i); }
Prestamo *bib_prestamo(Biblioteca *b, size_t i) { return (Prestamo *)vec_at(&b->prestamos, i); }

Libro *bib_libro_por_id(Biblioteca *b, const char *id)
{
    size_t i;

    if (id == NULL) {
        return NULL;
    }
    for (i = 0; i < bib_n_libros(b); i++) {
        Libro *l = bib_libro(b, i);
        if (str_ieq(l->id, id)) {
            return l;
        }
    }
    return NULL;
}

/*
 * Busca por ISBN normalizando ambos lados. Asi "978-84-376-0494-7" y
 * "9788437604947" se consideran el mismo libro.
 */
Libro *bib_libro_por_isbn(Biblioteca *b, const char *isbn)
{
    size_t i;
    char *clave;

    if (isbn == NULL || isbn[0] == '\0') {
        return NULL;
    }
    clave = isbn_normalizar(isbn);
    for (i = 0; i < bib_n_libros(b); i++) {
        Libro *l = bib_libro(b, i);
        char *otro = isbn_normalizar(l->isbn);
        int igual = str_ieq(clave, otro);
        mem_free(otro);
        if (igual) {
            mem_free(clave);
            return l;
        }
    }
    mem_free(clave);
    return NULL;
}

Estudiante *bib_est_por_id(Biblioteca *b, const char *id)
{
    size_t i;

    if (id == NULL) {
        return NULL;
    }
    for (i = 0; i < bib_n_estudiantes(b); i++) {
        Estudiante *e = bib_estudiante(b, i);
        if (str_ieq(e->id, id)) {
            return e;
        }
    }
    return NULL;
}

Estudiante *bib_est_por_matricula(Biblioteca *b, const char *matricula)
{
    size_t i;

    if (matricula == NULL || matricula[0] == '\0') {
        return NULL;
    }
    for (i = 0; i < bib_n_estudiantes(b); i++) {
        Estudiante *e = bib_estudiante(b, i);
        if (str_ieq(e->matricula, matricula)) {
            return e;
        }
    }
    return NULL;
}

Empleado *bib_emp_por_id(Biblioteca *b, const char *id)
{
    size_t i;

    if (id == NULL) {
        return NULL;
    }
    for (i = 0; i < bib_n_empleados(b); i++) {
        Empleado *e = bib_empleado(b, i);
        if (str_ieq(e->id, id)) {
            return e;
        }
    }
    return NULL;
}

Empleado *bib_emp_por_codigo(Biblioteca *b, const char *codigo)
{
    size_t i;

    if (codigo == NULL || codigo[0] == '\0') {
        return NULL;
    }
    for (i = 0; i < bib_n_empleados(b); i++) {
        Empleado *e = bib_empleado(b, i);
        if (str_ieq(e->codigo, codigo)) {
            return e;
        }
    }
    return NULL;
}

Prestamo *bib_prest_por_id(Biblioteca *b, const char *id)
{
    size_t i;

    if (id == NULL) {
        return NULL;
    }
    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = bib_prestamo(b, i);
        if (str_ieq(p->id, id)) {
            return p;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Libros                                                              */
/* ------------------------------------------------------------------ */

int bib_libro_guardar(Biblioteca *b, const Libro *d, const char *id_editar,
                      char *err, size_t n)
{
    Libro *l;
    Libro *otro;
    char id[16];
    int prestados;

    /* 1. Campos obligatorios y formato. */
    if (!val_requerido(d->titulo, "El titulo", err, n)) {
        return -1;
    }
    if (!val_requerido(d->autor, "El autor", err, n)) {
        return -1;
    }
    if (d->isbn != NULL && d->isbn[0] != '\0') {
        if (!val_isbn(d->isbn, err, n)) {
            return -1;
        }
    }
    if (d->ejemplares < 1) {
        error(err, n, "Debe haber al menos un ejemplar");
        return -1;
    }
    if (d->anio < 0 || d->anio > 2100) {
        error(err, n, "El anio debe estar entre 0 y 2100");
        return -1;
    }

    /* 2. Unicidad de ISBN. Al editar, el propio libro no cuenta como duplicado. */
    otro = bib_libro_por_isbn(b, d->isbn);
    if (otro != NULL && (id_editar == NULL || !str_ieq(otro->id, id_editar))) {
        error(err, n, "ISBN ya registrado");
        return -1;
    }

    /* 3. Alta: se clona, se asigna id y todo el stock queda disponible. */
    if (id_editar == NULL || id_editar[0] == '\0') {
        l = libro_clonar(d);
        snprintf(id, sizeof(id), "LIB-%04d", b->sig_libro++);
        poner(&l->id, id);
        l->disponibles = l->ejemplares;
        if (vec_push(&b->libros, l) != 0) {
            libro_free(l);
            error(err, n, "No se pudo agregar el libro");
            return -1;
        }
        return 0;
    }

    /* 4. Edicion: el total no puede quedar por debajo de lo prestado. */
    l = bib_libro_por_id(b, id_editar);
    if (l == NULL) {
        error(err, n, "Libro no encontrado");
        return -1;
    }
    prestados = l->ejemplares - l->disponibles;
    if (prestados < 0) {
        prestados = 0;
    }
    if (d->ejemplares < prestados) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "Hay %d ejemplares prestados", prestados);
        }
        return -1;
    }
    poner(&l->isbn, d->isbn);
    poner(&l->titulo, d->titulo);
    poner(&l->autor, d->autor);
    poner(&l->editorial, d->editorial);
    poner(&l->categoria, d->categoria);
    poner(&l->ubicacion, d->ubicacion);
    l->anio = d->anio;
    l->ejemplares = d->ejemplares;
    /* Los disponibles se recalculan conservando lo que esta prestado. */
    l->disponibles = d->ejemplares - prestados;
    return 0;
}

int bib_libro_eliminar(Biblioteca *b, const char *id, char *err, size_t n)
{
    size_t i;
    int activos;

    for (i = 0; i < bib_n_libros(b); i++) {
        Libro *l = bib_libro(b, i);
        if (!str_ieq(l->id, id)) {
            continue;
        }
        /* No se puede borrar un libro que esta en la calle. */
        activos = bib_prest_activos_libro(b, id);
        if (activos > 0) {
            if (err != NULL && n > 0) {
                snprintf(err, n, "El libro tiene %d prestamos activos", activos);
            }
            return -1;
        }
        libro_free(l);
        vec_erase(&b->libros, i);
        return 0;
    }
    error(err, n, "Libro no encontrado");
    return -1;
}

/* ------------------------------------------------------------------ */
/* Estudiantes                                                         */
/* ------------------------------------------------------------------ */

int bib_est_guardar(Biblioteca *b, const Estudiante *d, const char *id_editar,
                    char *err, size_t n)
{
    Estudiante *e;
    Estudiante *otro;
    char id[16];
    char e_msg[128];

    /* Validaciones de formato: matricula, nombres, semestre y contacto. */
    if (!val_matricula(d->matricula, e_msg, sizeof(e_msg))) {
        error(err, n, e_msg);
        return -1;
    }
    if (!val_requerido(d->nombres, "Los nombres", err, n)) {
        return -1;
    }
    if (!val_requerido(d->apellidos, "Los apellidos", err, n)) {
        return -1;
    }
    if (d->semestre < 1 || d->semestre > 12) {
        error(err, n, "El semestre debe estar entre 1 y 12");
        return -1;
    }
    /* El contacto es opcional, pero si viene debe ser valido. */
    if (d->email != NULL && d->email[0] != '\0') {
        if (!val_email(d->email, e_msg, sizeof(e_msg))) {
            error(err, n, e_msg);
            return -1;
        }
    }
    if (d->telefono != NULL && d->telefono[0] != '\0') {
        if (!val_telefono(d->telefono, e_msg, sizeof(e_msg))) {
            error(err, n, e_msg);
            return -1;
        }
    }

    /* Unicidad de matricula (sin distinguir mayusculas). */
    otro = bib_est_por_matricula(b, d->matricula);
    if (otro != NULL && (id_editar == NULL || !str_ieq(otro->id, id_editar))) {
        error(err, n, "Matricula ya registrada");
        return -1;
    }

    if (id_editar == NULL || id_editar[0] == '\0') {
        e = est_clonar(d);
        snprintf(id, sizeof(id), "EST-%04d", b->sig_est++);
        poner(&e->id, id);
        if (vec_push(&b->estudiantes, e) != 0) {
            est_free(e);
            error(err, n, "No se pudo agregar el estudiante");
            return -1;
        }
        return 0;
    }

    e = bib_est_por_id(b, id_editar);
    if (e == NULL) {
        error(err, n, "Estudiante no encontrado");
        return -1;
    }
    poner(&e->matricula, d->matricula);
    poner(&e->nombres, d->nombres);
    poner(&e->apellidos, d->apellidos);
    poner(&e->carrera, d->carrera);
    poner(&e->email, d->email);
    poner(&e->telefono, d->telefono);
    e->semestre = d->semestre;
    e->activo = d->activo;
    return 0;
}

int bib_est_eliminar(Biblioteca *b, const char *id, char *err, size_t n)
{
    size_t i;

    for (i = 0; i < bib_n_estudiantes(b); i++) {
        Estudiante *e = bib_estudiante(b, i);
        if (!str_ieq(e->id, id)) {
            continue;
        }
        /* Con historial no se borra: se conserva el registro para auditoria. */
        if (bib_prest_historial_est(b, id) > 0) {
            error(err, n, "El estudiante tiene prestamos registrados; inactivelo en su lugar");
            return -1;
        }
        est_free(e);
        vec_erase(&b->estudiantes, i);
        return 0;
    }
    error(err, n, "Estudiante no encontrado");
    return -1;
}

/* ------------------------------------------------------------------ */
/* Empleados                                                           */
/* ------------------------------------------------------------------ */

int bib_emp_guardar(Biblioteca *b, const Empleado *d, const char *id_editar,
                    char *err, size_t n)
{
    Empleado *e;
    Empleado *otro;
    char id[16];
    char e_msg[128];

    if (!val_requerido(d->codigo, "El codigo", err, n)) {
        return -1;
    }
    if (!val_requerido(d->nombres, "Los nombres", err, n)) {
        return -1;
    }
    if (!val_requerido(d->apellidos, "Los apellidos", err, n)) {
        return -1;
    }
    if (!val_requerido(d->cargo, "El cargo", err, n)) {
        return -1;
    }
    if (d->email != NULL && d->email[0] != '\0') {
        if (!val_email(d->email, e_msg, sizeof(e_msg))) {
            error(err, n, e_msg);
            return -1;
        }
    }
    if (d->telefono != NULL && d->telefono[0] != '\0') {
        if (!val_telefono(d->telefono, e_msg, sizeof(e_msg))) {
            error(err, n, e_msg);
            return -1;
        }
    }

    otro = bib_emp_por_codigo(b, d->codigo);
    if (otro != NULL && (id_editar == NULL || !str_ieq(otro->id, id_editar))) {
        error(err, n, "Codigo ya registrado");
        return -1;
    }

    if (id_editar == NULL || id_editar[0] == '\0') {
        e = emp_clonar(d);
        snprintf(id, sizeof(id), "EMP-%04d", b->sig_emp++);
        poner(&e->id, id);
        if (vec_push(&b->empleados, e) != 0) {
            emp_free(e);
            error(err, n, "No se pudo agregar el empleado");
            return -1;
        }
        return 0;
    }

    e = bib_emp_por_id(b, id_editar);
    if (e == NULL) {
        error(err, n, "Empleado no encontrado");
        return -1;
    }
    poner(&e->codigo, d->codigo);
    poner(&e->nombres, d->nombres);
    poner(&e->apellidos, d->apellidos);
    poner(&e->cargo, d->cargo);
    poner(&e->area, d->area);
    poner(&e->email, d->email);
    poner(&e->telefono, d->telefono);
    e->activo = d->activo;
    return 0;
}

int bib_emp_eliminar(Biblioteca *b, const char *id, char *err, size_t n)
{
    size_t i;

    for (i = 0; i < bib_n_empleados(b); i++) {
        Empleado *e = bib_empleado(b, i);
        if (!str_ieq(e->id, id)) {
            continue;
        }
        if (bib_prest_historial_emp(b, id) > 0) {
            error(err, n, "El empleado registro prestamos; inactivelo en su lugar");
            return -1;
        }
        emp_free(e);
        vec_erase(&b->empleados, i);
        return 0;
    }
    error(err, n, "Empleado no encontrado");
    return -1;
}

/* ------------------------------------------------------------------ */
/* Prestamos                                                           */
/* ------------------------------------------------------------------ */

int bib_prestar(Biblioteca *b, const char *libro_id, const char *est_id,
                const char *emp_id, Fecha hoy, char *err, size_t n)
{
    Libro *l;
    Estudiante *e;
    Empleado *emp;
    Prestamo *p;
    char id[16];
    int activos;

    /* 1. Que existan los tres implicados. */
    l = bib_libro_por_id(b, libro_id);
    if (l == NULL) {
        error(err, n, "Libro no encontrado");
        return -1;
    }
    e = bib_est_por_id(b, est_id);
    if (e == NULL) {
        error(err, n, "Estudiante no encontrado");
        return -1;
    }
    emp = bib_emp_por_id(b, emp_id);
    if (emp == NULL) {
        error(err, n, "Empleado no encontrado");
        return -1;
    }

    /* 2. Estados: nadie inactivo puede participar. */
    if (!e->activo) {
        error(err, n, "El estudiante no esta activo");
        return -1;
    }
    if (!emp->activo) {
        error(err, n, "El empleado no esta activo");
        return -1;
    }

    /* 3. Stock disponible. */
    if (l->disponibles <= 0) {
        error(err, n, "No hay ejemplares disponibles");
        return -1;
    }

    /* 4. La fecha del prestamo no puede ser futura. */
    if (fecha_dif(hoy, fecha_hoy()) > 0) {
        error(err, n, "La fecha del prestamo no puede ser futura");
        return -1;
    }

    /* 5. Limite de prestamos simultaneos por estudiante. */
    activos = bib_prest_activos_est(b, est_id);
    if (activos >= b->cfg.max_prestamos) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "El estudiante alcanzo el limite de %d prestamos activos",
                     b->cfg.max_prestamos);
        }
        return -1;
    }

    /* 6. No se puede tener dos veces el mismo libro. */
    if (bib_prest_duplicado(b, libro_id, est_id) > 0) {
        error(err, n, "El estudiante ya tiene este libro en prestamo");
        return -1;
    }

    /* Todo valido: se crea el prestamo y se descuenta el ejemplar. */
    p = prest_nuevo();
    snprintf(id, sizeof(id), "PRE-%04d", b->sig_pre++);
    poner(&p->id, id);
    poner(&p->libro_id, libro_id);
    poner(&p->estudiante_id, est_id);
    poner(&p->empleado_id, emp_id);
    p->f_prestamo = hoy;
    p->f_limite = fecha_sumar(hoy, b->cfg.dias_prestamo);
    p->devuelto = 0;
    p->f_devolucion.a = 0;
    p->f_devolucion.m = 0;
    p->f_devolucion.d = 0;
    p->multa = 0.0;
    if (vec_push(&b->prestamos, p) != 0) {
        prest_free(p);
        error(err, n, "No se pudo registrar el prestamo");
        return -1;
    }
    l->disponibles--;
    return 0;
}

int bib_devolver(Biblioteca *b, const char *prest_id, Fecha hoy, char *err, size_t n)
{
    Prestamo *p = bib_prest_por_id(b, prest_id);
    Libro *l;
    int retraso;

    if (p == NULL) {
        error(err, n, "Prestamo no encontrado");
        return -1;
    }
    if (p->devuelto) {
        error(err, n, "El prestamo ya fue devuelto");
        return -1;
    }
    /* Una devolucion no puede ocurrir antes de haberse prestado. */
    if (fecha_dif(hoy, p->f_prestamo) < 0) {
        error(err, n, "La devolucion no puede ser anterior al prestamo");
        return -1;
    }

    /* Dias de retraso contra la fecha limite; la multa se fija aqui. */
    retraso = fecha_dif(hoy, p->f_limite);
    if (retraso < 0) {
        retraso = 0;
    }
    p->devuelto = 1;
    p->f_devolucion = hoy;
    p->multa = (double)retraso * b->cfg.multa_por_dia;

    /* Se repone el ejemplar sin pasarse del total. */
    l = bib_libro_por_id(b, p->libro_id);
    if (l != NULL && l->disponibles < l->ejemplares) {
        l->disponibles++;
    }
    return 0;
}

int bib_prest_activos_libro(const Biblioteca *b, const char *libro_id)
{
    size_t i;
    int c = 0;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (!p->devuelto && str_ieq(p->libro_id, libro_id)) {
            c++;
        }
    }
    return c;
}

int bib_prest_activos_est(const Biblioteca *b, const char *est_id)
{
    size_t i;
    int c = 0;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (!p->devuelto && str_ieq(p->estudiante_id, est_id)) {
            c++;
        }
    }
    return c;
}

int bib_prest_historial_libro(const Biblioteca *b, const char *libro_id)
{
    size_t i;
    int c = 0;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (str_ieq(p->libro_id, libro_id)) {
            c++;
        }
    }
    return c;
}

int bib_prest_historial_est(const Biblioteca *b, const char *est_id)
{
    size_t i;
    int c = 0;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (str_ieq(p->estudiante_id, est_id)) {
            c++;
        }
    }
    return c;
}

int bib_prest_historial_emp(const Biblioteca *b, const char *emp_id)
{
    size_t i;
    int c = 0;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (str_ieq(p->empleado_id, emp_id)) {
            c++;
        }
    }
    return c;
}

int bib_prest_duplicado(const Biblioteca *b, const char *libro_id, const char *est_id)
{
    size_t i;

    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = (Prestamo *)vec_at(&b->prestamos, i);
        if (!p->devuelto && str_ieq(p->libro_id, libro_id) &&
            str_ieq(p->estudiante_id, est_id)) {
            return 1;
        }
    }
    return 0;
}

void bib_resumen(Biblioteca *b, Fecha hoy, Resumen *r)
{
    size_t i;

    memset(r, 0, sizeof(*r));
    for (i = 0; i < bib_n_libros(b); i++) {
        Libro *l = bib_libro(b, i);
        r->libros++;
        r->ejemplares += l->ejemplares;
        r->disponibles += l->disponibles;
    }
    for (i = 0; i < bib_n_estudiantes(b); i++) {
        Estudiante *e = bib_estudiante(b, i);
        r->estudiantes++;
        if (e->activo) {
            r->estudiantes_activos++;
        }
    }
    for (i = 0; i < bib_n_empleados(b); i++) {
        Empleado *e = bib_empleado(b, i);
        r->empleados++;
        if (e->activo) {
            r->empleados_activos++;
        }
    }
    for (i = 0; i < bib_n_prestamos(b); i++) {
        Prestamo *p = bib_prestamo(b, i);
        if (p->devuelto) {
            r->devueltos++;
            r->multa_cobrada += p->multa;
        } else {
            r->prestamos_activos++;
            if (prest_vencido(p, hoy)) {
                r->vencidos++;
                r->multa_pendiente += prest_multa(p, hoy, b->cfg.multa_por_dia);
            }
        }
    }
}

int bib_recalcular_disponibles(Biblioteca *b)
{
    size_t i;
    int cambios = 0;

    for (i = 0; i < bib_n_libros(b); i++) {
        Libro *l = bib_libro(b, i);
        int activos = bib_prest_activos_libro(b, l->id);
        /* El stock disponible es una consecuencia de los prestamos activos. */
        int esperado = l->ejemplares - activos;
        if (esperado < 0) {
            esperado = 0;
        }
        if (esperado > l->ejemplares) {
            esperado = l->ejemplares;
        }
        if (l->disponibles != esperado) {
            l->disponibles = esperado;
            cambios++;
        }
    }
    return cambios;
}

/* Extrae el numero final de un id con formato PREFIJO-0001. */
static int numero_de_id(const char *id)
{
    const char *guion;

    if (id == NULL) {
        return 0;
    }
    guion = strchr(id, '-');
    if (guion == NULL) {
        return 0;
    }
    return atoi(guion + 1);
}

void bib_actualizar_correlativos(Biblioteca *b)
{
    size_t i;
    int max;

    /* Tras cargar un archivo, el siguiente id debe continuar el maximo visto. */
    max = 0;
    for (i = 0; i < bib_n_libros(b); i++) {
        int v = numero_de_id(bib_libro(b, i)->id);
        if (v > max) {
            max = v;
        }
    }
    b->sig_libro = max + 1;

    max = 0;
    for (i = 0; i < bib_n_estudiantes(b); i++) {
        int v = numero_de_id(bib_estudiante(b, i)->id);
        if (v > max) {
            max = v;
        }
    }
    b->sig_est = max + 1;

    max = 0;
    for (i = 0; i < bib_n_empleados(b); i++) {
        int v = numero_de_id(bib_empleado(b, i)->id);
        if (v > max) {
            max = v;
        }
    }
    b->sig_emp = max + 1;

    max = 0;
    for (i = 0; i < bib_n_prestamos(b); i++) {
        int v = numero_de_id(bib_prestamo(b, i)->id);
        if (v > max) {
            max = v;
        }
    }
    b->sig_pre = max + 1;
}
