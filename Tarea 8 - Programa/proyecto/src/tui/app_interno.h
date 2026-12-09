/*
 * app_interno.h - Contrato privado entre las partes de la interfaz.
 *
 * app.c contiene el estado, las reglas de interaccion y los formularios;
 * app_vista.c contiene todo el dibujo. Este encabezado comparte la estructura
 * App y los ayudantes que ambos archivos necesitan, sin exponerlos a main.c.
 */

#ifndef TUI_APP_INTERNO_H
#define TUI_APP_INTERNO_H

#include "tui/app.h"
#include "tui/zonas.h"
#include "core/biblioteca.h"

#define APP_RUTA 600
#define APP_AVISO 300
#define APP_BUSQ 80
#define FORM_MAX 10
#define FORM_VALOR 180

/* Ventana emergente activa. Solo puede haber una a la vez. */
typedef enum {
    MODAL_NINGUNO = 0,
    MODAL_SALIR,
    MODAL_ELIMINAR,
    MODAL_DEVOLVER,
    MODAL_FORM
} Modal;

/* Tipo de formulario que se esta editando. */
typedef enum {
    FORM_LIBRO = 0,
    FORM_ESTUDIANTE,
    FORM_EMPLEADO,
    FORM_PRESTAMO
} FormTipo;

typedef enum {
    CAMPO_TEXTO = 0,
    CAMPO_ENTERO
} CampoTipo;

/* Un campo de formulario: etiqueta, valor editable y longitud maxima. */
typedef struct {
    char etiqueta[28];
    char valor[FORM_VALOR];
    int max;
    int tipo;
} CampoForm;

/* Estado completo de un formulario abierto. */
typedef struct {
    int activo;
    FormTipo tipo;
    char id_editar[16];
    CampoForm campos[FORM_MAX];
    int n;
    int foco;
    char error[320];
    int campo_error;
    int es_nuevo;
} Formulario;

/* Estado completo de la aplicacion. */
struct App {
    Biblioteca *bib;
    char dir[APP_RUTA];

    char aviso[APP_AVISO];
    int aviso_error;
    char guardado[8];

    char busqueda[APP_BUSQ];
    int buscando;

    Seccion seccion;
    int foco;
    int sel[SEC_N];
    int scroll[SEC_N];

    int rep_tab;
    int rep_scroll;
    int prest_filtro; /* 0 = activos, 1 = todos, 2 = devueltos */

    Modal modal;
    char modal_titulo[80];
    char modal_msg[320];
    int modal_sel;
    char modal_id[16];

    Formulario form;
    int salir;

    /* Zonas clicables registradas durante el ultimo app_render (raton). */
    Zona zonas[ZONAS_MAX];
    int n_zonas;
};

/* --- Utilidades compartidas --- */

/* Reemplaza un campo de texto reservando una copia nueva. */
void app_poner(char **dst, const char *src);

/* Fija el aviso de la barra inferior. error != 0 lo pinta en rojo. */
void app_aviso(App *a, const char *msg, int error);

/* Guarda los cinco archivos JSON. Devuelve 0 si todo fue bien. */
int app_guardar(App *a);

/* Corrige la seleccion de la seccion actual tras altas, bajas o busquedas. */
void app_ajustar(App *a);

/* Cantidad de elementos visibles en la seccion actual (con filtro). */
int app_total(App *a);

/* Acceso a las listas filtradas que dibuja la vista. */
int app_n_libros(App *a);
Libro *app_libro_i(App *a, int i);
int app_n_estudiantes(App *a);
Estudiante *app_est_i(App *a, int i);
int app_n_empleados(App *a);
Empleado *app_emp_i(App *a, int i);
int app_n_prestamos(App *a);
Prestamo *app_prest_i(App *a, int i);

/* Elemento seleccionado de la seccion actual. */
Libro *app_libro_sel(App *a);
Estudiante *app_est_sel(App *a);
Empleado *app_emp_sel(App *a);
Prestamo *app_prest_sel(App *a);

/* Texto auxiliar para los paneles de detalle. */
const char *app_titulo_libro(App *a, const char *id);
void app_nombre_estudiante(App *a, const char *id, char *buf, size_t n);
void app_nombre_empleado(App *a, const char *id, char *buf, size_t n);

/* Cantidad de filas del reporte activo (para el desplazamiento). */
int app_rep_total(App *a);

/* --- Acciones que abre el teclado --- */
void app_form_libro(App *a, const Libro *l);
void app_form_estudiante(App *a, const Estudiante *e);
void app_form_empleado(App *a, const Empleado *e);
void app_form_prestamo(App *a, const char *libro_id, const char *est_id,
                       const char *emp_id);

/* Registra una zona clicable en celdas para el raton. */
void app_zona_anadir(App *a, int x, int y, int w, int h, int tipo, int dato);

/* --- Dibujo (app_vista.c) --- */
void app_vista(App *a, Pantalla *p);
void app_vista_modal(App *a, Pantalla *p);
void app_vista_pie(App *a, Pantalla *p);

#endif
