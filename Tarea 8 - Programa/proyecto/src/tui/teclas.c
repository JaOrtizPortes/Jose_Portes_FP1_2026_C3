/*
 * teclas.c - Mapeo de teclas compartido.
 */
#include "tui/teclas.h"

#include <string.h>

void tecla_limpiar(Tecla *t)
{
    if (t == NULL) {
        return;
    }
    t->codigo = T_NINGUNA;
    t->ch = 0;
    t->texto[0] = '\0';
}

void tecla_cp_utf8(unsigned int cp, char *out)
{
    if (out == NULL) {
        return;
    }
    if (cp < 0x80) {
        out[0] = (char)cp;
        out[1] = '\0';
    } else if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        out[2] = '\0';
    } else if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        out[3] = '\0';
    } else {
        out[0] = (char)(0xF0 | (cp >> 18));
        out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (char)(0x80 | (cp & 0x3F));
        out[4] = '\0';
    }
}

int teclas_desde_vk(int vk, int estado, unsigned int cp, Tecla *t)
{
    int alt;
    int ctrl;

    if (t == NULL) {
        return 0;
    }
    tecla_limpiar(t);
    alt = (estado & TECLA_ALT_PRESSED) != 0;
    ctrl = (estado & TECLA_CTRL_PRESSED) != 0;

    /* Ctrl+C y cp==3 equivalen a T_CTRL_C. */
    if (cp == 3 || (ctrl && vk == TVK_C)) {
        t->codigo = T_CTRL_C;
        return 1;
    }
    /* Alt+1..Alt+9 -> T_ALT(n); cp=0 en KEYDOWN, asi que no exige cp. */
    if (alt && vk >= '1' && vk <= '9') {
        t->codigo = T_ALT((int)(vk - '0'));
        return 1;
    }
    /* Alt+7 es T_ALT(7); la app solo usa 1..7 pero no hay dano. */

    if (vk == TVK_UP) { t->codigo = T_UP; return 1; }
    if (vk == TVK_DOWN) { t->codigo = T_DOWN; return 1; }
    if (vk == TVK_LEFT) { t->codigo = T_LEFT; return 1; }
    if (vk == TVK_RIGHT) { t->codigo = T_RIGHT; return 1; }
    if (vk == TVK_HOME) { t->codigo = T_HOME; return 1; }
    if (vk == TVK_END) { t->codigo = T_END; return 1; }
    if (vk == TVK_PGUP) { t->codigo = T_PGUP; return 1; }
    if (vk == TVK_PGDN) { t->codigo = T_PGDN; return 1; }
    if (vk == TVK_DELETE) { t->codigo = T_DEL; return 1; }
    if (vk >= TVK_F1 && vk <= TVK_F1 + 11) {
        t->codigo = T_F1 + (vk - TVK_F1);
        return 1;
    }
    if (vk == TVK_TAB) {
        t->codigo = (estado & TECLA_SHIFT_PRESSED) ? T_BTAB : T_TAB;
        return 1;
    }

    if (cp == 0) {
        return 0;
    }
    if (cp == 13) { t->codigo = T_ENTER; return 1; }
    if (cp == 27) { t->codigo = T_ESC; return 1; }
    if (cp == 8) { t->codigo = T_BACKSPACE; return 1; }
    if (cp == 9) { t->codigo = T_TAB; return 1; }

    t->codigo = T_CHAR;
    t->ch = (int)cp;
    tecla_cp_utf8(cp, t->texto);
    return 1;
}
