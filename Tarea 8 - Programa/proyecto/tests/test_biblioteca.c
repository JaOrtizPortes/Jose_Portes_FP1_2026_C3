#include "runner.h"

#include "core/biblioteca.h"
#include "util/mem.h"
#include "util/str.h"

static void set(char **d, const char *s)
{
    mem_free(*d);
    *d = str_dup(s);
}

static void agregar_libro(Biblioteca *b, const char *isbn, const char *titulo, int ejemplares)
{
    Libro *l = libro_nuevo();
    char err[160];

    set(&l->isbn, isbn);
    set(&l->titulo, titulo);
    set(&l->autor, "Autor de prueba");
    set(&l->categoria, "Prueba");
    l->anio = 2020;
    l->ejemplares = ejemplares;
    (void)bib_libro_guardar(b, l, NULL, err, sizeof(err));
    libro_free(l);
}

static void agregar_estudiante(Biblioteca *b, const char *matricula, int activo)
{
    Estudiante *e = est_nuevo();
    char err[160];

    set(&e->matricula, matricula);
    set(&e->nombres, "Nombre");
    set(&e->apellidos, "Apellido");
    set(&e->carrera, "Carrera");
    set(&e->email, "a@b.co");
    set(&e->telefono, "809-555-0000");
    e->semestre = 1;
    e->activo = activo;
    (void)bib_est_guardar(b, e, NULL, err, sizeof(err));
    est_free(e);
}

static void agregar_empleado(Biblioteca *b, const char *codigo, int activo)
{
    Empleado *e = emp_nuevo();
    char err[160];

    set(&e->codigo, codigo);
    set(&e->nombres, "Empleado");
    set(&e->apellidos, "Prueba");
    set(&e->cargo, "Auxiliar");
    set(&e->area, "Circulacion");
    set(&e->email, "e@b.co");
    set(&e->telefono, "809-555-0001");
    e->activo = activo;
    (void)bib_emp_guardar(b, e, NULL, err, sizeof(err));
    emp_free(e);
}

static void fixture(Biblioteca *b)
{
    size_t i;

    for (i = 0; i < 4; i++) {
        char isbn[32];
        char titulo[32];
        snprintf(isbn, sizeof(isbn), "978000000000%d", (int)i);
        snprintf(titulo, sizeof(titulo), "Libro %d", (int)i);
        agregar_libro(b, isbn, titulo, 2);
    }
    agregar_estudiante(b, "MAT-0001", 1);
    agregar_estudiante(b, "MAT-0002", 1);
    agregar_estudiante(b, "MAT-0003", 1);
    agregar_estudiante(b, "MAT-0004", 1);
    agregar_estudiante(b, "MAT-0005", 1);
    agregar_empleado(b, "COD-01", 1);
}

static void prueba_altas(void)
{
    Biblioteca *b = bib_nueva();
    Libro *l;
    char err[160];

    SUITE("biblioteca: altas e identificadores");
    agregar_libro(b, "978-84-376-0494-7", "Primero", 3);
    agregar_libro(b, "978-84-376-0219-6", "Segundo", 1);
    CHECK_EQ(bib_n_libros(b), 2);
    l = bib_libro(b, 0);
    CHECK_STR(l->id, "LIB-0001");
    CHECK_STR(bib_libro(b, 1)->id, "LIB-0002");
    CHECK_EQ(l->disponibles, 3);

    /* ISBN duplicado, con guiones distintos */
    {
        Libro *d = libro_nuevo();
        set(&d->isbn, "9788437604947");
        set(&d->titulo, "Duplicado");
        set(&d->autor, "Alguien");
        d->ejemplares = 1;
        CHECK_EQ(bib_libro_guardar(b, d, NULL, err, sizeof(err)), -1);
        CHECK(strstr(err, "ISBN") != NULL);
        libro_free(d);
    }

    /* Titulo vacio */
    {
        Libro *d = libro_nuevo();
        set(&d->isbn, "9780000000009");
        set(&d->titulo, "");
        set(&d->autor, "Alguien");
        CHECK_EQ(bib_libro_guardar(b, d, NULL, err, sizeof(err)), -1);
        libro_free(d);
    }

    CHECK_EQ(bib_n_libros(b), 2);
    bib_free(b);
}

static void prueba_unicidad_personas(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Estudiante *e;
    Empleado *emp;

    SUITE("biblioteca: unicidad de personas");
    agregar_estudiante(b, "MAT-0001", 1);
    e = est_nuevo();
    set(&e->matricula, "mat-0001");
    set(&e->nombres, "Otro");
    set(&e->apellidos, "Igual");
    e->semestre = 2;
    CHECK_EQ(bib_est_guardar(b, e, NULL, err, sizeof(err)), -1);
    CHECK(strstr(err, "Matricula") != NULL);
    est_free(e);

    agregar_empleado(b, "COD-01", 1);
    emp = emp_nuevo();
    set(&emp->codigo, "cod-01");
    set(&emp->nombres, "Otro");
    set(&emp->apellidos, "Igual");
    set(&emp->cargo, "Auxiliar");
    CHECK_EQ(bib_emp_guardar(b, emp, NULL, err, sizeof(err)), -1);
    CHECK(strstr(err, "Codigo") != NULL);
    emp_free(emp);

    /* Correo invalido */
    e = est_nuevo();
    set(&e->matricula, "MAT-0002");
    set(&e->nombres, "Nombre");
    set(&e->apellidos, "Apellido");
    set(&e->email, "mal-correo");
    e->semestre = 1;
    CHECK_EQ(bib_est_guardar(b, e, NULL, err, sizeof(err)), -1);
    est_free(e);

    CHECK_EQ(bib_n_estudiantes(b), 1);
    CHECK_EQ(bib_n_empleados(b), 1);
    bib_free(b);
}

static void prueba_prestamo(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Libro *l;

    SUITE("biblioteca: prestamo y stock");
    fixture(b);
    l = bib_libro_por_id(b, "LIB-0001");
    CHECK_EQ(l->disponibles, 2);

    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(l->disponibles, 1);
    CHECK_EQ(bib_n_prestamos(b), 1);
    CHECK_STR(bib_prestamo(b, 0)->id, "PRE-0001");
    CHECK_EQ(fecha_dif(bib_prestamo(b, 0)->f_limite, hoy), 7);
    CHECK(!bib_prestamo(b, 0)->devuelto);

    /* Duplicado del mismo libro y estudiante */
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "ya tiene este libro") != NULL);

    /* Otro estudiante consume el segundo ejemplar */
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0002", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(l->disponibles, 0);

    /* Sin ejemplares */
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0003", "EMP-0001", hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "No hay ejemplares") != NULL);

    bib_free(b);
}

static void prueba_reglas(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();

    SUITE("biblioteca: reglas del prestamo");
    fixture(b);

    /* Estudiante inactivo */
    {
        Estudiante *e = bib_est_por_id(b, "EST-0005");
        Estudiante *copia = est_clonar(e);
        copia->activo = 0;
        CHECK_EQ(bib_est_guardar(b, copia, e->id, err, sizeof(err)), 0);
        est_free(copia);
    }
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0005", "EMP-0001", hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "no esta activo") != NULL);

    /* Empleado inactivo */
    {
        Empleado *e = bib_emp_por_id(b, "EMP-0001");
        Empleado *copia = emp_clonar(e);
        copia->activo = 0;
        CHECK_EQ(bib_emp_guardar(b, copia, e->id, err, sizeof(err)), 0);
        emp_free(copia);
    }
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "empleado no esta activo") != NULL);
    {
        Empleado *e = bib_emp_por_id(b, "EMP-0001");
        Empleado *copia = emp_clonar(e);
        copia->activo = 1;
        CHECK_EQ(bib_emp_guardar(b, copia, e->id, err, sizeof(err)), 0);
        emp_free(copia);
    }

    /* Limite de prestamos activos */
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(bib_prestar(b, "LIB-0002", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(bib_prestar(b, "LIB-0003", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(bib_prestar(b, "LIB-0004", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "limite") != NULL);

    /* Fecha futura */
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0002", "EMP-0001", fecha_sumar(hoy, 1), err,
                         sizeof(err)), -1);
    CHECK(strstr(err, "futura") != NULL);

    bib_free(b);
}

static void prueba_devolucion(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Prestamo *p;
    Libro *l;

    SUITE("biblioteca: devolucion y multa");
    fixture(b);
    l = bib_libro_por_id(b, "LIB-0001");

    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", fecha_sumar(hoy, -10),
                         err, sizeof(err)), 0);
    p = bib_prestamo(b, 0);
    CHECK_EQ(l->disponibles, 1);

    /* Vencido: limite hace 3 dias */
    p->f_limite = fecha_sumar(hoy, -3);
    CHECK(prest_vencido(p, hoy));
    CHECK_EQ(prest_dias_retraso(p, hoy), 3);
    CHECK_NEAR(prest_multa(p, hoy, b->cfg.multa_por_dia), 75.0, 0.01);
    CHECK_STR(prest_estado(p, hoy), "VENCIDO");

    CHECK_EQ(bib_devolver(b, p->id, hoy, err, sizeof(err)), 0);
    CHECK(p->devuelto);
    CHECK_EQ(p->f_devolucion.d, hoy.d);
    CHECK_NEAR(p->multa, 75.0, 0.01);
    CHECK_EQ(l->disponibles, 2);
    CHECK_STR(prest_estado(p, hoy), "DEVUELTO");

    /* Doble devolucion */
    CHECK_EQ(bib_devolver(b, p->id, hoy, err, sizeof(err)), -1);
    CHECK(strstr(err, "ya fue devuelto") != NULL);

    /* Devolucion anterior al prestamo */
    CHECK_EQ(bib_prestar(b, "LIB-0002", "EST-0002", "EMP-0001", hoy, err, sizeof(err)), 0);
    p = bib_prestamo(b, 1);
    CHECK_EQ(bib_devolver(b, p->id, fecha_sumar(hoy, -1), err, sizeof(err)), -1);
    CHECK(strstr(err, "anterior") != NULL);

    /* Devolucion en plazo: multa cero */
    CHECK_EQ(bib_devolver(b, p->id, hoy, err, sizeof(err)), 0);
    CHECK_NEAR(p->multa, 0.0, 0.01);

    bib_free(b);
}

static void prueba_bajas(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Prestamo *p;

    SUITE("biblioteca: bajas e integridad");
    fixture(b);
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);

    CHECK_EQ(bib_libro_eliminar(b, "LIB-0001", err, sizeof(err)), -1);
    CHECK(strstr(err, "prestamos activos") != NULL);

    p = bib_prestamo(b, 0);
    CHECK_EQ(bib_devolver(b, p->id, hoy, err, sizeof(err)), 0);
    CHECK_EQ(bib_libro_eliminar(b, "LIB-0001", err, sizeof(err)), 0);
    CHECK_EQ(bib_n_libros(b), 3);

    /* Estudiante con historial no se elimina */
    CHECK_EQ(bib_est_eliminar(b, "EST-0001", err, sizeof(err)), -1);
    CHECK(strstr(err, "inactivelo") != NULL);

    /* Estudiante sin historial si se elimina */
    CHECK_EQ(bib_est_eliminar(b, "EST-0004", err, sizeof(err)), 0);
    CHECK_EQ(bib_n_estudiantes(b), 4);

    /* Empleado con prestamos no se elimina */
    CHECK_EQ(bib_emp_eliminar(b, "EMP-0001", err, sizeof(err)), -1);

    /* Libro inexistente */
    CHECK_EQ(bib_libro_eliminar(b, "LIB-9999", err, sizeof(err)), -1);

    bib_free(b);
}

static void prueba_edicion_stock(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Libro *l;
    Libro *copia;

    SUITE("biblioteca: edicion y stock");
    fixture(b);
    l = bib_libro_por_id(b, "LIB-0001");
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(l->disponibles, 1);

    copia = libro_clonar(l);
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0002", "EMP-0001", hoy, err, sizeof(err)), 0);
    CHECK_EQ(l->disponibles, 0);

    copia->ejemplares = 1; /* hay 2 prestados: no puede bajar a 1 */
    CHECK_EQ(bib_libro_guardar(b, copia, l->id, err, sizeof(err)), -1);
    CHECK(strstr(err, "prestados") != NULL);

    copia->ejemplares = 5;
    CHECK_EQ(bib_libro_guardar(b, copia, l->id, err, sizeof(err)), 0);
    CHECK_EQ(l->ejemplares, 5);
    CHECK_EQ(l->disponibles, 3);
    libro_free(copia);

    bib_free(b);
}

static void prueba_resumen(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Resumen r;
    Prestamo *p;

    SUITE("biblioteca: resumen");
    fixture(b);
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", fecha_sumar(hoy, -10),
                         err, sizeof(err)), 0);
    p = bib_prestamo(b, 0);
    p->f_limite = fecha_sumar(hoy, -2);
    CHECK_EQ(bib_prestar(b, "LIB-0002", "EST-0002", "EMP-0001", hoy, err, sizeof(err)), 0);

    bib_resumen(b, hoy, &r);
    CHECK_EQ(r.libros, 4);
    CHECK_EQ(r.ejemplares, 8);
    CHECK_EQ(r.disponibles, 6);
    CHECK_EQ(r.estudiantes, 5);
    CHECK_EQ(r.estudiantes_activos, 5);
    CHECK_EQ(r.empleados, 1);
    CHECK_EQ(r.prestamos_activos, 2);
    CHECK_EQ(r.vencidos, 1);
    CHECK_EQ(r.devueltos, 0);
    CHECK_NEAR(r.multa_pendiente, 50.0, 0.01);

    bib_free(b);
}

static void prueba_recalculo(void)
{
    Biblioteca *b = bib_nueva();
    char err[160];
    Fecha hoy = fecha_hoy();
    Libro *l;

    SUITE("biblioteca: recalculo de stock");
    fixture(b);
    l = bib_libro_por_id(b, "LIB-0001");
    CHECK_EQ(bib_prestar(b, "LIB-0001", "EST-0001", "EMP-0001", hoy, err, sizeof(err)), 0);
    l->disponibles = 99;
    CHECK_EQ(bib_recalcular_disponibles(b), 1);
    CHECK_EQ(l->disponibles, 1);

    bib_actualizar_correlativos(b);
    CHECK_EQ(b->sig_libro, 5);
    CHECK_EQ(b->sig_est, 6);
    CHECK_EQ(b->sig_emp, 2);
    CHECK_EQ(b->sig_pre, 2);

    bib_free(b);
}

void test_biblioteca(void)
{
    prueba_altas();
    prueba_unicidad_personas();
    prueba_prestamo();
    prueba_reglas();
    prueba_devolucion();
    prueba_bajas();
    prueba_edicion_stock();
    prueba_resumen();
    prueba_recalculo();
}
