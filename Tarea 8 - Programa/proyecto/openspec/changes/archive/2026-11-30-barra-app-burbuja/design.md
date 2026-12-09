# Design

## Barra de aplicación propia

La capa `tui` sigue pintando en `Pantalla`; no se dibuja directamente en Win32.
`dibujar_cabecera()` se convierte en `dibujar_barra_app()`.

Barra normal (no compacta), 3 filas dentro del cliente + separador:

- fila 0: `>_`, nombre y chips de métricas;
- fila 1: pestañas `ZC_TAB`, redondeadas;
- fila 2: acciones rápidas `ZC_ACCION`, redondeadas;
- fila 3: separador suave.

Contenido: `y=4`, `h=p->h-7`, `x=2`, `w=p->w-4`. Mínimo GUI ~100×28.

Modo compacto conserva barra reducida: título, pestañas compactas y mensaje.

## Acciones sin duplicar lógica

`ZC_ACCION` `dato` ids:

```text
ACC_NUEVO      -> app_tecla('n')
ACC_EDITAR     -> app_tecla('e')
ACC_ELIMINAR   -> app_tecla('d')
ACC_PRESTAR    -> app_tecla('p')
ACC_DEVOLVER   -> app_tecla('r')
ACC_FILTRO     -> app_tecla('f')
ACC_BUSCAR     -> a->buscando=1
ACC_GUARDAR    -> app_tecla(T_F5)
ACC_AYUDA      -> app_tecla(T_F1)
ACC_SALIR      -> app_tecla(T_F10)
```

Los botones contextuales se dibujan según sección; nunca aparecen sobre un modal
(el modal limpia zonas como hoy).

## Decoraciones redondeadas

`Pantalla` gana array fijo `Deco decos[DECOS_MAX]; int n_decos;`, reset junto a
`n_zonas` en `pan_limpiar`/`pan_init`. `pan_deco_redonda(x,y,w,h,fondo,borde,radio)`
no reserva memoria y recorta a límites.

`estilo_redondo(1)` en GUI Windows; `estilo_redondo(0)` en terminal.

Pintor GDI en 3 pasadas para no tapar esquinas redondas con cuadrados:

1. fondo de celdas;
2. `RoundRect` por decoración (relleno + borde pastel), limpiando rectángulo con
   color de página antes;
3. texto UTF-8→UTF-16 con `ExtTextOutW`.

Fallback ANSI ignora `decos`; `pan_marco` conserva `╭╮╰╯`/`+ - |` según
`--ascii`; en modo GDI no emite borde recto que tape el redondeo.

Widgets aplican `pan_deco_redonda` a chip, tab, botón, peligro, campo, panel,
tarjeta, modal, aviso, vacío y fila seleccionada.

## Windows real

No cambia `WM_CLOSE`, `WM_QUERYENDSESSION`, `WM_GETMINMAXINFO`, `WM_SIZE`,
`WM_DPICHANGED`. No `CreateMenu`, no `SetMenu`, no `WM_COMMAND`, no `IDM_*`.
X sigue sintetizando `F10` y guardando. Nativos: minimizar/maximizar/restaurar.
