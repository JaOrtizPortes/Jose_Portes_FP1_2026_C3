/*
 * zonas.h - Zonas clicables de la interfaz.
 *
 * Durante el dibujo se registran rectangulos en celdas. Con la ultima lista
 * se puede saber sobre que elemento esta un clic de raton. No reserva memoria:
 * las zonas viven en un array fijo dentro de App.
 */
#ifndef TUI_ZONAS_H
#define TUI_ZONAS_H

#define ZONAS_MAX 256

typedef enum {
    ZC_TAB = 0,     /* pestana de seccion; dato = Seccion */
    ZC_TARJETA,     /* tarjeta del Inicio; dato = indice 0..5 */
    ZC_FILA,        /* fila de lista; dato = indice en la lista filtrada */
    ZC_BOTON,       /* boton de accion; dato = tecla equivalente (ej. 'n') */
    ZC_CAMPO,       /* campo de formulario; dato = indice de campo */
    ZC_FORM_OK,     /* guardar formulario */
    ZC_FORM_CANCEL, /* cancelar formulario */
    ZC_MODAL_CANCEL,/* cancelar modal */
    ZC_MODAL_OK,    /* confirmar modal */
    ZC_BUSCAR,      /* activar busqueda */
    ZC_REP_TAB,     /* pestana de reporte; dato = 0..4 */
    ZC_ACCION       /* boton de barra/accion rapida; dato = ACC_* */
} TipoZona;

/* Acciones rapidas de la barra propia; convergen con teclado. */
typedef enum {
    ACC_NUEVO = 0,
    ACC_EDITAR,
    ACC_ELIMINAR,
    ACC_PRESTAR,
    ACC_DEVOLVER,
    ACC_FILTRO,
    ACC_BUSCAR,
    ACC_GUARDAR,
    ACC_AYUDA,
    ACC_SALIR
} AccionZona;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int tipo; /* TipoZona */
    int dato;
} Zona;

/* 1 si (x,y) cae dentro del rectangulo (coordenadas en celdas). */
int zona_contiene(const Zona *z, int x, int y);

#endif
