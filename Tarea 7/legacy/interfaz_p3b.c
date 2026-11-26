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

    sb_appendf(sb, "\n  PRESTAMO #%d  ·  %s\n", p->id, p->vehiculo);
    sb_appendf(sb, "  ────────────────────────────────────────────────────────\n");
    sb_appendf(sb, "  Valor del vehiculo   %s\n", valor);
    sb_appendf(sb, "  Precio               %s\n", precio);
    sb_appendf(sb, "  Avance               %s\n", avance);
    sb_appendf(sb, "  Financiado           %s\n", fin);
    sb_appendf(sb, "  Plazo                %d meses  ·  %.2f%% anual\n",
               p->meses, p->tasaAnual);
    sb_appendf(sb, "  Inicio               %s\n", p->fechaInicio);
    sb_appendf(sb, "  Cuota mensual        %s\n", cuota);
    sb_appendf(sb, "\n  %-5s %-12s %13s %13s %13s %13s\n",
               "MES", "FECHA", "CUOTA", "CAPITAL", "INTERES", "SALDO");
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
               c->telefono[0] ? c->telefono : "sin telefono");

    for (i = 0; i < APP.numPrestamos; i++) {
        if (APP.prestamos[i].clienteId != c->id) continue;
        encontrados++;
        reporte_appendir_prestamo(sb, &APP.prestamos[i]);
    }

    if (!encontrados) {
        sb_appendf(sb, "  Sin prestamos registrados.\n");
    }
}

static char *generar_reporte(Cliente *solo)
{
    StrBuf sb;
    char hoy[16];
    int i;

    sb_init(&sb);
    fecha_hoy(hoy, sizeof hoy);

    sb_appendf(&sb, "GESTOR DE PRESTAMOS\n");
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
    sb_appendf(&sb, "GESTOR DE PRESTAMOS\n");
    sb_appendf(&sb, "Reporte de prestamo\n");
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
    f.campos[1].etiqueta = "IDENTIFICACION";
    f.campos[1].buffer = ident;
    f.campos[1].maxlength = (int)sizeof ident;
    f.campos[2].etiqueta = "TELEFONO";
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
    f.campos[1].etiqueta = "IDENTIFICACION";
    f.campos[1].buffer = ident;
    f.campos[1].maxlength = (int)sizeof ident;
    f.campos[2].etiqueta = "TELEFONO";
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
             "Se eliminara a %s y sus datos de contacto. Esta accion no se puede deshacer.",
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
    if (!ok) { aviso(f, "El valor del vehiculo no es valido."); return 0; }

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
    set_status("Prestamo #%d creado  ·  %s  ·  cuota %s", id, p->vehiculo, cuota);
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
             "Se eliminara el prestamo #%d de %s y todo su plan de pagos. Esta accion no se puede deshacer.",
             p->id, p->vehiculo);
    if (!confirmar_accion("Eliminar prestamo", mensaje, "Eliminar")) return;

    if (!prestamo_eliminar(p->id, error, sizeof error)) {
        set_status_error("%s", error);
        return;
    }

    datos_guardar();
    refrescar_prestamos(0);
    set_status("Prestamo eliminado.");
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
    snprintf(subtitulo, sizeof subtitulo, "Prestamo #%d  ·  %s", p->id, p->vehiculo);
    txt = generar_reporte_prestamo(p);
    mostrar_reporte(txt, "Reporte de prestamo", subtitulo);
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
    const char *etiquetas[3] = { "CLIENTES", "PRESTAMOS", "FINANCIADO" };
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

    dibujar_texto(dc, fMarca, C_TITULO, 20, 14, ">_");
    dibujar_texto(dc, fMarca, C_MUTED, 56, 14, "gestor");
    x = 56 + ancho_texto(dc, fMarca, "gestor");
    dibujar_texto(dc, fMarca, C_TITULO, x, 14, " prestamos");
    snprintf(subtitulo, sizeof subtitulo, "clientes  ·  prestamos  ·  planes de pago");
    dibujar_texto(dc, fMini, C_MUTED, 56, 44, subtitulo);

    right = rc.right - 20;
    for (i = 2; i >= 0; i--) {
        int wl = ancho_texto(dc, fMini, etiquetas[i]) + (int)strlen(etiquetas[i]);
        int wv = ancho_texto(dc, fValor, valores[i]);
        int ancho = wl > wv ? wl : wv;
        int x0 = right - ancho;
        RECT pill;

        pill.left = x0 - 12;
        pill.top = 10;
        pill.right = x0 + ancho + 12;
        pill.bottom = 58;
        redondear(dc, pill, C_SUBTLE, C_BORDE, 12);

        dibujar_label(dc, fMini, C_MUTED, x0, 16, etiquetas[i]);
        dibujar_texto(dc, fValor, C_TITULO, x0, 34, valores[i]);

        right = x0 - 24;
        if (i > 0) linea_v(dc, right + 12, 18, 56, C_BORDE);
    }

    linea_h(dc, 0, rc.right, 75, C_BORDE);
}

static void pintar_panel(HDC dc, const PanelLayout *lay, int esClientes)
{
    Cliente *c = cliente_seleccionado();
    int nPrestamos = c ? contar_prestamos_cliente(c->id) : 0;
    int cantidad = esClientes ? APP.numClientes : nPrestamos;
    const char *titulo = esClientes ? "CLIENTES" : "PRESTAMOS";
    const char **titulos = esClientes ? TIT_CLI : TIT_PRE;
    const int *alineacion = esClientes ? ALIN_CLI : ALIN_PRE;
    const int *anchos = esClientes ? layCli.anchoCols : layPre.anchoCols;
    int nCols = esClientes ? 3 : 8;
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
        snprintf(subtitulo, sizeof subtitulo, "%s  ·  %d prestamo%s",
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

    x = lay->lista.left;
    for (i = 0; i < nCols; i++) {
        RECT hr;
        UINT formato = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
        hr.left = x + 6;
        hr.top = lay->panel.top + 57;
        hr.right = x + anchos[i] - 6;
        hr.bottom = lay->panel.top + 81;
        if (alineacion[i]) formato |= DT_RIGHT;
        if (hr.right > hr.left) {
            dibujar_label_rect(dc, fCuerpo, C_CUERPO, hr, titulos[i], formato);
        }
        x += anchos[i];
    }
    linea_h(dc, lay->panel.left + 1, lay->panel.right - 1, lay->panel.top + 81, C_BORDE);

    r = lay->lista;
    InflateRect(&r, 1, 1);
    redondear(dc, r, (COLORREF)-1,
              GetFocus() == (esClientes ? hListaClientes : hListaPrestamos)
                  ? C_ACENTO : C_BORDE, 10);

    if (esClientes) {
        if (APP.numClientes == 0) {
            pintar_vacio(dc, lay->lista, "Sin clientes todavia",
                         "Usa + Cliente para registrar el primero.");
        }
    } else if (!c) {
        pintar_vacio(dc, lay->lista, "Selecciona un cliente",
                     "Sus prestamos apareceran aqui.");
    } else if (nPrestamos == 0) {
        pintar_vacio(dc, lay->lista, "Sin prestamos registrados",
                     "Usa + Prestamo para crear uno.");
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
                       "datos.json  ·  guardado automatico",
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
}

/* ------------------------------------------------------------------ */
/* Controles y procedimiento de la ventana principal                  */
/* ------------------------------------------------------------------ */

static void crear_controles(HWND hwnd)
{
    hListaClientes = crear_lista(hwnd, ID_LISTA_CLIENTES, 3, TIT_CLI);
    hListaPrestamos = crear_lista(hwnd, ID_LISTA_PRESTAMOS, 8, TIT_PRE);

    hBtnCliAdd = crear_boton(hwnd, ID_BTN_CLI_ADD, "+ Cliente", BTN_PRIMARIO);
    hBtnCliEdit = crear_boton(hwnd, ID_BTN_CLI_EDIT, "Editar", BTN_SECUNDARIO);
    hBtnCliDel = crear_boton(hwnd, ID_BTN_CLI_DEL, "Eliminar", BTN_PELIGRO);
    hBtnCliRep = crear_boton(hwnd, ID_BTN_CLI_REP, "Reporte", BTN_SECUNDARIO);

    hBtnPreAdd = crear_boton(hwnd, ID_BTN_PRE_ADD, "+ Prestamo", BTN_PRIMARIO);
    hBtnPreRep = crear_boton(hwnd, ID_BTN_PRE_REP, "Reporte de pagos", BTN_SECUNDARIO);
    hBtnPreDel = crear_boton(hwnd, ID_BTN_PRE_DEL, "Eliminar", BTN_PELIGRO);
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
        return 0;
    }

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

    hMain = CreateWindowExW(0, TXT_MAIN, L"Gestor de Prestamos",
                            WS_OVERLAPPEDWINDOW,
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
                   c->telefono[0] ? c->telefono : "sin telefono");
    } else {
        set_status("Sin clientes  ·  usa + Cliente para comenzar");
    }

    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
