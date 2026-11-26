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

    crear_boton(hwnd, ID_FORM_CANCELAR, "Cancelar", BTN_SECUNDARIO);
    SetWindowPos(GetDlgItem(hwnd, ID_FORM_CANCELAR), NULL, xCancelar, yBoton, 110, 34,
                 SWP_NOZORDER);
    crear_boton(hwnd, ID_FORM_ACEPTAR, f->textoAceptar, BTN_PRIMARIO);
    SetWindowPos(GetDlgItem(hwnd, ID_FORM_ACEPTAR), NULL, xAceptar, yBoton, 150, 34,
                 SWP_NOZORDER);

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

        dibujar_texto(db.mem, fTitulo, C_TITULO, 24, 20, f->titulo);
        if (f->subtitulo && f->subtitulo[0]) {
            dibujar_texto(db.mem, fMini, C_MUTED, 24, 46, f->subtitulo);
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
        case IDCANCEL:
            f->resultado = 0;
            DestroyWindow(hwnd);
            return 0;
        }

        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) {
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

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
    AdjustWindowRect(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE);
    ww = rc.right - rc.left;
    hh = rc.bottom - rc.top;

    hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE, TXT_FORM,
                           a_ancho(f->titulo),
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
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

    crear_boton(hwnd, ID_CONF_CANCELAR, "Cancelar", BTN_SECUNDARIO);
    SetWindowPos(GetDlgItem(hwnd, ID_CONF_CANCELAR), NULL,
                 w - 24 - 110, h - 48, 110, 34, SWP_NOZORDER);

    crear_boton(hwnd, ID_CONF_ACEPTAR, cd->accion, BTN_PELIGRO);
    SetWindowPos(GetDlgItem(hwnd, ID_CONF_ACEPTAR), NULL,
                 w - 24 - 110 - 10 - 130, h - 48, 130, 34, SWP_NOZORDER);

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

        dibujar_texto(db.mem, fTitulo, C_TITULO, 24, 22, cd->titulo);

        rcMensaje.left = 24;
        rcMensaje.top = 58;
        rcMensaje.right = rc.right - 24;
        rcMensaje.bottom = rc.bottom - 84;
        dibujar_texto_rect(db.mem, fCuerpo, C_CUERPO, rcMensaje, cd->mensaje,
                           DT_LEFT | DT_TOP | DT_WORDBREAK);

        linea_h(db.mem, 24, rc.right - 24, rc.bottom - 64, C_BORDE);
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
        } else if (LOWORD(wp) == ID_CONF_CANCELAR || LOWORD(wp) == IDCANCEL) {
            cd->resultado = 0;
            DestroyWindow(hwnd);
        }
        return 0;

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
    AdjustWindowRect(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE);
    ww = rc.right - rc.left;
    hh = rc.bottom - rc.top;

    hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE, TXT_CONF,
                           a_ancho(titulo),
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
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

        crear_boton(hwnd, ID_REP_COPIAR, "Copiar", BTN_SECUNDARIO);
        crear_boton(hwnd, ID_REP_CERRAR, "Cerrar", BTN_PRIMARIO);
        return 0;
    }

    case WM_SIZE: {
        int w = LOWORD(lp);
        int h = HIWORD(lp);
        HWND edit = GetDlgItem(hwnd, ID_REP_EDIT);
        HWND copiar = GetDlgItem(hwnd, ID_REP_COPIAR);
        HWND cerrar = GetDlgItem(hwnd, ID_REP_CERRAR);

        if (edit) SetWindowPos(edit, NULL, 20, 78, w - 40, h - 132, SWP_NOZORDER);
        if (copiar) SetWindowPos(copiar, NULL, w - 20 - 110 - 10 - 100, h - 46,
                                 100, 34, SWP_NOZORDER);
        if (cerrar) SetWindowPos(cerrar, NULL, w - 20 - 110, h - 46, 110, 34, SWP_NOZORDER);
        return 0;
    }

    case WM_PAINT: {
        DobleBuffer db;
        RECT rc;
        RECT rb;

        db_begin(hwnd, &db);
        GetClientRect(hwnd, &rc);

        dibujar_texto(db.mem, fTitulo, C_TITULO, 20, 16,
                      rd && rd->titulo[0] ? rd->titulo : "Reporte");
        if (rd && rd->subtitulo[0]) {
            dibujar_texto(db.mem, fMini, C_MUTED, 20, 40, rd->subtitulo);
        }
        linea_h(db.mem, 20, rc.right - 20, 64, C_BORDE);

        rb.left = 19;
        rb.top = 77;
        rb.right = rc.right - 19;
        rb.bottom = rc.bottom - 53;
        redondear(db.mem, rb, (COLORREF)-1, C_BORDE, 12);

        dibujar_texto(db.mem, fMini, C_DESHABILITADO, 20, rc.bottom - 38,
                      "TEXTO PLANO  ·  CONSOLAS");

        db_end(&db);
        return 0;
    }

    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, C_CUERPO);
        SetBkColor((HDC)wp, C_PANEL);
        return (LRESULT)brPanel;

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
        dibujar_boton((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_REP_COPIAR) {
            copiar_reporte(hwnd);
        } else if (LOWORD(wp) == ID_REP_CERRAR || LOWORD(wp) == IDCANCEL) {
            DestroyWindow(hwnd);
        }
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = 720;
        mm->ptMinTrackSize.y = 500;
        return 0;
    }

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

    hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE, TXT_REP,
                           a_ancho(rd->titulo),
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE |
                           WS_THICKFRAME | WS_MAXIMIZEBOX,
                           0, 0, 980, 680, NULL, NULL, hInst, rd);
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
