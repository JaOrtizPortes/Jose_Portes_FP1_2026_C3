/*
 * almacen.c - Persistencia en cinco archivos JSON de texto plano.
 *
 * Una carpeta contiene libros.json, estudiantes.json, empleados.json,
 * prestamos.json y config.json (esquema versionado + correlativos sig_*).
 *
 * Carga: cada archivo se lee a memoria, se analiza con json.c y se validan
 * relaciones; si un JSON esta corrupto se intenta su copia .bak; si no hay
 * respaldo se descarta ese archivo; los prestamos huerfanos se omiten;
 * las disponibilidades se recalculan desde los prestamos activos.
 *
 * Guardado atomico por archivo: escribir .tmp, fsync, renombrar el original
 * a .bak y renombrar .tmp a definitivo. El guardado es todo o nada por
 * archivo; el conjunto se guarda archivo a archivo.
 *
 * Si no hay ningun archivo en la carpeta, almacen_cargar genera la semilla
 * (almacen_semilla) y el llamador decide guardarla.
 */
#include "persist/almacen.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define mkdir_uno(p) _mkdir(p)
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#define mkdir_uno(p) mkdir((p), 0777)
#endif

#include "persist/json.h"
#include "util/mem.h"
#include "util/str.h"

#define MAX_RUTA 700

/* Reemplaza una cadena reservada (mem_alloc) por una copia nueva. */
static void poner(char **dst, const char *src)
{
    mem_free(*dst);
    *dst = (src == NULL) ? NULL : str_dup(src);
}

/* Agrega un aviso al final separando con " | ". */
static void avisar(char *aviso, size_t n, const char *msg)
{
    size_t usado;

    if (aviso == NULL || n == 0) {
        return;
    }
    usado = strlen(aviso);
    if (usado > 0 && usado + 2 < n) {
        snprintf(aviso + usado, n - usado, " | %s", msg);
    } else if (usado == 0) {
        snprintf(aviso, n, "%s", msg);
    }
}

/* Combina carpeta + nombre con "/". */
static void unir(char *dst, size_t n, const char *dir, const char *nombre)
{
    snprintf(dst, n, "%s/%s", dir, nombre);
}

/* 1 si el archivo se puede abrir para lectura. */
static int existe(const char *ruta)
{
    FILE *f = fopen(ruta, "rb");

    if (f == NULL) {
        return 0;
    }
    fclose(f);
    return 1;
}

/* Crea la carpeta y sus padres; 0 si ya existia. */
int almacen_crear_directorio(const char *dir)
{
    char tmp[MAX_RUTA];
    size_t i;

    if (dir == NULL || dir[0] == '\0') {
        return -1;
    }
    str_copiar(tmp, sizeof(tmp), dir);
    for (i = 1; tmp[i] != '\0'; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            char guardado = tmp[i];
            tmp[i] = '\0';
            if (tmp[0] != '\0') {
                (void)mkdir_uno(tmp);
            }
            tmp[i] = guardado;
        }
    }
    if (mkdir_uno(tmp) == 0 || errno == EEXIST) {
        return 0;
    }
    return -1;
}

/* Lee el archivo completo a un bufer reservado (NULL si falla). */
static char *leer_todo(const char *ruta)
{
    FILE *f = fopen(ruta, "rb");
    long tam;
    char *buf;

    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    tam = ftell(f);
    if (tam < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    buf = (char *)mem_alloc((size_t)tam + 1);
    if (fread(buf, 1, (size_t)tam, f) != (size_t)tam) {
        mem_free(buf);
        fclose(f);
        return NULL;
    }
    buf[tam] = '\0';
    fclose(f);
    return buf;
}

/* Escribe .tmp, sincroniza, rota .bak y renombra. */
static int escribir_atomico(const char *ruta, const char *texto, char *err, size_t n)
{
    char tmp[MAX_RUTA];
    char bak[MAX_RUTA];
    FILE *f;

    /* Copias manuales: evitan -Wformat-truncation al sufijar sin snprintf. */
    size_t len = strlen(ruta);
    size_t cap = sizeof(tmp);

    if (len + 4 >= cap || len + 4 >= sizeof(bak)) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "Ruta demasiado larga");
        }
        return -1;
    }
    memcpy(tmp, ruta, len);
    memcpy(tmp + len, ".tmp", 4 + 1);
    memcpy(bak, ruta, len);
    memcpy(bak + len, ".bak", 4 + 1);

    f = fopen(tmp, "wb");
    if (f == NULL) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "No se pudo escribir %s", tmp);
        }
        return -1;
    }
    if (fwrite(texto, 1, strlen(texto), f) != strlen(texto)) {
        fclose(f);
        remove(tmp);
        if (err != NULL && n > 0) {
            snprintf(err, n, "Escritura incompleta en %s", tmp);
        }
        return -1;
    }
    fflush(f);
#ifdef _WIN32
    _commit(_fileno(f));
#else
    fsync(fileno(f));
#endif
    fclose(f);

    if (existe(ruta)) {
        remove(bak);
        if (rename(ruta, bak) != 0) {
            if (err != NULL && n > 0) {
                snprintf(err, n, "No se pudo respaldar %s", ruta);
            }
            remove(tmp);
            return -1;
        }
    }
    if (rename(tmp, ruta) != 0) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "No se pudo reemplazar %s", ruta);
        }
        return -1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Lectura                                                             */
/* ------------------------------------------------------------------ */

static JVal *cargar_documento(const char *dir, const char *nombre, char *aviso,
                              size_t n, int *encontrado)
{
    char ruta[MAX_RUTA];
    char bak[MAX_RUTA];
    char mensaje[256];
    char *texto;
    JVal *raiz;
    int esquema;

    *encontrado = 0;
    unir(ruta, sizeof(ruta), dir, nombre);
    texto = leer_todo(ruta);
    if (texto == NULL) {
        return NULL;
    }
    *encontrado = 1;
    raiz = json_parse(texto, mensaje, sizeof(mensaje));
    mem_free(texto);

    if (raiz == NULL) {
        char detalle[320];
        snprintf(detalle, sizeof(detalle), "%s invalido (%s)", nombre, mensaje);
        avisar(aviso, n, detalle);
        snprintf(bak, sizeof(bak), "%s/%s.bak", dir, nombre);
        if (existe(bak)) {
            texto = leer_todo(bak);
            if (texto != NULL) {
                raiz = json_parse(texto, mensaje, sizeof(mensaje));
                mem_free(texto);
            }
            if (raiz != NULL) {
                snprintf(detalle, sizeof(detalle), "se uso el respaldo de %s", nombre);
                avisar(aviso, n, detalle);
            }
        }
        if (raiz == NULL) {
            snprintf(detalle, sizeof(detalle), "sin respaldo valido para %s", nombre);
            avisar(aviso, n, detalle);
            return NULL;
        }
    }

    esquema = j_int_val(j_obj_get(raiz, "esquema"), 0);
    if (esquema > ESQUEMA_ACTUAL) {
        char detalle[256];
        snprintf(detalle, sizeof(detalle), "%s usa esquema %d no soportado", nombre, esquema);
        avisar(aviso, n, detalle);
        j_free(raiz);
        return NULL;
    }
    return raiz;
}

/* Cadena del campo k o "" si falta. */
static const char *campo(const JVal *o, const char *k)
{
    return j_str_val(j_obj_get(o, k), "");
}

/* Reconstruye el vector de libros desde el JSON. */
static void cargar_libros(const JVal *doc, Biblioteca *b)
{
    const JVal *items = j_obj_get(doc, "items");
    size_t i;

    for (i = 0; i < j_arr_len(items); i++) {
        const JVal *o = j_arr_at(items, i);
        Libro *l;

        if (o == NULL || o->tipo != J_OBJ) {
            continue;
        }
        if (campo(o, "id")[0] == '\0') {
            continue;
        }
        l = libro_nuevo();
        poner(&l->id, campo(o, "id"));
        poner(&l->isbn, campo(o, "isbn"));
        poner(&l->titulo, campo(o, "titulo"));
        poner(&l->autor, campo(o, "autor"));
        poner(&l->editorial, campo(o, "editorial"));
        poner(&l->categoria, campo(o, "categoria"));
        poner(&l->ubicacion, campo(o, "ubicacion"));
        l->anio = j_int_val(j_obj_get(o, "anio"), 0);
        l->ejemplares = j_int_val(j_obj_get(o, "ejemplares"), 1);
        l->disponibles = j_int_val(j_obj_get(o, "disponibles"), l->ejemplares);
        if (vec_push(&b->libros, l) != 0) {
            libro_free(l);
        }
    }
}

/* Reconstruye el vector de estudiantes. */
static void cargar_estudiantes(const JVal *doc, Biblioteca *b)
{
    const JVal *items = j_obj_get(doc, "items");
    size_t i;

    for (i = 0; i < j_arr_len(items); i++) {
        const JVal *o = j_arr_at(items, i);
        Estudiante *e;

        if (o == NULL || o->tipo != J_OBJ) {
            continue;
        }
        if (campo(o, "id")[0] == '\0') {
            continue;
        }
        e = est_nuevo();
        poner(&e->id, campo(o, "id"));
        poner(&e->matricula, campo(o, "matricula"));
        poner(&e->nombres, campo(o, "nombres"));
        poner(&e->apellidos, campo(o, "apellidos"));
        poner(&e->carrera, campo(o, "carrera"));
        poner(&e->email, campo(o, "email"));
        poner(&e->telefono, campo(o, "telefono"));
        e->semestre = j_int_val(j_obj_get(o, "semestre"), 1);
        e->activo = j_bool_val(j_obj_get(o, "activo"), 1);
        if (vec_push(&b->estudiantes, e) != 0) {
            est_free(e);
        }
    }
}

/* Reconstruye el vector de empleados. */
static void cargar_empleados(const JVal *doc, Biblioteca *b)
{
    const JVal *items = j_obj_get(doc, "items");
    size_t i;

    for (i = 0; i < j_arr_len(items); i++) {
        const JVal *o = j_arr_at(items, i);
        Empleado *e;

        if (o == NULL || o->tipo != J_OBJ) {
            continue;
        }
        if (campo(o, "id")[0] == '\0') {
            continue;
        }
        e = emp_nuevo();
        poner(&e->id, campo(o, "id"));
        poner(&e->codigo, campo(o, "codigo"));
        poner(&e->nombres, campo(o, "nombres"));
        poner(&e->apellidos, campo(o, "apellidos"));
        poner(&e->cargo, campo(o, "cargo"));
        poner(&e->area, campo(o, "area"));
        poner(&e->email, campo(o, "email"));
        poner(&e->telefono, campo(o, "telefono"));
        e->activo = j_bool_val(j_obj_get(o, "activo"), 1);
        if (vec_push(&b->empleados, e) != 0) {
            emp_free(e);
        }
    }
}

/* Reconstruye prestamos; omite huerfanos y registra un aviso. */
static void cargar_prestamos(const JVal *doc, Biblioteca *b, char *aviso, size_t n)
{
    const JVal *items = j_obj_get(doc, "items");
    size_t i;
    int huerfanos = 0;

    for (i = 0; i < j_arr_len(items); i++) {
        const JVal *o = j_arr_at(items, i);
        Prestamo *p;
        Fecha f;
        int ok = 1;

        if (o == NULL || o->tipo != J_OBJ) {
            continue;
        }
        if (campo(o, "id")[0] == '\0') {
            continue;
        }
        p = prest_nuevo();
        poner(&p->id, campo(o, "id"));
        poner(&p->libro_id, campo(o, "libro_id"));
        poner(&p->estudiante_id, campo(o, "estudiante_id"));
        poner(&p->empleado_id, campo(o, "empleado_id"));
        poner(&p->obs, campo(o, "obs"));
        if (!fecha_parse(campo(o, "f_prestamo"), &f)) {
            ok = 0;
        } else {
            p->f_prestamo = f;
        }
        if (ok && !fecha_parse(campo(o, "f_limite"), &f)) {
            ok = 0;
        } else if (ok) {
            p->f_limite = f;
        }
        p->devuelto = j_bool_val(j_obj_get(o, "devuelto"), 0);
        p->multa = j_num_val(j_obj_get(o, "multa"), 0.0);
        if (p->devuelto) {
            if (!fecha_parse(campo(o, "f_devolucion"), &f)) {
                p->f_devolucion = p->f_limite;
            } else {
                p->f_devolucion = f;
            }
        }
        if (!ok) {
            prest_free(p);
            continue;
        }
        if (bib_libro_por_id(b, p->libro_id) == NULL ||
            bib_est_por_id(b, p->estudiante_id) == NULL ||
            bib_emp_por_id(b, p->empleado_id) == NULL) {
            huerfanos++;
            prest_free(p);
            continue;
        }
        if (vec_push(&b->prestamos, p) != 0) {
            prest_free(p);
        }
    }
    if (huerfanos > 0) {
        char detalle[128];
        snprintf(detalle, sizeof(detalle), "%d prestamos huerfanos descartados", huerfanos);
        avisar(aviso, n, detalle);
    }
}

/* Carga config.json incluyendo correlativos sig_*. */
static void cargar_config(const JVal *doc, Biblioteca *b)
{
    poner(&b->cfg.nombre, campo(doc, "nombre"));
    poner(&b->cfg.moneda, campo(doc, "moneda"));
    b->cfg.dias_prestamo = j_int_val(j_obj_get(doc, "dias_prestamo"), 7);
    b->cfg.max_prestamos = j_int_val(j_obj_get(doc, "max_prestamos"), 3);
    b->cfg.multa_por_dia = j_num_val(j_obj_get(doc, "multa_por_dia"), 25.0);
    if (b->cfg.dias_prestamo < 1) {
        b->cfg.dias_prestamo = 7;
    }
    if (b->cfg.max_prestamos < 1) {
        b->cfg.max_prestamos = 3;
    }
    if (b->cfg.multa_por_dia < 0.0) {
        b->cfg.multa_por_dia = 0.0;
    }
    if (b->cfg.nombre[0] == '\0') {
        poner(&b->cfg.nombre, "Biblioteca Escolar");
    }
    if (b->cfg.moneda[0] == '\0') {
        poner(&b->cfg.moneda, "RD$");
    }
}

/* Carga los 5 archivos; respaldo, semilla y recalculo de stock. */
int almacen_cargar(const char *dir, Biblioteca *b, char *aviso, size_t n)
{
    JVal *doc;
    int encontrado;
    int leidos = 0;
    int cambios;

    if (aviso != NULL && n > 0) {
        aviso[0] = '\0';
    }
    (void)almacen_crear_directorio(dir);

    doc = cargar_documento(dir, "libros.json", aviso, n, &encontrado);
    if (doc != NULL) {
        cargar_libros(doc, b);
        j_free(doc);
        leidos++;
    }

    doc = cargar_documento(dir, "estudiantes.json", aviso, n, &encontrado);
    if (doc != NULL) {
        cargar_estudiantes(doc, b);
        j_free(doc);
        leidos++;
    }

    doc = cargar_documento(dir, "empleados.json", aviso, n, &encontrado);
    if (doc != NULL) {
        cargar_empleados(doc, b);
        j_free(doc);
        leidos++;
    }

    doc = cargar_documento(dir, "prestamos.json", aviso, n, &encontrado);
    if (doc != NULL) {
        cargar_prestamos(doc, b, aviso, n);
        j_free(doc);
        leidos++;
    }

    doc = cargar_documento(dir, "config.json", aviso, n, &encontrado);
    if (doc != NULL) {
        cargar_config(doc, b);
        j_free(doc);
        leidos++;
    }

    if (leidos == 0) {
        almacen_semilla(b, fecha_hoy());
        avisar(aviso, n, "Se generaron datos de ejemplo");
        return 0;
    }

    bib_actualizar_correlativos(b);
    cambios = bib_recalcular_disponibles(b);
    if (cambios > 0) {
        char detalle[128];
        snprintf(detalle, sizeof(detalle), "%d libros ajustados al stock real", cambios);
        avisar(aviso, n, detalle);
    }
    return leidos;
}

/* ------------------------------------------------------------------ */
/* Escritura                                                           */
/* ------------------------------------------------------------------ */

/* Serializa un libro. */
static JVal *libro_a_json(const Libro *l)
{
    JVal *o = j_obj();

    j_obj_set(o, "id", j_str(l->id));
    j_obj_set(o, "isbn", j_str(l->isbn));
    j_obj_set(o, "titulo", j_str(l->titulo));
    j_obj_set(o, "autor", j_str(l->autor));
    j_obj_set(o, "editorial", j_str(l->editorial));
    j_obj_set(o, "anio", j_num(l->anio));
    j_obj_set(o, "categoria", j_str(l->categoria));
    j_obj_set(o, "ubicacion", j_str(l->ubicacion));
    j_obj_set(o, "ejemplares", j_num(l->ejemplares));
    j_obj_set(o, "disponibles", j_num(l->disponibles));
    return o;
}

/* Serializa un estudiante. */
static JVal *est_a_json(const Estudiante *e)
{
    JVal *o = j_obj();

    j_obj_set(o, "id", j_str(e->id));
    j_obj_set(o, "matricula", j_str(e->matricula));
    j_obj_set(o, "nombres", j_str(e->nombres));
    j_obj_set(o, "apellidos", j_str(e->apellidos));
    j_obj_set(o, "carrera", j_str(e->carrera));
    j_obj_set(o, "semestre", j_num(e->semestre));
    j_obj_set(o, "email", j_str(e->email));
    j_obj_set(o, "telefono", j_str(e->telefono));
    j_obj_set(o, "activo", j_bool(e->activo));
    return o;
}

/* Serializa un empleado. */
static JVal *emp_a_json(const Empleado *e)
{
    JVal *o = j_obj();

    j_obj_set(o, "id", j_str(e->id));
    j_obj_set(o, "codigo", j_str(e->codigo));
    j_obj_set(o, "nombres", j_str(e->nombres));
    j_obj_set(o, "apellidos", j_str(e->apellidos));
    j_obj_set(o, "cargo", j_str(e->cargo));
    j_obj_set(o, "area", j_str(e->area));
    j_obj_set(o, "email", j_str(e->email));
    j_obj_set(o, "telefono", j_str(e->telefono));
    j_obj_set(o, "activo", j_bool(e->activo));
    return o;
}

/* Serializa un prestamo. */
static JVal *prest_a_json(const Prestamo *p)
{
    JVal *o = j_obj();
    char buf[16];

    j_obj_set(o, "id", j_str(p->id));
    j_obj_set(o, "libro_id", j_str(p->libro_id));
    j_obj_set(o, "estudiante_id", j_str(p->estudiante_id));
    j_obj_set(o, "empleado_id", j_str(p->empleado_id));
    fecha_fmt(p->f_prestamo, buf, sizeof(buf));
    j_obj_set(o, "f_prestamo", j_str(buf));
    fecha_fmt(p->f_limite, buf, sizeof(buf));
    j_obj_set(o, "f_limite", j_str(buf));
    j_obj_set(o, "devuelto", j_bool(p->devuelto));
    if (p->devuelto) {
        fecha_fmt(p->f_devolucion, buf, sizeof(buf));
        j_obj_set(o, "f_devolucion", j_str(buf));
    } else {
        j_obj_set(o, "f_devolucion", j_nulo());
    }
    j_obj_set(o, "multa", j_num(p->multa));
    j_obj_set(o, "obs", j_str(p->obs));
    return o;
}

static JVal *documento(const Biblioteca *b, const char *clave_items, int tipo)
{
    JVal *raiz = j_obj();
    JVal *items = j_arr();
    size_t i;

    j_obj_set(raiz, "esquema", j_num(ESQUEMA_ACTUAL));
    for (i = 0; i < vec_len(&b->libros) && tipo == 0; i++) {
        j_arr_add(items, libro_a_json((const Libro *)vec_at(&b->libros, i)));
    }
    for (i = 0; i < vec_len(&b->estudiantes) && tipo == 1; i++) {
        j_arr_add(items, est_a_json((const Estudiante *)vec_at(&b->estudiantes, i)));
    }
    for (i = 0; i < vec_len(&b->empleados) && tipo == 2; i++) {
        j_arr_add(items, emp_a_json((const Empleado *)vec_at(&b->empleados, i)));
    }
    for (i = 0; i < vec_len(&b->prestamos) && tipo == 3; i++) {
        j_arr_add(items, prest_a_json((const Prestamo *)vec_at(&b->prestamos, i)));
    }
    j_obj_set(raiz, clave_items, items);
    return raiz;
}

/* Serializa y escribe un archivo de forma atomica. */
static int guardar_doc(const char *dir, const char *nombre, JVal *raiz,
                       char *err, size_t n)
{
    char ruta[MAX_RUTA];
    char *texto;
    int r;

    unir(ruta, sizeof(ruta), dir, nombre);
    texto = json_escribir(raiz);
    r = escribir_atomico(ruta, texto, err, n);
    mem_free(texto);
    return r;
}

/* Escribe los 5 archivos; 0 si todos salieron bien. */
int almacen_guardar(const char *dir, Biblioteca *b, char *err, size_t n)
{
    JVal *raiz;
    int r = 0;

    if (err != NULL && n > 0) {
        err[0] = '\0';
    }
    if (almacen_crear_directorio(dir) != 0) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "No se pudo crear el directorio de datos");
        }
        return -1;
    }

    raiz = documento(b, "items", 0);
    r |= guardar_doc(dir, "libros.json", raiz, err, n);
    j_free(raiz);

    raiz = documento(b, "items", 1);
    r |= guardar_doc(dir, "estudiantes.json", raiz, err, n);
    j_free(raiz);

    raiz = documento(b, "items", 2);
    r |= guardar_doc(dir, "empleados.json", raiz, err, n);
    j_free(raiz);

    raiz = documento(b, "items", 3);
    r |= guardar_doc(dir, "prestamos.json", raiz, err, n);
    j_free(raiz);

    raiz = j_obj();
    j_obj_set(raiz, "esquema", j_num(ESQUEMA_ACTUAL));
    j_obj_set(raiz, "nombre", j_str(b->cfg.nombre));
    j_obj_set(raiz, "moneda", j_str(b->cfg.moneda));
    j_obj_set(raiz, "dias_prestamo", j_num(b->cfg.dias_prestamo));
    j_obj_set(raiz, "max_prestamos", j_num(b->cfg.max_prestamos));
    j_obj_set(raiz, "multa_por_dia", j_num(b->cfg.multa_por_dia));
    j_obj_set(raiz, "sig_libro", j_num(b->sig_libro));
    j_obj_set(raiz, "sig_est", j_num(b->sig_est));
    j_obj_set(raiz, "sig_emp", j_num(b->sig_emp));
    j_obj_set(raiz, "sig_pre", j_num(b->sig_pre));
    r |= guardar_doc(dir, "config.json", raiz, err, n);
    j_free(raiz);

    return r == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* Semilla                                                             */
/* ------------------------------------------------------------------ */

static void semilla_libro(Biblioteca *b, const char *isbn, const char *titulo,
                          const char *autor, const char *editorial, int anio,
                          const char *categoria, const char *ubicacion, int ejemplares)
{
    Libro *l = libro_nuevo();
    char err[160];

    poner(&l->isbn, isbn);
    poner(&l->titulo, titulo);
    poner(&l->autor, autor);
    poner(&l->editorial, editorial);
    poner(&l->categoria, categoria);
    poner(&l->ubicacion, ubicacion);
    l->anio = anio;
    l->ejemplares = ejemplares;
    l->disponibles = ejemplares;
    (void)bib_libro_guardar(b, l, NULL, err, sizeof(err));
    libro_free(l);
}

static void semilla_estudiante(Biblioteca *b, const char *matricula, const char *nombres,
                               const char *apellidos, const char *carrera, int semestre,
                               const char *email, const char *telefono, int activo)
{
    Estudiante *e = est_nuevo();
    char err[160];

    poner(&e->matricula, matricula);
    poner(&e->nombres, nombres);
    poner(&e->apellidos, apellidos);
    poner(&e->carrera, carrera);
    poner(&e->email, email);
    poner(&e->telefono, telefono);
    e->semestre = semestre;
    e->activo = activo;
    (void)bib_est_guardar(b, e, NULL, err, sizeof(err));
    est_free(e);
}

static void semilla_empleado(Biblioteca *b, const char *codigo, const char *nombres,
                             const char *apellidos, const char *cargo, const char *area,
                             const char *email, const char *telefono)
{
    Empleado *e = emp_nuevo();
    char err[160];

    poner(&e->codigo, codigo);
    poner(&e->nombres, nombres);
    poner(&e->apellidos, apellidos);
    poner(&e->cargo, cargo);
    poner(&e->area, area);
    poner(&e->email, email);
    poner(&e->telefono, telefono);
    (void)bib_emp_guardar(b, e, NULL, err, sizeof(err));
    emp_free(e);
}

static void semilla_prestamo(Biblioteca *b, const char *libro, const char *est,
                             const char *emp, Fecha prestamo, Fecha devolucion)
{
    char err[160];

    if (bib_prestar(b, libro, est, emp, prestamo, err, sizeof(err)) == 0) {
        if (devolucion.a > 0) {
            Prestamo *p = bib_prestamo(b, bib_n_prestamos(b) - 1);
            (void)bib_devolver(b, p->id, devolucion, err, sizeof(err));
        }
    }
}

/* Datos de ejemplo para el primer arranque. */
void almacen_semilla(Biblioteca *b, Fecha hoy)
{
    semilla_libro(b, "978-84-376-0494-7", "Cien anos de soledad",
                  "Gabriel Garcia Marquez", "Sudamericana", 1967, "Novela", "A-01", 3);
    semilla_libro(b, "978-84-376-0219-6", "Rayuela", "Julio Cortazar",
                  "Sudamericana", 1963, "Novela", "A-02", 2);
    semilla_libro(b, "978-950-04-0195-7", "Ficciones", "Jorge Luis Borges",
                  "Emece", 1944, "Cuento", "A-03", 2);
    semilla_libro(b, "978-84-01-32424-4", "La casa de los espiritus",
                  "Isabel Allende", "Plaza y Janes", 1982, "Novela", "A-04", 2);
    semilla_libro(b, "978-958-06-0001-1", "El amor en los tiempos del colera",
                  "Gabriel Garcia Marquez", "Oveja Negra", 1985, "Novela", "A-05", 1);
    semilla_libro(b, "978-013-110163-0", "El lenguaje de programacion C",
                  "Brian Kernighan y Dennis Ritchie", "Prentice Hall", 1988,
                  "Informatica", "B-01", 4);
    semilla_libro(b, "978-013-034747-3", "Estructuras de datos en C",
                  "Aaron Tenenbaum", "Prentice Hall", 1990, "Informatica", "B-02", 3);
    semilla_libro(b, "978-607-522-267-1", "Calculo de una variable",
                  "James Stewart", "Cengage", 2012, "Matematica", "C-01", 5);
    semilla_libro(b, "978-9945-07-001-3", "Manual de historia dominicana",
                  "Frank Moya Pons", "Caribe", 2008, "Historia", "D-01", 2);
    semilla_libro(b, "978-84-9838-449-1", "El principito",
                  "Antoine de Saint-Exupery", "Salamandra", 1943, "Infantil", "E-01", 6);

    semilla_estudiante(b, "2023-0451", "Ana Maria", "Pena Jimenez",
                       "Ingenieria de Software", 6, "ana.pena@correo.edu.do",
                       "809-555-0101", 1);
    semilla_estudiante(b, "2022-1180", "Luis Alberto", "Ramirez Soto", "Medicina", 8,
                       "luis.ramirez@correo.edu.do", "829-555-0142", 1);
    semilla_estudiante(b, "2024-0032", "Carla Michelle", "Ortiz Nunez", "Derecho", 2,
                       "carla.ortiz@correo.edu.do", "849-555-0173", 1);
    semilla_estudiante(b, "2021-0977", "Jose Manuel", "Herrera Diaz", "Contabilidad", 10,
                       "jose.herrera@correo.edu.do", "809-555-0188", 1);
    semilla_estudiante(b, "2025-0014", "Yudelka", "Santana Mercedes", "Educacion", 1,
                       "yudelka.santana@correo.edu.do", "809-555-0199", 1);
    semilla_estudiante(b, "2020-0771", "Pedro Antonio", "Guzman Reyes",
                       "Ingenieria Civil", 12, "pedro.guzman@correo.edu.do",
                       "809-555-0120", 0);

    semilla_empleado(b, "BIB-001", "Rosa Elena", "Martinez Cruz", "Bibliotecaria",
                     "Circulacion", "rosa.martinez@biblio.edu.do", "809-555-0201");
    semilla_empleado(b, "BIB-002", "Miguel Angel", "Torres Perez", "Auxiliar",
                     "Circulacion", "miguel.torres@biblio.edu.do", "809-555-0202");
    semilla_empleado(b, "BIB-003", "Laura Isabel", "Fernandez Gomez", "Encargada",
                     "Referencia", "laura.fernandez@biblio.edu.do", "809-555-0203");

    semilla_prestamo(b, "LIB-0001", "EST-0001", "EMP-0001", fecha_sumar(hoy, -20),
                     (Fecha){0, 0, 0});
    semilla_prestamo(b, "LIB-0006", "EST-0002", "EMP-0002", fecha_sumar(hoy, -30),
                     fecha_sumar(hoy, -25));
    semilla_prestamo(b, "LIB-0002", "EST-0003", "EMP-0001", fecha_sumar(hoy, -3),
                     (Fecha){0, 0, 0});
    semilla_prestamo(b, "LIB-0008", "EST-0004", "EMP-0002", fecha_sumar(hoy, -40),
                     fecha_sumar(hoy, -30));
    semilla_prestamo(b, "LIB-0001", "EST-0002", "EMP-0001", fecha_sumar(hoy, -5),
                     (Fecha){0, 0, 0});

    bib_recalcular_disponibles(b);
}
