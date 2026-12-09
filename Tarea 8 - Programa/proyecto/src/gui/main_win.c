/*
 * main_win.c - Host Win32 GUI sin consola (solo Windows).
 *
 * Conserva toda la logica de aplicacion probada: se crea App, se renderiza en
 * Pantalla y se envia teclado/mouse a app_tecla/app_clic. Aqui solo se traduce
 * el bucle de mensajes Win32, se pinta con GDI (pintor.c), no se crea barra de
 * menu superior y se enlazan los controles de ventana reales con la confirmacion
 * de salida existente. La barra superior propia se dibuja dentro del cliente
 * en tui/app_vista.c. No se usa CMD/PowerShell ni se imprime en consola.
 */
#include <windows.h>
#include <shellapi.h>
/* Windows define RGB(); choca con typedef RGB de estilo.h. */
#ifdef RGB
#undef RGB
#endif

#include <stdio.h>
#include <string.h>

#include "gui/pintor.h"
#include "tui/app.h"
#include "tui/app_interno.h"
#include "tui/estilo.h"
#include "tui/pantalla.h"
#include "tui/teclas.h"
#include "tui/term.h"

#define APP_CLASS L"BibliotecaGUI"
#define APP_TITLE L"Biblioteca Escolar"
#define GUI_DIR_MAX 600

/* No hay HMENU ni ids de menu: la barra superior propia vive en Pantalla. */

#define CREF(r,g,b) ((COLORREF)(((DWORD)(BYTE)(r)) | (((DWORD)(BYTE)(g)) << 8) | (((DWORD)(BYTE)(b)) << 16)))

static App *g_app = NULL;
static Pantalla g_pantalla;
static Pintor g_pintor;
static HWND g_hwnd = NULL;
static HINSTANCE g_inst = NULL;
static int g_ascii = 0;
static int g_color = 1;
static int g_saliendo = 0;
static char g_dir[GUI_DIR_MAX];

/* Convierte UTF-16 de Windows a UTF-8. */
static void wide_to_utf8(const WCHAR *in, char *out, size_t n)
{
    int need;

    if (out == NULL || n == 0) {
        return;
    }
    out[0] = '\0';
    if (in == NULL) {
        return;
    }
    need = WideCharToMultiByte(CP_UTF8, 0, in, -1, NULL, 0, NULL, NULL);
    if (need <= 0) {
        return;
    }
    if ((size_t)need > n) {
        /* truncar de forma segura */
        WideCharToMultiByte(CP_UTF8, 0, in, -1, out, (int)n - 1, NULL, NULL);
        out[n - 1] = '\0';
        return;
    }
    WideCharToMultiByte(CP_UTF8, 0, in, -1, out, need, NULL, NULL);
}

/* Carpeta del ejecutable + data/biblioteca por defecto. */
static void dir_por_defecto(char *out, size_t n)
{
    WCHAR ruta[MAX_PATH];
    WCHAR completo[MAX_PATH + 64];
    DWORD len;

    len = GetModuleFileNameW(NULL, ruta, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        lstrcpynW(completo, L"data\\biblioteca", (int)(MAX_PATH + 64));
    } else {
        /* Quitar el nombre del exe, dejar solo la carpeta. */
        while (len > 0 && ruta[len - 1] != L'\\' && ruta[len - 1] != L'/') {
            len--;
        }
        ruta[len] = L'\0';
        _snwprintf(completo, (size_t)(MAX_PATH + 64), L"%sdata\\biblioteca", ruta);
        completo[(size_t)(MAX_PATH + 63)] = L'\0';
    }
    wide_to_utf8(completo, out, n);
}

/* Re-renderiza y re-pinta; si app_salir, cierra. */
static void redibujar(HWND hwnd);
static void cerrar_app(HWND hwnd);

static void despues_evento(HWND hwnd)
{
    if (g_saliendo) {
        return;
    }
    redibujar(hwnd);
    if (g_app != NULL && app_salir(g_app)) {
        cerrar_app(hwnd);
    }
}

static void app_tecla_codigo_evento(HWND hwnd, int codigo)
{
    if (g_app == NULL) {
        return;
    }
    {
        Tecla t;
        tecla_limpiar(&t);
        t.codigo = codigo;
        app_tecla(g_app, t);
    }
    despues_evento(hwnd);
}

static void cerrar_app(HWND hwnd)
{
    if (g_saliendo) {
        return;
    }
    g_saliendo = 1;
    if (g_app != NULL) {
        app_free(g_app);
        g_app = NULL;
    }
    if (g_pantalla.c != NULL) {
        pan_free(&g_pantalla);
        memset(&g_pantalla, 0, sizeof(g_pantalla));
    }
    DestroyWindow(hwnd);
}

/* ------------------------------------------------------------------ */
/* Renderizado                                                         */
/* ------------------------------------------------------------------ */

static void redibujar(HWND hwnd)
{
    RECT rc;
    int cw;
    int ch;
    int w;
    int h;

    if (g_app == NULL || !IsWindow(hwnd)) {
        return;
    }
    cw = g_pintor.celda_w;
    ch = g_pintor.celda_h;
    if (cw <= 0 || ch <= 0) {
        return;
    }
    GetClientRect(hwnd, &rc);
    w = (rc.right - rc.left) / cw;
    h = (rc.bottom - rc.top) / ch;
    if (w < 1) w = 1;
    if (h < 1) h = 1;

    if (g_pantalla.w != w || g_pantalla.h != h || g_pantalla.c == NULL) {
        pan_free(&g_pantalla);
        pan_init(&g_pantalla, w, h);
    }
    app_render(g_app, &g_pantalla);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void pintar(HWND hwnd, HDC hdc)
{
    RECT rc;
    RECT full;
    int cw;
    int ch;
    int client_w;
    int client_h;
    HDC memDC;
    HBITMAP bmp;
    HGDIOBJ oldBmp;
    HBRUSH bg;
    const RGB *fondo;

    GetClientRect(hwnd, &rc);
    client_w = rc.right - rc.left;
    client_h = rc.bottom - rc.top;
    if (client_w <= 0 || client_h <= 0) {
        return;
    }
    cw = g_pintor.celda_w;
    ch = g_pintor.celda_h;
    if (cw <= 0) cw = 8;
    if (ch <= 0) ch = 16;

    memDC = CreateCompatibleDC(hdc);
    bmp = CreateCompatibleBitmap(hdc, client_w, client_h);
    oldBmp = SelectObject(memDC, bmp);

    /* Fondo general #EFE7FA. */
    full.left = 0; full.top = 0; full.right = client_w; full.bottom = client_h;
    fondo = estilo_rgb(COL_FONDO);
    bg = CreateSolidBrush(CREF(fondo->r, fondo->g, fondo->b));
    FillRect(memDC, &full, bg);
    DeleteObject(bg);

    if (g_pantalla.c != NULL && g_pintor.fuente != NULL) {
        pintor_pintar(&g_pintor, memDC, &g_pantalla);
    }

    BitBlt(hdc, 0, 0, client_w, client_h, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBmp);
    DeleteObject(bmp);
    DeleteDC(memDC);
    (void)cw; (void)ch;
}

/* ------------------------------------------------------------------ */
/* WndProc                                                             */
/* ------------------------------------------------------------------ */

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        HDC hdc = GetDC(hwnd);
        int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
        ReleaseDC(hwnd, hdc);
        g_hwnd = hwnd;
        memset(&g_pantalla, 0, sizeof(g_pantalla));
        memset(&g_pintor, 0, sizeof(g_pintor));
        pintor_init(&g_pintor, hwnd, dpi);
        estilo_config(g_ascii, g_color);
        estilo_redondo_set(1); /* GDI RoundRect; no barra nativa */
        /* Barra propia + contenido; sin HMENU nativo. */
        g_app = app_nueva(g_dir);
        redibujar(hwnd);
        return 0;
    }

    case WM_SIZE:
        if (g_pintor.celda_w > 0) {
            redibujar(hwnd);
        }
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lParam;
        RECT minrect;
        int cw = g_pintor.celda_w > 0 ? g_pintor.celda_w : 8;
        int ch = g_pintor.celda_h > 0 ? g_pintor.celda_h : 16;
        minrect.left = 0; minrect.top = 0;
        minrect.right = 100 * cw;
        minrect.bottom = 28 * ch; /* barra propia + pie */
        AdjustWindowRectEx(&minrect, WS_OVERLAPPEDWINDOW, FALSE, 0);
        mm->ptMinTrackSize.x = minrect.right - minrect.left;
        mm->ptMinTrackSize.y = minrect.bottom - minrect.top;
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        pintar(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DPICHANGED: {
        int dpi = (int)LOWORD(wParam);
        RECT *sugerido = (RECT *)lParam;
        pintor_recrear(&g_pintor, hwnd, dpi);
        if (sugerido != NULL) {
            SetWindowPos(hwnd, NULL, sugerido->left, sugerido->top,
                         sugerido->right - sugerido->left,
                         sugerido->bottom - sugerido->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        redibujar(hwnd);
        return 0;
    }

    /* --- Teclado --- */
    case WM_KEYDOWN: {
        Tecla t;
        DWORD estado = 0;
        if (GetKeyState(VK_SHIFT) & 0x8000) estado |= TECLA_SHIFT_PRESSED;
        if (GetKeyState(VK_CONTROL) & 0x8000) {
            estado |= TECLA_LEFT_CTRL_PRESSED;
        }
        if (GetKeyState(VK_MENU) & 0x8000) estado |= TECLA_LEFT_ALT_PRESSED;
        if (g_app != NULL && teclas_desde_vk((int)wParam, (int)estado, 0, &t)) {
            app_tecla(g_app, t);
            despues_evento(hwnd);
        }
        return 0;
    }

    case WM_SYSKEYDOWN: {
        Tecla t;
        DWORD estado = TECLA_LEFT_ALT_PRESSED;
        if (GetKeyState(VK_SHIFT) & 0x8000) estado |= TECLA_SHIFT_PRESSED;
        if (g_app != NULL && teclas_desde_vk((int)wParam, (int)estado, 0, &t)) {
            app_tecla(g_app, t);
            despues_evento(hwnd);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    case WM_CHAR: {
        Tecla t;
        unsigned int cp = (unsigned int)wParam;
        if (cp == 0 || cp == 3 || cp == 9) {
            return 0; /* Ctrl+C y Tab ya manejados en WM_KEYDOWN */
        }
        if (g_app != NULL && teclas_desde_vk(0, 0, cp, &t)) {
            app_tecla(g_app, t);
            despues_evento(hwnd);
        }
        return 0;
    }

    case WM_SYSCHAR:
        return 0; /* no insertar alt+letra como caracter */

    /* --- Raton --- */
    case WM_LBUTTONDOWN: {
        int cw = g_pintor.celda_w > 0 ? g_pintor.celda_w : 8;
        int ch = g_pintor.celda_h > 0 ? g_pintor.celda_h : 16;
        int cx = (int)((short)LOWORD(lParam)) / cw;
        int cy = (int)((short)HIWORD(lParam)) / ch;
        SetFocus(hwnd);
        if (g_app != NULL) {
            app_clic(g_app, cx, cy, 0);
            despues_evento(hwnd);
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK: {
        int cw = g_pintor.celda_w > 0 ? g_pintor.celda_w : 8;
        int ch = g_pintor.celda_h > 0 ? g_pintor.celda_h : 16;
        int cx = (int)((short)LOWORD(lParam)) / cw;
        int cy = (int)((short)HIWORD(lParam)) / ch;
        SetFocus(hwnd);
        if (g_app != NULL) {
            app_clic(g_app, cx, cy, 1);
            despues_evento(hwnd);
        }
        return 0;
    }

    /* Sin despacho de menu nativo; la barra propia usa
       app_clic -> ZC_ACCION/ZC_TAB -> app_tecla/app_ir. */

    /* --- Ciclo de vida / controles de ventana --- */
    case WM_CLOSE:
        if (g_app != NULL && !g_saliendo) {
            /* X -> misma confirmacion y guardado que F10. */
            app_tecla_codigo_evento(hwnd, T_F10);
        } else {
            DestroyWindow(hwnd);
        }
        return 0;

    case WM_QUERYENDSESSION:
        if (g_app != NULL && !g_saliendo) {
            app_tecla_codigo_evento(hwnd, T_F10);
            return (app_salir(g_app) || g_app == NULL) ? TRUE : FALSE;
        }
        return TRUE;

    case WM_DESTROY:
        if (g_app != NULL) {
            app_free(g_app);
            g_app = NULL;
        }
        if (g_pantalla.c != NULL) {
            pan_free(&g_pantalla);
            memset(&g_pantalla, 0, sizeof(g_pantalla));
        }
        pintor_free(&g_pintor);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ------------------------------------------------------------------ */
/* WinMain                                                             */
/* ------------------------------------------------------------------ */

static void ayuda(HWND hwnd)
{
    MessageBoxW(hwnd,
                L"Uso: biblioteca.exe [opciones]\n\n"
                L"  --data DIR   carpeta de datos JSON (por defecto data\\biblioteca junto al exe)\n"
                L"  --ascii      fallback ASCII + - |; GUI sigue redondeada\n"
                L"  --no-color   sin colores\n"
                L"  --help       muestra esta ayuda\n\n"
                L"Mouse: clic en pestanas, tarjetas, filas, botones, campos y modales.\n"
                L"Teclado: Alt+1..7, flechas, Tab, Enter, Esc, N/E/D/P/R/F, /, F5, F1, F10.\n"
                L"Controles de ventana: minimizar, maximizar/restaurar, cerrar.",
                L"Biblioteca Escolar", MB_OK | MB_ICONINFORMATION);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEXW wc;
    HWND hwnd;
    MSG msg;
    int argc = 0;
    LPWSTR *argv;
    int i;

    (void)hPrevInstance;
    (void)lpCmdLine;

    g_inst = hInstance;
    g_ascii = 0;
    g_color = 1;
    g_saliendo = 0;
    g_dir[0] = '\0';
    dir_por_defecto(g_dir, sizeof(g_dir));

    /* Sin consola; evitar borrosidad en pantallas HiDPI. */
    SetProcessDPIAware();

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != NULL) {
        for (i = 1; i < argc; i++) {
            if (lstrcmpiW(argv[i], L"--help") == 0 || lstrcmpiW(argv[i], L"-h") == 0) {
                ayuda(NULL);
                LocalFree(argv);
                return 0;
            } else if (lstrcmpiW(argv[i], L"--ascii") == 0) {
                g_ascii = 1;
            } else if (lstrcmpiW(argv[i], L"--no-color") == 0) {
                g_color = 0;
            } else if (lstrcmpiW(argv[i], L"--data") == 0) {
                if (i + 1 >= argc) {
                    MessageBoxW(NULL, L"Falta el directorio despues de --data",
                                L"Biblioteca", MB_OK | MB_ICONERROR);
                    LocalFree(argv);
                    return 2;
                }
                wide_to_utf8(argv[++i], g_dir, sizeof(g_dir));
            } else {
                WCHAR msg[300];
                _snwprintf(msg, 300, L"Opcion desconocida: %s", argv[i]);
                msg[299] = L'\0';
                MessageBoxW(NULL, msg, L"Biblioteca", MB_OK | MB_ICONERROR);
                LocalFree(argv);
                return 2;
            }
        }
        LocalFree(argv);
    }

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS; /* recibir WM_LBUTTONDBLCLK */
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = APP_CLASS;

    if (!RegisterClassExW(&wc)) {
        return 1;
    }

    hwnd = CreateWindowExW(0, APP_CLASS, APP_TITLE, WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700,
                           NULL, NULL, hInstance, NULL);
    if (hwnd == NULL) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
