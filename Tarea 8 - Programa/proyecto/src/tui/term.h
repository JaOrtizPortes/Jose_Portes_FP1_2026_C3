#ifndef TUI_TERM_H
#define TUI_TERM_H

#include "tui/pantalla.h"

enum {
    T_NINGUNA = 0,
    T_CHAR,
    T_UP,
    T_DOWN,
    T_LEFT,
    T_RIGHT,
    T_ENTER,
    T_ESC,
    T_TAB,
    T_BTAB,
    T_BACKSPACE,
    T_DEL,
    T_HOME,
    T_END,
    T_PGUP,
    T_PGDN,
    T_F1,
    T_F2,
    T_F3,
    T_F4,
    T_F5,
    T_F6,
    T_F7,
    T_F8,
    T_F9,
    T_F10,
    T_F11,
    T_F12,
    T_CTRL_C,
    T_RESIZE,
    T_ALT_BASE
};

#define T_ALT(n) (T_ALT_BASE + (n))

typedef struct {
    int codigo;
    int ch;
    char texto[5];
} Tecla;

int  term_iniciar(void);
void term_restaurar(void);
void term_tamano(int *w, int *h);
int  term_leer(Tecla *t);
void term_presentar(Pantalla *p);
void term_limpiar(void);
void term_escribir(const char *texto);

#endif
