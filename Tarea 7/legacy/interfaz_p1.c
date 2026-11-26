#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>

#include "modelo.h"
#include "util.h"
#include "cliente.h"
#include "prestamo.h"
#include "almacenamiento.h"
#include "interfaz.h"

/* ------------------------------------------------------------------ */
/* Tema visual inspirado en opencode.ai                               */
/* ------------------------------------------------------------------ */

#define TXT_MAIN L"VentanaPrincipal"
#define TXT_FORM L"FormularioModal"
#define TXT_REP  L"VentanaReporte"
#define TXT_CONF L"DialogoConfirmar"

#define C_FONDO        RGB(0x0C, 0x0C, 0x0C)
#define C_PANEL        RGB(0x16, 0x16, 0x16)
#define C_SUBTLE       RGB(0x1A, 0x1A, 0x1A)
#define C_HOVER        RGB(0x24, 0x24, 0x24)
#define C_BORDE        RGB(0x2E, 0x2E, 0x2E)
#define C_BORDE_FUERTE RGB(0x4B, 0x4B, 0x4B)
#define C_DESHABILITADO RGB(0x6A, 0x6A, 0x6A)
#define C_MUTED        RGB(0x8F, 0x8F, 0x8F)
#define C_CUERPO       RGB(0xAE, 0xAE, 0xAE)
#define C_ENFASIS      RGB(0xDB, 0xDB, 0xDB)
#define C_TITULO       RGB(0xFA, 0xFA, 0xFA)
#define C_ACENTO       RGB(0x6B, 0x8F, 0xFF)
#define C_ACENTO_HOVER RGB(0x87, 0xA3, 0xFF)
#define C_PELIGRO      RGB(0xFF, 0x6B, 0x6B)
#define C_PELIGRO_HOVER RGB(0x3A, 0x21, 0x21)
#define C_PELIGRO_SUAVE RGB(0x2A, 0x1A, 0x1A)

#define ANCHO_INICIAL 1240
#define ALTO_INICIAL   780
#define ANCHO_MINIMO  1160
#define ALTO_MINIMO    700

#define ID_LISTA_CLIENTES   101
#define ID_LISTA_PRESTAMOS  102
#define ID_BTN_CLI_ADD      103
#define ID_BTN_CLI_EDIT     104
#define ID_BTN_CLI_DEL      105
#define ID_BTN_CLI_REP      106
#define ID_BTN_PRE_ADD      107
#define ID_BTN_PRE_REP      108
#define ID_BTN_PRE_DEL      109

#define ID_FORM_ACEPTAR     201
#define ID_FORM_CANCELAR    202
#define ID_FORM_EDIT_BASE   300

#define ID_CONF_ACEPTAR     401
#define ID_CONF_CANCELAR    402

#define ID_REP_EDIT         501
#define ID_REP_COPIAR       502
#define ID_REP_CERRAR       503

#define PROP_TIPO    "tipoBoton"
#define PROP_HOVER   "hoverBoton"
#define PROP_PRESSED "pressedBoton"

typedef enum {
    BTN_PRIMARIO = 1,
    BTN_SECUNDARIO,
    BTN_PELIGRO
} TipoBoton;

typedef struct {
    RECT panel;
    RECT lista;
    int  botonY;
    int  anchoCols[8];
} PanelLayout;

static HINSTANCE hInst;
static HWND hMain;
static HWND hListaClientes;
static HWND hListaPrestamos;
static HWND hBtnCliAdd;
static HWND hBtnCliEdit;
static HWND hBtnCliDel;
static HWND hBtnCliRep;
static HWND hBtnPreAdd;
static HWND hBtnPreRep;
static HWND hBtnPreDel;

static PanelLayout layCli;
static PanelLayout layPre;

static HFONT fMarca;
static HFONT fTitulo;
static HFONT fCuerpo;
static HFONT fLista;
static HFONT fMini;
static HFONT fValor;
static HFONT fReporte;

static HBRUSH brFondo;
static HBRUSH brPanel;
static HBRUSH brCampo;
static HBRUSH brHover;
static HBRUSH brBorde;
static HBRUSH brBordeFuerte;
static HBRUSH brAcento;
static HBRUSH brAcentoClaro;
static HBRUSH brPeligro;
static HBRUSH brPeligroSuave;
static HBRUSH brTitulo;
static HBRUSH brEnfasis;

static char statusTexto[512];
static COLORREF statusColor = C_MUTED;

static int refrescando = 0;
static HMODULE g_uxtheme = NULL;

static const char *TIT_CLI[3] = { "ID", "NOMBRE", "IDENTIFICACION" };
static const int   ALIN_CLI[3] = { 0, 0, 0 };
static const char *TIT_PRE[8] = {
    "ID", "VEHÍCULO", "PRECIO", "AVANCE", "FINANCIADO", "MESES", "TASA", "CUOTA"
};
static const int ALIN_PRE[8] = { 0, 0, 1, 1, 1, 1, 1, 1 };

/* ------------------------------------------------------------------ */
/* Fuentes, pinceles y utilidades de dibujo                           */
/* ------------------------------------------------------------------ */

static HFONT crear_fuente(int alto, int peso)
{
    HFONT f = CreateFontW(-alto, 0, 0, 0, peso, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    return f;
}

static void crear_recursos_graficos(void)
{
    fMarca   = crear_fuente(22, FW_NORMAL);
    fTitulo  = crear_fuente(17, FW_NORMAL);
    fCuerpo  = crear_fuente(13, FW_NORMAL);
    fLista   = crear_fuente(13, FW_NORMAL);
    fMini    = crear_fuente(11, FW_NORMAL);
    fValor   = crear_fuente(16, FW_NORMAL);
    fReporte = crear_fuente(13, FW_NORMAL);

    brFondo        = CreateSolidBrush(C_FONDO);
    brPanel        = CreateSolidBrush(C_PANEL);
    brCampo        = CreateSolidBrush(C_SUBTLE);
    brHover        = CreateSolidBrush(C_HOVER);
    brBorde        = CreateSolidBrush(C_BORDE);
    brBordeFuerte  = CreateSolidBrush(C_BORDE_FUERTE);
    brAcento       = CreateSolidBrush(C_ACENTO);
    brAcentoClaro  = CreateSolidBrush(C_ACENTO_HOVER);
    brPeligro      = CreateSolidBrush(C_PELIGRO);
    brPeligroSuave = CreateSolidBrush(C_PELIGRO_SUAVE);
    brTitulo       = CreateSolidBrush(C_TITULO);
    brEnfasis      = CreateSolidBrush(C_ENFASIS);
}

static HBRUSH brush_color(COLORREF c)
{
    if (c == C_FONDO) return brFondo;
    if (c == C_PANEL) return brPanel;
    if (c == C_SUBTLE) return brCampo;
    if (c == C_HOVER) return brHover;
    if (c == C_BORDE) return brBorde;
    if (c == C_BORDE_FUERTE) return brBordeFuerte;
    if (c == C_ACENTO) return brAcento;
    if (c == C_ACENTO_HOVER) return brAcentoClaro;
    if (c == C_PELIGRO) return brPeligro;
    if (c == C_PELIGRO_SUAVE) return brPeligroSuave;
    if (c == C_TITULO) return brTitulo;
    if (c == C_ENFASIS) return brEnfasis;
    return brPanel;
}

/* Bordes redondeados: el toque "bubbly" sin dejar el tema oscuro. */
static void redondear(HDC dc, RECT r, COLORREF relleno, COLORREF borde, int radio)
{
    HPEN pluma = CreatePen(PS_SOLID, 1, borde);
    HBRUSH brocha = relleno == (COLORREF)-1
                    ? (HBRUSH)GetStockObject(NULL_BRUSH)
                    : brush_color(relleno);
    HGDIOBJ viejaPluma = SelectObject(dc, pluma);
    HGDIOBJ viejaBrocha = SelectObject(dc, brocha);

    RoundRect(dc, r.left, r.top, r.right, r.bottom, radio, radio);

    SelectObject(dc, viejaPluma);
    SelectObject(dc, viejaBrocha);
    DeleteObject(pluma);
}

static void linea_h(HDC dc, int x1, int x2, int y, COLORREF color)
{
    RECT r;
    r.left = x1;
    r.top = y;
    r.right = x2;
    r.bottom = y + 1;
    FillRect(dc, &r, brush_color(color));
}

static void linea_v(HDC dc, int x, int y1, int y2, COLORREF color)
{
    RECT r;
    r.left = x;
    r.top = y1;
    r.right = x + 1;
    r.bottom = y2;
    FillRect(dc, &r, brush_color(color));
}

/* GDI no respeta la pagina de codigos UTF-8 del proceso: hay que
   convertir a UTF-16 y usar las funciones Unicode. */
static const wchar_t *a_ancho(const char *texto)
{
    static wchar_t buf[4096];
    int n;

    if (!texto) return L"";
    n = MultiByteToWideChar(CP_UTF8, 0, texto, -1, buf,
                            (int)(sizeof buf / sizeof buf[0]));
    if (n <= 0) buf[0] = L'\0';
    return buf;
}

static wchar_t *a_ancho_dup(const char *texto)
{
    wchar_t *r;
    int n;

    if (!texto) texto = "";
    n = MultiByteToWideChar(CP_UTF8, 0, texto, -1, NULL, 0);
    if (n <= 0) return NULL;
    r = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
    if (!r) return NULL;
    if (MultiByteToWideChar(CP_UTF8, 0, texto, -1, r, n) <= 0) {
        free(r);
        return NULL;
    }
    return r;
}

static void dibujar_texto_w(HDC dc, HFONT f, COLORREF color, int x, int y,
                            const wchar_t *texto)
{
    HGDIOBJ viejo = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, texto, (int)wcslen(texto));
    SelectObject(dc, viejo);
}

static void dibujar_texto_rect_w(HDC dc, HFONT f, COLORREF color, RECT r,
                                 const wchar_t *texto, UINT formato)
{
    HGDIOBJ viejo = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, texto, -1, &r, formato);
    SelectObject(dc, viejo);
}

static void dibujar_texto(HDC dc, HFONT f, COLORREF color, int x, int y,
                          const char *texto)
{
    dibujar_texto_w(dc, f, color, x, y, a_ancho(texto));
}

static void dibujar_texto_rect(HDC dc, HFONT f, COLORREF color, RECT r,
                               const char *texto, UINT formato)
{
    dibujar_texto_rect_w(dc, f, color, r, a_ancho(texto), formato);
}

static int ancho_texto(HDC dc, HFONT f, const char *texto)
{
    SIZE s;
    HGDIOBJ viejo;
    const wchar_t *w = a_ancho(texto);

    viejo = SelectObject(dc, f);
    GetTextExtentPoint32W(dc, w, (int)wcslen(w), &s);
    SelectObject(dc, viejo);
    return (int)s.cx;
}

static void dibujar_label(HDC dc, HFONT f, COLORREF color, int x, int y,
                          const char *texto)
{
    HGDIOBJ viejo = SelectObject(dc, f);
    const wchar_t *w = a_ancho(texto);
    int extra = SetTextCharacterExtra(dc, 1);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, w, (int)wcslen(w));
    SetTextCharacterExtra(dc, extra);
    SelectObject(dc, viejo);
}

static void dibujar_label_rect(HDC dc, HFONT f, COLORREF color, RECT r,
                               const char *texto, UINT formato)
{
    HGDIOBJ viejo = SelectObject(dc, f);
    const wchar_t *w = a_ancho(texto);
    int extra = SetTextCharacterExtra(dc, 1);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, w, -1, &r, formato);
    SetTextCharacterExtra(dc, extra);
    SelectObject(dc, viejo);
}

/* ------------------------------------------------------------------ */
/* Modo oscuro del sistema y barra de titulo                          */
/* ------------------------------------------------------------------ */

static void preparar_modo_oscuro(void)
{
    typedef int (WINAPI *PFN_SetPreferredAppMode)(int);
    PFN_SetPreferredAppMode set;

    g_uxtheme = LoadLibraryA("uxtheme.dll");
    if (!g_uxtheme) return;

    set = (PFN_SetPreferredAppMode)(void *)GetProcAddress(g_uxtheme, MAKEINTRESOURCEA(135));
    if (set) set(2);
}

static void permitir_oscuro(HWND hwnd)
{
    typedef BOOL (WINAPI *PFN_AllowDarkModeForWindow)(HWND, BOOL);
    PFN_AllowDarkModeForWindow allow;

    if (!g_uxtheme) return;
    allow = (PFN_AllowDarkModeForWindow)(void *)GetProcAddress(g_uxtheme, MAKEINTRESOURCEA(133));
    if (allow) allow(hwnd, TRUE);
    SetWindowTheme(hwnd, L"DarkMode_Explorer", NULL);
}

static void titulo_oscuro(HWND hwnd)
{
    typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    PFN_DwmSetWindowAttribute set;
    BOOL activo = TRUE;
    COLORREF cap = C_FONDO;
    COLORREF borde = C_BORDE;
    COLORREF texto = C_TITULO;

    if (!dwm) return;
    set = (PFN_DwmSetWindowAttribute)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (set) {
        set(hwnd, 20, &activo, sizeof activo);
        set(hwnd, 19, &activo, sizeof activo);
        set(hwnd, 35, &cap, sizeof cap);
        set(hwnd, 34, &borde, sizeof borde);
        set(hwnd, 36, &texto, sizeof texto);
    }
    FreeLibrary(dwm);
}

/* ------------------------------------------------------------------ */
/* Botones dibujados por la aplicacion                                */
/* ------------------------------------------------------------------ */

static LRESULT CALLBACK ProcBoton(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                  UINT_PTR idSubclase, DWORD_PTR ref)
{
    (void)idSubclase;
    (void)ref;

    switch (msg) {
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(hwnd)) {
            SetPropA(hwnd, PROP_PRESSED, (HANDLE)1);
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;

    case WM_LBUTTONUP:
        RemovePropA(hwnd, PROP_PRESSED);
        if (GetCapture() == hwnd) ReleaseCapture();
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_CAPTURECHANGED:
        RemovePropA(hwnd, PROP_PRESSED);
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_MOUSEMOVE:
        if (!GetPropA(hwnd, PROP_HOVER)) {
            TRACKMOUSEEVENT tme;
            SetPropA(hwnd, PROP_HOVER, (HANDLE)1);
            InvalidateRect(hwnd, NULL, FALSE);
            tme.cbSize = sizeof tme;
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
        }
        break;

    case WM_MOUSELEAVE:
        RemovePropA(hwnd, PROP_HOVER);
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_SETCURSOR:
        SetCursor(LoadCursor(NULL, IsWindowEnabled(hwnd) ? IDC_HAND : IDC_ARROW));
        return TRUE;

    case WM_ENABLE:
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_DESTROY:
        RemovePropA(hwnd, PROP_HOVER);
        RemovePropA(hwnd, PROP_PRESSED);
        RemovePropA(hwnd, PROP_TIPO);
        break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void dibujar_boton(const DRAWITEMSTRUCT *dis)
{
    RECT r = dis->rcItem;
    RECT fr;
    wchar_t texto[160];
    COLORREF fondo, colorTexto, borde;
    int tipo = (int)(INT_PTR)GetPropA(dis->hwndItem, PROP_TIPO);
    int hover = GetPropA(dis->hwndItem, PROP_HOVER) != NULL;
    int pressed = GetPropA(dis->hwndItem, PROP_PRESSED) != NULL;
    int deshabilitado = (dis->itemState & ODS_DISABLED) != 0;

    if (deshabilitado) {
        fondo = C_SUBTLE;
        colorTexto = C_DESHABILITADO;
        borde = C_BORDE;
    } else if (tipo == BTN_PRIMARIO) {
        fondo = hover ? C_ACENTO_HOVER : C_ACENTO;
        colorTexto = C_FONDO;
        borde = pressed ? C_TITULO : fondo;
    } else if (tipo == BTN_PELIGRO) {
        fondo = pressed ? C_PELIGRO : (hover ? C_PELIGRO_SUAVE : C_PANEL);
        colorTexto = pressed ? C_FONDO : C_PELIGRO;
        borde = (hover || pressed) ? C_PELIGRO : C_BORDE;
    } else {
        fondo = (hover || pressed) ? C_HOVER : C_SUBTLE;
        colorTexto = C_ENFASIS;
        borde = (hover || pressed) ? C_BORDE_FUERTE : C_BORDE;
    }

    if (pressed && !deshabilitado) OffsetRect(&r, 0, 1);
    redondear(dis->hDC, r, fondo, borde, 16);

    if ((dis->itemState & ODS_FOCUS) && !deshabilitado) {
        fr = r;
        InflateRect(&fr, -4, -4);
        redondear(dis->hDC, fr, (COLORREF)-1, C_ACENTO, 12);
    }

    GetWindowTextW(dis->hwndItem, texto, (int)(sizeof texto / sizeof texto[0]));
    dibujar_texto_rect_w(dis->hDC, fCuerpo, colorTexto, r, texto,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

static HWND crear_boton(HWND parent, int id, const char *texto, TipoBoton tipo)
{
    HWND b = CreateWindowExW(0, L"BUTTON", a_ancho(texto),
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                             0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, hInst, NULL);
    if (!b) return NULL;
    SetPropA(b, PROP_TIPO, (HANDLE)(INT_PTR)tipo);
    SendMessage(b, WM_SETFONT, (WPARAM)fCuerpo, TRUE);
    SetWindowSubclass(b, ProcBoton, 1, 0);
    return b;
}

/* ------------------------------------------------------------------ */
/* Ventanas modales y centrado                                        */
/* ------------------------------------------------------------------ */

static void modal_loop(HWND hwnd)
{
    MSG msg;
    EnableWindow(hMain, FALSE);
    while (IsWindow(hwnd) && GetMessage(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessage(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    EnableWindow(hMain, TRUE);
    SetForegroundWindow(hMain);
}

static void centrar(HWND hwnd)
{
    RECT rc, wr;
    int w, h, ww, hh;
    if (!GetWindowRect(hMain, &rc)) return;
    if (!GetWindowRect(hwnd, &wr)) return;
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    ww = wr.right - wr.left;
    hh = wr.bottom - wr.top;
    SetWindowPos(hwnd, NULL, rc.left + (w - ww) / 2, rc.top + (h - hh) / 2,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}
