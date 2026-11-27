#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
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

#define C_FONDO        RGB(0x00, 0x00, 0x00)
#define C_PANEL        RGB(0x07, 0x07, 0x07)
#define C_SUBTLE       RGB(0x0D, 0x0D, 0x0D)
#define C_HOVER        RGB(0x18, 0x18, 0x18)
#define C_BORDE        RGB(0x1E, 0x1E, 0x1E)
#define C_BORDE_FUERTE RGB(0x3A, 0x3A, 0x3A)
#define C_DESHABILITADO RGB(0x5A, 0x5A, 0x5A)
#define C_MUTED        RGB(0x80, 0x80, 0x80)
#define C_CUERPO       RGB(0xB4, 0xB4, 0xB4)
#define C_ENFASIS      RGB(0xDC, 0xDC, 0xDC)
#define C_TITULO       RGB(0xFF, 0xFF, 0xFF)
#define C_ACENTO       RGB(0xF2, 0xF2, 0xF2)
#define C_ACENTO_HOVER RGB(0xD8, 0xD8, 0xD8)
#define C_PELIGRO      RGB(0xE0, 0x6C, 0x6C)
#define C_PELIGRO_HOVER RGB(0x3A, 0x12, 0x12)
#define C_PELIGRO_SUAVE RGB(0x1A, 0x08, 0x08)

#define ANCHO_INICIAL 1360
#define ALTO_INICIAL   820
#define ANCHO_MINIMO  1180
#define ALTO_MINIMO    720

#define TITLEBAR_H       68
#define TITLEBAR_MODAL_H 40
#define TITLEBAR_REP_H   44
#define BTN_TITULO_W     46
#define BTN_TITULO_H     30

#define ID_LISTA_CLIENTES   101
#define ID_LISTA_PRESTAMOS  102
#define ID_BTN_CLI_ADD      103
#define ID_BTN_CLI_EDIT     104
#define ID_BTN_CLI_DEL      105
#define ID_BTN_CLI_REP      106
#define ID_BTN_PRE_ADD      107
#define ID_BTN_PRE_REP      108
#define ID_BTN_PRE_DEL      109
#define ID_BTN_MIN          110
#define ID_BTN_MAX          111
#define ID_BTN_CLOSE        112

#define ID_FORM_ACEPTAR     201
#define ID_FORM_CANCELAR    202
#define ID_FORM_CERRAR      203
#define ID_FORM_EDIT_BASE   300

#define ID_CONF_ACEPTAR     401
#define ID_CONF_CANCELAR    402
#define ID_CONF_CERRAR      403

#define ID_REP_EDIT         501
#define ID_REP_COPIAR       502
#define ID_REP_CERRAR       503
#define ID_REP_MIN          504
#define ID_REP_MAX          505
#define ID_REP_CLOSE        506

#define PROP_TIPO    "tipoBoton"
#define PROP_HOVER   "hoverBoton"
#define PROP_PRESSED "pressedBoton"
#define PROP_FONDO   "fondoBoton"

typedef enum {
    BTN_PRIMARIO = 1,
    BTN_SECUNDARIO,
    BTN_PELIGRO,
    BTN_TITULO,
    BTN_CERRAR
} TipoBoton;

typedef struct {
    RECT panel;
    RECT lista;
    RECT detalle;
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
static HWND hBtnMin;
static HWND hBtnMax;
static HWND hBtnClose;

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

static const char *TIT_CLI[3] = { "ID", "NOMBRE", "IDENTIFICACIÓN" };
static const int   ALIN_CLI[3] = { 0, 0, 0 };
static const char *TIT_PRE[6] = {
    "ID", "VEHÍCULO", "FINANCIADO", "MESES", "TASA", "CUOTA"
};
static const int ALIN_PRE[6] = { 0, 0, 1, 1, 1, 1 };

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
    fCuerpo  = crear_fuente(14, FW_NORMAL);
    fLista   = crear_fuente(14, FW_NORMAL);
    fMini    = crear_fuente(12, FW_NORMAL);
    fValor   = crear_fuente(17, FW_NORMAL);
    fReporte = crear_fuente(14, FW_NORMAL);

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
    COLORREF texto = C_TITULO;
    DWORD sinBorde = 0xFFFFFFFE; /* DWMWA_COLOR_NONE */
    int pref = 2;
    LONG_PTR exStyle;

    if (!dwm) return;
    set = (PFN_DwmSetWindowAttribute)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (set) {
        set(hwnd, 20, &activo, sizeof activo);
        set(hwnd, 19, &activo, sizeof activo);
        set(hwnd, 35, &cap, sizeof cap);
        set(hwnd, 34, &sinBorde, sizeof sinBorde); /* DWMWA_BORDER_COLOR */
        set(hwnd, 36, &texto, sizeof texto);
        set(hwnd, 33, &pref, sizeof pref); /* DWMWA_WINDOW_CORNER_PREFERENCE */
    }
    FreeLibrary(dwm);

    exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    exStyle &= ~(WS_EX_WINDOWEDGE | WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);
    SetWindowTheme(hwnd, L"DarkMode_Explorer", NULL);
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                 SWP_FRAMECHANGED);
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
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;

    case WM_LBUTTONUP:
        RemovePropA(hwnd, PROP_PRESSED);
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_CAPTURECHANGED:
        RemovePropA(hwnd, PROP_PRESSED);
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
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
        RemovePropA(hwnd, PROP_FONDO);
        break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void dibujar_boton(const DRAWITEMSTRUCT *dis)
{
    RECT r = dis->rcItem;
    wchar_t texto[160];
    COLORREF fondo, colorTexto, borde, fondoBase;
    int tipo = (int)(INT_PTR)GetPropA(dis->hwndItem, PROP_TIPO);
    int hover = GetPropA(dis->hwndItem, PROP_HOVER) != NULL;
    int pressed = GetPropA(dis->hwndItem, PROP_PRESSED) != NULL;
    int deshabilitado = (dis->itemState & ODS_DISABLED) != 0;
    int esTitulo = (tipo == BTN_TITULO || tipo == BTN_CERRAR);
    HFONT fuente = (tipo == BTN_CERRAR) ? fTitulo : fCuerpo;

    fondoBase = (COLORREF)(INT_PTR)GetPropA(dis->hwndItem, PROP_FONDO);
    FillRect(dis->hDC, &dis->rcItem, brush_color(fondoBase));

    if (deshabilitado) {
        fondo = C_SUBTLE;
        colorTexto = C_DESHABILITADO;
        borde = C_BORDE;
    } else if (tipo == BTN_PRIMARIO) {
        fondo = pressed ? C_HOVER : (hover ? C_SUBTLE : C_FONDO);
        colorTexto = C_TITULO;
        borde = pressed ? C_ACENTO : C_TITULO;
    } else if (tipo == BTN_PELIGRO) {
        fondo = (hover || pressed) ? C_PELIGRO_SUAVE : C_FONDO;
        colorTexto = C_PELIGRO;
        borde = (hover || pressed) ? C_PELIGRO : C_BORDE;
    } else if (tipo == BTN_TITULO) {
        fondo = (hover || pressed) ? C_HOVER : C_FONDO;
        colorTexto = (hover || pressed) ? C_TITULO : C_MUTED;
        borde = fondo;
    } else if (tipo == BTN_CERRAR) {
        fondo = (hover || pressed) ? C_PELIGRO_SUAVE : C_FONDO;
        colorTexto = (hover || pressed) ? C_PELIGRO : C_MUTED;
        borde = fondo;
    } else {
        fondo = (hover || pressed) ? C_HOVER : C_SUBTLE;
        colorTexto = C_ENFASIS;
        borde = (hover || pressed) ? C_BORDE_FUERTE : C_BORDE;
    }

    if (pressed && !deshabilitado) OffsetRect(&r, 0, 1);
    redondear(dis->hDC, r, fondo, borde, esTitulo ? 8 : 16);

    GetWindowTextW(dis->hwndItem, texto, (int)(sizeof texto / sizeof texto[0]));
    dibujar_texto_rect_w(dis->hDC, fuente, colorTexto, r, texto,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

static HWND crear_boton(HWND parent, int id, const char *texto, TipoBoton tipo,
                        COLORREF fondo)
{
    DWORD estilo = WS_CHILD | WS_VISIBLE | BS_OWNERDRAW;
    HWND b;

    if (tipo != BTN_TITULO && tipo != BTN_CERRAR) estilo |= WS_TABSTOP;
    b = CreateWindowExW(0, L"BUTTON", a_ancho(texto), estilo,
                        0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, hInst, NULL);
    if (!b) return NULL;
    SetPropA(b, PROP_TIPO, (HANDLE)(INT_PTR)tipo);
    SetPropA(b, PROP_FONDO, (HANDLE)(INT_PTR)fondo);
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

/* ------------------------------------------------------------------ */
/* Marco propio oscuro                                                */
/* ------------------------------------------------------------------ */

static void ajustar_maximizado(HWND hwnd, MINMAXINFO *mm)
{
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi;

    memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    if (GetMonitorInfoW(mon, &mi)) {
        mm->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
        mm->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
        mm->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
        mm->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
    }
}

static LRESULT hit_test_marco(HWND hwnd, LPARAM lp, int titleH, int redimensionable)
{
    POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
    RECT rc;
    int x, y, w, h, b = 6;

    GetWindowRect(hwnd, &rc);
    x = pt.x - rc.left;
    y = pt.y - rc.top;
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;

    if (redimensionable && !IsZoomed(hwnd)) {
        if (y < b) {
            if (x < b) return HTTOPLEFT;
            if (x >= w - b) return HTTOPRIGHT;
            return HTTOP;
        }
        if (y >= h - b) {
            if (x < b) return HTBOTTOMLEFT;
            if (x >= w - b) return HTBOTTOMRIGHT;
            return HTBOTTOM;
        }
        if (x < b) return HTLEFT;
        if (x >= w - b) return HTRIGHT;
    } else if (redimensionable && IsZoomed(hwnd)) {
        if (y < titleH) return HTCAPTION;
        return HTCLIENT;
    }

    if (y < titleH) return HTCAPTION;
    return HTCLIENT;
}

/* ------------------------------------------------------------------ */
/* Pintura con doble buffer                                           */
/* ------------------------------------------------------------------ */

typedef struct {
    HWND hwnd;
    HDC dc;
    HDC mem;
    HBITMAP bmp;
    HGDIOBJ viejo;
    RECT rc;
    PAINTSTRUCT ps;
} DobleBuffer;

static void db_begin(HWND hwnd, DobleBuffer *db)
{
    db->hwnd = hwnd;
    db->dc = BeginPaint(hwnd, &db->ps);
    GetClientRect(hwnd, &db->rc);
    db->mem = CreateCompatibleDC(db->dc);
    db->bmp = CreateCompatibleBitmap(db->dc,
                                     db->rc.right > 0 ? db->rc.right : 1,
                                     db->rc.bottom > 0 ? db->rc.bottom : 1);
    db->viejo = SelectObject(db->mem, db->bmp);
    FillRect(db->mem, &db->rc, brFondo);
}

static void db_end(DobleBuffer *db)
{
    BitBlt(db->dc, 0, 0, db->rc.right, db->rc.bottom, db->mem, 0, 0, SRCCOPY);
    SelectObject(db->mem, db->viejo);
    DeleteObject(db->bmp);
    DeleteDC(db->mem);
    EndPaint(db->hwnd, &db->ps);
}

/* ------------------------------------------------------------------ */
/* Formulario modal generico                                          */
/* ------------------------------------------------------------------ */

typedef struct Form Form;
typedef int (*FormAceptar)(Form *f);

struct Form {
    const char *titulo;
    const char *subtitulo;
    const char *textoAceptar;
    int ancho;
    int alto;
    int numCampos;
    struct {
        const char *etiqueta;
        char *buffer;
        int maxlength;
    } campos[10];
    HWND ediciones[10];
    HWND hwnd;
    int idRegistro;
    int resultado;
    char error[240];
    FormAceptar onAceptar;
};

static int form_y_campo(int i)
{
    return 88 + i * 62;
}

static RECT form_rect_edit(Form *f, int i)
{
    RECT r;
    r.left = 24;
    r.top = form_y_campo(i) + 20;
    r.right = f->ancho - 24;
    r.bottom = r.top + 34;
    return r;
}

static void form_leer(Form *f)
{
    int i;
    for (i = 0; i < f->numCampos; i++) {
        wchar_t wbuf[512];
        GetWindowTextW(f->ediciones[i], wbuf, (int)(sizeof wbuf / sizeof wbuf[0]));
        if (!WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, f->campos[i].buffer,
                                 f->campos[i].maxlength, NULL, NULL)) {
            if (f->campos[i].maxlength > 0) f->campos[i].buffer[0] = '\0';
        }
    }
}

static void aviso(Form *f, const char *msg)
{
    snprintf(f->error, sizeof f->error, "%s", msg);
    InvalidateRect(f->hwnd, NULL, FALSE);
}

static void form_crear_controles(HWND hwnd, Form *f)
{
    int i;
    int yBoton = f->alto - 50;
    int xCancelar = f->ancho - 24 - 110;
    int xAceptar = xCancelar - 10 - 150;

    for (i = 0; i < f->numCampos; i++) {
        RECT r = form_rect_edit(f, i);
        HWND ed = CreateWindowExW(0, L"EDIT", a_ancho(f->campos[i].buffer),
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  r.left, r.top, r.right - r.left, r.bottom - r.top,
                                  hwnd, (HMENU)(INT_PTR)(ID_FORM_EDIT_BASE + i), hInst, NULL);
        if (!ed) continue;
        SendMessage(ed, WM_SETFONT, (WPARAM)fCuerpo, TRUE);
        SendMessage(ed, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(8, 8));
        SendMessage(ed, EM_SETLIMITTEXT, (WPARAM)f->campos[i].maxlength - 1, 0);
        f->ediciones[i] = ed;
    }

    crear_boton(hwnd, ID_FORM_CANCELAR, "Cancelar", BTN_SECUNDARIO, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_FORM_CANCELAR), NULL, xCancelar, yBoton, 110, 34,
                 SWP_NOZORDER);
    crear_boton(hwnd, ID_FORM_ACEPTAR, f->textoAceptar, BTN_PRIMARIO, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_FORM_ACEPTAR), NULL, xAceptar, yBoton, 150, 34,
                 SWP_NOZORDER);

    crear_boton(hwnd, ID_FORM_CERRAR, "×", BTN_CERRAR, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_FORM_CERRAR), NULL, f->ancho - 12 - BTN_TITULO_W,
                 5, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);

    if (f->numCampos > 0 && f->ediciones[0]) SetFocus(f->ediciones[0]);
}

static LRESULT CALLBACK ProcForm(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    Form *f = (Form *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE:
        f = (Form *)((CREATESTRUCT *)lp)->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)f);
        f->hwnd = hwnd;
        form_crear_controles(hwnd, f);
        return 0;

    case WM_PAINT: {
        DobleBuffer db;
        int i;
        char pista[96];
        RECT rcError;

        db_begin(hwnd, &db);

        dibujar_texto(db.mem, fTitulo, C_TITULO, 24, 10, f->titulo);
        linea_h(db.mem, 0, db.rc.right, TITLEBAR_MODAL_H, C_BORDE);
        if (f->subtitulo && f->subtitulo[0]) {
            dibujar_texto(db.mem, fMini, C_MUTED, 24, TITLEBAR_MODAL_H + 10, f->subtitulo);
        }
        linea_h(db.mem, 24, f->ancho - 24, 72, C_BORDE);

        for (i = 0; i < f->numCampos; i++) {
            RECT r = form_rect_edit(f, i);
            RECT rb = r;
            int enfocado = GetFocus() == f->ediciones[i];

            dibujar_label(db.mem, fMini, C_MUTED, 24, form_y_campo(i) + 2,
                          f->campos[i].etiqueta);
            InflateRect(&rb, 1, 1);
            redondear(db.mem, rb, (COLORREF)-1,
                      enfocado ? C_ACENTO : C_BORDE, 10);
        }

        if (f->error[0]) {
            rcError.left = 24;
            rcError.top = form_y_campo(f->numCampos) + 8;
            rcError.right = f->ancho - 24;
            rcError.bottom = rcError.top + 34;
            dibujar_texto_rect(db.mem, fCuerpo, C_PELIGRO, rcError, f->error,
                               DT_LEFT | DT_TOP | DT_WORDBREAK);
        }

        linea_h(db.mem, 24, f->ancho - 24, f->alto - 58, C_BORDE);
        snprintf(pista, sizeof pista, "ENTER aceptar  ·  ESC cancelar");
        dibujar_texto(db.mem, fMini, C_DESHABILITADO, 24, f->alto - 30, pista);
        FrameRect(db.mem, &db.rc, brBorde);

        db_end(&db);
        return 0;
    }

    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, C_TITULO);
        SetBkColor((HDC)wp, C_SUBTLE);
        return (LRESULT)brCampo;

    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, C_CUERPO);
        SetBkColor((HDC)wp, C_FONDO);
        return (LRESULT)brFondo;

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
        dibujar_boton((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_FORM_ACEPTAR:
        case IDOK:
            form_leer(f);
            f->error[0] = '\0';
            if (!f->onAceptar || f->onAceptar(f)) {
                f->resultado = 1;
                DestroyWindow(hwnd);
            } else {
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case ID_FORM_CANCELAR:
        case ID_FORM_CERRAR:
        case IDCANCEL:
            f->resultado = 0;
            DestroyWindow(hwnd);
            return 0;
        }

        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) {
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;

    case WM_NCACTIVATE:
        return TRUE;

    case WM_NCPAINT:
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_ACTIVATE;

    case WM_NCHITTEST:
        return hit_test_marco(hwnd, lp, TITLEBAR_MODAL_H, 0);

    case WM_CLOSE:
        if (f) f->resultado = 0;
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int form_mostrar(Form *f)
{
    RECT rc;
    int ww, hh;
    HWND hwnd;

    if (f->alto <= 0) f->alto = 88 + f->numCampos * 62 + 120;
    if (!f->textoAceptar) f->textoAceptar = "Aceptar";
    f->error[0] = '\0';

    rc.left = 0;
    rc.top = 0;
    rc.right = f->ancho;
    rc.bottom = f->alto;
    AdjustWindowRect(&rc, WS_POPUP, FALSE);
    ww = rc.right - rc.left;
    hh = rc.bottom - rc.top;

    hwnd = CreateWindowExW(0, TXT_FORM,
                           a_ancho(f->titulo),
                           WS_POPUP | WS_VISIBLE,
                           0, 0, ww, hh, NULL, NULL, hInst, f);
    if (!hwnd) return 0;
    SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, (LONG_PTR)hMain);
    centrar(hwnd);
    titulo_oscuro(hwnd);
    modal_loop(hwnd);
    return f->resultado;
}

/* ------------------------------------------------------------------ */
/* Dialogo de confirmacion                                            */
/* ------------------------------------------------------------------ */

typedef struct {
    const char *titulo;
    const char *mensaje;
    const char *accion;
    int resultado;
    HWND hwnd;
} ConfirmData;

static void confirm_crear_controles(HWND hwnd, ConfirmData *cd)
{
    RECT rc;
    int w, h;

    GetClientRect(hwnd, &rc);
    w = rc.right;
    h = rc.bottom;

    crear_boton(hwnd, ID_CONF_CANCELAR, "Cancelar", BTN_SECUNDARIO, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_CONF_CANCELAR), NULL,
                 w - 24 - 110, h - 48, 110, 34, SWP_NOZORDER);

    crear_boton(hwnd, ID_CONF_ACEPTAR, cd->accion, BTN_PELIGRO, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_CONF_ACEPTAR), NULL,
                 w - 24 - 110 - 10 - 130, h - 48, 130, 34, SWP_NOZORDER);

    crear_boton(hwnd, ID_CONF_CERRAR, "×", BTN_CERRAR, C_FONDO);
    SetWindowPos(GetDlgItem(hwnd, ID_CONF_CERRAR), NULL,
                 w - 12 - BTN_TITULO_W, 5, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);

    SetFocus(GetDlgItem(hwnd, ID_CONF_CANCELAR));
}

static LRESULT CALLBACK ProcConfirmar(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    ConfirmData *cd = (ConfirmData *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE:
        cd = (ConfirmData *)((CREATESTRUCT *)lp)->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cd);
        cd->hwnd = hwnd;
        confirm_crear_controles(hwnd, cd);
        return 0;

    case WM_PAINT: {
        DobleBuffer db;
        RECT rcMensaje;
        RECT rc;

        db_begin(hwnd, &db);
        GetClientRect(hwnd, &rc);

        dibujar_texto(db.mem, fTitulo, C_TITULO, 24, 10, cd->titulo);
        linea_h(db.mem, 0, rc.right, TITLEBAR_MODAL_H, C_BORDE);

        rcMensaje.left = 24;
        rcMensaje.top = TITLEBAR_MODAL_H + 18;
        rcMensaje.right = rc.right - 24;
        rcMensaje.bottom = rc.bottom - 84;
        dibujar_texto_rect(db.mem, fCuerpo, C_CUERPO, rcMensaje, cd->mensaje,
                           DT_LEFT | DT_TOP | DT_WORDBREAK);

        linea_h(db.mem, 24, rc.right - 24, rc.bottom - 64, C_BORDE);
        FrameRect(db.mem, &db.rc, brBorde);
        db_end(&db);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
        dibujar_boton((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_CONF_ACEPTAR) {
            cd->resultado = 1;
            DestroyWindow(hwnd);
        } else if (LOWORD(wp) == ID_CONF_CANCELAR || LOWORD(wp) == ID_CONF_CERRAR ||
                   LOWORD(wp) == IDCANCEL) {
            cd->resultado = 0;
            DestroyWindow(hwnd);
        }
        return 0;

    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;

    case WM_NCACTIVATE:
        return TRUE;

    case WM_NCPAINT:
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_ACTIVATE;

    case WM_NCHITTEST:
        return hit_test_marco(hwnd, lp, TITLEBAR_MODAL_H, 0);

    case WM_CLOSE:
        cd->resultado = 0;
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int confirmar_accion(const char *titulo, const char *mensaje, const char *accion)
{
    ConfirmData cd;
    RECT rc;
    int ww, hh;
    HWND hwnd;

    memset(&cd, 0, sizeof cd);
    cd.titulo = titulo;
    cd.mensaje = mensaje;
    cd.accion = accion;

    rc.left = 0;
    rc.top = 0;
    rc.right = 500;
    rc.bottom = 240;
    AdjustWindowRect(&rc, WS_POPUP, FALSE);
    ww = rc.right - rc.left;
    hh = rc.bottom - rc.top;

    hwnd = CreateWindowExW(0, TXT_CONF,
                           a_ancho(titulo),
                           WS_POPUP | WS_VISIBLE,
                           0, 0, ww, hh, NULL, NULL, hInst, &cd);
    if (!hwnd) return 0;
    SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, (LONG_PTR)hMain);
    centrar(hwnd);
    titulo_oscuro(hwnd);
    modal_loop(hwnd);
    return cd.resultado;
}

/* ------------------------------------------------------------------ */
/* Ventana de reporte                                                 */
/* ------------------------------------------------------------------ */

typedef struct {
    char *texto;
    char titulo[120];
    char subtitulo[200];
} ReporteData;

static char *a_crlf(const char *s)
{
    size_t n = strlen(s);
    size_t i, j = 0;
    char *r = (char *)malloc(n * 2 + 1);
    if (!r) return NULL;
    for (i = 0; i < n; i++) {
        if (s[i] == '\r') continue;
        if (s[i] == '\n') { r[j++] = '\r'; r[j++] = '\n'; }
        else r[j++] = s[i];
    }
    r[j] = '\0';
    return r;
}

static void copiar_reporte(HWND hwnd)
{
    HWND edit = GetDlgItem(hwnd, ID_REP_EDIT);
    int len;
    wchar_t *buf;
    HGLOBAL mem;
    wchar_t *dst;

    if (!edit) return;
    len = GetWindowTextLengthW(edit);
    if (len <= 0) return;

    buf = (wchar_t *)malloc(((size_t)len + 1) * sizeof(wchar_t));
    if (!buf) return;
    GetWindowTextW(edit, buf, len + 1);

    if (OpenClipboard(hwnd)) {
        EmptyClipboard();
        mem = GlobalAlloc(GMEM_MOVEABLE, ((SIZE_T)len + 1) * sizeof(wchar_t));
        if (mem) {
            dst = (wchar_t *)GlobalLock(mem);
            if (dst) {
                memcpy(dst, buf, ((size_t)len + 1) * sizeof(wchar_t));
                GlobalUnlock(mem);
                if (SetClipboardData(CF_UNICODETEXT, mem)) {
                    SetWindowTextW(GetDlgItem(hwnd, ID_REP_COPIAR), L"Copiado");
                } else {
                    GlobalFree(mem);
                }
            } else {
                GlobalFree(mem);
            }
        }
        CloseClipboard();
    }
    free(buf);
}

static LRESULT CALLBACK ProcReporte(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    ReporteData *rd = (ReporteData *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        ReporteData *nuevo = (ReporteData *)((CREATESTRUCT *)lp)->lpCreateParams;
        char *texto;
        wchar_t *wtexto = NULL;
        HWND edit;

        rd = nuevo;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)rd);
        texto = a_crlf(rd->texto ? rd->texto : "");
        free(rd->texto);
        rd->texto = NULL;

        edit = CreateWindowExW(0, L"EDIT", L"",
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE |
                               ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                               0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_REP_EDIT, hInst, NULL);
        SendMessage(edit, WM_SETFONT, (WPARAM)fReporte, TRUE);
        SendMessage(edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(12, 12));
        permitir_oscuro(edit);
        if (texto) {
            wtexto = a_ancho_dup(texto);
            if (wtexto) {
                SetWindowTextW(edit, wtexto);
                free(wtexto);
            }
        }
        free(texto);

        crear_boton(hwnd, ID_REP_COPIAR, "Copiar", BTN_SECUNDARIO, C_FONDO);
        crear_boton(hwnd, ID_REP_CERRAR, "Cerrar", BTN_PRIMARIO, C_FONDO);

        crear_boton(hwnd, ID_REP_MIN, "—", BTN_TITULO, C_FONDO);
        crear_boton(hwnd, ID_REP_MAX, "□", BTN_TITULO, C_FONDO);
        crear_boton(hwnd, ID_REP_CLOSE, "×", BTN_CERRAR, C_FONDO);
        return 0;
    }

    case WM_SIZE: {
        int w = LOWORD(lp);
        int h = HIWORD(lp);
        int bx = w - 12 - 3 * BTN_TITULO_W;
        HWND edit = GetDlgItem(hwnd, ID_REP_EDIT);
        HWND copiar = GetDlgItem(hwnd, ID_REP_COPIAR);
        HWND cerrar = GetDlgItem(hwnd, ID_REP_CERRAR);
        HWND bmin = GetDlgItem(hwnd, ID_REP_MIN);
        HWND bmax = GetDlgItem(hwnd, ID_REP_MAX);
        HWND bclose = GetDlgItem(hwnd, ID_REP_CLOSE);

        if (edit) SetWindowPos(edit, NULL, 20, TITLEBAR_REP_H + 40, w - 40,
                               h - (TITLEBAR_REP_H + 40) - 58, SWP_NOZORDER);
        if (copiar) SetWindowPos(copiar, NULL, w - 20 - 110 - 10 - 100, h - 46,
                                 100, 34, SWP_NOZORDER);
        if (cerrar) SetWindowPos(cerrar, NULL, w - 20 - 110, h - 46, 110, 34, SWP_NOZORDER);
        if (bmin) SetWindowPos(bmin, NULL, bx, 7, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);
        if (bmax) SetWindowPos(bmax, NULL, bx + BTN_TITULO_W, 7, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);
        if (bclose) SetWindowPos(bclose, NULL, bx + 2 * BTN_TITULO_W, 7, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);
        return 0;
    }

    case WM_PAINT: {
        DobleBuffer db;
        RECT rc;
        RECT rb;

        db_begin(hwnd, &db);
        GetClientRect(hwnd, &rc);

        dibujar_texto(db.mem, fTitulo, C_TITULO, 20, 10,
                      rd && rd->titulo[0] ? rd->titulo : "Reporte");
        linea_h(db.mem, 0, rc.right, TITLEBAR_REP_H, C_BORDE);
        if (rd && rd->subtitulo[0]) {
            dibujar_texto(db.mem, fMini, C_MUTED, 20, TITLEBAR_REP_H + 8, rd->subtitulo);
        }
        linea_h(db.mem, 20, rc.right - 20, TITLEBAR_REP_H + 26, C_BORDE);

        rb.left = 19;
        rb.top = TITLEBAR_REP_H + 39;
        rb.right = rc.right - 19;
        rb.bottom = rc.bottom - 53;
        redondear(db.mem, rb, (COLORREF)-1, C_BORDE, 12);

        dibujar_texto(db.mem, fMini, C_DESHABILITADO, 20, rc.bottom - 38,
                      "TEXTO PLANO  ·  CONSOLAS");
        FrameRect(db.mem, &db.rc, brBorde);

        db_end(&db);
        return 0;
    }

    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, C_CUERPO);
        SetBkColor((HDC)wp, C_SUBTLE);
        return (LRESULT)brCampo;

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
        dibujar_boton((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_REP_COPIAR) {
            copiar_reporte(hwnd);
        } else if (LOWORD(wp) == ID_REP_CERRAR || LOWORD(wp) == ID_REP_CLOSE ||
                   LOWORD(wp) == IDCANCEL) {
            DestroyWindow(hwnd);
        } else if (LOWORD(wp) == ID_REP_MIN) {
            ShowWindow(hwnd, SW_MINIMIZE);
        } else if (LOWORD(wp) == ID_REP_MAX) {
            ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE);
        }
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = 720;
        mm->ptMinTrackSize.y = 500;
        ajustar_maximizado(hwnd, mm);
        return 0;
    }

    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;

    case WM_NCACTIVATE:
        return TRUE;

    case WM_NCPAINT:
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_ACTIVATE;

    case WM_NCHITTEST:
        return hit_test_marco(hwnd, lp, TITLEBAR_REP_H, 1);

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        free(rd);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void mostrar_reporte(char *texto, const char *titulo, const char *subtitulo)
{
    ReporteData *rd = (ReporteData *)calloc(1, sizeof(ReporteData));
    HWND hwnd;

    if (!rd) { free(texto); return; }
    rd->texto = texto;
    snprintf(rd->titulo, sizeof rd->titulo, "%s", titulo ? titulo : "Reporte");
    snprintf(rd->subtitulo, sizeof rd->subtitulo, "%s", subtitulo ? subtitulo : "");

    hwnd = CreateWindowExW(0, TXT_REP,
                           a_ancho(rd->titulo),
                           WS_POPUP | WS_VISIBLE | WS_THICKFRAME |
                           WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU,
                           0, 0, 980, 720, NULL, NULL, hInst, rd);
    if (!hwnd) {
        free(rd->texto);
        free(rd);
        return;
    }
    SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, (LONG_PTR)hMain);
    centrar(hwnd);
    titulo_oscuro(hwnd);
    modal_loop(hwnd);
}
/* ------------------------------------------------------------------ */
/* Estado y seleccion                                                  */
/* ------------------------------------------------------------------ */

static void invalidar_status(void)
{
    RECT rc, r;
    if (!hMain) return;
    GetClientRect(hMain, &rc);
    r.left = 0;
    r.top = rc.bottom - 38;
    r.right = rc.right;
    r.bottom = rc.bottom;
    InvalidateRect(hMain, &r, FALSE);
}

static void set_status(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(statusTexto, sizeof statusTexto, fmt, ap);
    va_end(ap);
    statusColor = C_MUTED;
    invalidar_status();
}

static void set_status_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(statusTexto, sizeof statusTexto, fmt, ap);
    va_end(ap);
    statusColor = C_PELIGRO;
    invalidar_status();
}

static int id_item_seleccionado(HWND lista)
{
    int i = ListView_GetNextItem(lista, -1, LVNI_SELECTED);
    LVITEM it;
    if (i < 0) return 0;
    memset(&it, 0, sizeof it);
    it.mask = LVIF_PARAM;
    it.iItem = i;
    if (!ListView_GetItem(lista, &it)) return 0;
    return (int)it.lParam;
}

static Cliente *cliente_seleccionado(void)
{
    int id = id_item_seleccionado(hListaClientes);
    return id > 0 ? cliente_por_id(id) : NULL;
}

static Prestamo *prestamo_seleccionado(void)
{
    int id = id_item_seleccionado(hListaPrestamos);
    return id > 0 ? prestamo_por_id(id) : NULL;
}

static void seleccionar_item_por_id(HWND lista, int id)
{
    int i, n;
    if (id <= 0) return;
    n = ListView_GetItemCount(lista);
    for (i = 0; i < n; i++) {
        LVITEM it;
        memset(&it, 0, sizeof it);
        it.mask = LVIF_PARAM;
        it.iItem = i;
        if (ListView_GetItem(lista, &it) && (int)it.lParam == id) {
            ListView_SetItemState(lista, i, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(lista, i, FALSE);
            return;
        }
    }
}

static int contar_prestamos_cliente(int clienteId)
{
    int i, n = 0;
    for (i = 0; i < APP.numPrestamos; i++) {
        if (APP.prestamos[i].clienteId == clienteId) n++;
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* Distribucion de la ventana principal                               */
/* ------------------------------------------------------------------ */

static void layout_main(HWND hwnd)
{
    RECT rc;
    int W, H;
    int margen = 20, gap = 16, statusH = 38;
    int top, bottom, contentW, leftW, rightW;
    int pad = 16, btnH = 38;
    int bx, by, w;
    int dispCli, flexCli, fixedCli;
    int dispPre, flexPre, fixedPre;
    int i;

    GetClientRect(hwnd, &rc);
    W = rc.right;
    H = rc.bottom;

    top = TITLEBAR_H + 16;
    bottom = H - statusH - 16;
    contentW = W - 2 * margen;

    leftW = contentW * 40 / 100;
    if (leftW < 440) leftW = 440;
    if (leftW > 540) leftW = 540;
    rightW = contentW - leftW - gap;
    if (rightW < 620) {
        rightW = 620;
        leftW = contentW - gap - rightW;
    }

    layCli.panel.left = margen;
    layCli.panel.top = top;
    layCli.panel.right = margen + leftW;
    layCli.panel.bottom = bottom;

    layPre.panel.left = margen + leftW + gap;
    layPre.panel.top = top;
    layPre.panel.right = W - margen;
    layPre.panel.bottom = bottom;

    SetRectEmpty(&layCli.detalle);
    layPre.detalle.left = layPre.panel.left + pad;
    layPre.detalle.top = layPre.panel.top + 64;
    layPre.detalle.right = layPre.panel.right - pad;
    layPre.detalle.bottom = layPre.detalle.top + 72;

    layCli.lista.left = layCli.panel.left + pad;
    layCli.lista.top = layCli.panel.top + 82;
    layCli.lista.right = layCli.panel.right - pad;
    layCli.lista.bottom = layCli.panel.bottom - pad - btnH - 14;

    layPre.lista.left = layPre.panel.left + pad;
    layPre.lista.top = layPre.detalle.bottom + 33;
    layPre.lista.right = layPre.panel.right - pad;
    layPre.lista.bottom = layPre.panel.bottom - pad - btnH - 14;

    if (layCli.lista.bottom < layCli.lista.top + 80)
        layCli.lista.bottom = layCli.lista.top + 80;
    if (layPre.lista.bottom < layPre.lista.top + 80)
        layPre.lista.bottom = layPre.lista.top + 80;

    SetWindowPos(hListaClientes, NULL, layCli.lista.left, layCli.lista.top,
                 layCli.lista.right - layCli.lista.left,
                 layCli.lista.bottom - layCli.lista.top, SWP_NOZORDER);
    SetWindowPos(hListaPrestamos, NULL, layPre.lista.left, layPre.lista.top,
                 layPre.lista.right - layPre.lista.left,
                 layPre.lista.bottom - layPre.lista.top, SWP_NOZORDER);

    by = layCli.panel.bottom - pad - btnH;
    bx = layCli.panel.left + pad;
    SetWindowPos(hBtnCliAdd, NULL, bx, by, 104, btnH, SWP_NOZORDER); bx += 112;
    SetWindowPos(hBtnCliEdit, NULL, bx, by, 84, btnH, SWP_NOZORDER); bx += 92;
    SetWindowPos(hBtnCliDel, NULL, bx, by, 88, btnH, SWP_NOZORDER); bx += 96;
    SetWindowPos(hBtnCliRep, NULL, bx, by, 92, btnH, SWP_NOZORDER);

    by = layPre.panel.bottom - pad - btnH;
    bx = layPre.panel.left + pad;
    SetWindowPos(hBtnPreAdd, NULL, bx, by, 128, btnH, SWP_NOZORDER); bx += 136;
    SetWindowPos(hBtnPreRep, NULL, bx, by, 156, btnH, SWP_NOZORDER); bx += 164;
    SetWindowPos(hBtnPreDel, NULL, bx, by, 92, btnH, SWP_NOZORDER);

    bx = W - 12 - 3 * BTN_TITULO_W;
    by = 8;
    SetWindowPos(hBtnMin, NULL, bx, by, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);
    SetWindowPos(hBtnMax, NULL, bx + BTN_TITULO_W, by, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);
    SetWindowPos(hBtnClose, NULL, bx + 2 * BTN_TITULO_W, by, BTN_TITULO_W, BTN_TITULO_H, SWP_NOZORDER);

    dispCli = (layCli.lista.right - layCli.lista.left) - 18;
    fixedCli = 44 + 150;
    flexCli = dispCli - fixedCli;
    if (flexCli < 140) flexCli = 140;
    layCli.anchoCols[0] = 44;
    layCli.anchoCols[1] = flexCli;
    layCli.anchoCols[2] = 150;
    for (i = 0; i < 3; i++) ListView_SetColumnWidth(hListaClientes, i, layCli.anchoCols[i]);

    dispPre = (layPre.lista.right - layPre.lista.left) - 18;
    fixedPre = 40 + 116 + 60 + 68 + 104;
    flexPre = dispPre - fixedPre;
    if (flexPre < 120) flexPre = 120;
    w = 0;
    layPre.anchoCols[w++] = 40;
    layPre.anchoCols[w++] = flexPre;
    layPre.anchoCols[w++] = 116;
    layPre.anchoCols[w++] = 60;
    layPre.anchoCols[w++] = 68;
    layPre.anchoCols[w++] = 104;
    for (i = 0; i < 6; i++) ListView_SetColumnWidth(hListaPrestamos, i, layPre.anchoCols[i]);

    InvalidateRect(hwnd, NULL, FALSE);
}

/* ------------------------------------------------------------------ */
/* Listas: creacion, hover y dibujo personalizado                     */
/* ------------------------------------------------------------------ */

static void invalidar_fila_lista(HWND lista, int idx)
{
    RECT r;
    if (idx < 0) return;
    if (ListView_GetItemRect(lista, idx, &r, LVIR_BOUNDS)) {
        InvalidateRect(lista, &r, FALSE);
    }
}

static LRESULT CALLBACK ProcLista(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                  UINT_PTR idSubclase, DWORD_PTR ref)
{
    (void)wp;
    (void)lp;
    (void)idSubclase;
    (void)ref;

    switch (msg) {
    case WM_MOUSEMOVE: {
        POINT p;
        LVHITTESTINFO ht;
        int nuevo, viejo;

        GetCursorPos(&p);
        ScreenToClient(hwnd, &p);
        memset(&ht, 0, sizeof ht);
        ht.pt = p;
        nuevo = ListView_HitTest(hwnd, &ht);
        viejo = (int)(INT_PTR)GetPropA(hwnd, "filaHover") - 1;

        if (nuevo != viejo) {
            SetPropA(hwnd, "filaHover", (HANDLE)(INT_PTR)(nuevo + 1));
            invalidar_fila_lista(hwnd, viejo);
            invalidar_fila_lista(hwnd, nuevo);
        }

        if (!GetPropA(hwnd, "trackHover")) {
            TRACKMOUSEEVENT tme;
            SetPropA(hwnd, "trackHover", (HANDLE)1);
            tme.cbSize = sizeof tme;
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
        }
        break;
    }

    case WM_MOUSELEAVE: {
        int viejo = (int)(INT_PTR)GetPropA(hwnd, "filaHover") - 1;
        RemovePropA(hwnd, "trackHover");
        SetPropA(hwnd, "filaHover", (HANDLE)0);
        invalidar_fila_lista(hwnd, viejo);
        break;
    }

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        InvalidateRect(GetParent(hwnd), NULL, FALSE);
        break;

    case WM_DESTROY:
        RemovePropA(hwnd, "filaHover");
        RemovePropA(hwnd, "trackHover");
        break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static HWND crear_lista(HWND parent, int id, int numCols, const char **titulos)
{
    HWND lista;
    HIMAGELIST imagenes;
    int i;

    lista = CreateWindowExW(0, WC_LISTVIEWW, L"",
                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
                            LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER | LVS_NOSORTHEADER,
                            0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, hInst, NULL);
    if (!lista) return NULL;

    ListView_SetExtendedListViewStyle(lista, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(lista, C_PANEL);
    ListView_SetTextBkColor(lista, C_PANEL);
    ListView_SetTextColor(lista, C_CUERPO);
    SendMessage(lista, WM_SETFONT, (WPARAM)fLista, TRUE);
    permitir_oscuro(lista);

    imagenes = ImageList_Create(1, 30, ILC_COLOR32, 1, 1);
    if (imagenes) ListView_SetImageList(lista, imagenes, LVSIL_SMALL);

    for (i = 0; i < numCols; i++) {
        LVCOLUMN c;
        memset(&c, 0, sizeof c);
        c.mask = LVCF_TEXT | LVCF_WIDTH;
        c.cx = 20;
        c.pszText = (LPWSTR)a_ancho(titulos[i]);
        ListView_InsertColumn(lista, i, &c);
    }

    SetWindowSubclass(lista, ProcLista, 1, 0);
    return lista;
}

static LRESULT pintar_lista(NMLVCUSTOMDRAW *cd)
{
    HWND lista = cd->nmcd.hdr.hwndFrom;
    int id = (int)cd->nmcd.hdr.idFrom;

    switch (cd->nmcd.dwDrawStage) {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;

    case CDDS_ITEMPREPAINT: {
        int item = (int)cd->nmcd.dwItemSpec;
        int seleccionado = (cd->nmcd.uItemState & CDIS_SELECTED) != 0;
        int hover = ((int)(INT_PTR)GetPropA(lista, "filaHover") - 1) == item;
        int esClientes = (id == ID_LISTA_CLIENTES);
        int nCols = esClientes ? 3 : 6;
        const int *anchos = esClientes ? layCli.anchoCols : layPre.anchoCols;
        const int *alineacion = esClientes ? ALIN_CLI : ALIN_PRE;
        RECT fila;
        int x, i;

        if (!ListView_GetItemRect(lista, item, &fila, LVIR_BOUNDS)) {
            return CDRF_DODEFAULT;
        }

        FillRect(cd->nmcd.hdc, &fila,
                 brush_color(seleccionado ? C_HOVER : (hover ? C_SUBTLE : C_PANEL)));

        if (seleccionado) {
            RECT barra = fila;
            barra.right = barra.left + 2;
            FillRect(cd->nmcd.hdc, &barra, brAcento);
        }

        x = fila.left;
        for (i = 0; i < nCols; i++) {
            wchar_t texto[512];
            RECT celda;
            UINT formato = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
            COLORREF color;

            celda.left = x;
            celda.top = fila.top;
            celda.right = x + anchos[i];
            celda.bottom = fila.bottom;
            x += anchos[i];
            if (celda.left >= fila.right) break;
            if (celda.right > fila.right) celda.right = fila.right;

            ListView_GetItemText(lista, item, i, texto,
                                 (int)(sizeof texto / sizeof texto[0]));
            if (!texto[0]) continue;

            if (seleccionado) color = C_TITULO;
            else if (i == 0) color = C_MUTED;
            else if (i == 1) color = C_ENFASIS;
            else color = C_CUERPO;

            celda.left += 6;
            celda.right -= 6;
            if (celda.right <= celda.left) continue;
            if (alineacion[i]) formato |= DT_RIGHT;

            dibujar_texto_rect_w(cd->nmcd.hdc, fLista, color, celda, texto, formato);
        }

        linea_h(cd->nmcd.hdc, fila.left, fila.right, fila.bottom - 1, C_SUBTLE);
        return CDRF_SKIPDEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

/* ------------------------------------------------------------------ */
/* Refresco de listas                                                 */
/* ------------------------------------------------------------------ */

static void actualizar_estado_listas(void)
{
    Cliente *c = cliente_seleccionado();
    Prestamo *p = prestamo_seleccionado();
    int nPrestamos = c ? contar_prestamos_cliente(c->id) : 0;

    ShowWindow(hListaClientes, APP.numClientes > 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(hListaPrestamos, (c && nPrestamos > 0) ? SW_SHOW : SW_HIDE);

    /* Los botones siguen disponibles: si falta seleccion, cada accion
       lo explica en la barra de estado en vez de desactivar la interfaz. */
    EnableWindow(hBtnCliEdit, TRUE);
    EnableWindow(hBtnCliDel, TRUE);
    EnableWindow(hBtnCliRep, TRUE);
    EnableWindow(hBtnPreAdd, TRUE);
    EnableWindow(hBtnPreRep, TRUE);
    EnableWindow(hBtnPreDel, TRUE);
    (void)p;

    InvalidateRect(hMain, NULL, FALSE);
}

static void actualizar_resumen(void)
{
    RECT rc, r;
    if (!hMain) return;
    GetClientRect(hMain, &rc);
    r.left = 0;
    r.top = 0;
    r.right = rc.right;
    r.bottom = TITLEBAR_H + 4;
    InvalidateRect(hMain, &r, FALSE);
}

static void refrescar_clientes(int seleccionar)
{
    int antes = id_item_seleccionado(hListaClientes);
    int i;

    refrescando = 1;
    ListView_DeleteAllItems(hListaClientes);

    for (i = 0; i < APP.numClientes; i++) {
        Cliente *c = &APP.clientes[i];
        char id[16];
        LVITEM it;
        int idx;

        snprintf(id, sizeof id, "%d", c->id);
        memset(&it, 0, sizeof it);
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = ListView_GetItemCount(hListaClientes);
        it.pszText = (LPWSTR)a_ancho(id);
        it.lParam = c->id;
        idx = ListView_InsertItem(hListaClientes, &it);
        if (idx >= 0) {
            ListView_SetItemText(hListaClientes, idx, 1, (LPWSTR)a_ancho(c->nombre));
            ListView_SetItemText(hListaClientes, idx, 2, (LPWSTR)a_ancho(c->identificacion));
        }
    }

    if (seleccionar <= 0) seleccionar = antes;
    if (seleccionar > 0) seleccionar_item_por_id(hListaClientes, seleccionar);
    if (id_item_seleccionado(hListaClientes) == 0 && APP.numClientes > 0) {
        seleccionar_item_por_id(hListaClientes, APP.clientes[0].id);
    }

    refrescando = 0;
    actualizar_estado_listas();
    actualizar_resumen();
}

static void refrescar_prestamos(int seleccionar)
{
    Cliente *c = cliente_seleccionado();
    int antes = id_item_seleccionado(hListaPrestamos);
    int i;

    refrescando = 1;
    ListView_DeleteAllItems(hListaPrestamos);

    if (c) {
        for (i = 0; i < APP.numPrestamos; i++) {
            Prestamo *p = &APP.prestamos[i];
            char id[16], meses[16], tasa[32], fin[40], cuota[40];
            LVITEM it;
            int idx;

            if (p->clienteId != c->id) continue;

            snprintf(id, sizeof id, "%d", p->id);
            snprintf(meses, sizeof meses, "%d", p->meses);
            snprintf(tasa, sizeof tasa, "%.2f%%", p->tasaAnual);
            fmt_numero(prestamo_monto_financiado(p), fin, sizeof fin);
            fmt_numero(prestamo_cuota(p), cuota, sizeof cuota);

            memset(&it, 0, sizeof it);
            it.mask = LVIF_TEXT | LVIF_PARAM;
            it.iItem = ListView_GetItemCount(hListaPrestamos);
            it.pszText = (LPWSTR)a_ancho(id);
            it.lParam = p->id;
            idx = ListView_InsertItem(hListaPrestamos, &it);
            if (idx >= 0) {
                ListView_SetItemText(hListaPrestamos, idx, 1, (LPWSTR)a_ancho(p->vehiculo));
                ListView_SetItemText(hListaPrestamos, idx, 2, (LPWSTR)a_ancho(fin));
                ListView_SetItemText(hListaPrestamos, idx, 3, (LPWSTR)a_ancho(meses));
                ListView_SetItemText(hListaPrestamos, idx, 4, (LPWSTR)a_ancho(tasa));
                ListView_SetItemText(hListaPrestamos, idx, 5, (LPWSTR)a_ancho(cuota));
            }
        }
    }

    if (seleccionar > 0) {
        seleccionar_item_por_id(hListaPrestamos, seleccionar);
    } else if (antes > 0) {
        Prestamo *pa = prestamo_por_id(antes);
        if (pa && c && pa->clienteId == c->id)
            seleccionar_item_por_id(hListaPrestamos, antes);
    }
    if (id_item_seleccionado(hListaPrestamos) == 0 &&
        ListView_GetItemCount(hListaPrestamos) > 0) {
        LVITEM it;
        memset(&it, 0, sizeof it);
        it.mask = LVIF_PARAM;
        it.iItem = 0;
        if (ListView_GetItem(hListaPrestamos, &it)) {
            seleccionar_item_por_id(hListaPrestamos, (int)it.lParam);
        }
    }

    refrescando = 0;
    actualizar_estado_listas();
    actualizar_resumen();
}

static void al_cambiar_seleccion_cliente(void)
{
    Cliente *c;
    if (refrescando) return;
    refrescar_prestamos(0);
    c = cliente_seleccionado();
    if (c) {
        set_status("Cliente: %s  ·  %s", c->nombre,
                   c->telefono[0] ? c->telefono : "sin teléfono");
    } else {
        set_status("Selecciona un cliente para ver sus préstamos.");
    }
}

static void al_cambiar_seleccion_prestamo(void)
{
    Prestamo *p;
    if (refrescando) return;
    actualizar_estado_listas();
    p = prestamo_seleccionado();
    if (p) {
        char cuota[40];
        fmt_moneda(prestamo_cuota(p), cuota, sizeof cuota);
        set_status("Préstamo #%d  ·  %s  ·  cuota %s", p->id, p->vehiculo, cuota);
    }
}
/* ------------------------------------------------------------------ */
/* Reportes                                                           */
/* ------------------------------------------------------------------ */

static void reporte_appendir_prestamo(StrBuf *sb, const Prestamo *p)
{
    char valor[64], precio[64], avance[64], fin[64], cuota[64];
    int k;

    fmt_moneda(p->valorVehiculo, valor, sizeof valor);
    fmt_moneda(p->precio, precio, sizeof precio);
    fmt_moneda(p->avance, avance, sizeof avance);
    fmt_moneda(prestamo_monto_financiado(p), fin, sizeof fin);
    fmt_moneda(prestamo_cuota(p), cuota, sizeof cuota);

    sb_appendf(sb, "\n  PRÉSTAMO #%d  ·  %s\n", p->id, p->vehiculo);
    sb_appendf(sb, "  ────────────────────────────────────────────────────────\n");
    sb_appendf(sb, "  Valor del vehículo   %s\n", valor);
    sb_appendf(sb, "  Precio               %s\n", precio);
    sb_appendf(sb, "  Avance               %s\n", avance);
    sb_appendf(sb, "  Financiado           %s\n", fin);
    sb_appendf(sb, "  Plazo                %d meses  ·  %.2f%% anual\n",
               p->meses, p->tasaAnual);
    sb_appendf(sb, "  Inicio               %s\n", p->fechaInicio);
    sb_appendf(sb, "  Cuota mensual        %s\n", cuota);
    sb_appendf(sb, "\n  %-5s %-12s %13s %13s %13s %13s\n",
               "MES", "FECHA", "CUOTA", "CAPITAL", "INTERÉS", "SALDO");
    sb_appendf(sb, "  ───── ──────────── ───────────── ───────────── ───────────── ─────────────\n");

    for (k = 0; k < p->numPagos; k++) {
        char c[32], cap[32], in[32], sa[32];
        fmt_numero(p->plan[k].cuota, c, sizeof c);
        fmt_numero(p->plan[k].capital, cap, sizeof cap);
        fmt_numero(p->plan[k].interes, in, sizeof in);
        fmt_numero(p->plan[k].saldo, sa, sizeof sa);
        sb_appendf(sb, "  %-5d %-12s %13s %13s %13s %13s\n",
                   p->plan[k].mes, p->plan[k].fecha, c, cap, in, sa);
    }
}

static void reporte_appendir_cliente(StrBuf *sb, const Cliente *c)
{
    int i;
    int encontrados = 0;

    sb_appendf(sb, "\nCLIENTE  %s\n", c->nombre);
    sb_appendf(sb, "  ID %d  ·  %s  ·  %s\n", c->id, c->identificacion,
               c->telefono[0] ? c->telefono : "sin teléfono");

    for (i = 0; i < APP.numPrestamos; i++) {
        if (APP.prestamos[i].clienteId != c->id) continue;
        encontrados++;
        reporte_appendir_prestamo(sb, &APP.prestamos[i]);
    }

    if (!encontrados) {
        sb_appendf(sb, "  Sin préstamos registrados.\n");
    }
}

static char *generar_reporte(Cliente *solo)
{
    StrBuf sb;
    char hoy[16];
    int i;

    sb_init(&sb);
    fecha_hoy(hoy, sizeof hoy);

    sb_appendf(&sb, "GESTOR DE PRÉSTAMOS\n");
    sb_appendf(&sb, "Reporte por cliente\n");
    sb_appendf(&sb, "Emitido %s\n", hoy);
    sb_appendf(&sb, "════════════════════════════════════════════════════════\n");

    if (solo) {
        reporte_appendir_cliente(&sb, solo);
    } else if (APP.numClientes == 0) {
        sb_appendf(&sb, "No hay clientes registrados.\n");
    } else {
        for (i = 0; i < APP.numClientes; i++) {
            reporte_appendir_cliente(&sb, &APP.clientes[i]);
        }
    }
    return sb.data;
}

static char *generar_reporte_prestamo(Prestamo *p)
{
    StrBuf sb;
    char hoy[16];

    sb_init(&sb);
    fecha_hoy(hoy, sizeof hoy);
    sb_appendf(&sb, "GESTOR DE PRÉSTAMOS\n");
    sb_appendf(&sb, "Reporte de préstamo\n");
    sb_appendf(&sb, "Emitido %s\n", hoy);
    sb_appendf(&sb, "════════════════════════════════════════════════════════\n");
    reporte_appendir_prestamo(&sb, p);
    return sb.data;
}

/* ------------------------------------------------------------------ */
/* Acciones                                                           */
/* ------------------------------------------------------------------ */

static int on_aceptar_cliente(Form *f)
{
    char error[220];
    int ok;
    int idNuevo = f->idRegistro;

    if (f->idRegistro > 0) {
        ok = cliente_modificar(f->idRegistro, f->campos[0].buffer, f->campos[1].buffer,
                               f->campos[2].buffer, error, sizeof error);
    } else {
        ok = cliente_agregar(f->campos[0].buffer, f->campos[1].buffer, f->campos[2].buffer,
                             error, sizeof error);
        if (ok) idNuevo = APP.clientes[APP.numClientes - 1].id;
    }

    if (!ok) {
        aviso(f, error);
        return 0;
    }

    datos_guardar();
    refrescar_clientes(idNuevo);
    refrescar_prestamos(0);
    set_status("Cliente guardado  ·  %s", f->campos[0].buffer);
    return 1;
}

static void cmd_cliente_agregar(void)
{
    static char nombre[120];
    static char ident[40];
    static char tel[40];
    Form f;

    memset(&f, 0, sizeof f);
    nombre[0] = ident[0] = tel[0] = '\0';

    f.titulo = "Nuevo cliente";
    f.subtitulo = "Agrega un cliente a la cartera";
    f.textoAceptar = "Crear cliente";
    f.ancho = 520;
    f.numCampos = 3;
    f.campos[0].etiqueta = "NOMBRE COMPLETO";
    f.campos[0].buffer = nombre;
    f.campos[0].maxlength = (int)sizeof nombre;
    f.campos[1].etiqueta = "IDENTIFICACIÓN";
    f.campos[1].buffer = ident;
    f.campos[1].maxlength = (int)sizeof ident;
    f.campos[2].etiqueta = "TELÉFONO";
    f.campos[2].buffer = tel;
    f.campos[2].maxlength = (int)sizeof tel;
    f.idRegistro = 0;
    f.onAceptar = on_aceptar_cliente;

    form_mostrar(&f);
}

static void cmd_cliente_modificar(void)
{
    static char nombre[120];
    static char ident[40];
    static char tel[40];
    Cliente *c = cliente_seleccionado();
    Form f;

    if (!c) {
        set_status_error("Selecciona un cliente para editar.");
        return;
    }

    memset(&f, 0, sizeof f);
    snprintf(nombre, sizeof nombre, "%s", c->nombre);
    snprintf(ident, sizeof ident, "%s", c->identificacion);
    snprintf(tel, sizeof tel, "%s", c->telefono);

    f.titulo = "Editar cliente";
    f.subtitulo = "Actualiza los datos del cliente";
    f.textoAceptar = "Guardar cambios";
    f.ancho = 520;
    f.numCampos = 3;
    f.campos[0].etiqueta = "NOMBRE COMPLETO";
    f.campos[0].buffer = nombre;
    f.campos[0].maxlength = (int)sizeof nombre;
    f.campos[1].etiqueta = "IDENTIFICACIÓN";
    f.campos[1].buffer = ident;
    f.campos[1].maxlength = (int)sizeof ident;
    f.campos[2].etiqueta = "TELÉFONO";
    f.campos[2].buffer = tel;
    f.campos[2].maxlength = (int)sizeof tel;
    f.idRegistro = c->id;
    f.onAceptar = on_aceptar_cliente;

    form_mostrar(&f);
}

static void cmd_cliente_eliminar(void)
{
    Cliente *c = cliente_seleccionado();
    char error[220];
    char mensaje[320];

    if (!c) {
        set_status_error("Selecciona un cliente para eliminar.");
        return;
    }
    snprintf(mensaje, sizeof mensaje,
             "Se eliminará a %s y sus datos de contacto. Esta acción no se puede deshacer.",
             c->nombre);
    if (!confirmar_accion("Eliminar cliente", mensaje, "Eliminar")) return;

    if (!cliente_eliminar(c->id, error, sizeof error)) {
        set_status_error("%s", error);
        return;
    }

    datos_guardar();
    refrescar_clientes(0);
    refrescar_prestamos(0);
    set_status("Cliente eliminado.");
}

static int on_aceptar_prestamo(Form *f)
{
    int ok;
    double valor, precio, avance, tasa;
    int meses;
    int id;
    char error[240];
    char cuota[40];
    Prestamo *p;

    valor = parse_double(f->campos[1].buffer, &ok);
    if (!ok) { aviso(f, "El valor del vehículo no es válido."); return 0; }

    precio = parse_double(f->campos[2].buffer, &ok);
    if (!ok) { aviso(f, "El precio no es valido."); return 0; }

    avance = parse_double(f->campos[3].buffer, &ok);
    if (!ok) { aviso(f, "El avance no es valido."); return 0; }

    meses = parse_int(f->campos[4].buffer, &ok);
    if (!ok) { aviso(f, "La cantidad de meses no es valida."); return 0; }

    tasa = parse_double(f->campos[5].buffer, &ok);
    if (!ok) { aviso(f, "El porcentaje de interes anual no es valido."); return 0; }

    p = prestamo_crear(f->idRegistro, f->campos[0].buffer, valor, precio, avance,
                       meses, tasa, f->campos[6].buffer, error, sizeof error);
    if (!p) {
        aviso(f, error);
        return 0;
    }

    id = p->id;
    fmt_moneda(prestamo_cuota(p), cuota, sizeof cuota);
    datos_guardar();
    refrescar_prestamos(id);
    set_status("Préstamo #%d creado  ·  %s  ·  cuota %s", id, p->vehiculo, cuota);
    return 1;
}

static void cmd_prestamo_nuevo(void)
{
    static char vehiculo[120];
    static char valor[32];
    static char precio[32];
    static char avance[32];
    static char meses[16];
    static char tasa[16];
    static char fecha[12];
    static char subtitulo[180];
    Cliente *c = cliente_seleccionado();
    Form f;

    if (!c) {
        set_status_error("Selecciona un cliente antes de crear un préstamo.");
        return;
    }

    memset(&f, 0, sizeof f);
    vehiculo[0] = valor[0] = precio[0] = avance[0] = meses[0] = tasa[0] = '\0';
    fecha_hoy(fecha, sizeof fecha);
    snprintf(subtitulo, sizeof subtitulo, "Para %s", c->nombre);

    f.titulo = "Nuevo préstamo";
    f.subtitulo = subtitulo;
    f.textoAceptar = "Crear préstamo";
    f.ancho = 560;
    f.numCampos = 7;
    f.campos[0].etiqueta = "VEHÍCULO";
    f.campos[0].buffer = vehiculo;
    f.campos[0].maxlength = (int)sizeof vehiculo;
    f.campos[1].etiqueta = "VALOR DEL VEHÍCULO";
    f.campos[1].buffer = valor;
    f.campos[1].maxlength = (int)sizeof valor;
    f.campos[2].etiqueta = "PRECIO";
    f.campos[2].buffer = precio;
    f.campos[2].maxlength = (int)sizeof precio;
    f.campos[3].etiqueta = "AVANCE DEL CLIENTE";
    f.campos[3].buffer = avance;
    f.campos[3].maxlength = (int)sizeof avance;
    f.campos[4].etiqueta = "MESES A PAGAR";
    f.campos[4].buffer = meses;
    f.campos[4].maxlength = (int)sizeof meses;
    f.campos[5].etiqueta = "INTERÉS ANUAL (%)";
    f.campos[5].buffer = tasa;
    f.campos[5].maxlength = (int)sizeof tasa;
    f.campos[6].etiqueta = "FECHA DE INICIO · DD/MM/AAAA";
    f.campos[6].buffer = fecha;
    f.campos[6].maxlength = (int)sizeof fecha;
    f.idRegistro = c->id;
    f.onAceptar = on_aceptar_prestamo;

    form_mostrar(&f);
}

static void cmd_prestamo_eliminar(void)
{
    Prestamo *p = prestamo_seleccionado();
    char error[220];
    char mensaje[320];

    if (!p) {
        set_status_error("Selecciona un préstamo para eliminar.");
        return;
    }
    snprintf(mensaje, sizeof mensaje,
             "Se eliminará el préstamo #%d de %s y todo su plan de pagos. Esta acción no se puede deshacer.",
             p->id, p->vehiculo);
    if (!confirmar_accion("Eliminar préstamo", mensaje, "Eliminar")) return;

    if (!prestamo_eliminar(p->id, error, sizeof error)) {
        set_status_error("%s", error);
        return;
    }

    datos_guardar();
    refrescar_prestamos(0);
    set_status("Préstamo eliminado.");
}

static void cmd_reporte_prestamo(void)
{
    Prestamo *p = prestamo_seleccionado();
    char subtitulo[220];
    char *txt;

    if (!p) {
        set_status_error("Selecciona un préstamo para ver su reporte.");
        return;
    }
    snprintf(subtitulo, sizeof subtitulo, "Préstamo #%d  ·  %s", p->id, p->vehiculo);
    txt = generar_reporte_prestamo(p);
    mostrar_reporte(txt, "Reporte de préstamo", subtitulo);
}

static void cmd_reporte_cliente(void)
{
    Cliente *c = cliente_seleccionado();
    char subtitulo[220];
    char *txt;

    if (c) snprintf(subtitulo, sizeof subtitulo, "%s  ·  %s", c->nombre, c->identificacion);
    else snprintf(subtitulo, sizeof subtitulo, "Todos los clientes");

    txt = generar_reporte(c);
    mostrar_reporte(txt, "Reporte por cliente", subtitulo);
}

static void manejar_comando(int id)
{
    switch (id) {
    case ID_BTN_CLI_ADD: cmd_cliente_agregar(); break;
    case ID_BTN_CLI_EDIT: cmd_cliente_modificar(); break;
    case ID_BTN_CLI_DEL: cmd_cliente_eliminar(); break;
    case ID_BTN_CLI_REP: cmd_reporte_cliente(); break;
    case ID_BTN_PRE_ADD: cmd_prestamo_nuevo(); break;
    case ID_BTN_PRE_REP: cmd_reporte_prestamo(); break;
    case ID_BTN_PRE_DEL: cmd_prestamo_eliminar(); break;
    case ID_BTN_MIN: ShowWindow(hMain, SW_MINIMIZE); break;
    case ID_BTN_MAX: ShowWindow(hMain, IsZoomed(hMain) ? SW_RESTORE : SW_MAXIMIZE); break;
    case ID_BTN_CLOSE: PostMessage(hMain, WM_CLOSE, 0, 0); break;
    default: break;
    }
}

/* ------------------------------------------------------------------ */
/* Pintura de la ventana principal                                    */
/* ------------------------------------------------------------------ */

static void pintar_vacio(HDC dc, RECT r, const char *titulo, const char *detalle)
{
    int cx = (r.left + r.right) / 2;
    int cy = (r.top + r.bottom) / 2;
    RECT caja, t;

    caja.left = cx - 18;
    caja.top = cy - 58;
    caja.right = cx + 18;
    caja.bottom = cy - 22;
    redondear(dc, caja, C_SUBTLE, C_BORDE_FUERTE, 10);
    linea_h(dc, cx - 7, cx + 8, cy - 40, C_BORDE_FUERTE);
    linea_v(dc, cx, cy - 47, cy - 32, C_BORDE_FUERTE);

    t.left = r.left;
    t.top = cy - 8;
    t.right = r.right;
    t.bottom = cy + 14;
    dibujar_texto_rect(dc, fCuerpo, C_ENFASIS, t, titulo,
                       DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

    t.top = cy + 16;
    t.bottom = cy + 38;
    dibujar_texto_rect(dc, fMini, C_MUTED, t, detalle,
                       DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
}

static void pintar_header(HDC dc, RECT rc)
{
    char valCli[16], valPre[16], valFin[64];
    char subtitulo[160];
    const char *etiquetas[3] = { "CLIENTES", "PRÉSTAMOS", "FINANCIADO" };
    const char *valores[3];
    double financiado = 0.0;
    int i;
    int x;
    int right;

    for (i = 0; i < APP.numPrestamos; i++) {
        financiado += prestamo_monto_financiado(&APP.prestamos[i]);
    }
    snprintf(valCli, sizeof valCli, "%02d", APP.numClientes);
    snprintf(valPre, sizeof valPre, "%02d", APP.numPrestamos);
    fmt_moneda(financiado, valFin, sizeof valFin);
    valores[0] = valCli;
    valores[1] = valPre;
    valores[2] = valFin;

    dibujar_texto(dc, fMarca, C_TITULO, 20, 10, ">_");
    dibujar_texto(dc, fMarca, C_MUTED, 56, 10, "gestor");
    x = 56 + ancho_texto(dc, fMarca, "gestor");
    dibujar_texto(dc, fMarca, C_TITULO, x, 10, " préstamos");
    snprintf(subtitulo, sizeof subtitulo, "clientes  ·  préstamos  ·  planes de pago");
    dibujar_texto(dc, fMini, C_MUTED, 56, 40, subtitulo);

    right = rc.right - 20 - 3 * BTN_TITULO_W - 8;
    for (i = 2; i >= 0; i--) {
        int wl = ancho_texto(dc, fMini, etiquetas[i]) + (int)strlen(etiquetas[i]);
        int wv = ancho_texto(dc, fValor, valores[i]);
        int ancho = wl > wv ? wl : wv;
        int x0 = right - ancho;
        RECT pill;

        pill.left = x0 - 12;
        pill.top = 8;
        pill.right = x0 + ancho + 12;
        pill.bottom = 58;
        redondear(dc, pill, C_SUBTLE, C_BORDE, 12);

        dibujar_label(dc, fMini, C_MUTED, x0, 12, etiquetas[i]);
        dibujar_texto(dc, fValor, C_TITULO, x0, 32, valores[i]);

        right = x0 - 24;
        if (i > 0) linea_v(dc, right + 12, 18, 56, C_BORDE);
    }

    linea_h(dc, 0, rc.right, TITLEBAR_H - 1, C_BORDE);
}

static void pintar_panel(HDC dc, const PanelLayout *lay, int esClientes)
{
    Cliente *c = cliente_seleccionado();
    Prestamo *p = esClientes ? NULL : prestamo_seleccionado();
    int nPrestamos = c ? contar_prestamos_cliente(c->id) : 0;
    int cantidad = esClientes ? APP.numClientes : nPrestamos;
    const char *titulo = esClientes ? "CLIENTES" : "PRÉSTAMOS";
    const char **titulos = esClientes ? TIT_CLI : TIT_PRE;
    const int *alineacion = esClientes ? ALIN_CLI : ALIN_PRE;
    const int *anchos = esClientes ? layCli.anchoCols : layPre.anchoCols;
    int nCols = esClientes ? 3 : 6;
    char subtitulo[240];
    char cuenta[16];
    RECT r;
    int i, x;

    redondear(dc, lay->panel, C_PANEL, C_BORDE, 14);

    dibujar_label(dc, fCuerpo, C_TITULO, lay->panel.left + 16, lay->panel.top + 13, titulo);
    snprintf(cuenta, sizeof cuenta, "%02d", cantidad);
    r.left = lay->panel.right - 60;
    r.top = lay->panel.top + 13;
    r.right = lay->panel.right - 16;
    r.bottom = r.top + 16;
    dibujar_texto_rect(dc, fMini, C_DESHABILITADO, r, cuenta,
                       DT_RIGHT | DT_SINGLELINE | DT_TOP);

    if (esClientes) {
        snprintf(subtitulo, sizeof subtitulo, "%s",
                 APP.numClientes ? "Cartera de clientes" : "Sin clientes registrados");
    } else if (c) {
        snprintf(subtitulo, sizeof subtitulo, "%s  ·  %d préstamo%s",
                 c->nombre, nPrestamos, nPrestamos == 1 ? "" : "s");
    } else {
        snprintf(subtitulo, sizeof subtitulo, "Selecciona un cliente");
    }
    r.left = lay->panel.left + 16;
    r.top = lay->panel.top + 33;
    r.right = lay->panel.right - 16;
    r.bottom = r.top + 16;
    dibujar_texto_rect(dc, fMini, C_MUTED, r, subtitulo,
                       DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    linea_h(dc, lay->panel.left + 1, lay->panel.right - 1, lay->panel.top + 56, C_BORDE);

    if (!esClientes && lay->detalle.right > lay->detalle.left) {
        const char *etiquetas[4] = { "PRECIO", "AVANCE", "FINANCIADO", "CUOTA" };
        char vals[4][64];
        RECT card = lay->detalle;
        int cw, k;

        for (k = 0; k < 4; k++) {
            if (p) {
                double v = (k == 0) ? p->precio
                         : (k == 1) ? p->avance
                         : (k == 2) ? prestamo_monto_financiado(p)
                         : prestamo_cuota(p);
                fmt_moneda(v, vals[k], sizeof vals[k]);
            } else {
                snprintf(vals[k], sizeof vals[k], "—");
            }
        }

        redondear(dc, card, C_SUBTLE, C_BORDE, 12);
        cw = (card.right - card.left - 24) / 4;
        for (k = 0; k < 4; k++) {
            int lx = card.left + 12 + k * cw;
            RECT lr = { lx, card.top + 12, lx + cw, card.top + 26 };
            RECT vr = { lx, card.top + 32, lx + cw, card.bottom - 8 };
            dibujar_label_rect(dc, fMini, C_MUTED, lr, etiquetas[k],
                               DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            dibujar_texto_rect(dc, fValor, p ? C_TITULO : C_DESHABILITADO, vr, vals[k],
                               DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        }
    }

    x = lay->lista.left;
    for (i = 0; i < nCols; i++) {
        RECT hr;
        UINT formato = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
        hr.left = x + 6;
        hr.top = lay->lista.top - 25;
        hr.right = x + anchos[i] - 6;
        hr.bottom = lay->lista.top - 1;
        if (alineacion[i]) formato |= DT_RIGHT;
        if (hr.right > hr.left) {
            dibujar_label_rect(dc, fCuerpo, C_CUERPO, hr, titulos[i], formato);
        }
        x += anchos[i];
    }
    linea_h(dc, lay->panel.left + 1, lay->panel.right - 1, lay->lista.top - 1, C_BORDE);

    r = lay->lista;
    InflateRect(&r, 1, 1);
    redondear(dc, r, (COLORREF)-1,
              GetFocus() == (esClientes ? hListaClientes : hListaPrestamos)
                  ? C_ACENTO : C_BORDE, 10);

    if (esClientes) {
        if (APP.numClientes == 0) {
            pintar_vacio(dc, lay->lista, "Sin clientes todavía",
                         "Usa + Cliente para registrar el primero.");
        }
    } else if (!c) {
        pintar_vacio(dc, lay->lista, "Selecciona un cliente",
                     "Sus préstamos aparecerán aquí.");
    } else if (nPrestamos == 0) {
        pintar_vacio(dc, lay->lista, "Sin préstamos registrados",
                     "Usa + Préstamo para crear uno.");
    }
}

static void pintar_status(HDC dc, RECT rc)
{
    int top = rc.bottom - 38;
    RECT r;

    linea_h(dc, 0, rc.right, top, C_BORDE);
    dibujar_texto(dc, fCuerpo, C_ACENTO, 20, top + 10, "›");

    r.left = 38;
    r.top = top + 11;
    r.right = rc.right - 240;
    r.bottom = top + 30;
    dibujar_texto_rect(dc, fMini, statusColor, r, statusTexto,
                       DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

    r.left = rc.right - 230;
    r.right = rc.right - 20;
    dibujar_texto_rect(dc, fMini, C_DESHABILITADO, r,
                       "datos.json  ·  guardado automático",
                       DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
}

static void pintar_main(HWND hwnd, HDC dc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    FillRect(dc, &rc, brFondo);
    pintar_header(dc, rc);
    pintar_panel(dc, &layCli, 1);
    pintar_panel(dc, &layPre, 0);
    pintar_status(dc, rc);
    FrameRect(dc, &rc, brBorde);
}

/* ------------------------------------------------------------------ */
/* Controles y procedimiento de la ventana principal                  */
/* ------------------------------------------------------------------ */

static void crear_controles(HWND hwnd)
{
    hListaClientes = crear_lista(hwnd, ID_LISTA_CLIENTES, 3, TIT_CLI);
    hListaPrestamos = crear_lista(hwnd, ID_LISTA_PRESTAMOS, 6, TIT_PRE);

    hBtnCliAdd = crear_boton(hwnd, ID_BTN_CLI_ADD, "+ Cliente", BTN_PRIMARIO, C_PANEL);
    hBtnCliEdit = crear_boton(hwnd, ID_BTN_CLI_EDIT, "Editar", BTN_SECUNDARIO, C_PANEL);
    hBtnCliDel = crear_boton(hwnd, ID_BTN_CLI_DEL, "Eliminar", BTN_PELIGRO, C_PANEL);
    hBtnCliRep = crear_boton(hwnd, ID_BTN_CLI_REP, "Reporte", BTN_SECUNDARIO, C_PANEL);

    hBtnPreAdd = crear_boton(hwnd, ID_BTN_PRE_ADD, "+ Préstamo", BTN_PRIMARIO, C_PANEL);
    hBtnPreRep = crear_boton(hwnd, ID_BTN_PRE_REP, "Reporte de pagos", BTN_SECUNDARIO, C_PANEL);
    hBtnPreDel = crear_boton(hwnd, ID_BTN_PRE_DEL, "Eliminar", BTN_PELIGRO, C_PANEL);

    hBtnMin = crear_boton(hwnd, ID_BTN_MIN, "—", BTN_TITULO, C_FONDO);
    hBtnMax = crear_boton(hwnd, ID_BTN_MAX, "□", BTN_TITULO, C_FONDO);
    hBtnClose = crear_boton(hwnd, ID_BTN_CLOSE, "×", BTN_CERRAR, C_FONDO);
}

static LRESULT CALLBACK ProcMain(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        crear_controles(hwnd);
        layout_main(hwnd);
        return 0;

    case WM_SIZE:
        layout_main(hwnd);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = ANCHO_MINIMO;
        mm->ptMinTrackSize.y = ALTO_MINIMO;
        ajustar_maximizado(hwnd, mm);
        return 0;
    }

    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;

    case WM_NCACTIVATE:
        return TRUE;

    case WM_NCPAINT:
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_ACTIVATE;

    case WM_NCHITTEST:
        return hit_test_marco(hwnd, lp, TITLEBAR_H, 1);

    case WM_PAINT: {
        DobleBuffer db;
        db_begin(hwnd, &db);
        pintar_main(hwnd, db.mem);
        db_end(&db);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
        dibujar_boton((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_COMMAND:
        manejar_comando(LOWORD(wp));
        return 0;

    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lp;

        if (nm->code == NM_CUSTOMDRAW) {
            return pintar_lista((NMLVCUSTOMDRAW *)lp);
        }

        if (nm->idFrom == ID_LISTA_CLIENTES) {
            if (nm->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *n = (NMLISTVIEW *)lp;
                if (!refrescando &&
                    (n->uNewState & LVIS_SELECTED) &&
                    !(n->uOldState & LVIS_SELECTED)) {
                    al_cambiar_seleccion_cliente();
                }
            } else if (nm->code == NM_DBLCLK) {
                cmd_cliente_modificar();
            } else if (nm->code == NM_SETFOCUS || nm->code == NM_KILLFOCUS) {
                InvalidateRect(hwnd, NULL, FALSE);
            }
        } else if (nm->idFrom == ID_LISTA_PRESTAMOS) {
            if (nm->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *n = (NMLISTVIEW *)lp;
                if (!refrescando &&
                    (n->uNewState & LVIS_SELECTED) &&
                    !(n->uOldState & LVIS_SELECTED)) {
                    al_cambiar_seleccion_prestamo();
                }
            } else if (nm->code == NM_DBLCLK) {
                cmd_reporte_prestamo();
            } else if (nm->code == NM_SETFOCUS || nm->code == NM_KILLFOCUS) {
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ------------------------------------------------------------------ */
/* Arranque                                                           */
/* ------------------------------------------------------------------ */

static void registrar_clases(void)
{
    WNDCLASSEX wc;
    HICON icono = LoadIcon(NULL, IDI_APPLICATION);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = ProcMain;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.hIcon = icono;
    wc.hIconSm = icono;
    wc.lpszClassName = TXT_MAIN;
    RegisterClassEx(&wc);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = ProcForm;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.hIcon = icono;
    wc.hIconSm = icono;
    wc.lpszClassName = TXT_FORM;
    RegisterClassEx(&wc);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = ProcConfirmar;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.hIcon = icono;
    wc.hIconSm = icono;
    wc.lpszClassName = TXT_CONF;
    RegisterClassEx(&wc);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = ProcReporte;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.hIcon = icono;
    wc.hIconSm = icono;
    wc.lpszClassName = TXT_REP;
    RegisterClassEx(&wc);
}

static int procesar_atajo(MSG *msg)
{
    int ctrl, shift;
    if (msg->message != WM_KEYDOWN) return 0;

    ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

    if (ctrl && (msg->wParam == 'N' || msg->wParam == 'n')) {
        if (shift) cmd_prestamo_nuevo();
        else cmd_cliente_agregar();
        return 1;
    }
    if (msg->wParam == VK_F2) { cmd_cliente_modificar(); return 1; }
    if (ctrl && (msg->wParam == 'R' || msg->wParam == 'r')) { cmd_reporte_prestamo(); return 1; }
    if (msg->wParam == VK_RETURN && GetFocus() == hListaPrestamos && prestamo_seleccionado()) {
        cmd_reporte_prestamo();
        return 1;
    }
    return 0;
}

int ejecutar_interfaz(void)
{
    INITCOMMONCONTROLSEX icc;
    MSG msg;
    Cliente *c;

    hInst = GetModuleHandle(NULL);

    preparar_modo_oscuro();
    crear_recursos_graficos();

    icc.dwSize = sizeof icc;
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    registrar_clases();

    hMain = CreateWindowExW(0, TXT_MAIN, L"Gestor de Préstamos",
                            WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX |
                            WS_MAXIMIZEBOX | WS_SYSMENU,
                            CW_USEDEFAULT, CW_USEDEFAULT, ANCHO_INICIAL, ALTO_INICIAL,
                            NULL, NULL, hInst, NULL);
    if (!hMain) return 1;

    titulo_oscuro(hMain);
    ShowWindow(hMain, SW_SHOW);
    UpdateWindow(hMain);

    refrescar_clientes(0);
    refrescar_prestamos(0);

    c = cliente_seleccionado();
    if (c) {
        set_status("Cliente: %s  ·  %s", c->nombre,
                   c->telefono[0] ? c->telefono : "sin teléfono");
    } else {
        set_status("Sin clientes  ·  usa + Cliente para comenzar");
    }

    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        if (procesar_atajo(&msg)) continue;
        if (!IsDialogMessage(hMain, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}
