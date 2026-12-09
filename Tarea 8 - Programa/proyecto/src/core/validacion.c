/*
 * validacion.c - Implementacion de las validaciones de formato.
 *
 * Se escriben a mano (sin expresiones regulares) para no agregar dependencias
 * y para que el mensaje de error explique exactamente que falta.
 */

#include "core/validacion.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/mem.h"
#include "util/str.h"

/* Copia el mensaje de error solo si el llamador paso un buffer util. */
static void fallo(char *err, size_t n, const char *msg)
{
    if (err != NULL && n > 0) {
        snprintf(err, n, "%s", msg);
    }
}

int val_requerido(const char *s, const char *nombre, char *err, size_t n)
{
    if (s == NULL || s[0] == '\0') {
        if (err != NULL && n > 0) {
            snprintf(err, n, "%s es obligatorio", nombre);
        }
        return 0;
    }
    return 1;
}

int val_email(const char *s, char *err, size_t n)
{
    const char *arroba;
    const char *punto;
    size_t i;

    if (s == NULL || s[0] == '\0') {
        fallo(err, n, "El correo es obligatorio");
        return 0;
    }
    /* Un espacio en el correo casi siempre es un error de tecleo. */
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] == ' ' || s[i] == '\t') {
            fallo(err, n, "El correo no puede contener espacios");
            return 0;
        }
    }
    arroba = strchr(s, '@');
    if (arroba == NULL) {
        fallo(err, n, "El correo debe contener @");
        return 0;
    }
    if (arroba == s) {
        fallo(err, n, "Falta el usuario antes de @");
        return 0;
    }
    if (strchr(arroba + 1, '@') != NULL) {
        fallo(err, n, "El correo tiene mas de una @");
        return 0;
    }
    /* El dominio debe tener al menos un punto con terminacion. */
    punto = strrchr(arroba + 1, '.');
    if (punto == NULL || punto == arroba + 1) {
        fallo(err, n, "Falta el dominio del correo");
        return 0;
    }
    if (strlen(punto + 1) < 2) {
        fallo(err, n, "El dominio del correo es demasiado corto");
        return 0;
    }
    return 1;
}

int val_telefono(const char *s, char *err, size_t n)
{
    size_t i;
    int digitos = 0;

    if (s == NULL || s[0] == '\0') {
        fallo(err, n, "El telefono es obligatorio");
        return 0;
    }
    /* Se cuentan solo los digitos; el resto debe ser separador conocido. */
    for (i = 0; s[i] != '\0'; i++) {
        if (isdigit((unsigned char)s[i])) {
            digitos++;
        } else if (s[i] != '-' && s[i] != ' ' && s[i] != '+' && s[i] != '(' && s[i] != ')') {
            fallo(err, n, "El telefono tiene caracteres no validos");
            return 0;
        }
    }
    if (digitos < 7) {
        fallo(err, n, "El telefono debe tener al menos 7 digitos");
        return 0;
    }
    if (digitos > 15) {
        fallo(err, n, "El telefono no puede superar 15 digitos");
        return 0;
    }
    return 1;
}

int val_entero(const char *s, int min, int max, int *out, char *err, size_t n)
{
    char *fin = NULL;
    long v;

    if (s == NULL || s[0] == '\0') {
        fallo(err, n, "El valor es obligatorio");
        return 0;
    }
    v = strtol(s, &fin, 10);
    /* fin == s significa que no se leyo ningun digito; *fin != 0, sobra texto. */
    if (fin == s || (fin != NULL && *fin != '\0')) {
        fallo(err, n, "El valor debe ser un numero entero");
        return 0;
    }
    if (v < min || v > max) {
        if (err != NULL && n > 0) {
            snprintf(err, n, "El valor debe estar entre %d y %d", min, max);
        }
        return 0;
    }
    if (out != NULL) {
        *out = (int)v;
    }
    return 1;
}

char *isbn_normalizar(const char *s)
{
    size_t i;
    size_t j = 0;
    char *r;

    if (s == NULL) {
        return str_dup("");
    }
    r = (char *)mem_alloc(strlen(s) + 1);
    for (i = 0; s[i] != '\0'; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '-' || c == ' ' || c == '\t') {
            continue; /* los separadores no cuentan para comparar */
        }
        if (c >= 'a' && c <= 'z') {
            c = (unsigned char)(c - 'a' + 'A');
        }
        r[j++] = (char)c;
    }
    r[j] = '\0';
    return r;
}

int val_isbn(const char *s, char *err, size_t n)
{
    char *norm = isbn_normalizar(s);
    size_t len = strlen(norm);
    size_t i;
    int ok = 1;

    if (len != 10 && len != 13) {
        fallo(err, n, "El ISBN debe tener 10 o 13 digitos");
        ok = 0;
    } else {
        for (i = 0; i < len; i++) {
            char c = norm[i];
            /* Solo el ultimo caracter de un ISBN-10 puede ser la X de control. */
            int es_x_final = (len == 10 && i == 9 && (c == 'X' || c == 'x'));
            if (!isdigit((unsigned char)c) && !es_x_final) {
                fallo(err, n, "El ISBN solo admite digitos");
                ok = 0;
                break;
            }
        }
    }
    mem_free(norm);
    return ok;
}

int val_matricula(const char *s, char *err, size_t n)
{
    size_t i;
    size_t len;

    if (s == NULL || s[0] == '\0') {
        fallo(err, n, "La matricula es obligatoria");
        return 0;
    }
    len = strlen(s);
    if (len < 4 || len > 20) {
        fallo(err, n, "La matricula debe tener entre 4 y 20 caracteres");
        return 0;
    }
    for (i = 0; i < len; i++) {
        char c = s[i];
        if (!isalnum((unsigned char)c) && c != '-') {
            fallo(err, n, "La matricula solo admite letras, numeros y guiones");
            return 0;
        }
    }
    return 1;
}
