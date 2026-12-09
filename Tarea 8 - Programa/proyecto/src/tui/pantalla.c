/*
 * pantalla.c - Bufer de celdas y dibujo a secuencias ANSI.
 *
 * Una Pantalla es una rejilla de w x h celdas. Cada celda guarda un caracter
 * UTF-8 (hasta 4 bytes + terminador), color de frente, color de fondo y
 * atributo (negrita). Nada se escribe directamente a la terminal: se dibuja
 * sobre el bufer y pan_render produce una cadena con escapes ANSI (posicion
 * de cursor + color por celda) que term_presentar envia de una vez.
 *
 * pan_texto mide el ancho en caracteres Unicode, no en bytes, para que los
 * acentos y los simbolos de dibujo no rompan la alineacion. Todo se recorta
 * a los limites del bufer: dibujar fuera no hace nada.
 *
 * Ademas de celdas, Pantalla acumula decoraciones redondeadas (`Deco`) en un
 * array fijo. En Windows GDI `pintor_pintar` las pinta con RoundRect; el
 * fallback ANSI de `pan_render` las ignora y conserva marcos Unicode/ASCII.
 */
#include "tui/pantalla.h"

#include <stdio.h>
#include <string.h>

#include "tui/estilo.h"
#include "util/mem.h"
#include "util/str.h"

/* Devuelve la celda (x,y) o NULL si esta fuera; evita accesos invalidos. */
static Celda *celda(Pantalla *p, int x, int y)
{
    if (x < 0 || y < 0 || x >= p->w || y >= p->h) {
        return NULL;
    }
    return &p->c[(size_t)y * (size_t)p->w + (size_t)x];
}

/* Reserva el bufer, limpia y fija fondo lavanda. */
void pan_init(Pantalla *p, int w, int h)
{
    p->w = w;
    p->h = h;
    p->c = (Celda *)mem_calloc((size_t)w * (size_t)h, sizeof(Celda));
    p->n_decos = 0;
    pan_limpiar(p, COL_FONDO);
}

/* Libera el bufer; seguro sobre una Pantalla ya liberada. */
void pan_free(Pantalla *p)
{
    mem_free(p->c);
    p->c = NULL;
    p->w = 0;
    p->h = 0;
    p->n_decos = 0;
}

/* Reinicia todo el bufer con celdas vacias del color dado. */
void pan_limpiar(Pantalla *p, Color fondo)
{
    int i;
    size_t total = (size_t)p->w * (size_t)p->h;

    for (i = 0; i < (int)total; i++) {
        p->c[i].ch[0] = ' ';
        p->c[i].ch[1] = '\0';
        p->c[i].fg = (unsigned char)COL_TEXTO;
        p->c[i].bg = (unsigned char)fondo;
        p->c[i].attr = 0;
    }
    p->n_decos = 0; /* cada fotograma re-registra decoraciones */
}

/* Pinta un rectangulo de fondo sin tocar el texto. */
void pan_relleno(Pantalla *p, int x, int y, int w, int h, Color fondo)
{
    int i;
    int j;

    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            Celda *c = celda(p, x + i, y + j);
            if (c != NULL) {
                c->ch[0] = ' ';
                c->ch[1] = '\0';
                c->bg = (unsigned char)fondo;
            }
        }
    }
}

/* Coloca un caracter UTF-8 (1 celda) con colores y negrita. */
void pan_poner(Pantalla *p, int x, int y, const char *utf8, Color fg, Color bg, int attr)
{
    Celda *c = celda(p, x, y);

    if (c == NULL) {
        return;
    }
    str_copiar(c->ch, sizeof(c->ch), utf8);
    c->fg = (unsigned char)fg;
    c->bg = (unsigned char)bg;
    c->attr = (unsigned char)(attr ? 1 : 0);
}

/* Escribe texto; cada caracter Unicode ocupa una celda. */
void pan_texto(Pantalla *p, int x, int y, Color fg, Color bg, const char *s)
{
    int col = 0;
    int b;

    if (s == NULL) {
        return;
    }
    while ((b = utf8_bytes(s)) > 0) {
        char tmp[5];
        int i;

        for (i = 0; i < b; i++) {
            tmp[i] = s[i];
        }
        tmp[b] = '\0';
        pan_poner(p, x + col, y, tmp, fg, bg, 0);
        s += b;
        col++;
    }
}

/* Como pan_texto pero recorta a w celdas y rellena con espacios. */
void pan_texto_n(Pantalla *p, int x, int y, int w, Color fg, Color bg, const char *s)
{
    char recorte[512];
    int usado;
    int i;

    if (w <= 0) {
        return;
    }
    if (s == NULL) {
        s = "";
    }
    usado = utf8_copiar_ancho(recorte, sizeof(recorte), s, w);
    pan_texto(p, x, y, fg, bg, recorte);
    for (i = usado; i < w; i++) {
        pan_poner(p, x + i, y, " ", fg, bg, 0);
    }
}

/* Alinea a la derecha: la ultima celda queda en xder. */
void pan_texto_der(Pantalla *p, int xder, int y, Color fg, Color bg, const char *s)
{
    int ancho = (int)utf8_len(s == NULL ? "" : s);

    pan_texto(p, xder - ancho + 1, y, fg, bg, s);
}

/* Centra el texto dentro de un campo de ancho w. */
void pan_centrado(Pantalla *p, int x, int y, int w, Color fg, Color bg, const char *s)
{
    int ancho = (int)utf8_len(s == NULL ? "" : s);
    int inicio = x + (w - ancho) / 2;

    if (inicio < x) {
        inicio = x;
    }
    pan_texto(p, inicio, y, fg, bg, s);
}

/* Linea horizontal (o '-' en ASCII). */
void pan_hl(Pantalla *p, int x, int y, int w, Color fg)
{
    int i;

    for (i = 0; i < w; i++) {
        Celda *c = celda(p, x + i, y);
        if (c != NULL) {
            c->fg = (unsigned char)fg;
            str_copiar(c->ch, sizeof(c->ch), "\xE2\x94\x80");
            if (estilo_ascii()) {
                str_copiar(c->ch, sizeof(c->ch), "-");
            }
        }
    }
}

/* Registra un rectangulo redondeado, recortado a los limites de Pantalla. */
void pan_deco_redonda(Pantalla *p, int x, int y, int w, int h, Color fondo,
                      Color borde, int radio)
{
    Deco *d;
    int x2;
    int y2;

    if (p == NULL || w <= 0 || h <= 0 || p->n_decos >= DECOS_MAX) {
        return;
    }
    /* recortar sin aceptar coordenadas fuera del bufer */
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (w <= 0 || h <= 0 || x >= p->w || y >= p->h) {
        return;
    }
    x2 = x + w;
    y2 = y + h;
    if (x2 > p->w) x2 = p->w;
    if (y2 > p->h) y2 = p->h;
    w = x2 - x;
    h = y2 - y;
    if (w <= 0 || h <= 0) return;

    d = &p->decos[p->n_decos++];
    d->x = x;
    d->y = y;
    d->w = w;
    d->h = h;
    d->radio = radio;
    d->tipo = DEC_REDONDA;
    d->fondo = (unsigned char)fondo;
    d->borde = (unsigned char)borde;
}

/* Marco rectangular; 'redondo' elige esquinas redondeadas; ASCII usa + - |. */
void pan_marco(Pantalla *p, int x, int y, int w, int h, Color borde, Color fondo, int redondo)
{
    const char *tl = redondo ? "\xE2\x95\xAD" : "\xE2\x94\x8C";
    const char *tr = redondo ? "\xE2\x95\xAE" : "\xE2\x94\x90";
    const char *bl = redondo ? "\xE2\x95\xB0" : "\xE2\x94\x94";
    const char *br = redondo ? "\xE2\x95\xAF" : "\xE2\x94\x98";
    const char *hz = "\xE2\x94\x80";
    const char *vt = "\xE2\x94\x82";
    int i;

    if (w < 2 || h < 2) {
        return;
    }

    /* En GUI Windows, el pintor dibuja un borde redondeado real; no taparlo. */
    if (estilo_redondo()) {
        pan_relleno(p, x + 1, y + 1, w - 2, h - 2, fondo);
        pan_deco_redonda(p, x, y, w, h, fondo, borde, 0);
        return;
    }

    if (estilo_ascii()) {
        tl = "+";
        tr = "+";
        bl = "+";
        br = "+";
        hz = "-";
        vt = "|";
    }
    pan_relleno(p, x + 1, y + 1, w - 2, h - 2, fondo);
    for (i = 1; i < w - 1; i++) {
        pan_poner(p, x + i, y, hz, borde, fondo, 0);
        pan_poner(p, x + i, y + h - 1, hz, borde, fondo, 0);
    }
    for (i = 1; i < h - 1; i++) {
        pan_poner(p, x, y + i, vt, borde, fondo, 0);
        pan_poner(p, x + w - 1, y + i, vt, borde, fondo, 0);
    }
    pan_poner(p, x, y, tl, borde, fondo, 0);
    pan_poner(p, x + w - 1, y, tr, borde, fondo, 0);
    pan_poner(p, x, y + h - 1, bl, borde, fondo, 0);
    pan_poner(p, x + w - 1, y + h - 1, br, borde, fondo, 0);
}

/* Marco redondo con titulo arriba a la izquierda y contador a la derecha. */
void pan_marco_titulo(Pantalla *p, int x, int y, int w, int h, const char *titulo,
                      const char *contador)
{
    int ancho;

    pan_marco(p, x, y, w, h, COL_BORDE, COL_PANEL, 1);
    if (titulo != NULL && w > 6) {
        ancho = (int)utf8_len(titulo);
        if (ancho > w - 8) {
            ancho = w - 8;
        }
        pan_poner(p, x + 2, y, " ", COL_TEXTO, COL_PANEL, 0);
        pan_texto_n(p, x + 3, y, ancho, COL_TEXTO, COL_PANEL, titulo);
        pan_poner(p, x + 3 + ancho, y, " ", COL_TEXTO, COL_PANEL, 0);
    }
    if (contador != NULL && w > 12) {
        pan_texto_der(p, x + w - 3, y, COL_TENUE, COL_PANEL, contador);
        pan_poner(p, x + w - 3 - (int)utf8_len(contador), y, " ", COL_TENUE, COL_PANEL, 0);
    }
}

/* ------------------------------------------------------------------ */
/* Volcado a secuencia de escape                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    char *d;
    size_t n;
    size_t cap;
} Sal;

/* Asegura espacio para extra bytes mas, duplicando capacidad. */
static void sal_reservar(Sal *s, size_t extra)
{
    if (s->n + extra + 1 > s->cap) {
        size_t cap = s->cap == 0 ? 4096 : s->cap;
        while (cap < s->n + extra + 1) {
            cap *= 2;
        }
        s->d = (char *)mem_realloc(s->d, cap);
        s->cap = cap;
    }
}

/* Agrega una cadena al final del buffer de salida. */
static void sal_txt(Sal *s, const char *t)
{
    size_t l = strlen(t);

    sal_reservar(s, l);
    memcpy(s->d + s->n, t, l);
    s->n += l;
    s->d[s->n] = '\0';
}

/* Emite SGR de color por celda (38;2;..;48;2;..); nada si no hay color. */
static void sal_color(Sal *s, Color fg, Color bg, int attr)
{
    char tmp[96];
    const RGB *f = estilo_rgb(fg);
    const RGB *b = estilo_rgb(bg);

    if (!estilo_color()) {
        return;
    }
    snprintf(tmp, sizeof(tmp), "\x1b[0%s;38;2;%d;%d;%d;48;2;%d;%d;%dm",
             attr ? ";1" : "", f->r, f->g, f->b, b->r, b->g, b->b);
    sal_txt(s, tmp);
}

/* Construye el fotograma completo en ANSI; *len recibe el largo. */
char *pan_render(const Pantalla *p, size_t *len)
{
    Sal s = {NULL, 0, 0};
    int x;
    int y;
    Color fg_act = COL_N;
    Color bg_act = COL_N;
    int attr_act = -1;
    char tmp[32];

    sal_reservar(&s, 64);
    s.d[0] = '\0';
    sal_txt(&s, "\x1b[0m");
    for (y = 0; y < p->h; y++) {
        snprintf(tmp, sizeof(tmp), "\x1b[%d;1H", y + 1);
        sal_txt(&s, tmp);
        for (x = 0; x < p->w; x++) {
            const Celda *c = &p->c[(size_t)y * (size_t)p->w + (size_t)x];
            if (c->fg != fg_act || c->bg != bg_act || c->attr != attr_act) {
                sal_color(&s, (Color)c->fg, (Color)c->bg, c->attr);
                fg_act = (Color)c->fg;
                bg_act = (Color)c->bg;
                attr_act = c->attr;
            }
            if (c->ch[0] == '\0') {
                sal_txt(&s, " ");
            } else {
                sal_txt(&s, c->ch);
            }
        }
    }
    sal_txt(&s, "\x1b[0m");
    if (len != NULL) {
        *len = s.n;
    }
    return s.d;
}
