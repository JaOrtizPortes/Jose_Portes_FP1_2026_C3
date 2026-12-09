/*
 * widgets.c - Dibujo de las piezas visuales comunes.
 *
 * Todas las funciones reciben una Pantalla ya inicializada y coordenadas
 * absolutas. No reservan memoria: escriben directamente en el bufer de celdas.
 * Los colores son indices de la paleta de tui/estilo, de modo que el modo
 * --no-color sigue funcionando porque el volcado final ignora los colores.
 */

#include "tui/widgets.h"

#include <stdio.h>
#include <string.h>

#include "tui/estilo.h"
#include "util/str.h"

void wgt_chip(Pantalla *p, int x, int y, int w, const char *etiqueta,
              const char *valor, Color fondo, Color texto)
{
    if (w < 4) {
        return;
    }
    /* Fondo completo del chip para que se lea como una tarjeta pequena. */
    pan_relleno(p, x, y, w, 1, fondo);
    pan_deco_redonda(p, x, y, w, 1, fondo, COL_BORDE, 0);
    pan_texto_n(p, x + 1, y, w - 2, texto, fondo, etiqueta);
    /* El valor se pega al borde derecho; si no cabe, pan_texto_der recorta. */
    pan_texto_der(p, x + w - 2, y, texto, fondo, valor);
}

void wgt_tab(Pantalla *p, int x, int y, const char *texto, int activa)
{
    int ancho = (int)utf8_len(texto) + 2;

    if (activa) {
        /* La pestana activa se distingue por fondo y color de texto. */
        pan_relleno(p, x, y, ancho, 1, COL_ACENTO);
        pan_deco_redonda(p, x, y, ancho, 1, COL_ACENTO, COL_ACENTO_TXT, 0);
        pan_texto_n(p, x + 1, y, ancho - 2, COL_BLANCO, COL_ACENTO, texto);
    } else {
        /* Pestanas inactivas tambien son burbujas pastel. */
        pan_relleno(p, x, y, ancho, 1, COL_PANEL);
        pan_deco_redonda(p, x, y, ancho, 1, COL_PANEL, COL_BORDE, 0);
        pan_texto_n(p, x + 1, y, ancho - 2, COL_TENUE, COL_PANEL, texto);
    }
}

void wgt_boton(Pantalla *p, int x, int y, int w, const char *texto, int activo)
{
    Color fondo = activo ? COL_BTN : COL_PANEL;
    Color texto_col = activo ? COL_ACENTO_TXT : COL_TENUE;

    if (w < 3) {
        return;
    }
    pan_relleno(p, x, y, w, 1, fondo);
    pan_deco_redonda(p, x, y, w, 1, fondo, COL_BORDE, 0);
    /* Se dejan dos espacios para que el texto no toque el borde visual. */
    pan_texto_n(p, x + 1, y, w - 2, texto_col, fondo, texto);
}

void wgt_boton_peligro(Pantalla *p, int x, int y, int w, const char *texto)
{
    if (w < 3) {
        return;
    }
    pan_relleno(p, x, y, w, 1, COL_PELIGRO);
    pan_deco_redonda(p, x, y, w, 1, COL_PELIGRO, COL_ACENTO_TXT, 0);
    pan_texto_n(p, x + 1, y, w - 2, COL_BLANCO, COL_PELIGRO, texto);
}

void wgt_campo(Pantalla *p, int x, int y, int w, const char *valor,
               int foco, int error)
{
    Color fondo;
    Color borde;

    if (w < 3) {
        return;
    }
    /*
     * El campo enfocado usa el lavanda de seleccion; el que tiene error usa
     * el rojo pastel. El resto queda sobre el fondo del panel.
     */
    if (error) {
        fondo = COL_BTN;
        borde = COL_PELIGRO;
    } else if (foco) {
        fondo = COL_SEL;
        borde = COL_ACENTO;
    } else {
        fondo = COL_BLANCO;
        borde = COL_BORDE;
    }
    pan_relleno(p, x, y, w, 1, fondo);
    pan_deco_redonda(p, x, y, w, 1, fondo, borde, 0);
    if (!estilo_redondo()) {
        pan_poner(p, x, y, "[", borde, fondo, 0);
        pan_poner(p, x + w - 1, y, "]", borde, fondo, 0);
    }
    pan_texto_n(p, x + 1, y, w - 2, COL_TEXTO, fondo, valor);

    /* Un guion bajo al final simula el cursor sin parpadear la consola. */
    if (foco) {
        int largo = (int)utf8_len(valor == NULL ? "" : valor);
        if (largo < w - 2) {
            pan_poner(p, x + 1 + largo, y, "_", COL_ACENTO_TXT, fondo, 0);
        }
    }
}

void wgt_modal(Pantalla *p, int x, int y, int w, int h, const char *titulo)
{
    if (w < 4 || h < 3) {
        return;
    }
    /* Sombra desplazada: da sensacion de profundidad sin transparencia. */
    pan_relleno(p, x + 2, y + 1, w, h, COL_BORDE);
    pan_deco_redonda(p, x + 2, y + 1, w, h, COL_BORDE, COL_BORDE, 0);
    pan_marco_titulo(p, x, y, w, h, titulo, NULL); /* anade modal redondeado */
}

void wgt_aviso(Pantalla *p, int x, int y, int w, const char *texto, int error)
{
    Color fondo = error ? COL_PELIGRO : COL_AVISO;
    Color texto_col = error ? COL_BLANCO : COL_TEXTO;

    if (w < 4) {
        return;
    }
    pan_relleno(p, x, y, w, 1, fondo);
    pan_deco_redonda(p, x, y, w, 1, fondo, COL_BORDE, 0);
    pan_texto_n(p, x + 1, y, w - 2, texto_col, fondo, texto);
}

void wgt_vacio(Pantalla *p, int x, int y, int w, int h, const char *mensaje,
               const char *sugerencia)
{
    const char *hz = estilo_ascii() ? "-" : "\xE2\x95\x8C"; /* ╌ */
    const char *vt = estilo_ascii() ? ":" : "\xE2\x95\x8E"; /* ╎ */
    int i;
    int medio;

    if (w < 6 || h < 4) {
        return;
    }
    pan_relleno(p, x, y, w, h, COL_PANEL);
    pan_deco_redonda(p, x, y, w, h, COL_PANEL, COL_BORDE, 0);

    /* Fallback punteado por celda; en GDI se usa RoundRect redondeado. */
    if (!estilo_redondo()) {
        for (i = 1; i < w - 1; i++) {
            pan_poner(p, x + i, y, hz, COL_BORDE, COL_PANEL, 0);
            pan_poner(p, x + i, y + h - 1, hz, COL_BORDE, COL_PANEL, 0);
        }
        for (i = 1; i < h - 1; i++) {
            pan_poner(p, x, y + i, vt, COL_BORDE, COL_PANEL, 0);
            pan_poner(p, x + w - 1, y + i, vt, COL_BORDE, COL_PANEL, 0);
        }
        pan_poner(p, x, y, "+", COL_ACENTO_TXT, COL_PANEL, 0);
        pan_poner(p, x + w - 1, y, "+", COL_ACENTO_TXT, COL_PANEL, 0);
        pan_poner(p, x, y + h - 1, "+", COL_ACENTO_TXT, COL_PANEL, 0);
        pan_poner(p, x + w - 1, y + h - 1, "+", COL_ACENTO_TXT, COL_PANEL, 0);
    }

    medio = y + h / 2 - 1;
    pan_centrado(p, x + 1, medio, w - 2, COL_TEXTO, COL_PANEL, mensaje);
    if (sugerencia != NULL && medio + 1 < y + h - 1) {
        pan_centrado(p, x + 1, medio + 1, w - 2, COL_TENUE, COL_PANEL, sugerencia);
    }
}

void wgt_dato(Pantalla *p, int x, int y, int w, const char *etiqueta,
              const char *valor)
{
    int etq = 14;

    if (w < etq + 4) {
        etq = w / 3;
    }
    pan_texto_n(p, x, y, etq, COL_TENUE, COL_PANEL, etiqueta);
    pan_texto_n(p, x + etq, y, w - etq, COL_TEXTO, COL_PANEL, valor);
}
