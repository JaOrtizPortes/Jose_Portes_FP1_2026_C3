#ifndef TUI_PANTALLA_H
#define TUI_PANTALLA_H

#include <stddef.h>

#include "tui/estilo.h"

typedef struct {
    char ch[5];
    unsigned char fg;
    unsigned char bg;
    unsigned char attr; /* 1 = negrita */
} Celda;

/* Decoracion redondeada: rectangulo en celdas, pintada por GDI tras el fondo. */
#define DECOS_MAX 256
#define DEC_REDONDA 0

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int radio;            /* radio en pixeles; 0 = automatico */
    int tipo;             /* DEC_REDONDA */
    unsigned char fondo;  /* Color */
    unsigned char borde;  /* Color */
} Deco;

typedef struct {
    int w;
    int h;
    Celda *c;
    Deco decos[DECOS_MAX]; /* sin memoria dinamica; reset con pan_limpiar */
    int n_decos;
} Pantalla;

void pan_init(Pantalla *p, int w, int h);
void pan_free(Pantalla *p);
void pan_limpiar(Pantalla *p, Color fondo);
void pan_relleno(Pantalla *p, int x, int y, int w, int h, Color fondo);
void pan_poner(Pantalla *p, int x, int y, const char *utf8, Color fg, Color bg, int attr);
void pan_texto(Pantalla *p, int x, int y, Color fg, Color bg, const char *s);
void pan_texto_n(Pantalla *p, int x, int y, int w, Color fg, Color bg, const char *s);
void pan_texto_der(Pantalla *p, int xder, int y, Color fg, Color bg, const char *s);
void pan_centrado(Pantalla *p, int x, int y, int w, Color fg, Color bg, const char *s);
void pan_marco(Pantalla *p, int x, int y, int w, int h, Color borde, Color fondo, int redondo);
void pan_marco_titulo(Pantalla *p, int x, int y, int w, int h, const char *titulo,
                      const char *contador);
void pan_hl(Pantalla *p, int x, int y, int w, Color fg);
/* Registra un rectangulo redondeado; recorta a limites; no reserva memoria. */
void pan_deco_redonda(Pantalla *p, int x, int y, int w, int h, Color fondo, Color borde, int radio);

/* Construye la secuencia de escape de un fotograma completo. */
char *pan_render(const Pantalla *p, size_t *len);

#endif
