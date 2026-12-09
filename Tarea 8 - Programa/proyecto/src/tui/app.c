/*
 * app.c - Estado, acciones y teclado de la aplicacion.
 *
 * Este archivo no dibuja nada: interpreta las teclas, aplica las reglas del
 * dominio y mantiene el estado de navegacion. El dibujo vive en app_vista.c.
 *
 * Flujo general de una tecla:
 *   1. Si hay un modal abierto, la tecla va al modal.
 *   2. Si no, se atienden los atajos globales (F1, F10, Alt+1..7).
 *   3. Finalmente se delega en la seccion activa (inicio, lista, reportes).
 */

#include "tui/app_interno.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "core/validacion.h"
#include "persist/almacen.h"
#include "tui/estilo.h"
#include "tui/teclas.h"
#include "util/mem.h"
#include "util/str.h"

/* ------------------------------------------------------------------ */
/* Utilidades basicas                                                  */
/* ------------------------------------------------------------------ */

void app_poner(char **dst, const char *src)
{
    /* Se libera el texto anterior antes de guardar el nuevo. */
    mem_free(*dst);
    *dst = (src == NULL) ? NULL : str_dup(src);
}

void app_aviso(App *a, const char *msg, int error)
{
    if (a == NULL) {
        return;
    }
    snprintf(a->aviso, sizeof(a->aviso), "%s", msg == NULL ? "" : msg);
    a->aviso_error = error ? 1 : 0;
}

/* Hora local en formato HH:MM para la barra de estado. */
static void hora_actual(char *buf, size_t n)
{
    time_t t = time(NULL);
    struct tm *tm_local = localtime(&t);

    if (tm_local == NULL) {
        snprintf(buf, n, "--:--");
        return;
    }
    snprintf(buf, n, "%02d:%02d", tm_local->tm_hour, tm_local->tm_min);
}

int app_guardar(App *a)
{
    char err[300];

    if (almacen_guardar(a->dir, a->bib, err, sizeof(err)) == 0) {
        hora_actual(a->guardado, sizeof(a->guardado));
        return 0;
    }
    app_aviso(a, err, 1);
    return -1;
}

/* Convierte una letra ASCII a minuscula sin depender del locale. */
static int bajar(int c)
{
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 'a';
    }
    return c;
}

/* Borra el ultimo caracter UTF-8 de una cadena (no un byte suelto). */
static void quitar_ultimo(char *s)
{
    size_t n = strlen(s);

    if (n == 0) {
        return;
    }
    n--;
    while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) {
        n--;
    }
    s[n] = '\0';
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

App *app_nueva(const char *dir)
{
    App *a = (App *)mem_calloc(1, sizeof(App));
    char aviso[400];
    int leidos;

    a->bib = bib_nueva();
    str_copiar(a->dir, sizeof(a->dir), (dir == NULL || dir[0] == '\0')
                                            ? "data/biblioteca"
                                            : dir);
    aviso[0] = '\0';
    leidos = almacen_cargar(a->dir, a->bib, aviso, sizeof(aviso));

    a->seccion = SEC_INICIO;
    a->foco = 0;
    a->prest_filtro = 0;
    a->rep_tab = 0;
    a->modal = MODAL_NINGUNO;
    a->form.campo_error = -1;
    snprintf(a->guardado, sizeof(a->guardado), "--:--");

    if (leidos == 0) {
        /*
         * Primer arranque: almacen_cargar genero la semilla en memoria. Se
         * escribe de inmediato para que el usuario vea archivos reales.
         */
        (void)app_guardar(a);
    } else {
        hora_actual(a->guardado, sizeof(a->guardado));
    }
    if (aviso[0] != '\0') {
        app_aviso(a, aviso, 0);
    }
    return a;
}

void app_free(App *a)
{
    if (a == NULL) {
        return;
    }
    /*
     * Si el cierre no paso por la confirmacion, se intenta guardar una ultima
     * vez. Nunca se pierde el trabajo de una sesion normal.
     */
    if (!a->salir) {
        (void)app_guardar(a);
    }
    bib_free(a->bib);
    mem_free(a);
}

int app_salir(const App *a)
{
    return a != NULL && a->salir;
}

void app_ir(App *a, Seccion s)
{
    if (a == NULL || s < 0 || s >= SEC_N) {
        return;
    }
    a->seccion = s;
    a->foco = 0;
    a->buscando = 0;
    a->busqueda[0] = '\0';
    if (s == SEC_REPORTES) {
        a->rep_scroll = 0;
    }
    app_ajustar(a);
}

/* ------------------------------------------------------------------ */
/* Filtros y seleccion                                                 */
/* ------------------------------------------------------------------ */

static int libro_coincide(const Libro *l, const char *q)
{
    if (q == NULL || q[0] == '\0') {
        return 1;
    }
    return str_contiene(l->id, q) || str_contiene(l->titulo, q) ||
           str_contiene(l->autor, q) || str_contiene(l->isbn, q) ||
           str_contiene(l->categoria, q);
}

static int est_coincide(const Estudiante *e, const char *q)
{
    if (q == NULL || q[0] == '\0') {
        return 1;
    }
    return str_contiene(e->id, q) || str_contiene(e->matricula, q) ||
           str_contiene(e->nombres, q) || str_contiene(e->apellidos, q) ||
           str_contiene(e->carrera, q);
}

static int emp_coincide(const Empleado *e, const char *q)
{
    if (q == NULL || q[0] == '\0') {
        return 1;
    }
    return str_contiene(e->id, q) || str_contiene(e->codigo, q) ||
           str_contiene(e->nombres, q) || str_contiene(e->apellidos, q) ||
           str_contiene(e->cargo, q) || str_contiene(e->area, q);
}

static int prest_coincide(App *a, const Prestamo *p, const char *q)
{
    Libro *l;
    Estudiante *e;
    const char *estado;

    if (q == NULL || q[0] == '\0') {
        return 1;
    }
    l = bib_libro_por_id(a->bib, p->libro_id);
    e = bib_est_por_id(a->bib, p->estudiante_id);
    estado = prest_estado(p, fecha_hoy());
    return str_contiene(p->id, q) ||
           (l != NULL && str_contiene(l->titulo, q)) ||
           (e != NULL && (str_contiene(e->nombres, q) ||
                          str_contiene(e->apellidos, q) ||
                          str_contiene(e->matricula, q))) ||
           str_contiene(estado, q);
}

int app_n_libros(App *a)
{
    int i;
    int n = 0;
    int total = (int)bib_n_libros(a->bib);

    for (i = 0; i < total; i++) {
        if (libro_coincide(bib_libro(a->bib, (size_t)i), a->busqueda)) {
            n++;
        }
    }
    return n;
}

Libro *app_libro_i(App *a, int idx)
{
    int i;
    int k = 0;
    int total = (int)bib_n_libros(a->bib);

    for (i = 0; i < total; i++) {
        Libro *l = bib_libro(a->bib, (size_t)i);
        if (!libro_coincide(l, a->busqueda)) {
            continue;
        }
        if (k == idx) {
            return l;
        }
        k++;
    }
    return NULL;
}

int app_n_estudiantes(App *a)
{
    int i;
    int n = 0;
    int total = (int)bib_n_estudiantes(a->bib);

    for (i = 0; i < total; i++) {
        if (est_coincide(bib_estudiante(a->bib, (size_t)i), a->busqueda)) {
            n++;
        }
    }
    return n;
}

Estudiante *app_est_i(App *a, int idx)
{
    int i;
    int k = 0;
    int total = (int)bib_n_estudiantes(a->bib);

    for (i = 0; i < total; i++) {
        Estudiante *e = bib_estudiante(a->bib, (size_t)i);
        if (!est_coincide(e, a->busqueda)) {
            continue;
        }
        if (k == idx) {
            return e;
        }
        k++;
    }
    return NULL;
}

int app_n_empleados(App *a)
{
    int i;
    int n = 0;
    int total = (int)bib_n_empleados(a->bib);

    for (i = 0; i < total; i++) {
        if (emp_coincide(bib_empleado(a->bib, (size_t)i), a->busqueda)) {
            n++;
        }
    }
    return n;
}

Empleado *app_emp_i(App *a, int idx)
{
    int i;
    int k = 0;
    int total = (int)bib_n_empleados(a->bib);

    for (i = 0; i < total; i++) {
        Empleado *e = bib_empleado(a->bib, (size_t)i);
        if (!emp_coincide(e, a->busqueda)) {
            continue;
        }
        if (k == idx) {
            return e;
        }
        k++;
    }
    return NULL;
}

int app_n_prestamos(App *a)
{
    int i;
    int n = 0;
    int total = (int)bib_n_prestamos(a->bib);

    for (i = 0; i < total; i++) {
        Prestamo *p = bib_prestamo(a->bib, (size_t)i);
        if (a->prest_filtro == 0 && p->devuelto) {
            continue;
        }
        if (a->prest_filtro == 2 && !p->devuelto) {
            continue;
        }
        if (prest_coincide(a, p, a->busqueda)) {
            n++;
        }
    }
    return n;
}

Prestamo *app_prest_i(App *a, int idx)
{
    int i;
    int k = 0;
    int total = (int)bib_n_prestamos(a->bib);

    for (i = 0; i < total; i++) {
        Prestamo *p = bib_prestamo(a->bib, (size_t)i);
        if (a->prest_filtro == 0 && p->devuelto) {
            continue;
        }
        if (a->prest_filtro == 2 && !p->devuelto) {
            continue;
        }
        if (!prest_coincide(a, p, a->busqueda)) {
            continue;
        }
        if (k == idx) {
            return p;
        }
        k++;
    }
    return NULL;
}

int app_total(App *a)
{
    switch (a->seccion) {
    case SEC_INICIO:
        return 6;
    case SEC_LIBROS:
        return app_n_libros(a);
    case SEC_ESTUDIANTES:
        return app_n_estudiantes(a);
    case SEC_EMPLEADOS:
        return app_n_empleados(a);
    case SEC_PRESTAMOS:
        return app_n_prestamos(a);
    case SEC_REPORTES:
        return 5;
    case SEC_AYUDA:
    default:
        return 0;
    }
}

void app_ajustar(App *a)
{
    int total;

    if (a == NULL) {
        return;
    }
    total = app_total(a);
    if (total <= 0) {
        a->sel[a->seccion] = 0;
        return;
    }
    if (a->sel[a->seccion] < 0) {
        a->sel[a->seccion] = 0;
    }
    if (a->sel[a->seccion] >= total) {
        a->sel[a->seccion] = total - 1;
    }
}

Libro *app_libro_sel(App *a)
{
    return app_libro_i(a, a->sel[SEC_LIBROS]);
}

Estudiante *app_est_sel(App *a)
{
    return app_est_i(a, a->sel[SEC_ESTUDIANTES]);
}

Empleado *app_emp_sel(App *a)
{
    return app_emp_i(a, a->sel[SEC_EMPLEADOS]);
}

Prestamo *app_prest_sel(App *a)
{
    return app_prest_i(a, a->sel[SEC_PRESTAMOS]);
}

const char *app_titulo_libro(App *a, const char *id)
{
    Libro *l = bib_libro_por_id(a->bib, id);
    return l == NULL ? "(libro desconocido)" : l->titulo;
}

void app_nombre_estudiante(App *a, const char *id, char *buf, size_t n)
{
    Estudiante *e = bib_est_por_id(a->bib, id);

    if (e == NULL) {
        snprintf(buf, n, "(estudiante desconocido)");
        return;
    }
    snprintf(buf, n, "%s %s", e->nombres, e->apellidos);
}

void app_nombre_empleado(App *a, const char *id, char *buf, size_t n)
{
    Empleado *e = bib_emp_por_id(a->bib, id);

    if (e == NULL) {
        snprintf(buf, n, "(empleado desconocido)");
        return;
    }
    snprintf(buf, n, "%s %s", e->nombres, e->apellidos);
}

/* ------------------------------------------------------------------ */
/* Formularios                                                         */
/* ------------------------------------------------------------------ */

/* Deja el formulario listo para capturar datos. */
static void form_iniciar(App *a, FormTipo tipo, const char *id_editar)
{
    Formulario *f = &a->form;

    memset(f, 0, sizeof(*f));
    f->activo = 1;
    f->tipo = tipo;
    f->campo_error = -1;
    f->es_nuevo = (id_editar == NULL || id_editar[0] == '\0');
    str_copiar(f->id_editar, sizeof(f->id_editar),
               id_editar == NULL ? "" : id_editar);
    a->modal = MODAL_FORM;
}

/* Agrega un campo al formulario actual. */
static void form_agregar(Formulario *f, const char *etiqueta, const char *valor,
                         int max, int tipo)
{
    CampoForm *c;

    if (f->n >= FORM_MAX) {
        return;
    }
    c = &f->campos[f->n++];
    str_copiar(c->etiqueta, sizeof(c->etiqueta), etiqueta);
    str_copiar(c->valor, sizeof(c->valor), valor == NULL ? "" : valor);
    c->max = max;
    c->tipo = tipo;
}

void app_form_libro(App *a, const Libro *l)
{
    char anio[12];
    char ejemplares[12];

    form_iniciar(a, FORM_LIBRO, l == NULL ? NULL : l->id);
    if (l == NULL) {
        snprintf(anio, sizeof(anio), "%d", fecha_hoy().a);
        snprintf(ejemplares, sizeof(ejemplares), "1");
    } else {
        snprintf(anio, sizeof(anio), "%d", l->anio);
        snprintf(ejemplares, sizeof(ejemplares), "%d", l->ejemplares);
    }
    form_agregar(&a->form, "ISBN (opcional)", l == NULL ? "" : l->isbn, 20,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Titulo", l == NULL ? "" : l->titulo, 120, CAMPO_TEXTO);
    form_agregar(&a->form, "Autor", l == NULL ? "" : l->autor, 80, CAMPO_TEXTO);
    form_agregar(&a->form, "Editorial", l == NULL ? "" : l->editorial, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Anio", anio, 4, CAMPO_ENTERO);
    form_agregar(&a->form, "Categoria", l == NULL ? "" : l->categoria, 40,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Ubicacion", l == NULL ? "" : l->ubicacion, 20,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Ejemplares", ejemplares, 4, CAMPO_ENTERO);
}

void app_form_estudiante(App *a, const Estudiante *e)
{
    char semestre[8];

    form_iniciar(a, FORM_ESTUDIANTE, e == NULL ? NULL : e->id);
    snprintf(semestre, sizeof(semestre), "%d", e == NULL ? 1 : e->semestre);
    form_agregar(&a->form, "Matricula", e == NULL ? "" : e->matricula, 20,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Nombres", e == NULL ? "" : e->nombres, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Apellidos", e == NULL ? "" : e->apellidos, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Carrera", e == NULL ? "" : e->carrera, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Semestre", semestre, 2, CAMPO_ENTERO);
    form_agregar(&a->form, "Correo", e == NULL ? "" : e->email, 80, CAMPO_TEXTO);
    form_agregar(&a->form, "Telefono", e == NULL ? "" : e->telefono, 20,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Activo (S/N)", (e == NULL || e->activo) ? "S" : "N", 2,
                 CAMPO_TEXTO);
}

void app_form_empleado(App *a, const Empleado *e)
{
    form_iniciar(a, FORM_EMPLEADO, e == NULL ? NULL : e->id);
    form_agregar(&a->form, "Codigo", e == NULL ? "" : e->codigo, 20, CAMPO_TEXTO);
    form_agregar(&a->form, "Nombres", e == NULL ? "" : e->nombres, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Apellidos", e == NULL ? "" : e->apellidos, 60,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Cargo", e == NULL ? "" : e->cargo, 40, CAMPO_TEXTO);
    form_agregar(&a->form, "Area", e == NULL ? "" : e->area, 40, CAMPO_TEXTO);
    form_agregar(&a->form, "Correo", e == NULL ? "" : e->email, 80, CAMPO_TEXTO);
    form_agregar(&a->form, "Telefono", e == NULL ? "" : e->telefono, 20,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Activo (S/N)", (e == NULL || e->activo) ? "S" : "N", 2,
                 CAMPO_TEXTO);
}

/* Primer empleado activo: se usa como valor comodo al crear un prestamo. */
static const char *primer_empleado_activo(App *a)
{
    int i;
    int total = (int)bib_n_empleados(a->bib);

    for (i = 0; i < total; i++) {
        Empleado *e = bib_empleado(a->bib, (size_t)i);
        if (e->activo) {
            return e->id;
        }
    }
    return "";
}

void app_form_prestamo(App *a, const char *libro_id, const char *est_id,
                       const char *emp_id)
{
    char fecha[16];
    const char *empleado = emp_id;

    if (empleado == NULL || empleado[0] == '\0') {
        empleado = primer_empleado_activo(a);
    }
    fecha_fmt(fecha_hoy(), fecha, sizeof(fecha));
    form_iniciar(a, FORM_PRESTAMO, NULL);
    form_agregar(&a->form, "Libro (ID)", libro_id == NULL ? "" : libro_id, 16,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Estudiante (ID)", est_id == NULL ? "" : est_id, 16,
                 CAMPO_TEXTO);
    form_agregar(&a->form, "Empleado (ID)", empleado, 16, CAMPO_TEXTO);
    form_agregar(&a->form, "Fecha (AAAA-MM-DD)", fecha, 10, CAMPO_TEXTO);
    form_agregar(&a->form, "Observaciones", "", 80, CAMPO_TEXTO);
}

/* Traduce el mensaje del dominio al campo que lo origino. */
static int campo_error_para(FormTipo tipo, const char *msg)
{
    if (msg == NULL) {
        return -1;
    }
    if (tipo == FORM_LIBRO) {
        if (str_contiene(msg, "isbn")) return 0;
        if (str_contiene(msg, "titulo")) return 1;
        if (str_contiene(msg, "autor")) return 2;
        if (str_contiene(msg, "anio")) return 4;
        if (str_contiene(msg, "ejemplar")) return 7;
    } else if (tipo == FORM_ESTUDIANTE) {
        if (str_contiene(msg, "matricula")) return 0;
        if (str_contiene(msg, "nombres")) return 1;
        if (str_contiene(msg, "apellidos")) return 2;
        if (str_contiene(msg, "semestre")) return 4;
        if (str_contiene(msg, "correo")) return 5;
        if (str_contiene(msg, "telefono")) return 6;
    } else if (tipo == FORM_EMPLEADO) {
        if (str_contiene(msg, "codigo")) return 0;
        if (str_contiene(msg, "nombres")) return 1;
        if (str_contiene(msg, "apellidos")) return 2;
        if (str_contiene(msg, "cargo")) return 3;
        if (str_contiene(msg, "correo")) return 5;
        if (str_contiene(msg, "telefono")) return 6;
    } else if (tipo == FORM_PRESTAMO) {
        if (str_contiene(msg, "libro")) return 0;
        if (str_contiene(msg, "estudiante")) return 1;
        if (str_contiene(msg, "empleado")) return 2;
        if (str_contiene(msg, "fecha")) return 3;
    }
    return -1;
}

static void form_error(App *a, int campo, const char *msg)
{
    snprintf(a->form.error, sizeof(a->form.error), "%s", msg == NULL ? "" : msg);
    a->form.campo_error = campo;
}

/* Cierra el formulario, guarda y deja el aviso de exito. */
static void form_ok(App *a, const char *msg, Seccion seccion_nueva)
{
    int nuevo = a->form.es_nuevo;

    a->modal = MODAL_NINGUNO;
    if (app_guardar(a) != 0) {
        return; /* app_guardar ya dejo el aviso de error */
    }
    if (nuevo && seccion_nueva == a->seccion) {
        a->buscando = 0;
        a->busqueda[0] = '\0';
        a->sel[a->seccion] = app_total(a) - 1;
    }
    app_aviso(a, msg, 0);
}

/* Interpreta S/SI/1 o N/NO/0. Devuelve 0 si el texto no es valido. */
static int valor_activo(const char *s, int *out)
{
    if (str_ieq(s, "s") || str_ieq(s, "si") || strcmp(s, "1") == 0) {
        *out = 1;
        return 1;
    }
    if (str_ieq(s, "n") || str_ieq(s, "no") || strcmp(s, "0") == 0) {
        *out = 0;
        return 1;
    }
    return 0;
}

static void guardar_form(App *a)
{
    Formulario *f = &a->form;
    char err[300];

    if (f->tipo == FORM_LIBRO) {
        Libro *l = libro_nuevo();
        int anio = 0;
        int ejemplares = 0;
        int r;

        app_poner(&l->isbn, f->campos[0].valor);
        app_poner(&l->titulo, f->campos[1].valor);
        app_poner(&l->autor, f->campos[2].valor);
        app_poner(&l->editorial, f->campos[3].valor);
        app_poner(&l->categoria, f->campos[5].valor);
        app_poner(&l->ubicacion, f->campos[6].valor);
        if (!val_entero(f->campos[4].valor, 0, 2100, &anio, err, sizeof(err))) {
            form_error(a, 4, err);
            libro_free(l);
            return;
        }
        if (!val_entero(f->campos[7].valor, 1, 9999, &ejemplares, err,
                        sizeof(err))) {
            form_error(a, 7, err);
            libro_free(l);
            return;
        }
        l->anio = anio;
        l->ejemplares = ejemplares;
        l->disponibles = ejemplares;
        r = bib_libro_guardar(a->bib, l,
                              f->es_nuevo ? NULL : f->id_editar, err,
                              sizeof(err));
        libro_free(l);
        if (r == 0) {
            form_ok(a, "Libro guardado", SEC_LIBROS);
        } else {
            form_error(a, campo_error_para(FORM_LIBRO, err), err);
        }
        return;
    }

    if (f->tipo == FORM_ESTUDIANTE) {
        Estudiante *e = est_nuevo();
        int semestre = 0;
        int activo = 1;
        int r;

        app_poner(&e->matricula, f->campos[0].valor);
        app_poner(&e->nombres, f->campos[1].valor);
        app_poner(&e->apellidos, f->campos[2].valor);
        app_poner(&e->carrera, f->campos[3].valor);
        app_poner(&e->email, f->campos[5].valor);
        app_poner(&e->telefono, f->campos[6].valor);
        if (!val_entero(f->campos[4].valor, 1, 12, &semestre, err,
                        sizeof(err))) {
            form_error(a, 4, err);
            est_free(e);
            return;
        }
        if (!valor_activo(f->campos[7].valor, &activo)) {
            form_error(a, 7, "Use S para activo o N para inactivo");
            est_free(e);
            return;
        }
        e->semestre = semestre;
        e->activo = activo;
        r = bib_est_guardar(a->bib, e, f->es_nuevo ? NULL : f->id_editar, err,
                            sizeof(err));
        est_free(e);
        if (r == 0) {
            form_ok(a, "Estudiante guardado", SEC_ESTUDIANTES);
        } else {
            form_error(a, campo_error_para(FORM_ESTUDIANTE, err), err);
        }
        return;
    }

    if (f->tipo == FORM_EMPLEADO) {
        Empleado *e = emp_nuevo();
        int activo = 1;
        int r;

        app_poner(&e->codigo, f->campos[0].valor);
        app_poner(&e->nombres, f->campos[1].valor);
        app_poner(&e->apellidos, f->campos[2].valor);
        app_poner(&e->cargo, f->campos[3].valor);
        app_poner(&e->area, f->campos[4].valor);
        app_poner(&e->email, f->campos[5].valor);
        app_poner(&e->telefono, f->campos[6].valor);
        if (!valor_activo(f->campos[7].valor, &activo)) {
            form_error(a, 7, "Use S para activo o N para inactivo");
            emp_free(e);
            return;
        }
        e->activo = activo;
        r = bib_emp_guardar(a->bib, e, f->es_nuevo ? NULL : f->id_editar, err,
                            sizeof(err));
        emp_free(e);
        if (r == 0) {
            form_ok(a, "Empleado guardado", SEC_EMPLEADOS);
        } else {
            form_error(a, campo_error_para(FORM_EMPLEADO, err), err);
        }
        return;
    }

    if (f->tipo == FORM_PRESTAMO) {
        Fecha fecha;
        int r;

        if (!fecha_parse(f->campos[3].valor, &fecha)) {
            form_error(a, 3, "Use el formato AAAA-MM-DD");
            return;
        }
        r = bib_prestar(a->bib, f->campos[0].valor, f->campos[1].valor,
                        f->campos[2].valor, fecha, err, sizeof(err));
        if (r == 0) {
            Prestamo *p = bib_prestamo(a->bib, bib_n_prestamos(a->bib) - 1);
            app_poner(&p->obs, f->campos[4].valor);
            form_ok(a, "Prestamo registrado", SEC_PRESTAMOS);
        } else {
            form_error(a, campo_error_para(FORM_PRESTAMO, err), err);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Acciones de la lista                                                */
/* ------------------------------------------------------------------ */

static void accion_editar(App *a)
{
    if (a->seccion == SEC_LIBROS) {
        Libro *l = app_libro_sel(a);
        if (l == NULL) {
            app_aviso(a, "No hay libros para editar", 1);
            return;
        }
        app_form_libro(a, l);
    } else if (a->seccion == SEC_ESTUDIANTES) {
        Estudiante *e = app_est_sel(a);
        if (e == NULL) {
            app_aviso(a, "No hay estudiantes para editar", 1);
            return;
        }
        app_form_estudiante(a, e);
    } else if (a->seccion == SEC_EMPLEADOS) {
        Empleado *e = app_emp_sel(a);
        if (e == NULL) {
            app_aviso(a, "No hay empleados para editar", 1);
            return;
        }
        app_form_empleado(a, e);
    } else if (a->seccion == SEC_PRESTAMOS) {
        app_aviso(a, "Los prestamos no se editan; use Devolver", 1);
    }
}

static void accion_eliminar(App *a)
{
    if (a->seccion == SEC_LIBROS) {
        Libro *l = app_libro_sel(a);
        if (l == NULL) {
            app_aviso(a, "No hay libro seleccionado", 1);
            return;
        }
        snprintf(a->modal_titulo, sizeof(a->modal_titulo), "Eliminar libro");
        snprintf(a->modal_msg, sizeof(a->modal_msg),
                 "Se eliminara \"%s\". Esta accion no se puede deshacer.", l->titulo);
        str_copiar(a->modal_id, sizeof(a->modal_id), l->id);
    } else if (a->seccion == SEC_ESTUDIANTES) {
        Estudiante *e = app_est_sel(a);
        if (e == NULL) {
            app_aviso(a, "No hay estudiante seleccionado", 1);
            return;
        }
        snprintf(a->modal_titulo, sizeof(a->modal_titulo), "Eliminar estudiante");
        snprintf(a->modal_msg, sizeof(a->modal_msg),
                 "Se eliminara a %s %s (%s).", e->nombres, e->apellidos,
                 e->matricula);
        str_copiar(a->modal_id, sizeof(a->modal_id), e->id);
    } else if (a->seccion == SEC_EMPLEADOS) {
        Empleado *e = app_emp_sel(a);
        if (e == NULL) {
            app_aviso(a, "No hay empleado seleccionado", 1);
            return;
        }
        snprintf(a->modal_titulo, sizeof(a->modal_titulo), "Eliminar empleado");
        snprintf(a->modal_msg, sizeof(a->modal_msg),
                 "Se eliminara a %s %s (%s).", e->nombres, e->apellidos, e->codigo);
        str_copiar(a->modal_id, sizeof(a->modal_id), e->id);
    } else {
        app_aviso(a, "Esta seccion no permite eliminar registros", 1);
        return;
    }
    a->modal = MODAL_ELIMINAR;
    a->modal_sel = 0;
}

static void accion_prestar(App *a)
{
    if (a->seccion == SEC_LIBROS) {
        Libro *l = app_libro_sel(a);
        if (l == NULL) {
            app_aviso(a, "No hay libro seleccionado", 1);
            return;
        }
        app_form_prestamo(a, l->id, NULL, NULL);
    } else if (a->seccion == SEC_ESTUDIANTES) {
        Estudiante *e = app_est_sel(a);
        if (e == NULL) {
            app_aviso(a, "No hay estudiante seleccionado", 1);
            return;
        }
        app_form_prestamo(a, NULL, e->id, NULL);
    } else if (a->seccion == SEC_EMPLEADOS) {
        Empleado *e = app_emp_sel(a);
        app_form_prestamo(a, NULL, NULL, e == NULL ? NULL : e->id);
    } else if (a->seccion == SEC_PRESTAMOS) {
        app_form_prestamo(a, NULL, NULL, NULL);
    } else {
        app_aviso(a, "Abra Libros, Estudiantes o Prestamos para prestar", 1);
    }
}

static void accion_devolver(App *a)
{
    Prestamo *p;
    char est[120];
    double multa;

    if (a->seccion != SEC_PRESTAMOS) {
        app_aviso(a, "Seleccione un prestamo para devolverlo", 1);
        return;
    }
    p = app_prest_sel(a);
    if (p == NULL) {
        app_aviso(a, "No hay prestamo seleccionado", 1);
        return;
    }
    if (p->devuelto) {
        app_aviso(a, "Ese prestamo ya fue devuelto", 1);
        return;
    }
    app_nombre_estudiante(a, p->estudiante_id, est, sizeof(est));
    multa = prest_multa(p, fecha_hoy(), a->bib->cfg.multa_por_dia);
    snprintf(a->modal_titulo, sizeof(a->modal_titulo), "Registrar devolucion");
    snprintf(a->modal_msg, sizeof(a->modal_msg),
             "Libro: %s\nEstudiante: %s\nMulta estimada: %s %.2f",
             app_titulo_libro(a, p->libro_id), est, a->bib->cfg.moneda, multa);
    str_copiar(a->modal_id, sizeof(a->modal_id), p->id);
    a->modal = MODAL_DEVOLVER;
    a->modal_sel = 0;
}

static void accion_salir(App *a)
{
    snprintf(a->modal_titulo, sizeof(a->modal_titulo), "Salir de la aplicacion");
    snprintf(a->modal_msg, sizeof(a->modal_msg),
             "Los cambios ya guardados se conservan. Desea cerrar la biblioteca?");
    a->modal = MODAL_SALIR;
    a->modal_sel = 0;
}

/* Ejecuta la accion confirmada en el modal. */
static void confirmar_accion(App *a)
{
    char err[300];

    if (a->modal == MODAL_ELIMINAR) {
        int r = -1;

        if (a->seccion == SEC_LIBROS) {
            r = bib_libro_eliminar(a->bib, a->modal_id, err, sizeof(err));
        } else if (a->seccion == SEC_ESTUDIANTES) {
            r = bib_est_eliminar(a->bib, a->modal_id, err, sizeof(err));
        } else if (a->seccion == SEC_EMPLEADOS) {
            r = bib_emp_eliminar(a->bib, a->modal_id, err, sizeof(err));
        }
        a->modal = MODAL_NINGUNO;
        if (r == 0) {
            if (app_guardar(a) == 0) {
                app_aviso(a, "Registro eliminado", 0);
            }
            app_ajustar(a);
        } else {
            app_aviso(a, err, 1);
        }
        return;
    }

    if (a->modal == MODAL_DEVOLVER) {
        double multa = 0.0;
        int r;

        {
            Prestamo *p = bib_prest_por_id(a->bib, a->modal_id);
            if (p != NULL) {
                multa = prest_multa(p, fecha_hoy(), a->bib->cfg.multa_por_dia);
            }
        }
        r = bib_devolver(a->bib, a->modal_id, fecha_hoy(), err, sizeof(err));
        a->modal = MODAL_NINGUNO;
        if (r == 0) {
            char msg[220];
            if (app_guardar(a) == 0) {
                snprintf(msg, sizeof(msg), "Devolucion registrada. Multa: %s %.2f",
                         a->bib->cfg.moneda, multa);
                app_aviso(a, msg, 0);
            }
            app_ajustar(a);
        } else {
            app_aviso(a, err, 1);
        }
        return;
    }

    if (a->modal == MODAL_SALIR) {
        a->modal = MODAL_NINGUNO;
        if (app_guardar(a) == 0) {
            a->salir = 1;
        }
        return;
    }
}

int app_rep_total(App *a)
{
    int i;
    int n = 0;
    int total;
    Fecha hoy = fecha_hoy();

    if (a->rep_tab == 0) {
        return 1;
    }
    if (a->rep_tab == 1) {
        total = (int)bib_n_prestamos(a->bib);
        for (i = 0; i < total; i++) {
            if (prest_vencido(bib_prestamo(a->bib, (size_t)i), hoy)) {
                n++;
            }
        }
        return n;
    }
    if (a->rep_tab == 2) {
        total = (int)bib_n_libros(a->bib);
        for (i = 0; i < total; i++) {
            if (bib_libro(a->bib, (size_t)i)->disponibles > 0) {
                n++;
            }
        }
        return n;
    }
    if (a->rep_tab == 3) {
        return (int)bib_n_prestamos(a->bib);
    }
    total = (int)bib_n_prestamos(a->bib);
    for (i = 0; i < total; i++) {
        Prestamo *p = bib_prestamo(a->bib, (size_t)i);
        if (prest_multa(p, hoy, a->bib->cfg.multa_por_dia) > 0.0) {
            n++;
        }
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* Teclado                                                             */
/* ------------------------------------------------------------------ */

/* 1 si la seccion actual es una lista con busqueda y seleccion. */
static int es_lista(Seccion s)
{
    return s == SEC_LIBROS || s == SEC_ESTUDIANTES || s == SEC_EMPLEADOS ||
           s == SEC_PRESTAMOS;
}

/* Mueve la seleccion dentro de la lista actual, sin salir de los limites. */
static void mover_seleccion(App *a, int delta)
{
    int total = app_total(a);
    int s;

    if (total <= 0) {
        a->sel[a->seccion] = 0;
        return;
    }
    s = a->sel[a->seccion] + delta;
    if (s < 0) {
        s = 0;
    }
    if (s >= total) {
        s = total - 1;
    }
    a->sel[a->seccion] = s;
}

/* Teclas mientras el buscador esta activo. */
static void tecla_busqueda(App *a, Tecla t)
{
    if (t.codigo == T_ESC) {
        a->buscando = 0;
        a->busqueda[0] = '\0';
        a->sel[a->seccion] = 0;
        app_ajustar(a);
        return;
    }
    if (t.codigo == T_ENTER) {
        a->buscando = 0; /* conserva el filtro escrito */
        return;
    }
    if (t.codigo == T_BACKSPACE) {
        quitar_ultimo(a->busqueda);
        a->sel[a->seccion] = 0;
        app_ajustar(a);
        return;
    }
    if (t.codigo == T_UP) {
        mover_seleccion(a, -1);
        return;
    }
    if (t.codigo == T_DOWN) {
        mover_seleccion(a, 1);
        return;
    }
    if (t.codigo == T_HOME) {
        a->sel[a->seccion] = 0;
        return;
    }
    if (t.codigo == T_END) {
        a->sel[a->seccion] = app_total(a) - 1;
        if (a->sel[a->seccion] < 0) {
            a->sel[a->seccion] = 0;
        }
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] != '\0') {
        size_t usado = strlen(a->busqueda);
        size_t extra = strlen(t.texto);
        if (usado + extra < sizeof(a->busqueda)) {
            memcpy(a->busqueda + usado, t.texto, extra + 1);
            a->sel[a->seccion] = 0;
            app_ajustar(a);
        }
    }
}

/* Abre el formulario de alta correspondiente a la seccion. */
static void accion_nuevo(App *a)
{
    if (a->seccion == SEC_LIBROS) {
        app_form_libro(a, NULL);
    } else if (a->seccion == SEC_ESTUDIANTES) {
        app_form_estudiante(a, NULL);
    } else if (a->seccion == SEC_EMPLEADOS) {
        app_form_empleado(a, NULL);
    } else if (a->seccion == SEC_PRESTAMOS) {
        app_form_prestamo(a, NULL, NULL, NULL);
    }
}

/* Teclas de las pantallas de lista (libros, estudiantes, empleados, prestamos). */
static void tecla_lista(App *a, Tecla t)
{
    char c;

    switch (t.codigo) {
    case T_UP:
        mover_seleccion(a, -1);
        return;
    case T_DOWN:
        mover_seleccion(a, 1);
        return;
    case T_HOME:
        a->sel[a->seccion] = 0;
        return;
    case T_END:
        a->sel[a->seccion] = app_total(a) - 1;
        if (a->sel[a->seccion] < 0) {
            a->sel[a->seccion] = 0;
        }
        return;
    case T_LEFT:
        a->foco = 0;
        return;
    case T_RIGHT:
        a->foco = 1;
        return;
    case T_TAB:
    case T_BTAB:
        a->foco = a->foco ? 0 : 1;
        return;
    case T_ENTER:
        if (a->foco == 0) {
            a->foco = 1;
        } else {
            accion_editar(a);
        }
        return;
    case T_DEL:
        if (a->seccion != SEC_PRESTAMOS) {
            accion_eliminar(a);
        } else {
            app_aviso(a, "Los prestamos se conservan como historial", 1);
        }
        return;
    case T_CHAR:
        break;
    default:
        return;
    }

    if (t.texto[0] == '\0') {
        return;
    }
    c = (char)bajar((unsigned char)t.texto[0]);
    if (c == 'n') {
        accion_nuevo(a);
    } else if (c == 'e') {
        accion_editar(a);
    } else if (c == 'd') {
        if (a->seccion == SEC_PRESTAMOS) {
            app_aviso(a, "Los prestamos se conservan como historial", 1);
        } else {
            accion_eliminar(a);
        }
    } else if (c == 'p') {
        accion_prestar(a);
    } else if (c == 'r') {
        accion_devolver(a);
    } else if (c == 'f' && a->seccion == SEC_PRESTAMOS) {
        a->prest_filtro = (a->prest_filtro + 1) % 3;
        a->sel[a->seccion] = 0;
        app_ajustar(a);
        app_aviso(a, a->prest_filtro == 0 ? "Filtro: prestamos activos"
                     : a->prest_filtro == 1 ? "Filtro: todos los prestamos"
                                            : "Filtro: prestamos devueltos",
                  0);
    } else if (c == 'g') {
        if (app_guardar(a) == 0) {
            app_aviso(a, "Datos guardados", 0);
        }
    }
}

/* Teclas de la pantalla de inicio: rejilla de 3x2 tarjetas. */
static void tecla_inicio(App *a, Tecla t)
{
    int s = a->sel[SEC_INICIO];

    if (t.codigo == T_LEFT) {
        s--;
    } else if (t.codigo == T_RIGHT) {
        s++;
    } else if (t.codigo == T_UP) {
        s -= 3;
    } else if (t.codigo == T_DOWN) {
        s += 3;
    } else if (t.codigo == T_TAB) {
        s = (s + 1) % 6;
    } else if (t.codigo == T_BTAB) {
        s = (s + 5) % 6;
    } else if (t.codigo == T_ENTER) {
        app_ir(a, (Seccion)(s + 1));
        return;
    } else if (t.codigo == T_CHAR && t.texto[0] >= '1' && t.texto[0] <= '6') {
        app_ir(a, (Seccion)(t.texto[0] - '1' + 1));
        return;
    } else {
        return;
    }
    if (s < 0) {
        s = 0;
    }
    if (s > 5) {
        s = 5;
    }
    a->sel[SEC_INICIO] = s;
}

/* Teclas de la pantalla de reportes: pestanas y desplazamiento vertical. */
static void tecla_reportes(App *a, Tecla t)
{
    int total;

    if (t.codigo == T_LEFT) {
        if (a->rep_tab > 0) {
            a->rep_tab--;
            a->rep_scroll = 0;
        }
        return;
    }
    if (t.codigo == T_RIGHT) {
        if (a->rep_tab < 4) {
            a->rep_tab++;
            a->rep_scroll = 0;
        }
        return;
    }
    if (t.codigo == T_TAB) {
        a->rep_tab = (a->rep_tab + 1) % 5;
        a->rep_scroll = 0;
        return;
    }
    if (t.codigo == T_BTAB) {
        a->rep_tab = (a->rep_tab + 4) % 5;
        a->rep_scroll = 0;
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] >= '1' && t.texto[0] <= '5') {
        a->rep_tab = t.texto[0] - '1';
        a->rep_scroll = 0;
        return;
    }
    total = app_rep_total(a);
    if (t.codigo == T_UP) {
        if (a->rep_scroll > 0) {
            a->rep_scroll--;
        }
        return;
    }
    if (t.codigo == T_DOWN) {
        if (a->rep_scroll + 1 < total) {
            a->rep_scroll++;
        }
        return;
    }
    if (t.codigo == T_HOME) {
        a->rep_scroll = 0;
        return;
    }
    if (t.codigo == T_END) {
        a->rep_scroll = total > 0 ? total - 1 : 0;
        return;
    }
    if (t.codigo == T_CHAR && bajar((unsigned char)t.texto[0]) == 'g') {
        if (app_guardar(a) == 0) {
            app_aviso(a, "Datos guardados", 0);
        }
    }
}

/* Teclas dentro de un formulario. */
static void tecla_form(App *a, Tecla t)
{
    Formulario *f = &a->form;
    CampoForm *c;

    if (f->n <= 0) {
        a->modal = MODAL_NINGUNO;
        return;
    }
    if (t.codigo == T_ESC) {
        a->modal = MODAL_NINGUNO;
        f->activo = 0;
        return;
    }
    if (t.codigo == T_TAB || t.codigo == T_DOWN) {
        f->foco = (f->foco + 1) % f->n;
        return;
    }
    if (t.codigo == T_BTAB || t.codigo == T_UP) {
        f->foco = (f->foco + f->n - 1) % f->n;
        return;
    }
    if (t.codigo == T_ENTER || t.codigo == T_F5) {
        if (t.codigo == T_ENTER && f->foco != f->n - 1) {
            f->foco++;
        } else {
            guardar_form(a);
        }
        return;
    }
    c = &f->campos[f->foco];
    if (t.codigo == T_BACKSPACE) {
        quitar_ultimo(c->valor);
        f->error[0] = '\0';
        f->campo_error = -1;
        return;
    }
    if (t.codigo == T_DEL) {
        c->valor[0] = '\0';
        f->error[0] = '\0';
        f->campo_error = -1;
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] != '\0') {
        size_t usado = strlen(c->valor);
        size_t extra = strlen(t.texto);
        if (usado + extra < (size_t)c->max) {
            memcpy(c->valor + usado, t.texto, extra + 1);
            f->error[0] = '\0';
            f->campo_error = -1;
        }
    }
}

/* Teclas de un modal: formulario o confirmacion. */
static void tecla_modal(App *a, Tecla t)
{
    char c;

    if (a->modal == MODAL_FORM) {
        tecla_form(a, t);
        return;
    }
    if (t.codigo == T_ESC) {
        a->modal = MODAL_NINGUNO;
        return;
    }
    if (t.codigo == T_LEFT || t.codigo == T_RIGHT || t.codigo == T_TAB ||
        t.codigo == T_BTAB) {
        a->modal_sel = a->modal_sel ? 0 : 1;
        return;
    }
    if (t.codigo == T_ENTER) {
        if (a->modal_sel == 1) {
            confirmar_accion(a);
        } else {
            a->modal = MODAL_NINGUNO;
        }
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] != '\0') {
        c = (char)bajar((unsigned char)t.texto[0]);
        if (c == 's' || c == 'y') {
            confirmar_accion(a);
        } else if (c == 'n') {
            a->modal = MODAL_NINGUNO;
        }
    }
}

void app_tecla(App *a, Tecla t)
{
    if (a == NULL || t.codigo == T_NINGUNA || t.codigo == T_RESIZE) {
        return;
    }
    /* Cualquier tecla nueva retira el aviso anterior. */
    a->aviso[0] = '\0';
    a->aviso_error = 0;

    if (a->modal != MODAL_NINGUNO) {
        tecla_modal(a, t);
        return;
    }

    if (t.codigo == T_F10 || t.codigo == T_CTRL_C) {
        accion_salir(a);
        return;
    }
    if (t.codigo == T_F1) {
        app_ir(a, SEC_AYUDA);
        return;
    }
    if (t.codigo == T_F5) {
        if (app_guardar(a) == 0) {
            app_aviso(a, "Datos guardados", 0);
        }
        return;
    }
    if (t.codigo >= T_ALT(1) && t.codigo <= T_ALT(7)) {
        app_ir(a, (Seccion)(t.codigo - T_ALT(1)));
        return;
    }
    if (a->buscando) {
        tecla_busqueda(a, t);
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] == '/') {
        if (es_lista(a->seccion)) {
            a->buscando = 1;
            a->busqueda[0] = '\0';
            a->sel[a->seccion] = 0;
        }
        return;
    }
    if (t.codigo == T_CHAR && t.texto[0] == '?') {
        app_ir(a, SEC_AYUDA);
        return;
    }
    if (t.codigo == T_ESC) {
        if (a->busqueda[0] != '\0') {
            a->busqueda[0] = '\0';
            a->buscando = 0;
            a->sel[a->seccion] = 0;
            app_ajustar(a);
        } else if (a->seccion != SEC_INICIO) {
            app_ir(a, SEC_INICIO);
        }
        return;
    }

    switch (a->seccion) {
    case SEC_INICIO:
        tecla_inicio(a, t);
        break;
    case SEC_REPORTES:
        tecla_reportes(a, t);
        break;
    case SEC_AYUDA:
        /* En Ayuda solo funcionan los atajos globales ya atendidos. */
        break;
    case SEC_LIBROS:
    case SEC_ESTUDIANTES:
    case SEC_EMPLEADOS:
    case SEC_PRESTAMOS:
    default:
        tecla_lista(a, t);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Raton                                                               */
/* ------------------------------------------------------------------ */

void app_zona_anadir(App *a, int x, int y, int w, int h, int tipo, int dato)
{
    Zona *z;

    if (a == NULL || a->n_zonas >= ZONAS_MAX) {
        return;
    }
    if (w <= 0 || h <= 0) {
        return;
    }
    z = &a->zonas[a->n_zonas];
    z->x = x;
    z->y = y;
    z->w = w;
    z->h = h;
    z->tipo = tipo;
    z->dato = dato;
    a->n_zonas++;
}

/* Sintetiza una tecla de caracter imprimible para reutilizar app_tecla. */
static void app_tecla_ch(App *a, int ch)
{
    Tecla t;

    tecla_limpiar(&t);
    t.codigo = T_CHAR;
    t.ch = ch;
    t.texto[0] = (char)ch;
    t.texto[1] = '\0';
    app_tecla(a, t);
}

static void app_tecla_codigo(App *a, int codigo)
{
    Tecla t;

    tecla_limpiar(&t);
    t.codigo = codigo;
    app_tecla(a, t);
}

/*
 * Procesa un clic en (x,y) celda. La ultima zona dibujada que contiene el
 * punto gana. No hay logica duplicada: se reutilizan app_tecla/app_ir.
 */
void app_clic(App *a, int x, int y, int doble)
{
    int i;
    int tipo = -1;
    int dato = 0;

    if (a == NULL) {
        return;
    }
    for (i = a->n_zonas - 1; i >= 0; i--) {
        if (zona_contiene(&a->zonas[i], x, y)) {
            tipo = a->zonas[i].tipo;
            dato = a->zonas[i].dato;
            break;
        }
    }
    if (tipo < 0) {
        return;
    }

    /* Igual que app_tecla: una interaccion retira el aviso anterior. */
    a->aviso[0] = '\0';
    a->aviso_error = 0;

    switch (tipo) {
    case ZC_TAB:
        app_ir(a, (Seccion)dato);
        break;
    case ZC_TARJETA:
        app_ir(a, (Seccion)(dato + 1));
        break;
    case ZC_FILA:
        if (dato < 0) {
            dato = 0;
        }
        a->sel[a->seccion] = dato;
        a->foco = 0;
        app_ajustar(a);
        if (doble) {
            accion_editar(a);
        }
        break;
    case ZC_BOTON:
        /* Un clic explicito en un boton sale del modo busqueda. */
        if (a->buscando) a->buscando = 0;
        app_tecla_ch(a, dato);
        break;
    case ZC_CAMPO:
        if (a->modal == MODAL_FORM && a->form.n > 0) {
            if (dato < 0) {
                dato = 0;
            }
            if (dato >= a->form.n) {
                dato = a->form.n - 1;
            }
            a->form.foco = dato;
        }
        break;
    case ZC_FORM_OK:
        app_tecla_codigo(a, T_F5);
        break;
    case ZC_FORM_CANCEL:
        app_tecla_codigo(a, T_ESC);
        break;
    case ZC_MODAL_CANCEL:
        a->modal = MODAL_NINGUNO;
        break;
    case ZC_MODAL_OK:
        confirmar_accion(a);
        break;
    case ZC_BUSCAR:
        a->buscando = 1;
        break;
    case ZC_REP_TAB:
        if (a->seccion == SEC_REPORTES) {
            if (dato < 0) dato = 0;
            if (dato > 4) dato = 4;
            a->rep_tab = dato;
            a->rep_scroll = 0;
        }
        break;
    case ZC_ACCION:
        /* Barra de aplicacion: no duplica reglas; sintetiza tecla/accion. */
        if (dato == ACC_BUSCAR) {
            a->buscando = 1;
            break;
        }
        if (a->buscando) a->buscando = 0;
        switch (dato) {
        case ACC_NUEVO:    app_tecla_ch(a, 'n'); break;
        case ACC_EDITAR:   app_tecla_ch(a, 'e'); break;
        case ACC_ELIMINAR: app_tecla_ch(a, 'd'); break;
        case ACC_PRESTAR:  app_tecla_ch(a, 'p'); break;
        case ACC_DEVOLVER: app_tecla_ch(a, 'r'); break;
        case ACC_FILTRO:   app_tecla_ch(a, 'f'); break;
        case ACC_GUARDAR:  app_tecla_codigo(a, T_F5); break;
        case ACC_AYUDA:    app_tecla_codigo(a, T_F1); break;
        case ACC_SALIR:    app_tecla_codigo(a, T_F10); break;
        default: break;
        }
        break;
    default:
        break;
    }
}


