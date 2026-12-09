/*
 * app_vista.c - Dibujo de todas las pantallas.
 *
 * Cada funcion recibe la Pantalla y coordenadas absolutas. La vista no modifica
 * los datos ni el estado de navegacion (salvo la correccion de la seleccion que
 * hace app_ajustar antes de dibujar), de modo que se puede llamar tantas veces
 * como haga falta sin efectos secundarios.
 *
 * Distribucion general en 120x35:
 *   filas 0-3   barra de aplicacion propia: titulo/chips, pestanas, acciones, separador
 *   filas 4-31  contenido (lista + detalle, inicio, reportes o ayuda)
 *   fila 32     aviso o pista de teclas
 *   fila 33     separador
 *   fila 34     barra de estado
 */

#include "tui/app_interno.h"

#include <stdio.h>
#include <string.h>

#include "tui/estilo.h"
#include "tui/widgets.h"
#include "util/fecha.h"
#include "util/str.h"

/* Nombres de las secciones en el mismo orden que el enum Seccion. */
static const char *NOMBRES[SEC_N] = {
    "Inicio", "Libros", "Estudiantes", "Empleados",
    "Prestamos", "Reportes", "Ayuda"
};

/* Texto de ayuda que cambia segun la seccion. */
static const char *ayuda_seccion(Seccion s)
{
    switch (s) {
    case SEC_INICIO:
        return "Flechas mover · Enter abrir · Alt+1..7 secciones · F1 ayuda · F10 salir";
    case SEC_LIBROS:
        return "↑↓ mover · Tab panel · Enter abrir · N nuevo · E editar · D eliminar · P prestar · / buscar · F10 salir";
    case SEC_ESTUDIANTES:
        return "↑↓ mover · Tab panel · Enter abrir · N nuevo · E editar · D eliminar · P prestar · / buscar · F10 salir";
    case SEC_EMPLEADOS:
        return "↑↓ mover · Tab panel · Enter abrir · N nuevo · E editar · D eliminar · P prestar · / buscar · F10 salir";
    case SEC_PRESTAMOS:
        return "↑↓ mover · Tab panel · N nuevo · R devolver · F filtro · / buscar · F5 guardar · F10 salir";
    case SEC_REPORTES:
        return "← → pestana · 1..5 acceso directo · ↑↓ desplazar · F1 ayuda · F10 salir";
    case SEC_AYUDA:
    default:
        return "Alt+1..7 secciones · F10 salir · Esc volver";
    }
}

/* ------------------------------------------------------------------ */
/* Barra de aplicacion dibujada (propia, no menu nativo de Windows)    */
/* ------------------------------------------------------------------ */

/* Dibuja un boton de accion rapida y registra su zona clicable. */
static void poner_accion(App *a, Pantalla *p, int *x, int y, int max_x,
                         const char *texto, int accion)
{
    int bw = (int)utf8_len(texto) + 2;

    if (bw < 6) bw = 6;
    if (*x + bw > max_x) {
        return; /* no dibujar fuera del area; el teclado siempre funciona */
    }
    wgt_boton(p, *x, y, bw, texto, 0);
    app_zona_anadir(a, *x, y, bw, 1, ZC_ACCION, accion);
    *x += bw + 1;
}

static void dibujar_barra_app(App *a, Pantalla *p)
{
    Resumen r;
    char buf[64];
    int w = p->w;
    int x;
    int bx;
    int i;
    int chip = 17;
    int gap = 1;
    int s = a->seccion;

    bib_resumen(a->bib, fecha_hoy(), &r);

    /* Fila 0: titulo propio + chips. No es HMENU ni barra de menu nativa. */
    pan_texto(p, 2, 0, COL_ACENTO_TXT, COL_FONDO, ">_");
    pan_texto_n(p, 5, 0, 52, COL_TEXTO, COL_FONDO, a->bib->cfg.nombre);

    /* Tres indicadores alineados a la derecha. */
    x = w - 2 - (chip * 3 + gap * 2);
    if (x > 52) {
        snprintf(buf, sizeof(buf), "%d", r.libros);
        wgt_chip(p, x, 0, chip, "LIBROS", buf, COL_PANEL, COL_TENUE);
        x += chip + gap;
        snprintf(buf, sizeof(buf), "%d", r.prestamos_activos);
        wgt_chip(p, x, 0, chip, "PRÉSTAMOS", buf, COL_PANEL, COL_TENUE);
        x += chip + gap;
        snprintf(buf, sizeof(buf), "%d", r.vencidos);
        wgt_chip(p, x, 0, chip, "VENCIDOS", buf, COL_PANEL, COL_TENUE);
    }

    /* Fila 1: pestañas de primer nivel, redondeadas y clicables. */
    x = 2;
    for (i = 0; i < SEC_N; i++) {
        int ancho_tab = (int)utf8_len(NOMBRES[i]) + 2;
        wgt_tab(p, x, 1, NOMBRES[i], s == i);
        app_zona_anadir(a, x, 1, ancho_tab, 1, ZC_TAB, i);
        x += (int)utf8_len(NOMBRES[i]) + 3;
    }

    /* Fila 2: acciones rapidas; convergen con teclado via ZC_ACCION. */
    bx = 2;
    if (s == SEC_LIBROS || s == SEC_ESTUDIANTES || s == SEC_EMPLEADOS) {
        poner_accion(a, p, &bx, 2, w - 2, "Nuevo", ACC_NUEVO);
        poner_accion(a, p, &bx, 2, w - 2, "Editar", ACC_EDITAR);
        poner_accion(a, p, &bx, 2, w - 2, "Borrar", ACC_ELIMINAR);
        poner_accion(a, p, &bx, 2, w - 2, "Prestar", ACC_PRESTAR);
    } else if (s == SEC_PRESTAMOS) {
        poner_accion(a, p, &bx, 2, w - 2, "Nuevo", ACC_NUEVO);
        poner_accion(a, p, &bx, 2, w - 2, "Devolver", ACC_DEVOLVER);
        poner_accion(a, p, &bx, 2, w - 2, "Filtro", ACC_FILTRO);
    }
    poner_accion(a, p, &bx, 2, w - 2, "Buscar", ACC_BUSCAR);
    poner_accion(a, p, &bx, 2, w - 2, "Guardar", ACC_GUARDAR);
    poner_accion(a, p, &bx, 2, w - 2, "Ayuda", ACC_AYUDA);
    poner_accion(a, p, &bx, 2, w - 2, "Salir", ACC_SALIR);

    /* Los controles de ventana siguen siendo los reales de Windows; esta barra
       es propia y dibujada, sin menu nativo `Archivo/Editar/Ver/Ayuda`. */
    pan_hl(p, 0, 3, w, COL_BORDE);
}

static void dibujar_cabecera_compacta(App *a, Pantalla *p)
{
    int w = p->w;

    pan_texto(p, 2, 0, COL_ACENTO_TXT, COL_FONDO, ">_");
    pan_texto_n(p, 5, 0, w - 26, COL_TEXTO, COL_FONDO, a->bib->cfg.nombre);
    pan_texto_der(p, w - 2, 0, COL_ACENTO_TXT, COL_FONDO, "MODO COMPACTO");
    pan_texto_n(p, 2, 1, w - 4, COL_TENUE, COL_FONDO,
                "Alt+1 Inicio · Alt+2 Libros · Alt+3 Estudiantes · Alt+4 Empleados · Alt+5 Prestamos · Alt+6 Reportes · Alt+7 Ayuda");
    wgt_aviso(p, 2, 2, w - 4,
              "Terminal pequeno: se recomienda 120x35. Se muestra un solo panel.",
              0);
}

/* ------------------------------------------------------------------ */
/* Inicio                                                              */
/* ------------------------------------------------------------------ */

static void dibujar_inicio(App *a, Pantalla *p, int x, int y, int w, int h)
{
    static const char *titulos[6] = {
        "Libros", "Estudiantes", "Empleados",
        "Prestamos", "Reportes", "Ayuda"
    };
    static const char *desc[6] = {
        "Catalogo, stock y ejemplares",
        "Padron y prestamos activos",
        "Personal que autoriza prestamos",
        "Salidas, devoluciones y multas",
        "Vencidos, disponibles e historial",
        "Teclas y reglas del sistema"
    };
    static const char *teclas[6] = {"Alt+2", "Alt+3", "Alt+4", "Alt+5", "Alt+6", "F1"};
    Resumen r;
    char buf[80];
    int cardw;
    int cardh;
    int i;
    int gap = 2;
    int y0 = y + 3;

    bib_resumen(a->bib, fecha_hoy(), &r);
    pan_texto_n(p, x + 1, y + 1, w - 2, COL_ACENTO_TXT, COL_FONDO,
                "Bienvenido a la biblioteca");
    pan_texto_n(p, x + 1, y + 2, w - 2, COL_TENUE, COL_FONDO,
                "Seleccione una seccion con las flechas y Enter.");

    cardw = (w - 2 * gap) / 3;
    cardh = (h - 6) / 2;
    if (cardh < 5) {
        cardh = 5;
    }
    for (i = 0; i < 6; i++) {
        int col = i % 3;
        int fila = i / 3;
        int cx = x + col * (cardw + gap);
        int cy = y0 + fila * (cardh + 1);
        int sel = a->sel[SEC_INICIO] == i;
        Color fondo = sel ? COL_SEL : COL_PANEL;

        if (cy + cardh > y + h) {
            break;
        }
        pan_marco(p, cx, cy, cardw, cardh,
                  sel ? COL_ACENTO : COL_BORDE, COL_PANEL, 1);
        if (sel) {
            pan_relleno(p, cx + 1, cy + 1, cardw - 2, cardh - 2, COL_SEL);
            pan_deco_redonda(p, cx + 1, cy + 1, cardw - 2, cardh - 2,
                             COL_SEL, COL_ACENTO, 0);
            pan_poner(p, cx + 1, cy + 1, estilo_ascii() ? ">" : "▌",
                      COL_ACENTO_TXT, COL_SEL, 0);
        }
        pan_texto_n(p, cx + 3, cy + 1, cardw - 5, COL_ACENTO_TXT, fondo,
                    titulos[i]);
        pan_texto_n(p, cx + 3, cy + 3, cardw - 5, COL_TENUE, fondo, desc[i]);

        if (i == 0) {
            snprintf(buf, sizeof(buf), "%d titulos", r.libros);
        } else if (i == 1) {
            snprintf(buf, sizeof(buf), "%d estudiantes", r.estudiantes);
        } else if (i == 2) {
            snprintf(buf, sizeof(buf), "%d empleados", r.empleados);
        } else if (i == 3) {
            snprintf(buf, sizeof(buf), "%d activos", r.prestamos_activos);
        } else if (i == 4) {
            snprintf(buf, sizeof(buf), "5 reportes");
        } else {
            snprintf(buf, sizeof(buf), "F1 en cualquier momento");
        }
        pan_texto_n(p, cx + 3, cy + cardh - 3, cardw - 5, COL_TEXTO, fondo, buf);
        pan_texto_der(p, cx + cardw - 3, cy + cardh - 2, COL_TENUE, fondo,
                      teclas[i]);
        app_zona_anadir(a, cx, cy, cardw, cardh, ZC_TARJETA, i);
    }
}

/* Version de una sola columna para terminales angostos. */
static void dibujar_inicio_compacto(App *a, Pantalla *p, int x, int y, int w,
                                    int h)
{
    static const char *titulos[6] = {
        "Libros", "Estudiantes", "Empleados",
        "Prestamos", "Reportes", "Ayuda"
    };
    static const char *desc[6] = {
        "Catalogo y stock",
        "Padron de estudiantes",
        "Personal de la biblioteca",
        "Salidas y devoluciones",
        "Cinco reportes",
        "Teclas y reglas"
    };
    int i;
    int filas = h - 4;

    pan_marco_titulo(p, x, y, w, h, "Inicio", "6 secciones");
    if (filas > 6) {
        filas = 6;
    }
    for (i = 0; i < filas; i++) {
        int ry = y + 2 + i * 2;
        int sel = a->sel[SEC_INICIO] == i;
        Color fondo = sel ? COL_SEL : COL_PANEL;

        if (sel) {
            pan_relleno(p, x + 1, ry, w - 2, 2, COL_SEL);
            pan_deco_redonda(p, x + 1, ry, w - 2, 2, COL_SEL, COL_ACENTO, 0);
            pan_poner(p, x + 1, ry, estilo_ascii() ? ">" : "▌",
                      COL_ACENTO_TXT, COL_SEL, 0);
        }
        pan_texto_n(p, x + 3, ry, w - 5, COL_ACENTO_TXT, fondo, titulos[i]);
        pan_texto_n(p, x + 3, ry + 1, w - 5, COL_TENUE, fondo, desc[i]);
        app_zona_anadir(a, x + 1, ry, w - 2, 2, ZC_TARJETA, i);
    }
}

/* ------------------------------------------------------------------ */
/* Listas                                                              */
/* ------------------------------------------------------------------ */

/* Corrige el desplazamiento para que la fila seleccionada quede visible. */
static void ajustar_scroll(App *a, Seccion s, int filas)
{
    int *scr = &a->scroll[s];
    int sel = a->sel[s];

    if (filas <= 0) {
        *scr = 0;
        return;
    }
    if (sel < *scr) {
        *scr = sel;
    }
    if (sel >= *scr + filas) {
        *scr = sel - filas + 1;
    }
    if (*scr < 0) {
        *scr = 0;
    }
}

/* Devuelve la tecla equivalente de un boton, 0 si no tiene accion. */
static int boton_tecla(const char *texto)
{
    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }
    switch (texto[0]) {
    case 'N': case 'n': return 'n';
    case 'E': case 'e': return 'e';
    case 'D': case 'd': return 'd';
    case 'P': case 'p': return 'p';
    case 'R': case 'r': return 'r';
    case 'F': case 'f': return 'f';
    default: return 0;
    }
}

/* Dibuja una fila de botones centrada al pie de un panel y los registra. */
static void dibujar_botones(App *a, Pantalla *p, int x, int y, int w,
                            const char *const textos[], int n)
{
    int bw;
    int total;
    int bx;
    int i;

    if (n <= 0 || w < 8) {
        return;
    }
    bw = (w - 2 - (n - 1)) / n;
    if (bw > 13) {
        bw = 13;
    }
    if (bw < 6) {
        bw = 6;
    }
    total = n * bw + (n - 1);
    bx = x + (w - total) / 2;
    for (i = 0; i < n; i++) {
        int bxi = bx + i * (bw + 1);
        int tecla;
        wgt_boton(p, bxi, y, bw, textos[i], i == 0 ? 1 : 0);
        tecla = boton_tecla(textos[i]);
        if (tecla != 0) {
            app_zona_anadir(a, bxi, y, bw, 1, ZC_BOTON, tecla);
        }
    }
}

/* Texto de la linea de busqueda, con cursor si se esta escribiendo. */
static void dibujar_busqueda(App *a, Pantalla *p, int x, int y, int w)
{
    char buf[APP_BUSQ + 20];

    /* La zona siempre es clicable; el texto se muestra si hay busqueda activa. */
    app_zona_anadir(a, x, y, w, 1, ZC_BUSCAR, 0);
    if (!a->buscando && a->busqueda[0] == '\0') {
        return;
    }
    snprintf(buf, sizeof(buf), "Buscar: %s%s", a->busqueda,
             a->buscando ? "_" : "");
    pan_texto_n(p, x, y, w, COL_ACENTO_TXT, COL_PANEL, buf);
}

static void dibujar_lista_libros(App *a, Pantalla *p, int x, int y, int w,
                                 int h)
{
    const char *botones[] = {"N Nuevo", "E Editar", "D Borrar", "P Prestar"};
    char cont[40];
    char buf[16];
    int total = app_n_libros(a);
    int ybtn = y + h - 2;
    int ybus = y + h - 3;
    int fin = y + h - 4;
    int filas;
    int row;

    if (a->busqueda[0] != '\0') {
        snprintf(cont, sizeof(cont), "%d de %d", total,
                 (int)bib_n_libros(a->bib));
    } else {
        snprintf(cont, sizeof(cont), "%d libros", total);
    }
    pan_marco_titulo(p, x, y, w, h, "Libros", cont);
    pan_texto_n(p, x + 2, y + 1, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, x + 12, y + 1, w - 18, COL_TENUE, COL_PANEL, "TITULO");
    pan_texto_der(p, x + w - 3, y + 1, COL_TENUE, COL_PANEL, "DISP");
    pan_hl(p, x + 2, y + 2, w - 4, COL_BORDE);

    if (a->buscando || a->busqueda[0] != '\0') {
        fin--;
    }
    filas = fin - (y + 3) + 1;
    if (filas < 0) {
        filas = 0;
    }
    ajustar_scroll(a, SEC_LIBROS, filas);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 3, w - 4, filas > 3 ? filas : 3,
                  "Sin libros", "Pulse N para agregar el primero");
    } else {
        for (row = 0; row < filas; row++) {
            int idx = a->scroll[SEC_LIBROS] + row;
            Libro *l = app_libro_i(a, idx);
            int ry = y + 3 + row;
            Color fondo;
            Color col_disp;

            if (l == NULL) {
                break;
            }
            app_zona_anadir(a, x + 1, ry, w - 2, 1, ZC_FILA, idx);
            fondo = (idx == a->sel[SEC_LIBROS]) ? COL_SEL : COL_PANEL;
            if (idx == a->sel[SEC_LIBROS]) {
                pan_relleno(p, x + 1, ry, w - 2, 1, COL_SEL);
                pan_deco_redonda(p, x + 1, ry, w - 2, 1, COL_SEL, COL_ACENTO, 0);
                pan_poner(p, x + 1, ry, estilo_ascii() ? ">" : "▌",
                          COL_ACENTO_TXT, COL_SEL, 0);
            }
            pan_texto_n(p, x + 3, ry, 8, COL_TEXTO, fondo, l->id);
            pan_texto_n(p, x + 12, ry, w - 18, COL_TEXTO, fondo, l->titulo);
            snprintf(buf, sizeof(buf), "%d", l->disponibles);
            col_disp = l->disponibles > 0 ? COL_TENUE : COL_PELIGRO;
            pan_texto_der(p, x + w - 3, ry, col_disp, fondo, buf);
        }
    }
    dibujar_busqueda(a, p, x + 2, ybus, w - 4);
    dibujar_botones(a, p, x, ybtn, w, botones, 4);
}

static void dibujar_lista_estudiantes(App *a, Pantalla *p, int x, int y, int w,
                                      int h)
{
    const char *botones[] = {"N Nuevo", "E Editar", "D Borrar", "P Prestar"};
    char cont[40];
    char nombre[140];
    int total = app_n_estudiantes(a);
    int ybtn = y + h - 2;
    int ybus = y + h - 3;
    int fin = y + h - 4;
    int filas;
    int row;

    if (a->busqueda[0] != '\0') {
        snprintf(cont, sizeof(cont), "%d de %d", total,
                 (int)bib_n_estudiantes(a->bib));
    } else {
        snprintf(cont, sizeof(cont), "%d estudiantes", total);
    }
    pan_marco_titulo(p, x, y, w, h, "Estudiantes", cont);
    pan_texto_n(p, x + 2, y + 1, 11, COL_TENUE, COL_PANEL, "MATRICULA");
    pan_texto_n(p, x + 14, y + 1, w - 21, COL_TENUE, COL_PANEL, "NOMBRE");
    pan_texto_der(p, x + w - 3, y + 1, COL_TENUE, COL_PANEL, "ACT");
    pan_hl(p, x + 2, y + 2, w - 4, COL_BORDE);

    if (a->buscando || a->busqueda[0] != '\0') {
        fin--;
    }
    filas = fin - (y + 3) + 1;
    if (filas < 0) {
        filas = 0;
    }
    ajustar_scroll(a, SEC_ESTUDIANTES, filas);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 3, w - 4, filas > 3 ? filas : 3,
                  "Sin estudiantes", "Pulse N para agregar el primero");
    } else {
        for (row = 0; row < filas; row++) {
            int idx = a->scroll[SEC_ESTUDIANTES] + row;
            Estudiante *e = app_est_i(a, idx);
            int ry = y + 3 + row;
            Color fondo;

            if (e == NULL) {
                break;
            }
            app_zona_anadir(a, x + 1, ry, w - 2, 1, ZC_FILA, idx);
            fondo = (idx == a->sel[SEC_ESTUDIANTES]) ? COL_SEL : COL_PANEL;
            if (idx == a->sel[SEC_ESTUDIANTES]) {
                pan_relleno(p, x + 1, ry, w - 2, 1, COL_SEL);
                pan_deco_redonda(p, x + 1, ry, w - 2, 1, COL_SEL, COL_ACENTO, 0);
                pan_poner(p, x + 1, ry, estilo_ascii() ? ">" : "▌",
                          COL_ACENTO_TXT, COL_SEL, 0);
            }
            snprintf(nombre, sizeof(nombre), "%s %s", e->nombres, e->apellidos);
            pan_texto_n(p, x + 3, ry, 11, COL_TEXTO, fondo, e->matricula);
            pan_texto_n(p, x + 14, ry, w - 21, COL_TEXTO, fondo, nombre);
            pan_texto_der(p, x + w - 3, ry,
                          e->activo ? COL_OK : COL_PELIGRO, fondo,
                          e->activo ? "SI" : "NO");
        }
    }
    dibujar_busqueda(a, p, x + 2, ybus, w - 4);
    dibujar_botones(a, p, x, ybtn, w, botones, 4);
}

static void dibujar_lista_empleados(App *a, Pantalla *p, int x, int y, int w,
                                    int h)
{
    const char *botones[] = {"N Nuevo", "E Editar", "D Borrar", "P Prestar"};
    char cont[40];
    char nombre[140];
    int total = app_n_empleados(a);
    int ybtn = y + h - 2;
    int ybus = y + h - 3;
    int fin = y + h - 4;
    int filas;
    int row;

    if (a->busqueda[0] != '\0') {
        snprintf(cont, sizeof(cont), "%d de %d", total,
                 (int)bib_n_empleados(a->bib));
    } else {
        snprintf(cont, sizeof(cont), "%d empleados", total);
    }
    pan_marco_titulo(p, x, y, w, h, "Empleados", cont);
    pan_texto_n(p, x + 2, y + 1, 9, COL_TENUE, COL_PANEL, "CODIGO");
    pan_texto_n(p, x + 12, y + 1, w - 19, COL_TENUE, COL_PANEL, "NOMBRE");
    pan_texto_der(p, x + w - 3, y + 1, COL_TENUE, COL_PANEL, "ACT");
    pan_hl(p, x + 2, y + 2, w - 4, COL_BORDE);

    if (a->buscando || a->busqueda[0] != '\0') {
        fin--;
    }
    filas = fin - (y + 3) + 1;
    if (filas < 0) {
        filas = 0;
    }
    ajustar_scroll(a, SEC_EMPLEADOS, filas);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 3, w - 4, filas > 3 ? filas : 3,
                  "Sin empleados", "Pulse N para agregar el primero");
    } else {
        for (row = 0; row < filas; row++) {
            int idx = a->scroll[SEC_EMPLEADOS] + row;
            Empleado *e = app_emp_i(a, idx);
            int ry = y + 3 + row;
            Color fondo;

            if (e == NULL) {
                break;
            }
            app_zona_anadir(a, x + 1, ry, w - 2, 1, ZC_FILA, idx);
            fondo = (idx == a->sel[SEC_EMPLEADOS]) ? COL_SEL : COL_PANEL;
            if (idx == a->sel[SEC_EMPLEADOS]) {
                pan_relleno(p, x + 1, ry, w - 2, 1, COL_SEL);
                pan_deco_redonda(p, x + 1, ry, w - 2, 1, COL_SEL, COL_ACENTO, 0);
                pan_poner(p, x + 1, ry, estilo_ascii() ? ">" : "▌",
                          COL_ACENTO_TXT, COL_SEL, 0);
            }
            snprintf(nombre, sizeof(nombre), "%s %s", e->nombres, e->apellidos);
            pan_texto_n(p, x + 3, ry, 9, COL_TEXTO, fondo, e->codigo);
            pan_texto_n(p, x + 12, ry, w - 19, COL_TEXTO, fondo, nombre);
            pan_texto_der(p, x + w - 3, ry,
                          e->activo ? COL_OK : COL_PELIGRO, fondo,
                          e->activo ? "SI" : "NO");
        }
    }
    dibujar_busqueda(a, p, x + 2, ybus, w - 4);
    dibujar_botones(a, p, x, ybtn, w, botones, 4);
}

static void dibujar_lista_prestamos(App *a, Pantalla *p, int x, int y, int w,
                                    int h)
{
    const char *botones[] = {"N Nuevo", "R Devolver", "F Filtro"};
    char cont[40];
    char est[140];
    int total = app_n_prestamos(a);
    int ybtn = y + h - 2;
    int ybus = y + h - 3;
    int fin = y + h - 4;
    int filas;
    int row;
    int col_lib = x + 12;
    int col_est = x + 12 + (w - 26) / 2;
    int col_estado = x + w - 3;
    int wlib = col_est - col_lib - 1;
    int west = col_estado - col_est - 9;

    if (a->prest_filtro == 0) {
        snprintf(cont, sizeof(cont), "%d activos", total);
    } else if (a->prest_filtro == 1) {
        snprintf(cont, sizeof(cont), "%d totales", total);
    } else {
        snprintf(cont, sizeof(cont), "%d devueltos", total);
    }
    pan_marco_titulo(p, x, y, w, h, "Prestamos", cont);
    pan_texto_n(p, x + 2, y + 1, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, col_lib, y + 1, wlib, COL_TENUE, COL_PANEL, "LIBRO");
    pan_texto_n(p, col_est, y + 1, west, COL_TENUE, COL_PANEL, "ESTUDIANTE");
    pan_texto_der(p, col_estado, y + 1, COL_TENUE, COL_PANEL, "ESTADO");
    pan_hl(p, x + 2, y + 2, w - 4, COL_BORDE);

    if (a->buscando || a->busqueda[0] != '\0') {
        fin--;
    }
    filas = fin - (y + 3) + 1;
    if (filas < 0) {
        filas = 0;
    }
    ajustar_scroll(a, SEC_PRESTAMOS, filas);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 3, w - 4, filas > 3 ? filas : 3,
                  "Sin prestamos", "Pulse N para registrar uno");
    } else {
        Fecha hoy = fecha_hoy();
        for (row = 0; row < filas; row++) {
            int idx = a->scroll[SEC_PRESTAMOS] + row;
            Prestamo *pr = app_prest_i(a, idx);
            int ry = y + 3 + row;
            const char *estado;
            Color fondo;
            Color col_estado;

            if (pr == NULL) {
                break;
            }
            app_zona_anadir(a, x + 1, ry, w - 2, 1, ZC_FILA, idx);
            fondo = (idx == a->sel[SEC_PRESTAMOS]) ? COL_SEL : COL_PANEL;
            if (idx == a->sel[SEC_PRESTAMOS]) {
                pan_relleno(p, x + 1, ry, w - 2, 1, COL_SEL);
                pan_deco_redonda(p, x + 1, ry, w - 2, 1, COL_SEL, COL_ACENTO, 0);
                pan_poner(p, x + 1, ry, estilo_ascii() ? ">" : "▌",
                          COL_ACENTO_TXT, COL_SEL, 0);
            }
            app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
            estado = prest_estado(pr, hoy);
            col_estado = pr->devuelto ? COL_TENUE
                         : prest_vencido(pr, hoy) ? COL_PELIGRO
                                                  : COL_OK;
            pan_texto_n(p, x + 3, ry, 8, COL_TEXTO, fondo, pr->id);
            pan_texto_n(p, col_lib, ry, wlib, COL_TEXTO, fondo,
                        app_titulo_libro(a, pr->libro_id));
            pan_texto_n(p, col_est, ry, west, COL_TEXTO, fondo, est);
            pan_texto_der(p, col_estado, ry, col_estado, fondo, estado);
        }
    }
    dibujar_busqueda(a, p, x + 2, ybus, w - 4);
    dibujar_botones(a, p, x, ybtn, w, botones, 3);
}

/* ------------------------------------------------------------------ */
/* Paneles de detalle                                                  */
/* ------------------------------------------------------------------ */

/* Encabezado de una subseccion dentro del panel de detalle. */
static void dibujar_subtitulo(Pantalla *p, int x, int y, int w, const char *texto)
{
    pan_texto_n(p, x, y, w, COL_ACENTO_TXT, COL_PANEL, texto);
    pan_hl(p, x, y + 1, w, COL_BORDE);
}

/* Lista compacta de prestamos de un libro dentro de su ficha. */
static void prestamos_de_libro(App *a, Pantalla *p, int x, int y, int w, int h,
                               const char *libro_id)
{
    int i;
    int filas = 0;
    int total = (int)bib_n_prestamos(a->bib);
    Fecha hoy = fecha_hoy();

    for (i = 0; i < total && filas < h; i++) {
        Prestamo *pr = bib_prestamo(a->bib, (size_t)i);
        char est[120];
        int ry = y + filas;

        if (!str_ieq(pr->libro_id, libro_id)) {
            continue;
        }
        app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
        pan_texto_n(p, x, ry, 9, COL_TEXTO, COL_PANEL, pr->id);
        pan_texto_n(p, x + 10, ry, w - 25, COL_TENUE, COL_PANEL, est);
        pan_texto_der(p, x + w - 1, ry,
                      pr->devuelto ? COL_TENUE
                      : prest_vencido(pr, hoy) ? COL_PELIGRO : COL_OK,
                      COL_PANEL, prest_estado(pr, hoy));
        filas++;
    }
    if (filas == 0) {
        wgt_vacio(p, x, y, w, h > 3 ? h : 3, "Sin prestamos registrados",
                  "Pulse P para crear uno");
    }
}

/* Lista compacta de prestamos de un estudiante. */
static void prestamos_de_estudiante(App *a, Pantalla *p, int x, int y, int w,
                                    int h, const char *est_id)
{
    int i;
    int filas = 0;
    int total = (int)bib_n_prestamos(a->bib);
    Fecha hoy = fecha_hoy();

    for (i = 0; i < total && filas < h; i++) {
        Prestamo *pr = bib_prestamo(a->bib, (size_t)i);
        int ry = y + filas;

        if (!str_ieq(pr->estudiante_id, est_id)) {
            continue;
        }
        pan_texto_n(p, x, ry, 9, COL_TEXTO, COL_PANEL, pr->id);
        pan_texto_n(p, x + 10, ry, w - 25, COL_TENUE, COL_PANEL,
                    app_titulo_libro(a, pr->libro_id));
        pan_texto_der(p, x + w - 1, ry,
                      pr->devuelto ? COL_TENUE
                      : prest_vencido(pr, hoy) ? COL_PELIGRO : COL_OK,
                      COL_PANEL, prest_estado(pr, hoy));
        filas++;
    }
    if (filas == 0) {
        wgt_vacio(p, x, y, w, h > 3 ? h : 3, "Sin prestamos registrados",
                  "Pulse P para crear uno");
    }
}

static void dibujar_detalle_libro(App *a, Pantalla *p, int x, int y, int w,
                                  int h)
{
    Libro *l = app_libro_sel(a);
    char buf[80];
    int fy;

    pan_marco_titulo(p, x, y, w, h, "Ficha del libro", NULL);
    if (l == NULL) {
        wgt_vacio(p, x + 2, y + 2, w - 4, h - 4, "Sin libro seleccionado",
                  "Elija una fila de la lista");
        return;
    }
    pan_texto_n(p, x + 3, y + 2, w - 6, COL_ACENTO_TXT, COL_PANEL, l->titulo);
    fy = y + 4;
    wgt_dato(p, x + 3, fy++, w - 6, "ID", l->id);
    wgt_dato(p, x + 3, fy++, w - 6, "ISBN", l->isbn);
    wgt_dato(p, x + 3, fy++, w - 6, "Autor", l->autor);
    wgt_dato(p, x + 3, fy++, w - 6, "Editorial", l->editorial);
    snprintf(buf, sizeof(buf), "%d", l->anio);
    wgt_dato(p, x + 3, fy++, w - 6, "Anio", buf);
    wgt_dato(p, x + 3, fy++, w - 6, "Categoria", l->categoria);
    wgt_dato(p, x + 3, fy++, w - 6, "Ubicacion", l->ubicacion);
    snprintf(buf, sizeof(buf), "%d total · %d disp.", l->ejemplares,
             l->disponibles);
    wgt_dato(p, x + 3, fy++, w - 6, "Ejemplares", buf);

    dibujar_subtitulo(p, x + 3, y + 14, w - 6, "PRESTAMOS DEL LIBRO");
    prestamos_de_libro(a, p, x + 3, y + 16, w - 6, h - 19, l->id);
}

static void dibujar_detalle_estudiante(App *a, Pantalla *p, int x, int y, int w,
                                       int h)
{
    Estudiante *e = app_est_sel(a);
    char buf[80];
    int fy;

    pan_marco_titulo(p, x, y, w, h, "Ficha del estudiante", NULL);
    if (e == NULL) {
        wgt_vacio(p, x + 2, y + 2, w - 4, h - 4, "Sin estudiante seleccionado",
                  "Elija una fila de la lista");
        return;
    }
    snprintf(buf, sizeof(buf), "%s %s", e->nombres, e->apellidos);
    pan_texto_n(p, x + 3, y + 2, w - 6, COL_ACENTO_TXT, COL_PANEL, buf);
    fy = y + 4;
    wgt_dato(p, x + 3, fy++, w - 6, "Matricula", e->matricula);
    wgt_dato(p, x + 3, fy++, w - 6, "Carrera", e->carrera);
    snprintf(buf, sizeof(buf), "%d", e->semestre);
    wgt_dato(p, x + 3, fy++, w - 6, "Semestre", buf);
    wgt_dato(p, x + 3, fy++, w - 6, "Correo", e->email);
    wgt_dato(p, x + 3, fy++, w - 6, "Telefono", e->telefono);
    wgt_dato(p, x + 3, fy++, w - 6, "Estado", e->activo ? "ACTIVO" : "INACTIVO");
    snprintf(buf, sizeof(buf), "Prestamos activos: %d",
             bib_prest_activos_est(a->bib, e->id));
    wgt_dato(p, x + 3, fy++, w - 6, "Cartera", buf);

    dibujar_subtitulo(p, x + 3, y + 13, w - 6, "PRESTAMOS");
    prestamos_de_estudiante(a, p, x + 3, y + 15, w - 6, h - 18, e->id);
}

static void dibujar_detalle_empleado(App *a, Pantalla *p, int x, int y, int w,
                                     int h)
{
    Empleado *e = app_emp_sel(a);
    char buf[80];
    int fy;

    pan_marco_titulo(p, x, y, w, h, "Ficha del empleado", NULL);
    if (e == NULL) {
        wgt_vacio(p, x + 2, y + 2, w - 4, h - 4, "Sin empleado seleccionado",
                  "Elija una fila de la lista");
        return;
    }
    snprintf(buf, sizeof(buf), "%s %s", e->nombres, e->apellidos);
    pan_texto_n(p, x + 3, y + 2, w - 6, COL_ACENTO_TXT, COL_PANEL, buf);
    fy = y + 4;
    wgt_dato(p, x + 3, fy++, w - 6, "Codigo", e->codigo);
    wgt_dato(p, x + 3, fy++, w - 6, "Cargo", e->cargo);
    wgt_dato(p, x + 3, fy++, w - 6, "Area", e->area);
    wgt_dato(p, x + 3, fy++, w - 6, "Correo", e->email);
    wgt_dato(p, x + 3, fy++, w - 6, "Telefono", e->telefono);
    wgt_dato(p, x + 3, fy++, w - 6, "Estado", e->activo ? "ACTIVO" : "INACTIVO");
    snprintf(buf, sizeof(buf), "%d", bib_prest_historial_emp(a->bib, e->id));
    wgt_dato(p, x + 3, fy++, w - 6, "Prestamos", buf);

    dibujar_subtitulo(p, x + 3, y + 14, w - 6, "PERMISOS");
    pan_texto_n(p, x + 3, y + 16, w - 6, COL_TENUE, COL_PANEL,
                e->activo ? "Puede autorizar prestamos."
                          : "Inactivo: no puede autorizar prestamos.");
    pan_texto_n(p, x + 3, y + 18, w - 6, COL_TENUE, COL_PANEL,
                "El historial se conserva aunque el empleado se inactive.");
}

static void dibujar_detalle_prestamo(App *a, Pantalla *p, int x, int y, int w,
                                     int h)
{
    Prestamo *pr = app_prest_sel(a);
    const char *botones[] = {"R Devolver"};
    char buf[180];
    char est[140];
    int fy;
    Fecha hoy = fecha_hoy();

    pan_marco_titulo(p, x, y, w, h, "Detalle del prestamo", NULL);
    if (pr == NULL) {
        wgt_vacio(p, x + 2, y + 2, w - 4, h - 4, "Sin prestamo seleccionado",
                  "Elija una fila de la lista");
        return;
    }
    snprintf(buf, sizeof(buf), "Prestamo %s", pr->id);
    pan_texto_n(p, x + 3, y + 2, w - 18, COL_ACENTO_TXT, COL_PANEL, buf);
    pan_texto_der(p, x + w - 3, y + 2,
                  pr->devuelto ? COL_TENUE
                  : prest_vencido(pr, hoy) ? COL_PELIGRO : COL_OK,
                  COL_PANEL, prest_estado(pr, hoy));

    fy = y + 4;
    snprintf(buf, sizeof(buf), "%s (%s)", app_titulo_libro(a, pr->libro_id),
             pr->libro_id);
    wgt_dato(p, x + 3, fy++, w - 6, "Libro", buf);
    app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
    snprintf(buf, sizeof(buf), "%s (%s)", est, pr->estudiante_id);
    wgt_dato(p, x + 3, fy++, w - 6, "Estudiante", buf);
    app_nombre_empleado(a, pr->empleado_id, est, sizeof(est));
    snprintf(buf, sizeof(buf), "%s (%s)", est, pr->empleado_id);
    wgt_dato(p, x + 3, fy++, w - 6, "Empleado", buf);

    fecha_fmt_larga(pr->f_prestamo, buf, sizeof(buf));
    wgt_dato(p, x + 3, fy++, w - 6, "Prestamo", buf);
    fecha_fmt_larga(pr->f_limite, buf, sizeof(buf));
    wgt_dato(p, x + 3, fy++, w - 6, "Limite", buf);
    if (pr->devuelto) {
        fecha_fmt_larga(pr->f_devolucion, buf, sizeof(buf));
        wgt_dato(p, x + 3, fy++, w - 6, "Devolucion", buf);
    } else {
        wgt_dato(p, x + 3, fy++, w - 6, "Devolucion", "pendiente");
    }
    snprintf(buf, sizeof(buf), "%s %.2f", a->bib->cfg.moneda,
             prest_multa(pr, hoy, a->bib->cfg.multa_por_dia));
    wgt_dato(p, x + 3, fy++, w - 6, "Multa", buf);
    wgt_dato(p, x + 3, fy++, w - 6, "Observaciones", pr->obs);

    if (!pr->devuelto && y + h - 3 > fy) {
        dibujar_botones(a, p, x, y + h - 2, w, botones, 1);
    }
}

/* ------------------------------------------------------------------ */
/* Reportes                                                            */
/* ------------------------------------------------------------------ */

static const char *TABS_REPORTE[5] = {
    "Resumen", "Vencidos", "Disponibles", "Historial", "Multas"
};

/* Limita el desplazamiento para no dejar filas vacias al final. */
static void limitar_scroll(App *a, int total, int filas)
{
    int max;

    if (filas <= 0) {
        a->rep_scroll = 0;
        return;
    }
    max = total - filas;
    if (max < 0) {
        max = 0;
    }
    if (a->rep_scroll > max) {
        a->rep_scroll = max;
    }
    if (a->rep_scroll < 0) {
        a->rep_scroll = 0;
    }
}

static void dibujar_reporte_resumen(App *a, Pantalla *p, int x, int y, int w)
{
    Resumen r;
    char buf[180];

    bib_resumen(a->bib, fecha_hoy(), &r);
    pan_texto_n(p, x + 2, y + 4, w - 4, COL_ACENTO_TXT, COL_PANEL,
                "RESUMEN GENERAL");
    pan_hl(p, x + 2, y + 5, w - 4, COL_BORDE);

    snprintf(buf, sizeof(buf), "Libros: %d   Ejemplares: %d   Disponibles: %d",
             r.libros, r.ejemplares, r.disponibles);
    pan_texto_n(p, x + 3, y + 7, w - 6, COL_TEXTO, COL_PANEL, buf);
    snprintf(buf, sizeof(buf),
             "Estudiantes: %d (activos %d)   Empleados: %d (activos %d)",
             r.estudiantes, r.estudiantes_activos, r.empleados,
             r.empleados_activos);
    pan_texto_n(p, x + 3, y + 8, w - 6, COL_TEXTO, COL_PANEL, buf);
    snprintf(buf, sizeof(buf),
             "Prestamos activos: %d   Vencidos: %d   Devueltos: %d",
             r.prestamos_activos, r.vencidos, r.devueltos);
    pan_texto_n(p, x + 3, y + 9, w - 6, COL_TEXTO, COL_PANEL, buf);
    snprintf(buf, sizeof(buf), "Multa pendiente: %s %.2f   Multa cobrada: %s %.2f",
             a->bib->cfg.moneda, r.multa_pendiente, a->bib->cfg.moneda,
             r.multa_cobrada);
    pan_texto_n(p, x + 3, y + 10, w - 6, COL_TEXTO, COL_PANEL, buf);

    pan_texto_n(p, x + 3, y + 13, w - 6, COL_TENUE, COL_PANEL,
                "Use las flechas o las teclas 1..5 para cambiar de reporte.");
    pan_texto_n(p, x + 3, y + 14, w - 6, COL_TENUE, COL_PANEL,
                "Las multas pendientes se estiman con la fecha de hoy.");
}

static void dibujar_reporte_vencidos(App *a, Pantalla *p, int x, int y, int w,
                                     int h)
{
    int total = 0;
    int i;
    int fila = 0;
    int filas = h - 7;
    int col_lib = x + 12;
    int col_est = x + 42;
    int col_lim = x + 76;
    int col_dias = x + 88;
    int col_multa = x + w - 2;
    Fecha hoy = fecha_hoy();
    char buf[120];
    char est[140];

    for (i = 0; i < (int)bib_n_prestamos(a->bib); i++) {
        if (prest_vencido(bib_prestamo(a->bib, (size_t)i), hoy)) {
            total++;
        }
    }
    limitar_scroll(a, total, filas);
    pan_texto_n(p, x + 2, y + 4, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, col_lib, y + 4, 28, COL_TENUE, COL_PANEL, "LIBRO");
    pan_texto_n(p, col_est, y + 4, 30, COL_TENUE, COL_PANEL, "ESTUDIANTE");
    pan_texto_n(p, col_lim, y + 4, 12, COL_TENUE, COL_PANEL, "LIMITE");
    pan_texto_n(p, col_dias, y + 4, 8, COL_TENUE, COL_PANEL, "DIAS");
    pan_texto_der(p, col_multa, y + 4, COL_TENUE, COL_PANEL, "MULTA");
    pan_hl(p, x + 2, y + 5, w - 4, COL_BORDE);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 6, w - 4, filas > 3 ? filas : 3,
                  "Sin prestamos vencidos", "Todo esta al dia");
        return;
    }
    for (i = 0; i < (int)bib_n_prestamos(a->bib) && fila < filas; i++) {
        Prestamo *pr = bib_prestamo(a->bib, (size_t)i);
        int idx = 0;
        int j;
        int ry;
        char lim[16];

        if (!prest_vencido(pr, hoy)) {
            continue;
        }
        /* Se cuenta la posicion para respetar el desplazamiento. */
        for (j = 0; j < i; j++) {
            if (prest_vencido(bib_prestamo(a->bib, (size_t)j), hoy)) {
                idx++;
            }
        }
        if (idx < a->rep_scroll) {
            continue;
        }
        ry = y + 6 + fila;
        app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
        fecha_fmt_larga(pr->f_limite, lim, sizeof(lim));
        pan_texto_n(p, x + 2, ry, 8, COL_TEXTO, COL_PANEL, pr->id);
        pan_texto_n(p, col_lib, ry, 28, COL_TEXTO, COL_PANEL,
                    app_titulo_libro(a, pr->libro_id));
        pan_texto_n(p, col_est, ry, 30, COL_TEXTO, COL_PANEL, est);
        pan_texto_n(p, col_lim, ry, 12, COL_TEXTO, COL_PANEL, lim);
        snprintf(buf, sizeof(buf), "%d", prest_dias_retraso(pr, hoy));
        pan_texto_n(p, col_dias, ry, 6, COL_PELIGRO, COL_PANEL, buf);
        snprintf(buf, sizeof(buf), "%s %.2f", a->bib->cfg.moneda,
                 prest_multa(pr, hoy, a->bib->cfg.multa_por_dia));
        pan_texto_der(p, col_multa, ry, COL_PELIGRO, COL_PANEL, buf);
        fila++;
    }
}

static void dibujar_reporte_disponibles(App *a, Pantalla *p, int x, int y,
                                        int w, int h)
{
    int total = 0;
    int i;
    int fila = 0;
    int filas = h - 7;
    int col_tit = x + 12;
    int col_disp = x + w - 24;
    int col_ubi = x + w - 2;
    char buf[40];

    for (i = 0; i < (int)bib_n_libros(a->bib); i++) {
        if (bib_libro(a->bib, (size_t)i)->disponibles > 0) {
            total++;
        }
    }
    limitar_scroll(a, total, filas);
    pan_texto_n(p, x + 2, y + 4, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, col_tit, y + 4, col_disp - col_tit - 2, COL_TENUE, COL_PANEL,
                "TITULO");
    pan_texto_n(p, col_disp, y + 4, 10, COL_TENUE, COL_PANEL, "DISP/TOTAL");
    pan_texto_der(p, col_ubi, y + 4, COL_TENUE, COL_PANEL, "UBIC.");
    pan_hl(p, x + 2, y + 5, w - 4, COL_BORDE);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 6, w - 4, filas > 3 ? filas : 3,
                  "Sin ejemplares disponibles", "Todos estan prestados");
        return;
    }
    for (i = 0; i < (int)bib_n_libros(a->bib) && fila < filas; i++) {
        Libro *l = bib_libro(a->bib, (size_t)i);
        int idx = 0;
        int j;
        int ry;

        if (l->disponibles <= 0) {
            continue;
        }
        for (j = 0; j < i; j++) {
            if (bib_libro(a->bib, (size_t)j)->disponibles > 0) {
                idx++;
            }
        }
        if (idx < a->rep_scroll) {
            continue;
        }
        ry = y + 6 + fila;
        pan_texto_n(p, x + 2, ry, 8, COL_TEXTO, COL_PANEL, l->id);
        pan_texto_n(p, col_tit, ry, col_disp - col_tit - 2, COL_TEXTO,
                    COL_PANEL, l->titulo);
        snprintf(buf, sizeof(buf), "%d/%d", l->disponibles, l->ejemplares);
        pan_texto_n(p, col_disp, ry, 10, COL_OK, COL_PANEL, buf);
        pan_texto_der(p, col_ubi, ry, COL_TENUE, COL_PANEL, l->ubicacion);
        fila++;
    }
}

static void dibujar_reporte_historial(App *a, Pantalla *p, int x, int y, int w,
                                      int h)
{
    int total = (int)bib_n_prestamos(a->bib);
    int i;
    int filas = h - 7;
    int col_lib = x + 12;
    int col_est = x + 42;
    int col_fecha = x + 76;
    int col_estado = x + w - 2;
    char est[140];
    char fecha[16];
    Fecha hoy = fecha_hoy();

    limitar_scroll(a, total, filas);
    pan_texto_n(p, x + 2, y + 4, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, col_lib, y + 4, 28, COL_TENUE, COL_PANEL, "LIBRO");
    pan_texto_n(p, col_est, y + 4, 30, COL_TENUE, COL_PANEL, "ESTUDIANTE");
    pan_texto_n(p, col_fecha, y + 4, 12, COL_TENUE, COL_PANEL, "PRESTAMO");
    pan_texto_der(p, col_estado, y + 4, COL_TENUE, COL_PANEL, "ESTADO");
    pan_hl(p, x + 2, y + 5, w - 4, COL_BORDE);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 6, w - 4, filas > 3 ? filas : 3,
                  "Sin historial", "Registre un prestamo con N");
        return;
    }
    for (i = a->rep_scroll; i < total && i - a->rep_scroll < filas; i++) {
        Prestamo *pr = bib_prestamo(a->bib, (size_t)i);
        int ry = y + 6 + (i - a->rep_scroll);

        app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
        fecha_fmt_larga(pr->f_prestamo, fecha, sizeof(fecha));
        pan_texto_n(p, x + 2, ry, 8, COL_TEXTO, COL_PANEL, pr->id);
        pan_texto_n(p, col_lib, ry, 28, COL_TEXTO, COL_PANEL,
                    app_titulo_libro(a, pr->libro_id));
        pan_texto_n(p, col_est, ry, 30, COL_TEXTO, COL_PANEL, est);
        pan_texto_n(p, col_fecha, ry, 12, COL_TEXTO, COL_PANEL, fecha);
        pan_texto_der(p, col_estado, ry,
                      pr->devuelto ? COL_TENUE
                      : prest_vencido(pr, hoy) ? COL_PELIGRO : COL_OK,
                      COL_PANEL, prest_estado(pr, hoy));
    }
}

static void dibujar_reporte_multas(App *a, Pantalla *p, int x, int y, int w,
                                   int h)
{
    int total = 0;
    int i;
    int fila = 0;
    int filas = h - 7;
    int col_lib = x + 12;
    int col_est = x + 42;
    int col_multa = x + w - 16;
    int col_estado = x + w - 2;
    char est[140];
    char buf[40];
    Fecha hoy = fecha_hoy();

    for (i = 0; i < (int)bib_n_prestamos(a->bib); i++) {
        if (prest_multa(bib_prestamo(a->bib, (size_t)i), hoy,
                        a->bib->cfg.multa_por_dia) > 0.0) {
            total++;
        }
    }
    limitar_scroll(a, total, filas);
    pan_texto_n(p, x + 2, y + 4, 8, COL_TENUE, COL_PANEL, "ID");
    pan_texto_n(p, col_lib, y + 4, 28, COL_TENUE, COL_PANEL, "LIBRO");
    pan_texto_n(p, col_est, y + 4, 30, COL_TENUE, COL_PANEL, "ESTUDIANTE");
    pan_texto_n(p, col_multa, y + 4, 12, COL_TENUE, COL_PANEL, "MULTA");
    pan_texto_der(p, col_estado, y + 4, COL_TENUE, COL_PANEL, "ESTADO");
    pan_hl(p, x + 2, y + 5, w - 4, COL_BORDE);

    if (total == 0) {
        wgt_vacio(p, x + 2, y + 6, w - 4, filas > 3 ? filas : 3,
                  "Sin multas registradas", "No hay retrasos pendientes");
        return;
    }
    for (i = 0; i < (int)bib_n_prestamos(a->bib) && fila < filas; i++) {
        Prestamo *pr = bib_prestamo(a->bib, (size_t)i);
        double multa = prest_multa(pr, hoy, a->bib->cfg.multa_por_dia);
        int idx = 0;
        int j;
        int ry;

        if (multa <= 0.0) {
            continue;
        }
        for (j = 0; j < i; j++) {
            if (prest_multa(bib_prestamo(a->bib, (size_t)j), hoy,
                            a->bib->cfg.multa_por_dia) > 0.0) {
                idx++;
            }
        }
        if (idx < a->rep_scroll) {
            continue;
        }
        ry = y + 6 + fila;
        app_nombre_estudiante(a, pr->estudiante_id, est, sizeof(est));
        pan_texto_n(p, x + 2, ry, 8, COL_TEXTO, COL_PANEL, pr->id);
        pan_texto_n(p, col_lib, ry, 28, COL_TEXTO, COL_PANEL,
                    app_titulo_libro(a, pr->libro_id));
        pan_texto_n(p, col_est, ry, 30, COL_TEXTO, COL_PANEL, est);
        snprintf(buf, sizeof(buf), "%s %.2f", a->bib->cfg.moneda, multa);
        pan_texto_n(p, col_multa, ry, 12, COL_PELIGRO, COL_PANEL, buf);
        pan_texto_der(p, col_estado, ry,
                      pr->devuelto ? COL_TENUE : COL_PELIGRO, COL_PANEL,
                      prest_estado(pr, hoy));
        fila++;
    }
}

static void dibujar_reportes(App *a, Pantalla *p, int x, int y, int w, int h)
{
    int i;
    int tx = x + 3;

    pan_marco_titulo(p, x, y, w, h, "Reportes", NULL);
    for (i = 0; i < 5; i++) {
        int ancho_tab = (int)utf8_len(TABS_REPORTE[i]) + 2;
        wgt_tab(p, tx, y + 1, TABS_REPORTE[i], a->rep_tab == i);
        app_zona_anadir(a, tx, y + 1, ancho_tab, 1, ZC_REP_TAB, i);
        tx += (int)utf8_len(TABS_REPORTE[i]) + 3;
    }
    pan_hl(p, x + 2, y + 2, w - 4, COL_BORDE);

    switch (a->rep_tab) {
    case 0:
        dibujar_reporte_resumen(a, p, x, y, w);
        break;
    case 1:
        dibujar_reporte_vencidos(a, p, x, y, w, h);
        break;
    case 2:
        dibujar_reporte_disponibles(a, p, x, y, w, h);
        break;
    case 3:
        dibujar_reporte_historial(a, p, x, y, w, h);
        break;
    default:
        dibujar_reporte_multas(a, p, x, y, w, h);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Ayuda                                                               */
/* ------------------------------------------------------------------ */

static void dibujar_ayuda(App *a, Pantalla *p, int x, int y, int w, int h)
{
    int fy = y + 2;

    pan_marco_titulo(p, x, y, w, h, "Ayuda", NULL);
    pan_texto_n(p, x + 3, fy++, w - 6, COL_ACENTO_TXT, COL_PANEL,
                "ATAJOS DE TECLADO");
    pan_hl(p, x + 3, fy++, w - 6, COL_BORDE);
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Flechas    mover seleccion / desplazar reportes");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Tab        cambiar de panel o de pestana");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Enter      abrir ficha / confirmar");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Esc        cancelar / volver al inicio");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Alt+1..7   Inicio, Libros, Estudiantes, Empleados, Prestamos, Reportes, Ayuda");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "N / E / D  nuevo / editar / eliminar");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "P / R      prestar / devolver");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "/          buscar en la lista");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "F5 / F1 / F10   guardar / ayuda / salir");

    fy++;
    pan_texto_n(p, x + 3, fy++, w - 6, COL_ACENTO_TXT, COL_PANEL,
                "REGLAS DE NEGOCIO");
    pan_hl(p, x + 3, fy++, w - 6, COL_BORDE);
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Maximo 3 prestamos activos por estudiante.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "No se presta un libro sin ejemplares disponibles.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "La multa es dias de retraso por la tarifa diaria.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Con historial no se elimina: se inactiva.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Vencido se calcula con la fecha de hoy.");

    fy++;
    pan_texto_n(p, x + 3, fy++, w - 6, COL_ACENTO_TXT, COL_PANEL,
                "PERSISTENCIA");
    pan_hl(p, x + 3, fy++, w - 6, COL_BORDE);
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Datos en libros.json, estudiantes.json, empleados.json,");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "prestamos.json y config.json, dentro de la carpeta de datos.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TEXTO, COL_PANEL,
                "Cada guardado conserva una copia .bak del archivo anterior.");
    pan_texto_n(p, x + 3, fy++, w - 6, COL_TENUE, COL_PANEL,
                a->bib->cfg.nombre);
}

/* ------------------------------------------------------------------ */
/* Modales                                                             */
/* ------------------------------------------------------------------ */

static void dibujar_confirmacion(App *a, Pantalla *p)
{
    const char *accion = "Eliminar";
    char copia[320];
    char *linea;
    int w = p->w - 12;
    int h = 10;
    int x;
    int y;
    int fila = 0;
    int bw = 16;
    int total;
    int bx;

    if (w > 74) {
        w = 74;
    }
    if (w < 40) {
        w = p->w - 4;
    }
    if (h > p->h - 4) {
        h = p->h - 4;
    }
    if (w < 20 || h < 7) {
        return;
    }
    x = (p->w - w) / 2;
    y = (p->h - h) / 2;
    if (a->modal == MODAL_SALIR) {
        accion = "Salir";
    } else if (a->modal == MODAL_DEVOLVER) {
        accion = "Devolver";
    }
    wgt_modal(p, x, y, w, h, a->modal_titulo);

    /* El mensaje puede traer saltos de linea explicitos (por ejemplo, la
       devolucion muestra libro, estudiante y multa en lineas separadas). */
    str_copiar(copia, sizeof(copia), a->modal_msg);
    linea = copia;
    while (linea != NULL && *linea != '\0' && fila < 4) {
        char *nl = strchr(linea, '\n');
        if (nl != NULL) {
            *nl = '\0';
        }
        pan_texto_n(p, x + 3, y + 2 + fila, w - 6, COL_TEXTO, COL_PANEL, linea);
        fila++;
        if (nl == NULL) {
            break;
        }
        linea = nl + 1;
    }

    if (h >= 9) {
        pan_texto_n(p, x + 3, y + h - 3, w - 6, COL_TENUE, COL_PANEL,
                    "← → elegir · Enter confirmar · Esc cancelar");
        total = bw * 2 + 2;
        bx = x + (w - total) / 2;
        wgt_boton(p, bx, y + h - 2, bw, "Cancelar", a->modal_sel == 0);
        app_zona_anadir(a, bx, y + h - 2, bw, 1, ZC_MODAL_CANCEL, 0);
        if (a->modal_sel == 1) {
            wgt_boton_peligro(p, bx + bw + 2, y + h - 2, bw, accion);
        } else {
            wgt_boton(p, bx + bw + 2, y + h - 2, bw, accion, 0);
        }
        app_zona_anadir(a, bx + bw + 2, y + h - 2, bw, 1, ZC_MODAL_OK, 1);
    }
}

static const char *titulo_formulario(const Formulario *f)
{
    if (f->tipo == FORM_LIBRO) {
        return f->es_nuevo ? "Nuevo libro" : "Editar libro";
    }
    if (f->tipo == FORM_ESTUDIANTE) {
        return f->es_nuevo ? "Nuevo estudiante" : "Editar estudiante";
    }
    if (f->tipo == FORM_EMPLEADO) {
        return f->es_nuevo ? "Nuevo empleado" : "Editar empleado";
    }
    return "Nuevo prestamo";
}

static void dibujar_form(App *a, Pantalla *p)
{
    Formulario *f = &a->form;
    int h = 9 + f->n * 2 + (f->campo_error >= 0 ? 1 : 0);
    int w = p->w - 10;
    int x;
    int y;
    int fy;
    int i;
    int bw = 16;

    if (h > p->h - 4) {
        h = p->h - 4;
    }
    if (w > 80) {
        w = 80;
    }
    if (w < 46) {
        w = p->w - 4;
    }
    if (w < 20 || h < 8) {
        return;
    }
    x = (p->w - w) / 2;
    y = (p->h - h) / 2;
    wgt_modal(p, x, y, w, h, titulo_formulario(f));
    pan_texto_n(p, x + 3, y + 1, w - 6, COL_TENUE, COL_PANEL,
                f->es_nuevo ? "Complete los datos y presione Enter al final"
                            : "Modifique los datos y presione Enter al final");

    fy = y + 2;
    for (i = 0; i < f->n; i++) {
        int es_error = f->campo_error == i;
        if (fy + 2 >= y + h - 3) {
            break; /* se reserva espacio para la pista y los botones */
        }
        pan_texto_n(p, x + 3, fy, w - 6, COL_TENUE, COL_PANEL,
                    f->campos[i].etiqueta);
        wgt_campo(p, x + 3, fy + 1, w - 6, f->campos[i].valor,
                  f->foco == i, es_error);
        app_zona_anadir(a, x + 3, fy + 1, w - 6, 1, ZC_CAMPO, i);
        if (es_error && f->error[0] != '\0') {
            pan_texto_n(p, x + 3, fy + 2, w - 6, COL_PELIGRO, COL_PANEL,
                        f->error);
            fy += 3;
        } else {
            fy += 2;
        }
    }
    if (f->campo_error < 0 && f->error[0] != '\0') {
        pan_texto_n(p, x + 3, y + h - 4, w - 6, COL_PELIGRO, COL_PANEL,
                    f->error);
    }
    if (h >= 9) {
        pan_texto_n(p, x + 3, y + h - 3, w - 6, COL_TENUE, COL_PANEL,
                    "Tab cambia de campo · Enter guarda · Esc cancela");
        wgt_boton(p, x + 3, y + h - 2, bw, "Enter Guardar", 1);
        app_zona_anadir(a, x + 3, y + h - 2, bw, 1, ZC_FORM_OK, 0);
        wgt_boton(p, x + 3 + bw + 2, y + h - 2, bw, "Esc Cancelar", 0);
        app_zona_anadir(a, x + 3 + bw + 2, y + h - 2, bw, 1, ZC_FORM_CANCEL, 0);
    }
}

void app_vista_modal(App *a, Pantalla *p)
{
    if (a->modal == MODAL_FORM) {
        dibujar_form(a, p);
    } else if (a->modal != MODAL_NINGUNO) {
        dibujar_confirmacion(a, p);
    }
}

/* ------------------------------------------------------------------ */
/* Pie de pagina                                                       */
/* ------------------------------------------------------------------ */

static void estado_izquierda(App *a, char *buf, size_t n)
{
    Fecha hoy = fecha_hoy();

    switch (a->seccion) {
    case SEC_INICIO:
        snprintf(buf, n, "> Inicio · 6 secciones");
        break;
    case SEC_LIBROS: {
        Libro *l = app_libro_sel(a);
        if (l == NULL) {
            snprintf(buf, n, "> Libros · sin registros");
        } else {
            snprintf(buf, n, "> Libro: %s · %d disponibles", l->titulo,
                     l->disponibles);
        }
        break;
    }
    case SEC_ESTUDIANTES: {
        Estudiante *e = app_est_sel(a);
        if (e == NULL) {
            snprintf(buf, n, "> Estudiantes · sin registros");
        } else {
            snprintf(buf, n, "> Estudiante: %s %s · %s", e->nombres,
                     e->apellidos, e->matricula);
        }
        break;
    }
    case SEC_EMPLEADOS: {
        Empleado *e = app_emp_sel(a);
        if (e == NULL) {
            snprintf(buf, n, "> Empleados · sin registros");
        } else {
            snprintf(buf, n, "> Empleado: %s %s · %s", e->nombres,
                     e->apellidos, e->codigo);
        }
        break;
    }
    case SEC_PRESTAMOS: {
        Prestamo *pr = app_prest_sel(a);
        if (pr == NULL) {
            snprintf(buf, n, "> Prestamos · sin registros");
        } else {
            snprintf(buf, n, "> Prestamo: %s · %s", pr->id,
                     prest_estado(pr, hoy));
        }
        break;
    }
    case SEC_REPORTES:
        snprintf(buf, n, "> Reporte: %s", TABS_REPORTE[a->rep_tab]);
        break;
    case SEC_AYUDA:
    default:
        snprintf(buf, n, "> Ayuda · atajos y reglas");
        break;
    }
}

void app_vista_pie(App *a, Pantalla *p)
{
    char izq[320];
    char der[80];
    int w = p->w;

    if (p->h < 3) {
        return;
    }
    if (a->aviso[0] != '\0') {
        wgt_aviso(p, 2, p->h - 3, w - 4, a->aviso, a->aviso_error);
    } else {
        pan_texto_n(p, 2, p->h - 3, w - 4, COL_TENUE, COL_FONDO,
                    ayuda_seccion(a->seccion));
    }
    pan_hl(p, 0, p->h - 2, w, COL_BORDE);

    estado_izquierda(a, izq, sizeof(izq));
    pan_texto_n(p, 2, p->h - 1, w > 40 ? w - 30 : w / 2, COL_TEXTO, COL_FONDO,
                izq);
    snprintf(der, sizeof(der), "biblioteca.json · guardado %s", a->guardado);
    pan_texto_der(p, w - 2, p->h - 1, COL_TENUE, COL_FONDO, der);
}

/* ------------------------------------------------------------------ */
/* Composicion final                                                   */
/* ------------------------------------------------------------------ */

static void dibujar_contenido(App *a, Pantalla *p, int x, int y, int w, int h)
{
    int wl;
    int wd;

    if (h < 5) {
        return;
    }
    switch (a->seccion) {
    case SEC_INICIO:
        dibujar_inicio(a, p, x, y, w, h);
        break;
    case SEC_LIBROS:
        wl = w * 55 / 100;
        if (wl < 52) {
            wl = 52;
        }
        if (wl > w - 30) {
            wl = w - 30;
        }
        wd = w - wl - 2;
        dibujar_lista_libros(a, p, x, y, wl, h);
        dibujar_detalle_libro(a, p, x + wl + 2, y, wd, h);
        break;
    case SEC_ESTUDIANTES:
        wl = w * 55 / 100;
        if (wl < 52) {
            wl = 52;
        }
        if (wl > w - 30) {
            wl = w - 30;
        }
        wd = w - wl - 2;
        dibujar_lista_estudiantes(a, p, x, y, wl, h);
        dibujar_detalle_estudiante(a, p, x + wl + 2, y, wd, h);
        break;
    case SEC_EMPLEADOS:
        wl = w * 55 / 100;
        if (wl < 52) {
            wl = 52;
        }
        if (wl > w - 30) {
            wl = w - 30;
        }
        wd = w - wl - 2;
        dibujar_lista_empleados(a, p, x, y, wl, h);
        dibujar_detalle_empleado(a, p, x + wl + 2, y, wd, h);
        break;
    case SEC_PRESTAMOS:
        wl = w * 55 / 100;
        if (wl < 52) {
            wl = 52;
        }
        if (wl > w - 30) {
            wl = w - 30;
        }
        wd = w - wl - 2;
        dibujar_lista_prestamos(a, p, x, y, wl, h);
        dibujar_detalle_prestamo(a, p, x + wl + 2, y, wd, h);
        break;
    case SEC_REPORTES:
        dibujar_reportes(a, p, x, y, w, h);
        break;
    case SEC_AYUDA:
    default:
        dibujar_ayuda(a, p, x, y, w, h);
        break;
    }
}

static void dibujar_contenido_compacto(App *a, Pantalla *p, int x, int y,
                                       int w, int h)
{
    if (h < 5) {
        return;
    }
    switch (a->seccion) {
    case SEC_INICIO:
        dibujar_inicio_compacto(a, p, x, y, w, h);
        break;
    case SEC_LIBROS:
        dibujar_lista_libros(a, p, x, y, w, h);
        break;
    case SEC_ESTUDIANTES:
        dibujar_lista_estudiantes(a, p, x, y, w, h);
        break;
    case SEC_EMPLEADOS:
        dibujar_lista_empleados(a, p, x, y, w, h);
        break;
    case SEC_PRESTAMOS:
        dibujar_lista_prestamos(a, p, x, y, w, h);
        break;
    case SEC_REPORTES:
        dibujar_reportes(a, p, x, y, w, h);
        break;
    case SEC_AYUDA:
    default:
        dibujar_ayuda(a, p, x, y, w, h);
        break;
    }
}

void app_render(App *a, Pantalla *p)
{
    int x;
    int y;
    int w;
    int h;
    int compacto;

    if (a == NULL || p == NULL || p->c == NULL || p->w <= 0 || p->h <= 0) {
        return;
    }
    pan_limpiar(p, COL_FONDO);
    a->n_zonas = 0;
    app_ajustar(a);
    compacto = p->w < 100 || p->h < 26;

    if (compacto) {
        dibujar_cabecera_compacta(a, p);
    } else {
        dibujar_barra_app(a, p);
    }

    x = 2;
    y = compacto ? 3 : 4; /* barra propia mas alta en modo normal */
    w = p->w - 4;
    h = p->h - y - 3;
    if (w > 0 && h > 0) {
        if (compacto) {
            dibujar_contenido_compacto(a, p, x, y, w, h);
        } else {
            dibujar_contenido(a, p, x, y, w, h);
        }
    }
    if (a->modal != MODAL_NINGUNO) {
        /* Con un modal abierto, solo sus botones son clicables. */
        a->n_zonas = 0;
        app_vista_modal(a, p);
    }
    app_vista_pie(a, p);
}




