/*
 * pintor.c - Pintura GDI de Pantalla (solo Windows).
 *
 * Cada Celda se pinta como rectangulo de fondo + glifo UTF-8 convertido a
 * UTF-16. Los colores salen de estilo_rgb. No usa ANSI ni consola. Con
 * estilo_color()==0 se pinta sin color pero se conservan los marcadores.
 */
#include "gui/pintor.h"

#include <string.h>

#include "tui/estilo.h"

/* Crea una fuente monoespacio ajustada al DPI. */
static HFONT crear_fuente(int dpi, int peso)
{
    int altura = -MulDiv(16, dpi, 96);

    return CreateFontW(altura, 0, 0, 0, peso, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN,
                       L"Consolas");
}

int pintor_init(Pintor *pintor, HWND hwnd, int dpi)
{
    HDC hdc;
    HFONT old;
    TEXTMETRICW tm;

    if (pintor == NULL) {
        return -1;
    }
    memset(pintor, 0, sizeof(*pintor));
    if (dpi <= 0) {
        dpi = 96;
    }
    pintor->dpi = dpi;
    pintor->fuente = crear_fuente(dpi, FW_NORMAL);
    pintor->fuente_bold = crear_fuente(dpi, FW_BOLD);
    if (pintor->fuente == NULL) {
        pintor->fuente = (HFONT)GetStockObject(SYSTEM_FIXED_FONT);
    }

    hdc = GetDC(hwnd);
    old = (HFONT)SelectObject(hdc, pintor->fuente);
    if (GetTextMetricsW(hdc, &tm)) {
        pintor->celda_w = tm.tmAveCharWidth;
        pintor->celda_h = tm.tmHeight + tm.tmExternalLeading;
    } else {
        pintor->celda_w = 8;
        pintor->celda_h = 16;
    }
    if (pintor->celda_w < 1) pintor->celda_w = 8;
    if (pintor->celda_h < 1) pintor->celda_h = 16;
    SelectObject(hdc, old);
    ReleaseDC(hwnd, hdc);
    return 0;
}

void pintor_free(Pintor *pintor)
{
    if (pintor == NULL) {
        return;
    }
    if (pintor->fuente != NULL && pintor->fuente != GetStockObject(SYSTEM_FIXED_FONT)) {
        DeleteObject(pintor->fuente);
    }
    if (pintor->fuente_bold != NULL) {
        DeleteObject(pintor->fuente_bold);
    }
    pintor->fuente = NULL;
    pintor->fuente_bold = NULL;
}

int pintor_recrear(Pintor *pintor, HWND hwnd, int dpi)
{
    pintor_free(pintor);
    return pintor_init(pintor, hwnd, dpi);
}

/* Convierte RGB de la paleta a COLORREF sin la macro RGB de Windows. */
#define CREF(r,g,b) ((COLORREF)(((DWORD)(BYTE)(r)) | (((DWORD)(BYTE)(g)) << 8) | (((DWORD)(BYTE)(b)) << 16)))

static COLORREF a_color(Color c, int color_activo, Color si_no)
{
    const RGB *rgb;

    if (!color_activo) {
        c = si_no;
    }
    rgb = estilo_rgb(c);
    return CREF(rgb->r, rgb->g, rgb->b);
}

/* Rellena un rectangulo con un color GDI. */
static void rellenar(HDC dc, const RECT *r, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, r, brush);
    DeleteObject(brush);
}

void pintor_pintar(Pintor *pintor, HDC memDC, const Pantalla *p)
{
    int x;
    int y;
    int i;
    int cw;
    int ch;
    int color_activo;
    COLORREF color_pagina;

    if (pintor == NULL || memDC == NULL || p == NULL || p->c == NULL) {
        return;
    }
    if (pintor->fuente == NULL) {
        return;
    }
    cw = pintor->celda_w;
    ch = pintor->celda_h;
    color_activo = estilo_color();
    color_pagina = a_color(COL_FONDO, color_activo, COL_FONDO);

    SetBkMode(memDC, TRANSPARENT);

    /* Pasada 1: fondo cuadrado de cada celda. */
    for (y = 0; y < p->h; y++) {
        for (x = 0; x < p->w; x++) {
            const Celda *cell = &p->c[y * p->w + x];
            RECT celda_rect;
            COLORREF bg = a_color((Color)cell->bg, color_activo, COL_FONDO);

            celda_rect.left = x * cw;
            celda_rect.top = y * ch;
            celda_rect.right = celda_rect.left + cw;
            celda_rect.bottom = celda_rect.top + ch;
            rellenar(memDC, &celda_rect, bg);
        }
    }

    /* Pasada 2: decoraciones redondeadas, antes del texto para no taparlo. */
    for (i = 0; i < p->n_decos; i++) {
        const Deco *d = &p->decos[i];
        RECT r;
        HBRUSH brush;
        HPEN pen;
        HGDIOBJ oldBrush;
        HGDIOBJ oldPen;
        int rx;
        int ry;
        int ancho_px;
        int alto_px;

        if (d->tipo != DEC_REDONDA || d->w <= 0 || d->h <= 0) {
            continue;
        }
        r.left = d->x * cw;
        r.top = d->y * ch;
        r.right = (d->x + d->w) * cw;
        r.bottom = (d->y + d->h) * ch;
        ancho_px = r.right - r.left;
        alto_px = r.bottom - r.top;
        rx = d->radio > 0 ? d->radio : (cw < ch ? cw : ch);
        ry = d->radio > 0 ? d->radio : (cw < ch ? cw : ch);
        if (rx < 3) rx = 3;
        if (ry < 3) ry = 3;
        if (rx * 2 > ancho_px) rx = ancho_px / 2;
        if (ry * 2 > alto_px) ry = alto_px / 2;

        /* Borra cuadrados de celda en las esquinas antes de RoundRect. */
        rellenar(memDC, &r, color_pagina);
        brush = CreateSolidBrush(a_color((Color)d->fondo, color_activo, COL_FONDO));
        pen = CreatePen(PS_SOLID, 1, a_color((Color)d->borde, color_activo, COL_TEXTO));
        oldBrush = SelectObject(memDC, brush);
        oldPen = SelectObject(memDC, pen);
        RoundRect(memDC, r.left, r.top, r.right, r.bottom, rx * 2, ry * 2);
        SelectObject(memDC, oldBrush);
        SelectObject(memDC, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    /* Pasada 3: glifos UTF-8 -> UTF-16, con fondo transparente. */
    for (y = 0; y < p->h; y++) {
        for (x = 0; x < p->w; x++) {
            const Celda *cell = &p->c[y * p->w + x];
            int px = x * cw;
            int py = y * ch;
            RECT celda_rect;
            COLORREF fg = a_color((Color)cell->fg, color_activo, COL_TEXTO);
            HFONT oldfont;

            celda_rect.left = px;
            celda_rect.top = py;
            celda_rect.right = px + cw;
            celda_rect.bottom = py + ch;

            if (cell->ch[0] != '\0') {
                WCHAR wbuf[4];
                int n = MultiByteToWideChar(CP_UTF8, 0, cell->ch,
                                            (int)strlen(cell->ch), wbuf, 3);
                if (n > 0) {
                    wbuf[n] = L'\0';
                    SetTextColor(memDC, fg);
                    oldfont = (HFONT)SelectObject(
                        memDC, (cell->attr & 1) ? pintor->fuente_bold : pintor->fuente);
                    ExtTextOutW(memDC, px, py, ETO_CLIPPED, &celda_rect, wbuf, (UINT)n, NULL);
                    SelectObject(memDC, oldfont);
                }
            }
        }
    }
}
