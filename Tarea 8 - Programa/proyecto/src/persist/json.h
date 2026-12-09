/*
 * json.h - Arbol de valores JSON propio (sin librerias externas).
 *
 * El requisito pide guardar los datos en JSON de texto plano. Para no agregar
 * dependencias se implementa aqui un arbol de valores y su conversor a texto.
 *
 * Un JVal representa cualquier valor JSON. Los objetos conservan el orden de
 * insercion (clave/valor en paralelo), lo que hace los archivos mas legibles y
 * las pruebas mas estables.
 *
 * Memoria: cada JVal es dueno de sus cadenas e hijos. j_free libera todo el
 * arbol de forma recursiva.
 */

#ifndef PERSIST_JSON_H
#define PERSIST_JSON_H

#include <stddef.h>

typedef enum {
    J_NULO = 0,
    J_BOOL,
    J_NUM,
    J_STR,
    J_ARR,
    J_OBJ
} JTipo;

typedef struct JVal JVal;

struct JVal {
    JTipo tipo;
    union {
        int b;      /* J_BOOL */
        double num; /* J_NUM  */
        char *str;  /* J_STR  */
        struct {
            JVal **it;
            size_t n;
            size_t cap;
        } arr;      /* J_ARR: arreglo dinamico de hijos */
        struct {
            char **k;   /* claves, en el mismo orden que los valores */
            JVal **v;
            size_t n;
            size_t cap;
        } obj;      /* J_OBJ: pares clave/valor */
    } u;
};

/* Constructores. Todos devuelven un nodo nuevo en memoria dinamica. */
JVal *j_nulo(void);
JVal *j_bool(int v);
JVal *j_num(double v);
JVal *j_str(const char *v);
JVal *j_arr(void);
JVal *j_obj(void);

/* Libera el nodo y todos sus descendientes. Acepta NULL. */
void  j_free(JVal *v);

/* Agrega un hijo al final de un arreglo. */
int   j_arr_add(JVal *arr, JVal *v);
JVal *j_arr_at(const JVal *arr, size_t i);
size_t j_arr_len(const JVal *arr);

/* Inserta o reemplaza una clave en un objeto. Toma propiedad de "v". */
int   j_obj_set(JVal *obj, const char *clave, JVal *v);
JVal *j_obj_get(const JVal *obj, const char *clave);
size_t j_obj_len(const JVal *obj);
const char *j_obj_clave(const JVal *obj, size_t i);
JVal *j_obj_valor(const JVal *obj, size_t i);

/* Lectura tolerante: si el nodo no existe o es de otro tipo, devuelve "def". */
const char *j_str_val(const JVal *v, const char *def);
int         j_int_val(const JVal *v, int def);
double      j_num_val(const JVal *v, double def);
int         j_bool_val(const JVal *v, int def);

/*
 * Convierte texto JSON en arbol. Devuelve NULL si el documento esta mal
 * formado y escribe el motivo (con la posicion) en "err".
 */
JVal *json_parse(const char *texto, char *err, size_t n);

/*
 * Convierte el arbol en texto JSON indentado con 2 espacios, terminado en
 * salto de linea. Devuelve memoria dinamica que el llamador debe liberar.
 */
char *json_escribir(const JVal *v);

#endif
