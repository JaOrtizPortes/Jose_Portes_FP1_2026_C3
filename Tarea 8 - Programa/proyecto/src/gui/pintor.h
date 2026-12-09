/*
 * pintor.h - Pintado GDI de una Pantalla (solo Windows).
 */
#ifndef GUI_PINTOR_H
#define GUI_PINTOR_H

#ifdef _WIN32

#include <windows.h>
/* Windows define una macro RGB(); choca con el typedef RGB de estilo.h. */
#ifdef RGB
#undef RGB
#endif

#include "tui/pantalla.h"

typedef struct {
    int celda_w;
    int celda_h;
    int dpi;
    HFONT fuente;
    HFONT fuente_bold;
} Pintor;

/* Crea fuentes y mide la celda en pixeles. 0 si se pudo crear. */
int pintor_init(Pintor *pintor, HWND hwnd, int dpi);
void pintor_free(Pintor *pintor);
int pintor_recrear(Pintor *pintor, HWND hwnd, int dpi);

/* Pinta todas las celdas sobre memDC. No hace BitBlt; eso lo hace el host. */
void pintor_pintar(Pintor *pintor, HDC memDC, const Pantalla *p);

#endif /* _WIN32 */
#endif
