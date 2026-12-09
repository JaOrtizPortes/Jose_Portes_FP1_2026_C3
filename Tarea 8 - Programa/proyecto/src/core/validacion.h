/*
 * validacion.h - Validacion de campos, primera capa de la estrategia.
 *
 * Cada funcion devuelve 1 si el dato es valido y 0 si no. Cuando falla,
 * escribe el motivo en "err" para que la interfaz lo muestre junto al campo.
 * Estas comprobaciones son de formato; las de unicidad y las reglas de negocio
 * viven en core/biblioteca.c.
 */

#ifndef CORE_VALIDACION_H
#define CORE_VALIDACION_H

#include <stddef.h>

/* Campo obligatorio: no vacio. "nombre" es el texto que aparece en el error. */
int  val_requerido(const char *s, const char *nombre, char *err, size_t n);

/* Correo con forma usuario@dominio.algo. */
int  val_email(const char *s, char *err, size_t n);

/* Telefono con 7 a 15 digitos; admite guiones, espacios, parentesis y +. */
int  val_telefono(const char *s, char *err, size_t n);

/* Entero dentro de un rango. Si es valido, deja el valor en *out. */
int  val_entero(const char *s, int min, int max, int *out, char *err, size_t n);

/* ISBN de 10 o 13 digitos (con o sin guiones; X permitida al final del ISBN-10). */
int  val_isbn(const char *s, char *err, size_t n);

/* Matricula de 4 a 20 caracteres alfanumericos o guiones. */
int  val_matricula(const char *s, char *err, size_t n);

/*
 * Deja el ISBN solo con digitos y en mayusculas, sin guiones ni espacios.
 * Se usa para comparar dos ISBN escritos de forma distinta.
 * Devuelve memoria dinamica: el llamador debe liberarla.
 */
char *isbn_normalizar(const char *s);

#endif
