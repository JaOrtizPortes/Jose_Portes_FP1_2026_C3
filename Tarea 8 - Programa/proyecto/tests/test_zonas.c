/*
 * test_zonas.c - Pruebas de raton sin abrir ventana.
 *
 * Verifica que las zonas clicables registradas durante app_render se puedan
 * usar con app_clic, que no se haga clic a traves de modales y que no queden
 * asignaciones vivas. Tambien prueba el mapeo compartido de teclas.
 */
#include "runner.h"

#include <stdlib.h>
#include <time.h>

#include "tui/app.h"
#include "tui/app_interno.h"
#include "tui/pantalla.h"
#include "tui/teclas.h"
#include "tui/term.h"
#include "tui/zonas.h"
#include "util/mem.h"

/* Busca una zona por tipo/dato; escribe su esquina superior izquierda. */
static int buscar_zona(const App *a, int tipo, int dato, int *x, int *y)
{
    int i;

    if (a == NULL) {
        return 0;
    }
    for (i = 0; i < a->n_zonas; i++) {
        if (a->zonas[i].tipo == tipo && a->zonas[i].dato == dato) {
            if (x != NULL) *x = a->zonas[i].x;
            if (y != NULL) *y = a->zonas[i].y;
            return 1;
        }
    }
    return 0;
}

static int hay_zona_tipo(const App *a, int tipo)
{
    int i;

    if (a == NULL) return 0;
    for (i = 0; i < a->n_zonas; i++) {
        if (a->zonas[i].tipo == tipo) return 1;
    }
    return 0;
}

static void check_zonas_en_pantalla(const App *a, const Pantalla *p, const char *etiqueta)
{
    int i;

    (void)etiqueta;
    for (i = 0; i < a->n_zonas; i++) {
        const Zona *z = &a->zonas[i];
        CHECK(z->x >= 0);
        CHECK(z->y >= 0);
        CHECK(z->x + z->w <= p->w);
        CHECK(z->y + z->h <= p->h);
    }
}

static void test_zona_contiene(void)
{
    Zona z;

    SUITE("zonas: contencion de punto");
    z.x = 2; z.y = 3; z.w = 4; z.h = 2; z.tipo = ZC_TAB; z.dato = 0;
    CHECK(zona_contiene(&z, 2, 3));
    CHECK(zona_contiene(&z, 5, 4));
    CHECK(!zona_contiene(&z, 6, 3));
    CHECK(!zona_contiene(&z, 2, 5));
    CHECK(!zona_contiene(&z, 1, 3));
    CHECK(!zona_contiene(NULL, 2, 3));
    z.w = 0; CHECK(!zona_contiene(&z, 2, 3));
}

static void test_deco_redonda(void)
{
    Pantalla p;

    SUITE("pantalla: decoraciones redondeadas");
    pan_init(&p, 10, 10);
    CHECK_EQ(p.n_decos, 0);
    pan_deco_redonda(&p, 1, 1, 4, 3, COL_PANEL, COL_BORDE, 0);
    CHECK_EQ(p.n_decos, 1);
    CHECK(p.decos[0].x == 1 && p.decos[0].y == 1);
    CHECK(p.decos[0].w == 4 && p.decos[0].h == 3);
    CHECK(p.decos[0].fondo == COL_PANEL && p.decos[0].borde == COL_BORDE);
    /* recorta a limites sin malloc */
    pan_deco_redonda(&p, -2, -2, 6, 6, COL_SEL, COL_ACENTO, 4);
    CHECK(p.n_decos == 2);
    CHECK(p.decos[1].x == 0 && p.decos[1].y == 0);
    CHECK(p.decos[1].w == 4 && p.decos[1].h == 4);
    /* fuera de pantalla no anade */
    pan_deco_redonda(&p, 100, 100, 5, 5, COL_PANEL, COL_BORDE, 0);
    CHECK_EQ(p.n_decos, 2);
    /* sin tamano no anade */
    pan_deco_redonda(&p, 1, 1, 0, 4, COL_PANEL, COL_BORDE, 0);
    CHECK_EQ(p.n_decos, 2);
    pan_limpiar(&p, COL_FONDO);
    CHECK_EQ(p.n_decos, 0);
    pan_free(&p);
    CHECK_EQ(mem_vivas(), 0);
}

static void test_teclas(void)
{
    Tecla t;

    SUITE("teclas: mapeo compartido");

    CHECK(teclas_desde_vk(TVK_UP, 0, 0, &t) && t.codigo == T_UP);
    CHECK(teclas_desde_vk(TVK_DOWN, 0, 0, &t) && t.codigo == T_DOWN);
    CHECK(teclas_desde_vk(TVK_LEFT, 0, 0, &t) && t.codigo == T_LEFT);
    CHECK(teclas_desde_vk(TVK_RIGHT, 0, 0, &t) && t.codigo == T_RIGHT);
    CHECK(teclas_desde_vk(TVK_HOME, 0, 0, &t) && t.codigo == T_HOME);
    CHECK(teclas_desde_vk(TVK_END, 0, 0, &t) && t.codigo == T_END);
    CHECK(teclas_desde_vk(TVK_PGUP, 0, 0, &t) && t.codigo == T_PGUP);
    CHECK(teclas_desde_vk(TVK_PGDN, 0, 0, &t) && t.codigo == T_PGDN);
    CHECK(teclas_desde_vk(TVK_DELETE, 0, 0, &t) && t.codigo == T_DEL);
    CHECK(teclas_desde_vk(TVK_TAB, 0, 0, &t) && t.codigo == T_TAB);
    CHECK(teclas_desde_vk(TVK_TAB, TECLA_SHIFT_PRESSED, 0, &t) && t.codigo == T_BTAB);
    CHECK(teclas_desde_vk(TVK_RETURN, 0, 13, &t) && t.codigo == T_ENTER);
    CHECK(teclas_desde_vk(TVK_ESCAPE, 0, 27, &t) && t.codigo == T_ESC);
    CHECK(teclas_desde_vk(TVK_BACK, 0, 8, &t) && t.codigo == T_BACKSPACE);
    CHECK(teclas_desde_vk(TVK_F1, 0, 0, &t) && t.codigo == T_F1);
    CHECK(teclas_desde_vk(TVK_F1 + 9, 0, 0, &t) && t.codigo == T_F10);
    CHECK(teclas_desde_vk('1', TECLA_LEFT_ALT_PRESSED, 0, &t) && t.codigo == T_ALT(1));
    CHECK(teclas_desde_vk('7', TECLA_RIGHT_ALT_PRESSED, 0, &t) && t.codigo == T_ALT(7));
    CHECK(teclas_desde_vk(TVK_C, TECLA_LEFT_CTRL_PRESSED, 0, &t) && t.codigo == T_CTRL_C);
    CHECK(teclas_desde_vk(0, 0, 3, &t) && t.codigo == T_CTRL_C);
    CHECK(!teclas_desde_vk(0, 0, 0, &t));
    /* caracter Unicode -> UTF-8 */
    CHECK(teclas_desde_vk('a', 0, 'a', &t) && t.codigo == T_CHAR);
    CHECK_STR(t.texto, "a");
    CHECK(teclas_desde_vk(0xE9, 0, 0xE9, &t) && t.codigo == T_CHAR);
    CHECK((unsigned char)t.texto[0] == 0xC3 && (unsigned char)t.texto[1] == 0xA9);
    CHECK_STR(t.texto + 2, "");
}

static void test_clic_raton(void)
{
    Pantalla p;
    App *a;
    char dir[600];
    const char *tmp = getenv("TEMP");
    int x = 0;
    int y = 0;

    SUITE("zonas: clic de raton converge con teclado");

    if (tmp == NULL) tmp = ".";
    snprintf(dir, sizeof(dir), "%s/bib_zonas_%ld", tmp, (long)time(NULL));
    pan_init(&p, 120, 35);
    a = app_nueva(dir);

    /* pestana de seccion */
    app_ir(a, SEC_INICIO);
    app_render(a, &p);
    CHECK(a->n_zonas > 0);
    CHECK(buscar_zona(a, ZC_TAB, SEC_LIBROS, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->seccion == SEC_LIBROS);

    /* tarjeta del inicio */
    app_ir(a, SEC_INICIO);
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_TARJETA, 4, &x, &y)); /* Reportes */
    app_clic(a, x, y, 0);
    CHECK(a->seccion == SEC_REPORTES);

    /* pestana de reporte */
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_REP_TAB, 3, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->rep_tab == 3);

    /* fila de lista: clic simple selecciona, doble abre editor */
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);
    if (buscar_zona(a, ZC_FILA, 1, &x, &y)) {
        app_clic(a, x, y, 0);
        CHECK(a->sel[SEC_LIBROS] == 1);
        app_clic(a, x, y, 1);
        CHECK(a->modal == MODAL_FORM);
        CHECK(a->form.tipo == FORM_LIBRO);
    } else {
        CHECK(0); /* la semilla debe tener al menos 2 libros */
    }

    /* boton N nuevo en lista */
    a->modal = MODAL_NINGUNO;
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_BOTON, 'n', &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->modal == MODAL_FORM);
    CHECK(a->form.tipo == FORM_LIBRO);

    /* campo de formulario */
    app_render(a, &p);
    if (buscar_zona(a, ZC_CAMPO, 1, &x, &y)) {
        app_clic(a, x, y, 0);
        CHECK(a->form.foco == 1);
    } else {
        CHECK(0);
    }

    /* cancelar formulario */
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_FORM_CANCEL, 0, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->modal == MODAL_NINGUNO);

    /* guardar formulario: con datos invalidos no cierra y marca error */
    a->modal = MODAL_FORM;
    a->form.activo = 1;
    a->form.tipo = FORM_LIBRO;
    a->form.es_nuevo = 1;
    a->form.n = 1;
    a->form.foco = 0;
    a->form.campos[0].valor[0] = '\0';
    snprintf(a->form.campos[0].etiqueta, sizeof(a->form.campos[0].etiqueta), "Titulo");
    a->form.campos[0].max = 180;
    a->form.campo_error = -1;
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_FORM_OK, 0, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->modal == MODAL_FORM); /* no guarda vacio */
    CHECK(a->form.campo_error >= 0);

    /* buscador */
    a->modal = MODAL_NINGUNO;
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_BUSCAR, 0, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->buscando == 1);

    /* barra de aplicacion propia: ZC_ACCION converge con teclado */
    a->modal = MODAL_NINGUNO;
    a->buscando = 0;
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);
    CHECK(hay_zona_tipo(a, ZC_ACCION));
    CHECK(buscar_zona(a, ZC_ACCION, ACC_BUSCAR, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->buscando == 1);
    app_render(a, &p);
    CHECK(buscar_zona(a, ZC_ACCION, ACC_AYUDA, &x, &y));
    app_clic(a, x, y, 0);
    CHECK(a->seccion == SEC_AYUDA);
    a->buscando = 0;

    /* clic fuera de zonas no cambia estado */
    {
        Seccion antes = a->seccion;
        int sel_antes = a->sel[a->seccion];
        app_clic(a, -10, -10, 0);
        app_clic(a, 10000, 10000, 0);
        CHECK(a->seccion == antes);
        CHECK(a->sel[a->seccion] == sel_antes);
    }

    /* modal limpia zonas de fondo; solo botones del modal */
    a->buscando = 0;
    app_ir(a, SEC_LIBROS);
    {
        Tecla t;
        tecla_limpiar(&t);
        t.codigo = T_F10;
        app_tecla(a, t); /* MODAL_SALIR */
    }
    app_render(a, &p);
    CHECK(a->modal == MODAL_SALIR);
    CHECK(!hay_zona_tipo(a, ZC_TAB));
    CHECK(!hay_zona_tipo(a, ZC_FILA));
    CHECK(hay_zona_tipo(a, ZC_MODAL_CANCEL));
    CHECK(hay_zona_tipo(a, ZC_MODAL_OK));

    /* cancelar modal */
    if (buscar_zona(a, ZC_MODAL_CANCEL, 0, &x, &y)) {
        app_clic(a, x, y, 0);
        CHECK(a->modal == MODAL_NINGUNO);
    } else CHECK(0);

    /* confirmar salida */
    {
        Tecla t;
        tecla_limpiar(&t);
        t.codigo = T_F10;
        app_tecla(a, t);
    }
    app_render(a, &p);
    if (buscar_zona(a, ZC_MODAL_OK, 1, &x, &y)) {
        app_clic(a, x, y, 0);
        CHECK(app_salir(a));
    } else CHECK(0);

    app_free(a);
    pan_free(&p);
    CHECK_EQ(mem_vivas(), 0);
}

static void test_zonas_dentro_de_pantalla(void)
{
    Pantalla p;
    App *a;
    char dir[600];
    const char *tmp = getenv("TEMP");

    SUITE("zonas: dentro de los limites");

    if (tmp == NULL) tmp = ".";
    snprintf(dir, sizeof(dir), "%s/bib_zonas2_%ld", tmp, (long)time(NULL));

    pan_init(&p, 120, 35);
    a = app_nueva(dir);
    app_render(a, &p);
    check_zonas_en_pantalla(a, &p, "inicio-120x35");
    app_ir(a, SEC_LIBROS);
    app_render(a, &p);
    check_zonas_en_pantalla(a, &p, "libros-120x35");
    pan_free(&p);

    pan_init(&p, 80, 24);
    app_render(a, &p);
    check_zonas_en_pantalla(a, &p, "compacto-80x24");
    app_free(a);
    pan_free(&p);
    CHECK_EQ(mem_vivas(), 0);
}

void test_zonas(void)
{
    test_zona_contiene();
    test_deco_redonda();
    test_teclas();
    test_clic_raton();
    test_zonas_dentro_de_pantalla();
}
