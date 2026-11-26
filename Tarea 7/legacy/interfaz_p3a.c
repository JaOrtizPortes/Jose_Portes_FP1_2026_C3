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
    int margen = 20, gap = 16, headerH = 76, statusH = 38;
    int top, bottom, contentW, leftW, rightW;
    int pad = 16, btnH = 36;
    int bx, by, w;
    int dispCli, flexCli, fixedCli;
    int dispPre, flexPre, fixedPre;
    int i;

    GetClientRect(hwnd, &rc);
    W = rc.right;
    H = rc.bottom;

    top = headerH + 16;
    bottom = H - statusH - 16;
    contentW = W - 2 * margen;

    leftW = contentW * 38 / 100;
    if (leftW < 420) leftW = 420;
    if (leftW > 560) leftW = 560;
    rightW = contentW - leftW - gap;
    if (rightW < 520) {
        rightW = 520;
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

    layCli.lista.left = layCli.panel.left + pad;
    layCli.lista.top = layCli.panel.top + 82;
    layCli.lista.right = layCli.panel.right - pad;
    layCli.lista.bottom = layCli.panel.bottom - pad - btnH - 14;

    layPre.lista.left = layPre.panel.left + pad;
    layPre.lista.top = layPre.panel.top + 82;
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
    SetWindowPos(hBtnCliAdd, NULL, bx, by, 100, btnH, SWP_NOZORDER); bx += 108;
    SetWindowPos(hBtnCliEdit, NULL, bx, by, 82, btnH, SWP_NOZORDER); bx += 90;
    SetWindowPos(hBtnCliDel, NULL, bx, by, 86, btnH, SWP_NOZORDER); bx += 94;
    SetWindowPos(hBtnCliRep, NULL, bx, by, 92, btnH, SWP_NOZORDER);

    by = layPre.panel.bottom - pad - btnH;
    bx = layPre.panel.left + pad;
    SetWindowPos(hBtnPreAdd, NULL, bx, by, 128, btnH, SWP_NOZORDER); bx += 136;
    SetWindowPos(hBtnPreRep, NULL, bx, by, 150, btnH, SWP_NOZORDER); bx += 158;
    SetWindowPos(hBtnPreDel, NULL, bx, by, 94, btnH, SWP_NOZORDER);

    dispCli = (layCli.lista.right - layCli.lista.left) - 18;
    fixedCli = 44 + 130;
    flexCli = dispCli - fixedCli;
    if (flexCli < 140) flexCli = 140;
    layCli.anchoCols[0] = 44;
    layCli.anchoCols[1] = flexCli;
    layCli.anchoCols[2] = 130;
    for (i = 0; i < 3; i++) ListView_SetColumnWidth(hListaClientes, i, layCli.anchoCols[i]);

    dispPre = (layPre.lista.right - layPre.lista.left) - 18;
    fixedPre = 36 + 88 + 88 + 112 + 56 + 60 + 88;
    flexPre = dispPre - fixedPre;
    if (flexPre < 100) flexPre = 100;
    w = 0;
    layPre.anchoCols[w++] = 36;
    layPre.anchoCols[w++] = flexPre;
    layPre.anchoCols[w++] = 88;
    layPre.anchoCols[w++] = 88;
    layPre.anchoCols[w++] = 112;
    layPre.anchoCols[w++] = 56;
    layPre.anchoCols[w++] = 60;
    layPre.anchoCols[w++] = 88;
    for (i = 0; i < 8; i++) ListView_SetColumnWidth(hListaPrestamos, i, layPre.anchoCols[i]);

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

    imagenes = ImageList_Create(1, 28, ILC_COLOR32, 1, 1);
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
        int nCols = esClientes ? 3 : 8;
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
    r.bottom = 76;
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
            char id[16], meses[16], tasa[32], precio[40], avance[40], fin[40], cuota[40];
            LVITEM it;
            int idx;

            if (p->clienteId != c->id) continue;

            snprintf(id, sizeof id, "%d", p->id);
            snprintf(meses, sizeof meses, "%d", p->meses);
            snprintf(tasa, sizeof tasa, "%.2f%%", p->tasaAnual);
            fmt_numero(p->precio, precio, sizeof precio);
            fmt_numero(p->avance, avance, sizeof avance);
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
                ListView_SetItemText(hListaPrestamos, idx, 2, (LPWSTR)a_ancho(precio));
                ListView_SetItemText(hListaPrestamos, idx, 3, (LPWSTR)a_ancho(avance));
                ListView_SetItemText(hListaPrestamos, idx, 4, (LPWSTR)a_ancho(fin));
                ListView_SetItemText(hListaPrestamos, idx, 5, (LPWSTR)a_ancho(meses));
                ListView_SetItemText(hListaPrestamos, idx, 6, (LPWSTR)a_ancho(tasa));
                ListView_SetItemText(hListaPrestamos, idx, 7, (LPWSTR)a_ancho(cuota));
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
                   c->telefono[0] ? c->telefono : "sin telefono");
    } else {
        set_status("Selecciona un cliente para ver sus prestamos.");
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
        set_status("Prestamo #%d  ·  %s  ·  cuota %s", p->id, p->vehiculo, cuota);
    }
}
