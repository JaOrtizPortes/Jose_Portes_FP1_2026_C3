/*
 * json.c - Implementacion del arbol JSON, el analizador y el escritor.
 *
 * El analizador es recursivo descendente: cada funcion consume la parte del
 * texto que le corresponde y devuelve un nodo. Se lleva un contador de
 * profundidad para que un archivo malicioso con miles de corchetes anidados no
 * desborde la pila.
 *
 * El escritor recorre el arbol y produce texto indentado. Las cadenas se
 * escapan (comillas, barra invertida y caracteres de control) pero los bytes
 * UTF-8 se copian tal cual: el archivo queda legible con acentos y enes.
 */

#include "persist/json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/mem.h"
#include "util/str.h"

/* ------------------------------------------------------------------ */
/* Construccion de nodos                                               */
/* ------------------------------------------------------------------ */

/* Reserva un nodo del tipo indicado, con todos sus campos a cero. */
static JVal *nuevo(JTipo t)
{
    JVal *v = (JVal *)mem_calloc(1, sizeof(JVal));
    v->tipo = t;
    return v;
}

JVal *j_nulo(void)
{
    return nuevo(J_NULO);
}

JVal *j_bool(int v)
{
    JVal *j = nuevo(J_BOOL);
    j->u.b = v ? 1 : 0;
    return j;
}

JVal *j_num(double v)
{
    JVal *j = nuevo(J_NUM);
    j->u.num = v;
    return j;
}

JVal *j_str(const char *v)
{
    JVal *j = nuevo(J_STR);
    j->u.str = str_dup(v == NULL ? "" : v);
    return j;
}

JVal *j_arr(void)
{
    return nuevo(J_ARR);
}

JVal *j_obj(void)
{
    return nuevo(J_OBJ);
}

void j_free(JVal *v)
{
    size_t i;

    if (v == NULL) {
        return;
    }
    /* Liberacion recursiva segun el tipo de nodo. */
    switch (v->tipo) {
    case J_STR:
        mem_free(v->u.str);
        break;
    case J_ARR:
        for (i = 0; i < v->u.arr.n; i++) {
            j_free(v->u.arr.it[i]);
        }
        mem_free(v->u.arr.it);
        break;
    case J_OBJ:
        for (i = 0; i < v->u.obj.n; i++) {
            mem_free(v->u.obj.k[i]);
            j_free(v->u.obj.v[i]);
        }
        mem_free(v->u.obj.k);
        mem_free(v->u.obj.v);
        break;
    default:
        break;
    }
    mem_free(v);
}

int j_arr_add(JVal *arr, JVal *v)
{
    if (arr == NULL || arr->tipo != J_ARR) {
        return -1;
    }
    /* Crecimiento geometrico igual que en Vec. */
    if (arr->u.arr.n == arr->u.arr.cap) {
        size_t cap = arr->u.arr.cap == 0 ? 8 : arr->u.arr.cap * 2;
        JVal **p = (JVal **)mem_realloc(arr->u.arr.it, cap * sizeof(JVal *));
        arr->u.arr.it = p;
        arr->u.arr.cap = cap;
    }
    arr->u.arr.it[arr->u.arr.n++] = v;
    return 0;
}

JVal *j_arr_at(const JVal *arr, size_t i)
{
    if (arr == NULL || arr->tipo != J_ARR || i >= arr->u.arr.n) {
        return NULL;
    }
    return arr->u.arr.it[i];
}

size_t j_arr_len(const JVal *arr)
{
    if (arr == NULL || arr->tipo != J_ARR) {
        return 0;
    }
    return arr->u.arr.n;
}

/* Devuelve la posicion de una clave dentro del objeto, o -1 si no existe. */
static int obj_indice(const JVal *obj, const char *clave)
{
    size_t i;

    for (i = 0; i < obj->u.obj.n; i++) {
        if (strcmp(obj->u.obj.k[i], clave) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int j_obj_set(JVal *obj, const char *clave, JVal *v)
{
    int i;

    if (obj == NULL || obj->tipo != J_OBJ || clave == NULL) {
        j_free(v);
        return -1;
    }
    i = obj_indice(obj, clave);
    if (i >= 0) {
        /* La clave ya existe: se sustituye el valor y se libera el anterior. */
        j_free(obj->u.obj.v[i]);
        obj->u.obj.v[i] = v;
        return 0;
    }
    if (obj->u.obj.n == obj->u.obj.cap) {
        size_t cap = obj->u.obj.cap == 0 ? 8 : obj->u.obj.cap * 2;
        obj->u.obj.k = (char **)mem_realloc(obj->u.obj.k, cap * sizeof(char *));
        obj->u.obj.v = (JVal **)mem_realloc(obj->u.obj.v, cap * sizeof(JVal *));
        obj->u.obj.cap = cap;
    }
    obj->u.obj.k[obj->u.obj.n] = str_dup(clave);
    obj->u.obj.v[obj->u.obj.n] = v;
    obj->u.obj.n++;
    return 0;
}

JVal *j_obj_get(const JVal *obj, const char *clave)
{
    int i;

    if (obj == NULL || obj->tipo != J_OBJ || clave == NULL) {
        return NULL;
    }
    i = obj_indice(obj, clave);
    if (i < 0) {
        return NULL;
    }
    return obj->u.obj.v[i];
}

size_t j_obj_len(const JVal *obj)
{
    if (obj == NULL || obj->tipo != J_OBJ) {
        return 0;
    }
    return obj->u.obj.n;
}

const char *j_obj_clave(const JVal *obj, size_t i)
{
    if (obj == NULL || obj->tipo != J_OBJ || i >= obj->u.obj.n) {
        return NULL;
    }
    return obj->u.obj.k[i];
}

JVal *j_obj_valor(const JVal *obj, size_t i)
{
    if (obj == NULL || obj->tipo != J_OBJ || i >= obj->u.obj.n) {
        return NULL;
    }
    return obj->u.obj.v[i];
}

const char *j_str_val(const JVal *v, const char *def)
{
    if (v == NULL || v->tipo != J_STR) {
        return def;
    }
    return v->u.str;
}

int j_int_val(const JVal *v, int def)
{
    if (v == NULL) {
        return def;
    }
    if (v->tipo == J_NUM) {
        return (int)v->u.num;
    }
    if (v->tipo == J_BOOL) {
        return v->u.b;
    }
    return def;
}

double j_num_val(const JVal *v, double def)
{
    if (v == NULL) {
        return def;
    }
    if (v->tipo == J_NUM) {
        return v->u.num;
    }
    if (v->tipo == J_BOOL) {
        return (double)v->u.b;
    }
    return def;
}

int j_bool_val(const JVal *v, int def)
{
    if (v == NULL) {
        return def;
    }
    if (v->tipo == J_BOOL) {
        return v->u.b;
    }
    if (v->tipo == J_NUM) {
        return v->u.num != 0.0;
    }
    return def;
}

/* ------------------------------------------------------------------ */
/* Analizador (lectura)                                                */
/* ------------------------------------------------------------------ */

/* Estado del analizador: posicion actual, buffer de error y profundidad. */
typedef struct {
    const char *s;
    size_t i;
    char *err;
    size_t en;
    int fallo;
    int prof;
} Parser;

/* Registra el primer error y no lo sobrescribe con los siguientes. */
static void fallo(Parser *p, const char *msg)
{
    if (!p->fallo) {
        p->fallo = 1;
        if (p->err != NULL && p->en > 0) {
            snprintf(p->err, p->en, "%s (posicion %lu)", msg, (unsigned long)p->i);
        }
    }
}

/* Salta espacios, tabuladores y saltos de linea entre elementos. */
static void saltar(Parser *p)
{
    while (p->s[p->i] == ' ' || p->s[p->i] == '\t' || p->s[p->i] == '\n' ||
           p->s[p->i] == '\r') {
        p->i++;
    }
}

static int hex_valor(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

/* Buffer de crecimiento dinamico para armar cadenas durante el analisis. */
typedef struct {
    char *d;
    size_t n;
    size_t cap;
} Buf;

static void buf_add(Buf *b, char c)
{
    if (b->n + 1 >= b->cap) {
        size_t cap = b->cap == 0 ? 32 : b->cap * 2;
        b->d = (char *)mem_realloc(b->d, cap);
        b->cap = cap;
    }
    b->d[b->n++] = c;
    b->d[b->n] = '\0';
}

/* Convierte un punto de codigo Unicode a UTF-8 (para los escapes \uXXXX). */
static void buf_add_utf8(Buf *b, unsigned cp)
{
    if (cp < 0x80) {
        buf_add(b, (char)cp);
    } else if (cp < 0x800) {
        buf_add(b, (char)(0xC0 | (cp >> 6)));
        buf_add(b, (char)(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        buf_add(b, (char)(0xE0 | (cp >> 12)));
        buf_add(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        buf_add(b, (char)(0x80 | (cp & 0x3F)));
    } else {
        buf_add(b, (char)(0xF0 | (cp >> 18)));
        buf_add(b, (char)(0x80 | ((cp >> 12) & 0x3F)));
        buf_add(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        buf_add(b, (char)(0x80 | (cp & 0x3F)));
    }
}

/* Lee exactamente 4 digitos hexadecimales de un escape \u. */
static int leer_hex4(Parser *p, unsigned *out)
{
    unsigned v = 0;
    int k;

    for (k = 0; k < 4; k++) {
        int d = hex_valor(p->s[p->i]);
        if (d < 0) {
            return 0;
        }
        v = v * 16 + (unsigned)d;
        p->i++;
    }
    *out = v;
    return 1;
}

/* Lee una cadena entre comillas, resolviendo todos los escapes. */
static JVal *parsear_cadena(Parser *p)
{
    Buf b = {NULL, 0, 0};
    JVal *v;

    p->i++; /* salta la comilla de apertura */
    buf_add(&b, '\0');
    b.n = 0;
    while (p->s[p->i] != '\0' && p->s[p->i] != '"') {
        char c = p->s[p->i];
        if (c == '\\') {
            p->i++;
            switch (p->s[p->i]) {
            case '"': buf_add(&b, '"'); p->i++; break;
            case '\\': buf_add(&b, '\\'); p->i++; break;
            case '/': buf_add(&b, '/'); p->i++; break;
            case 'b': buf_add(&b, '\b'); p->i++; break;
            case 'f': buf_add(&b, '\f'); p->i++; break;
            case 'n': buf_add(&b, '\n'); p->i++; break;
            case 'r': buf_add(&b, '\r'); p->i++; break;
            case 't': buf_add(&b, '\t'); p->i++; break;
            case 'u': {
                unsigned cp;
                p->i++;
                if (!leer_hex4(p, &cp)) {
                    fallo(p, "Escape unicode invalido");
                    mem_free(b.d);
                    return NULL;
                }
                /* Pares subrogados (emoji y simbolos fuera del BMP). */
                if (cp >= 0xD800 && cp <= 0xDBFF && p->s[p->i] == '\\' &&
                    p->s[p->i + 1] == 'u') {
                    unsigned bajo;
                    size_t guardar = p->i;
                    p->i += 2;
                    if (leer_hex4(p, &bajo) && bajo >= 0xDC00 && bajo <= 0xDFFF) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (bajo - 0xDC00);
                    } else {
                        p->i = guardar;
                    }
                }
                buf_add_utf8(&b, cp);
                break;
            }
            default:
                fallo(p, "Escape desconocido");
                mem_free(b.d);
                return NULL;
            }
        } else {
            buf_add(&b, c);
            p->i++;
        }
    }
    if (p->s[p->i] != '"') {
        fallo(p, "Cadena sin cerrar");
        mem_free(b.d);
        return NULL;
    }
    p->i++;
    v = j_str(b.d == NULL ? "" : b.d);
    mem_free(b.d);
    return v;
}

static JVal *parsear_valor(Parser *p);

/* Lee "[ ... ]" con cero o mas valores separados por comas. */
static JVal *parsear_arreglo(Parser *p)
{
    JVal *arr = j_arr();

    p->i++;
    saltar(p);
    if (p->s[p->i] == ']') {
        p->i++;
        return arr;
    }
    for (;;) {
        JVal *v;
        saltar(p);
        v = parsear_valor(p);
        if (v == NULL) {
            j_free(arr);
            return NULL;
        }
        j_arr_add(arr, v);
        saltar(p);
        if (p->s[p->i] == ',') {
            p->i++;
            continue;
        }
        if (p->s[p->i] == ']') {
            p->i++;
            return arr;
        }
        fallo(p, "Se esperaba , o ]");
        j_free(arr);
        return NULL;
    }
}

/* Lee "{ "clave": valor, ... }" conservando el orden de las claves. */
static JVal *parsear_objeto(Parser *p)
{
    JVal *obj = j_obj();

    p->i++;
    saltar(p);
    if (p->s[p->i] == '}') {
        p->i++;
        return obj;
    }
    for (;;) {
        char *clave;
        JVal *val;

        saltar(p);
        if (p->s[p->i] != '"') {
            fallo(p, "Se esperaba una clave de texto");
            j_free(obj);
            return NULL;
        }
        /* La clave se lee como cadena normal y luego se copia. */
        {
            JVal *k = parsear_cadena(p);
            if (k == NULL) {
                j_free(obj);
                return NULL;
            }
            clave = str_dup(k->u.str);
            j_free(k);
        }
        saltar(p);
        if (p->s[p->i] != ':') {
            fallo(p, "Se esperaba :");
            mem_free(clave);
            j_free(obj);
            return NULL;
        }
        p->i++;
        saltar(p);
        val = parsear_valor(p);
        if (val == NULL) {
            mem_free(clave);
            j_free(obj);
            return NULL;
        }
        j_obj_set(obj, clave, val);
        mem_free(clave);
        saltar(p);
        if (p->s[p->i] == ',') {
            p->i++;
            continue;
        }
        if (p->s[p->i] == '}') {
            p->i++;
            return obj;
        }
        fallo(p, "Se esperaba , o }");
        j_free(obj);
        return NULL;
    }
}

/* Decide que tipo de valor viene segun su primer caracter. */
static JVal *parsear_valor(Parser *p)
{
    char c;

    saltar(p);
    c = p->s[p->i];
    /* Limite de anidamiento para proteger la pila. */
    if (p->prof > 64) {
        fallo(p, "Anidamiento demasiado profundo");
        return NULL;
    }
    p->prof++;
    if (c == '{') {
        JVal *v = parsear_objeto(p);
        p->prof--;
        return v;
    }
    if (c == '[') {
        JVal *v = parsear_arreglo(p);
        p->prof--;
        return v;
    }
    if (c == '"') {
        JVal *v = parsear_cadena(p);
        p->prof--;
        return v;
    }
    if (strncmp(p->s + p->i, "true", 4) == 0) {
        p->i += 4;
        p->prof--;
        return j_bool(1);
    }
    if (strncmp(p->s + p->i, "false", 5) == 0) {
        p->i += 5;
        p->prof--;
        return j_bool(0);
    }
    if (strncmp(p->s + p->i, "null", 4) == 0) {
        p->i += 4;
        p->prof--;
        return j_nulo();
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
        char *fin = NULL;
        double d = strtod(p->s + p->i, &fin);
        if (fin == p->s + p->i) {
            fallo(p, "Numero invalido");
            p->prof--;
            return NULL;
        }
        p->i = (size_t)(fin - p->s);
        p->prof--;
        return j_num(d);
    }
    fallo(p, "Valor inesperado");
    p->prof--;
    return NULL;
}

JVal *json_parse(const char *texto, char *err, size_t n)
{
    Parser p;
    JVal *v;

    if (err != NULL && n > 0) {
        err[0] = '\0';
    }
    if (texto == NULL) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "Texto vacio");
        }
        return NULL;
    }
    p.s = texto;
    p.i = 0;
    p.err = err;
    p.en = n;
    p.fallo = 0;
    p.prof = 0;
    v = parsear_valor(&p);
    if (v == NULL) {
        return NULL;
    }
    /* Solo se admite espacio en blanco despues del valor principal. */
    saltar(&p);
    if (p.s[p.i] != '\0') {
        fallo(&p, "Contenido extra al final del documento");
        j_free(v);
        return NULL;
    }
    return v;
}

/* ------------------------------------------------------------------ */
/* Escritor (salida)                                                   */
/* ------------------------------------------------------------------ */

typedef struct {
    char *d;
    size_t n;
    size_t cap;
} Salida;

/* Agrega texto al buffer de salida, reservando mas espacio si hace falta. */
static void sal_add(Salida *s, const char *txt)
{
    size_t l = strlen(txt);

    if (s->n + l + 1 > s->cap) {
        size_t cap = s->cap == 0 ? 256 : s->cap;
        while (cap < s->n + l + 1) {
            cap *= 2;
        }
        s->d = (char *)mem_realloc(s->d, cap);
        s->cap = cap;
    }
    memcpy(s->d + s->n, txt, l);
    s->n += l;
    s->d[s->n] = '\0';
}

/* Escribe 2 espacios por nivel de anidamiento. */
static void sal_indentar(Salida *s, int nivel)
{
    int i;

    for (i = 0; i < nivel * 2; i++) {
        sal_add(s, " ");
    }
}

/* Escribe una cadena JSON escapando comillas, barras y controles. */
static void escribir_cadena(Salida *s, const char *txt)
{
    const unsigned char *p = (const unsigned char *)txt;
    char esc[8];

    sal_add(s, "\"");
    while (*p != '\0') {
        switch (*p) {
        case '"': sal_add(s, "\\\""); break;
        case '\\': sal_add(s, "\\\\"); break;
        case '\n': sal_add(s, "\\n"); break;
        case '\r': sal_add(s, "\\r"); break;
        case '\t': sal_add(s, "\\t"); break;
        case '\b': sal_add(s, "\\b"); break;
        case '\f': sal_add(s, "\\f"); break;
        default:
            if (*p < 0x20) {
                snprintf(esc, sizeof(esc), "\\u%04x", (unsigned)*p);
                sal_add(s, esc);
            } else {
                /* Los bytes UTF-8 se copian sin tocar. */
                esc[0] = (char)*p;
                esc[1] = '\0';
                sal_add(s, esc);
            }
            break;
        }
        p++;
    }
    sal_add(s, "\"");
}

static void escribir_valor(Salida *s, const JVal *v, int nivel)
{
    size_t i;
    char num[64];

    if (v == NULL) {
        sal_add(s, "null");
        return;
    }
    switch (v->tipo) {
    case J_NULO:
        sal_add(s, "null");
        break;
    case J_BOOL:
        sal_add(s, v->u.b ? "true" : "false");
        break;
    case J_NUM:
        /* %.17g conserva el valor y evita ceros sobrantes (25 en vez de 25.0). */
        snprintf(num, sizeof(num), "%.17g", v->u.num);
        sal_add(s, num);
        break;
    case J_STR:
        escribir_cadena(s, v->u.str);
        break;
    case J_ARR:
        if (v->u.arr.n == 0) {
            sal_add(s, "[]");
            break;
        }
        sal_add(s, "[\n");
        for (i = 0; i < v->u.arr.n; i++) {
            sal_indentar(s, nivel + 1);
            escribir_valor(s, v->u.arr.it[i], nivel + 1);
            if (i + 1 < v->u.arr.n) {
                sal_add(s, ",");
            }
            sal_add(s, "\n");
        }
        sal_indentar(s, nivel);
        sal_add(s, "]");
        break;
    case J_OBJ:
        if (v->u.obj.n == 0) {
            sal_add(s, "{}");
            break;
        }
        sal_add(s, "{\n");
        for (i = 0; i < v->u.obj.n; i++) {
            sal_indentar(s, nivel + 1);
            escribir_cadena(s, v->u.obj.k[i]);
            sal_add(s, ": ");
            escribir_valor(s, v->u.obj.v[i], nivel + 1);
            if (i + 1 < v->u.obj.n) {
                sal_add(s, ",");
            }
            sal_add(s, "\n");
        }
        sal_indentar(s, nivel);
        sal_add(s, "}");
        break;
    default:
        sal_add(s, "null");
        break;
    }
}

char *json_escribir(const JVal *v)
{
    Salida s;

    s.d = NULL;
    s.n = 0;
    s.cap = 0;
    sal_add(&s, "");
    escribir_valor(&s, v, 0);
    sal_add(&s, "\n");
    return s.d;
}
