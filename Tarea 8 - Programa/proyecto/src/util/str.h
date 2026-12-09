/*
 * str.h - Utilidades de cadena y UTF-8.
 *
 * El programa trabaja con texto en UTF-8 porque los titulos llevan acentos y
 * enes. Para alinear columnas no sirve strlen (cuenta bytes), asi que se
 * ofrecen funciones que cuentan "puntos de codigo" (caracteres visibles).
 */

#ifndef UTIL_STR_H
#define UTIL_STR_H

#include <stddef.h>

/* Duplica una cadena en memoria dinamica. */
char *str_dup(const char *s);

/* Quita espacios al inicio y al final y convierte tabuladores en espacios. */
void  str_recortar(char *s);

/* Copia segura: nunca escribe mas de n-1 bytes y siempre termina en '\0'. */
void  str_copiar(char *dst, size_t n, const char *src);

/* Compara sin distinguir mayusculas (solo ASCII). 1 = iguales. */
int   str_ieq(const char *a, const char *b);

/* Busca "aguja" dentro de "pajar" sin distinguir mayusculas. */
int   str_contiene(const char *pajar, const char *aguja);

/* Construye una cadena nueva con formato printf (memoria dinamica). */
char *str_fmt(const char *fmt, ...);

/* Longitud en caracteres visibles (no en bytes). */
size_t utf8_len(const char *s);

/* Cantidad de bytes del primer caracter UTF-8; 0 al llegar al final. */
int utf8_bytes(const char *s);

/* Copia hasta "ancho" caracteres visibles; devuelve los copiados. */
int utf8_copiar_ancho(char *dst, size_t n, const char *src, int ancho);

#endif
