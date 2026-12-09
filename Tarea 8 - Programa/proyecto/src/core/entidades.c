/*
 * entidades.c - Construccion, copia y liberacion de las entidades.
 *
 * Toda entidad nace con sus cadenas ya reservadas (aunque vacias). Eso evita
 * tener que comprobar NULL por todas partes: cualquier campo de texto se puede
 * imprimir sin riesgo. La contrapartida es que la liberacion debe recorrer
 * todos los campos, y eso lo hacen las funciones _free.
 */

#include "core/modelo.h"

#include <string.h>

#include "util/mem.h"
#include "util/str.h"

/*
 * Reemplaza el contenido de un campo de texto reservando una copia nueva.
 * Libera el valor anterior para no dejar memoria colgada.
 */
static void poner(char **dst, const char *src)
{
    mem_free(*dst);
    *dst = (src == NULL) ? NULL : str_dup(src);
}

void cfg_init(Config *c)
{
    memset(c, 0, sizeof(*c));
    c->nombre = str_dup("Biblioteca Escolar");
    c->moneda = str_dup("RD$");
    c->dias_prestamo = 7;
    c->max_prestamos = 3;
    c->multa_por_dia = 25.0;
}

void cfg_free(Config *c)
{
    if (c == NULL) {
        return;
    }
    mem_free(c->nombre);
    mem_free(c->moneda);
    memset(c, 0, sizeof(*c));
}

Libro *libro_nuevo(void)
{
    Libro *l = (Libro *)mem_calloc(1, sizeof(Libro));

    /* Todos los textos arrancan vacios pero validos (nunca NULL). */
    l->id = str_dup("");
    l->isbn = str_dup("");
    l->titulo = str_dup("");
    l->autor = str_dup("");
    l->editorial = str_dup("");
    l->categoria = str_dup("");
    l->ubicacion = str_dup("");
    l->ejemplares = 1;
    l->disponibles = 1;
    return l;
}

Libro *libro_clonar(const Libro *l)
{
    Libro *c;

    if (l == NULL) {
        return NULL;
    }
    c = libro_nuevo();
    poner(&c->id, l->id);
    poner(&c->isbn, l->isbn);
    poner(&c->titulo, l->titulo);
    poner(&c->autor, l->autor);
    poner(&c->editorial, l->editorial);
    poner(&c->categoria, l->categoria);
    poner(&c->ubicacion, l->ubicacion);
    c->anio = l->anio;
    c->ejemplares = l->ejemplares;
    c->disponibles = l->disponibles;
    return c;
}

void libro_free(Libro *l)
{
    if (l == NULL) {
        return;
    }
    mem_free(l->id);
    mem_free(l->isbn);
    mem_free(l->titulo);
    mem_free(l->autor);
    mem_free(l->editorial);
    mem_free(l->categoria);
    mem_free(l->ubicacion);
    mem_free(l);
}

Estudiante *est_nuevo(void)
{
    Estudiante *e = (Estudiante *)mem_calloc(1, sizeof(Estudiante));

    e->id = str_dup("");
    e->matricula = str_dup("");
    e->nombres = str_dup("");
    e->apellidos = str_dup("");
    e->carrera = str_dup("");
    e->email = str_dup("");
    e->telefono = str_dup("");
    e->semestre = 1;
    e->activo = 1; /* todo estudiante nuevo puede pedir prestamos */
    return e;
}

Estudiante *est_clonar(const Estudiante *e)
{
    Estudiante *c;

    if (e == NULL) {
        return NULL;
    }
    c = est_nuevo();
    poner(&c->id, e->id);
    poner(&c->matricula, e->matricula);
    poner(&c->nombres, e->nombres);
    poner(&c->apellidos, e->apellidos);
    poner(&c->carrera, e->carrera);
    poner(&c->email, e->email);
    poner(&c->telefono, e->telefono);
    c->semestre = e->semestre;
    c->activo = e->activo;
    return c;
}

void est_free(Estudiante *e)
{
    if (e == NULL) {
        return;
    }
    mem_free(e->id);
    mem_free(e->matricula);
    mem_free(e->nombres);
    mem_free(e->apellidos);
    mem_free(e->carrera);
    mem_free(e->email);
    mem_free(e->telefono);
    mem_free(e);
}

Empleado *emp_nuevo(void)
{
    Empleado *e = (Empleado *)mem_calloc(1, sizeof(Empleado));

    e->id = str_dup("");
    e->codigo = str_dup("");
    e->nombres = str_dup("");
    e->apellidos = str_dup("");
    e->cargo = str_dup("");
    e->area = str_dup("");
    e->email = str_dup("");
    e->telefono = str_dup("");
    e->activo = 1;
    return e;
}

Empleado *emp_clonar(const Empleado *e)
{
    Empleado *c;

    if (e == NULL) {
        return NULL;
    }
    c = emp_nuevo();
    poner(&c->id, e->id);
    poner(&c->codigo, e->codigo);
    poner(&c->nombres, e->nombres);
    poner(&c->apellidos, e->apellidos);
    poner(&c->cargo, e->cargo);
    poner(&c->area, e->area);
    poner(&c->email, e->email);
    poner(&c->telefono, e->telefono);
    c->activo = e->activo;
    return c;
}

void emp_free(Empleado *e)
{
    if (e == NULL) {
        return;
    }
    mem_free(e->id);
    mem_free(e->codigo);
    mem_free(e->nombres);
    mem_free(e->apellidos);
    mem_free(e->cargo);
    mem_free(e->area);
    mem_free(e->email);
    mem_free(e->telefono);
    mem_free(e);
}

Prestamo *prest_nuevo(void)
{
    Prestamo *p = (Prestamo *)mem_calloc(1, sizeof(Prestamo));

    p->id = str_dup("");
    p->libro_id = str_dup("");
    p->estudiante_id = str_dup("");
    p->empleado_id = str_dup("");
    p->obs = str_dup("");
    p->devuelto = 0; /* nace activo */
    return p;
}

void prest_free(Prestamo *p)
{
    if (p == NULL) {
        return;
    }
    mem_free(p->id);
    mem_free(p->libro_id);
    mem_free(p->estudiante_id);
    mem_free(p->empleado_id);
    mem_free(p->obs);
    mem_free(p);
}

int prest_activo(const Prestamo *p)
{
    return p != NULL && !p->devuelto;
}

int prest_vencido(const Prestamo *p, Fecha hoy)
{
    if (p == NULL || p->devuelto) {
        return 0; /* un prestamo cerrado nunca esta vencido */
    }
    return fecha_dif(hoy, p->f_limite) > 0;
}

int prest_dias_retraso(const Prestamo *p, Fecha hoy)
{
    int d;

    if (p == NULL) {
        return 0;
    }
    /* Si ya volvio, el retraso se mide contra la fecha de devolucion. */
    if (p->devuelto) {
        d = fecha_dif(p->f_devolucion, p->f_limite);
    } else {
        d = fecha_dif(hoy, p->f_limite);
    }
    return d > 0 ? d : 0; /* nunca negativo */
}

double prest_multa(const Prestamo *p, Fecha hoy, double tarifa)
{
    if (p == NULL) {
        return 0.0;
    }
    if (p->devuelto) {
        return p->multa; /* monto ya fijado al devolver */
    }
    /* Prestamo abierto: se estima lo que costaria devolverlo hoy. */
    return (double)prest_dias_retraso(p, hoy) * tarifa;
}

const char *prest_estado(const Prestamo *p, Fecha hoy)
{
    if (p == NULL) {
        return "";
    }
    if (p->devuelto) {
        return "DEVUELTO";
    }
    if (prest_vencido(p, hoy)) {
        return "VENCIDO";
    }
    return "ACTIVO";
}
