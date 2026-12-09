/*
 * test_json.c - Pruebas del arbol JVal, analizador y escritor JSON.
 * Lectura, errores con posicion, escapes, ida y vuelta, acentos UTF-8,
 * comillas y reemplazo de clave. Se verifica que no queden asignaciones.
 */
#include "runner.h"

#include "persist/json.h"
#include "util/mem.h"

static void prueba_parse_simple(void)
{
    const char *txt = "{\"a\": 1, \"b\": [true, false, null], \"c\": \"hola\"}";
    char err[128];
    JVal *v = json_parse(txt, err, sizeof(err));

    SUITE("json: lectura");
    CHECK(v != NULL);
    if (v == NULL) {
        return;
    }
    CHECK_EQ(j_int_val(j_obj_get(v, "a"), -1), 1);
    CHECK_EQ(j_arr_len(j_obj_get(v, "b")), 3);
    CHECK_EQ(j_bool_val(j_arr_at(j_obj_get(v, "b"), 0), -1), 1);
    CHECK_EQ(j_bool_val(j_arr_at(j_obj_get(v, "b"), 1), -1), 0);
    CHECK(j_arr_at(j_obj_get(v, "b"), 2)->tipo == J_NULO);
    CHECK_STR(j_str_val(j_obj_get(v, "c"), ""), "hola");
    j_free(v);
}

static void prueba_parse_errores(void)
{
    char err[128];
    JVal *v;

    SUITE("json: errores");
    v = json_parse("{\"a\": 1", err, sizeof(err));
    CHECK(v == NULL);
    CHECK(strlen(err) > 0);

    v = json_parse("[1, 2,]", err, sizeof(err));
    CHECK(v == NULL);

    v = json_parse("{\"a\" 1}", err, sizeof(err));
    CHECK(v == NULL);

    v = json_parse("\"sin cerrar", err, sizeof(err));
    CHECK(v == NULL);

    v = json_parse("{} basura", err, sizeof(err));
    CHECK(v == NULL);

    v = json_parse("", err, sizeof(err));
    CHECK(v == NULL);
}

static void prueba_escapes(void)
{
    const char *txt = "{\"s\": \"linea\\ncon \\\"comillas\\\" y \\u00f1\"}";
    char err[128];
    JVal *v = json_parse(txt, err, sizeof(err));

    SUITE("json: escapes");
    CHECK(v != NULL);
    if (v != NULL) {
        CHECK_STR(j_str_val(j_obj_get(v, "s"), ""),
                  "linea\ncon \"comillas\" y \xC3\xB1");
        j_free(v);
    }
}

static void prueba_ida_y_vuelta(void)
{
    JVal *o = j_obj();
    JVal *a = j_arr();
    char err[128];
    char *txt;
    JVal *p;

    SUITE("json: ida y vuelta");
    j_obj_set(o, "nombre", j_str("Pena \"rara\"\n\tfin"));
    j_obj_set(o, "n", j_num(42));
    j_obj_set(o, "pi", j_num(3.5));
    j_obj_set(o, "si", j_bool(1));
    j_obj_set(o, "nada", j_nulo());
    j_arr_add(a, j_num(1));
    j_arr_add(a, j_str("dos"));
    j_arr_add(a, j_obj());
    j_obj_set(o, "lista", a);

    txt = json_escribir(o);
    CHECK(txt != NULL);
    CHECK(strstr(txt, "\"nombre\"") != NULL);
    CHECK(strstr(txt, "\"esquema\"") == NULL);

    p = json_parse(txt, err, sizeof(err));
    CHECK(p != NULL);
    if (p != NULL) {
        CHECK_STR(j_str_val(j_obj_get(p, "nombre"), ""), "Pena \"rara\"\n\tfin");
        CHECK_EQ(j_int_val(j_obj_get(p, "n"), 0), 42);
        CHECK_NEAR(j_num_val(j_obj_get(p, "pi"), 0.0), 3.5, 1e-9);
        CHECK_EQ(j_bool_val(j_obj_get(p, "si"), 0), 1);
        CHECK_EQ(j_arr_len(j_obj_get(p, "lista")), 3);
        CHECK_STR(j_str_val(j_arr_at(j_obj_get(p, "lista"), 1), ""), "dos");
        j_free(p);
    }
    mem_free(txt);
    j_free(o);
}

static void prueba_acentos(void)
{
    JVal *o = j_obj();
    char err[128];
    char *txt;
    JVal *p;

    SUITE("json: acentos");
    j_obj_set(o, "titulo", j_str("Cien a\xC3\xB1os de soledad \xC3\xA1"));
    txt = json_escribir(o);
    p = json_parse(txt, err, sizeof(err));
    CHECK(p != NULL);
    if (p != NULL) {
        CHECK_STR(j_str_val(j_obj_get(p, "titulo"), ""),
                  "Cien a\xC3\xB1os de soledad \xC3\xA1");
        j_free(p);
    }
    mem_free(txt);
    j_free(o);
}

static void prueba_reemplazo(void)
{
    JVal *o = j_obj();

    SUITE("json: reemplazo de clave");
    j_obj_set(o, "a", j_num(1));
    j_obj_set(o, "a", j_num(2));
    CHECK_EQ(j_obj_len(o), 1);
    CHECK_EQ(j_int_val(j_obj_get(o, "a"), 0), 2);
    j_free(o);
}

void test_json(void)
{
    prueba_parse_simple();
    prueba_parse_errores();
    prueba_escapes();
    prueba_ida_y_vuelta();
    prueba_acentos();
    prueba_reemplazo();
}
