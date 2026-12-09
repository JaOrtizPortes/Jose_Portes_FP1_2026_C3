/*
 * widgets.h - Piezas visuales reutilizables de la interfaz.
 *
 * La pantalla se construye con un bufer de celdas (tui/pantalla). Este modulo
 * agrupa los dibujos que se repiten en todas las secciones: chips de metricas,
 * pestanas, botones, campos de formulario, modales y recuadros de estado vacio.
 *
 * Tenerlos aqui evita duplicar coordenadas y colores en cada pantalla y hace
 * que un cambio de estilo se aplique en un solo lugar.
 */

#ifndef TUI_WIDGETS_H
#define TUI_WIDGETS_H

#include "tui/pantalla.h"

/* Chip de metrica: etiqueta a la izquierda y valor alineado a la derecha. */
void wgt_chip(Pantalla *p, int x, int y, int w, const char *etiqueta,
              const char *valor, Color fondo, Color texto);

/* Pestana de navegacion. La activa usa el acento pastel. */
void wgt_tab(Pantalla *p, int x, int y, const char *texto, int activa);

/* Boton de accion. "activo" lo pinta con el fondo pastel rojo. */
void wgt_boton(Pantalla *p, int x, int y, int w, const char *texto, int activo);

/* Boton de accion destructiva (eliminar, salir). */
void wgt_boton_peligro(Pantalla *p, int x, int y, int w, const char *texto);

/* Campo de texto de una linea. "foco" y "error" cambian el borde. */
void wgt_campo(Pantalla *p, int x, int y, int w, const char *valor,
               int foco, int error);

/* Marco de modal con sombra y titulo centrado. */
void wgt_modal(Pantalla *p, int x, int y, int w, int h, const char *titulo);

/* Aviso temporal de una linea (exito o error). */
void wgt_aviso(Pantalla *p, int x, int y, int w, const char *texto, int error);

/* Recuadro redondeado para listas vacias, con mensaje y sugerencia. */
void wgt_vacio(Pantalla *p, int x, int y, int w, int h, const char *mensaje,
               const char *sugerencia);

/* Fila etiqueta/valor usada por los paneles de detalle. */
void wgt_dato(Pantalla *p, int x, int y, int w, const char *etiqueta,
              const char *valor);

#endif
