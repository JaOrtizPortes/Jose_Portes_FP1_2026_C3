/*
 * term.c - Entrada y presentacion en terminal real.
 *
 * Dos backends con la misma API:
 *   - Windows: ReadConsoleInputW/WriteConsoleA, modo UTF-8 (65001),
 *     ENABLE_VIRTUAL_TERMINAL_PROCESSING, Alt+1..9, flechas, F1..F12,
 *     Tab/Shift+Tab, Backspace, Supr, Home/End, Ctrl+C.
 *   - POSIX: termios en modo crudo, secuencias ANSI (flechas, F1..F4,
 *     Home/End, Supr, PgUp/PgDn, Shift+Tab, Alt+1..9) con una pequena espera
 *     para distinguir Esc suelto de Esc+secuencia. UTF-8 por bytes.
 *
 * term_iniciar guarda el estado previo y term_restaurar lo recupera.
 * term_presentar escribe un fotograma completo en una sola llamada.
 */
#include "tui/term.h"

#include <stdio.h>
#include <string.h>

#include "tui/teclas.h"
#include "util/mem.h"

#ifdef _WIN32
#include <windows.h>

static HANDLE s_hin = INVALID_HANDLE_VALUE;
static HANDLE s_hout = INVALID_HANDLE_VALUE;
static DWORD s_modo_in = 0;
static DWORD s_modo_out = 0;
static int s_iniciado = 0;

/* Pasa a modo crudo/UTF-8 y guarda el estado previo. */
int term_iniciar(void)
{
    s_hin = GetStdHandle(STD_INPUT_HANDLE);
    s_hout = GetStdHandle(STD_OUTPUT_HANDLE);
    if (s_hin == INVALID_HANDLE_VALUE || s_hout == INVALID_HANDLE_VALUE) {
        return -1;
    }
    GetConsoleMode(s_hin, &s_modo_in);
    GetConsoleMode(s_hout, &s_modo_out);

    SetConsoleMode(s_hin, (s_modo_in &
                           ~(DWORD)(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT |
                                    ENABLE_PROCESSED_INPUT | ENABLE_QUICK_EDIT_MODE)) |
                              ENABLE_EXTENDED_FLAGS);
    SetConsoleMode(s_hout, s_modo_out | ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                               ENABLE_PROCESSED_OUTPUT);
    SetConsoleOutputCP(65001);
    s_iniciado = 1;
    term_escribir("\x1b[?25l\x1b[2J\x1b[H");
    return 0;
}

/* Restaura modo y estilos previos de la terminal. */
void term_restaurar(void)
{
    if (!s_iniciado) {
        return;
    }
    term_escribir("\x1b[0m\x1b[?25h");
    SetConsoleMode(s_hin, s_modo_in);
    SetConsoleMode(s_hout, s_modo_out);
    s_iniciado = 0;
}

/* Escribe ancho/alto en celdas; 120x35 si no se puede saber. */
void term_tamano(int *w, int *h)
{
    CONSOLE_SCREEN_BUFFER_INFO info;

    if (GetConsoleScreenBufferInfo(s_hout, &info)) {
        *w = info.srWindow.Right - info.srWindow.Left + 1;
        *h = info.srWindow.Bottom - info.srWindow.Top + 1;
    } else {
        *w = 120;
        *h = 35;
    }
}

/* Traduce un evento de teclado de Windows a Tecla (mapa compartido). */
static int mapear(const KEY_EVENT_RECORD *k, Tecla *t)
{
    return teclas_desde_vk((int)k->wVirtualKeyCode,
                           (int)k->dwControlKeyState,
                           (unsigned int)k->uChar.UnicodeChar, t);
}

/* Bloquea hasta obtener una tecla; 1 si llena *t. */
int term_leer(Tecla *t)
{
    INPUT_RECORD r;
    DWORD leidos;

    for (;;) {
        if (!ReadConsoleInputW(s_hin, &r, 1, &leidos) || leidos == 0) {
            return 0;
        }
        if (r.EventType == WINDOW_BUFFER_SIZE_EVENT) {
            t->codigo = T_RESIZE;
            return 1;
        }
        if (r.EventType == KEY_EVENT && r.Event.KeyEvent.bKeyDown) {
            if (mapear(&r.Event.KeyEvent, t)) {
                return 1;
            }
        }
    }
}

/* Escribe una cadena tal cual a la salida. */
void term_escribir(const char *texto)
{
    DWORD escritos;

    WriteConsoleA(s_hout, texto, (DWORD)strlen(texto), &escritos, NULL);
}

/* Borra la pantalla y vuelve a la esquina superior izquierda. */
void term_limpiar(void)
{
    term_escribir("\x1b[2J\x1b[H");
}

#else /* POSIX */

#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

static struct termios s_orig;
static int s_iniciado = 0;

int term_iniciar(void)
{
    struct termios raw;

    if (!isatty(STDIN_FILENO)) {
        return -1;
    }
    if (tcgetattr(STDIN_FILENO, &s_orig) != 0) {
        return -1;
    }
    raw = s_orig;
    raw.c_iflag &= (tcflag_t)~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= (tcflag_t)~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    s_iniciado = 1;
    term_escribir("\x1b[?25l\x1b[2J\x1b[H");
    return 0;
}

void term_restaurar(void)
{
    if (!s_iniciado) {
        return;
    }
    term_escribir("\x1b[0m\x1b[?25h");
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &s_orig);
    s_iniciado = 0;
}

void term_tamano(int *w, int *h)
{
    struct winsize ws;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        *w = ws.ws_col;
        *h = ws.ws_row;
    } else {
        *w = 120;
        *h = 35;
    }
}

/* Lee un byte crudo; 1 si lo obtuvo. */
static int leer_byte(unsigned char *c)
{
    return read(STDIN_FILENO, c, 1) == 1;
}

/* select() con tiempo limite en ms para secuencias de escape. */
static int hay_mas(int ms)
{
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

int term_leer(Tecla *t)
{
    unsigned char c;

    t->codigo = T_NINGUNA;
    t->ch = 0;
    t->texto[0] = '\0';
    if (!leer_byte(&c)) {
        return 0;
    }
    if (c == 27) {
        unsigned char s;
        if (!hay_mas(40)) {
            t->codigo = T_ESC;
            return 1;
        }
        if (!leer_byte(&s)) {
            t->codigo = T_ESC;
            return 1;
        }
        if (s == '[') {
            unsigned char f;
            if (!leer_byte(&f)) {
                return 0;
            }
            switch (f) {
            case 'A': t->codigo = T_UP; return 1;
            case 'B': t->codigo = T_DOWN; return 1;
            case 'C': t->codigo = T_RIGHT; return 1;
            case 'D': t->codigo = T_LEFT; return 1;
            case 'H': t->codigo = T_HOME; return 1;
            case 'F': t->codigo = T_END; return 1;
            case 'Z': t->codigo = T_BTAB; return 1;
            case '1': case '2': case '3': case '4': case '5': case '6': {
                unsigned char fin;
                if (leer_byte(&fin) && fin == '~') {
                    if (f == '1' || f == '7') t->codigo = T_HOME;
                    else if (f == '4' || f == '8') t->codigo = T_END;
                    else if (f == '3') t->codigo = T_DEL;
                    else if (f == '5') t->codigo = T_PGUP;
                    else if (f == '6') t->codigo = T_PGDN;
                    return 1;
                }
                return 0;
            }
            default:
                return 0;
            }
        }
        if (s == 'O') {
            unsigned char f;
            if (!leer_byte(&f)) {
                return 0;
            }
            if (f == 'P') t->codigo = T_F1;
            else if (f == 'Q') t->codigo = T_F2;
            else if (f == 'R') t->codigo = T_F3;
            else if (f == 'S') t->codigo = T_F4;
            else return 0;
            return 1;
        }
        if (s >= '1' && s <= '9') {
            t->codigo = T_ALT((int)(s - '0'));
            return 1;
        }
        t->codigo = T_ESC;
        return 1;
    }
    if (c == 3) { t->codigo = T_CTRL_C; return 1; }
    if (c == 13 || c == 10) { t->codigo = T_ENTER; return 1; }
    if (c == 9) { t->codigo = T_TAB; return 1; }
    if (c == 127 || c == 8) { t->codigo = T_BACKSPACE; return 1; }
    if (c < 0x80) {
        t->codigo = T_CHAR;
        t->ch = c;
        t->texto[0] = (char)c;
        t->texto[1] = '\0';
        return 1;
    }
    {
        int extra = (c & 0xE0) == 0xC0 ? 1 : ((c & 0xF0) == 0xE0 ? 2 : 3);
        int i;
        t->texto[0] = (char)c;
        for (i = 1; i <= extra; i++) {
            unsigned char cont;
            if (!leer_byte(&cont)) {
                break;
            }
            t->texto[i] = (char)cont;
        }
        t->texto[extra + 1] = '\0';
        t->codigo = T_CHAR;
        t->ch = (int)c;
        return 1;
    }
}

void term_escribir(const char *texto)
{
    fputs(texto, stdout);
}

void term_limpiar(void)
{
    term_escribir("\x1b[2J\x1b[H");
}

#endif

/* Renderiza el fotograma y lo escribe de una sola vez. */
void term_presentar(Pantalla *p)
{
    size_t len = 0;
    char *buf = pan_render(p, &len);

    fwrite(buf, 1, len, stdout);
    fflush(stdout);
    mem_free(buf);
}
