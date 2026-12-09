/*
 * teclas.h - Mapeo de teclas compartido entre terminal y ventana GUI.
 *
 * Mantiene los mismos codigos Tecla sin depender de la API concreta del
 * sistema. Los codigos TVK_* son compatibles con Windows VK_*.
 */
#ifndef TUI_TECLAS_H
#define TUI_TECLAS_H

#include "tui/term.h"

/* Codigos de tecla virtual neutrales (valores Win32). */
#define TVK_SHIFT 0x10
#define TVK_CONTROL 0x11
#define TVK_MENU 0x12
#define TVK_UP 0x26
#define TVK_DOWN 0x28
#define TVK_LEFT 0x25
#define TVK_RIGHT 0x27
#define TVK_HOME 0x24
#define TVK_END 0x23
#define TVK_PGUP 0x21
#define TVK_PGDN 0x22
#define TVK_DELETE 0x2E
#define TVK_TAB 0x09
#define TVK_RETURN 0x0D
#define TVK_ESCAPE 0x1B
#define TVK_BACK 0x08
#define TVK_F1 0x70
#define TVK_C 0x43

/* Bits de estado neutrales (compatibles con Win32 dwControlKeyState). */
#define TECLA_SHIFT_PRESSED 0x0010
#define TECLA_RIGHT_ALT_PRESSED 0x0001
#define TECLA_LEFT_ALT_PRESSED 0x0002
#define TECLA_RIGHT_CTRL_PRESSED 0x0004
#define TECLA_LEFT_CTRL_PRESSED 0x0008

#define TECLA_ALT_PRESSED (TECLA_LEFT_ALT_PRESSED | TECLA_RIGHT_ALT_PRESSED)
#define TECLA_CTRL_PRESSED (TECLA_LEFT_CTRL_PRESSED | TECLA_RIGHT_CTRL_PRESSED)

/* Limpia una Tecla. */
void tecla_limpiar(Tecla *t);

/* Convierte un punto de codigo Unicode a UTF-8 en out[5]. */
void tecla_cp_utf8(unsigned int cp, char *out);

/* Traduce tecla virtual + estado + caracter Unicode a Tecla. 1 si produce tecla. */
int teclas_desde_vk(int vk, int estado, unsigned int cp, Tecla *t);

#endif
