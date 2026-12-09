# Change: Barra de aplicación dibujada y esquinas burbuja

## Why

La ventana quedó sin menú nativo, pero la barra superior dentro de la app queda
poco visible y sus controles no aprovechan el estilo pastel. El usuario pide una
barra de aplicación propia, no la barra predeterminada de Windows, y esquinas
redondeadas en toda la interfaz para una imagen más “bubbly”.

## What changes

- Se dibuja una **barra de aplicación propia** dentro del área de cliente,
  arriba del contenido, con título, chips, pestañas redondeadas y acciones
  rápidas clicables.
- La barra **no** es `HMENU` ni `Archivo · Editar · Ver · Ayuda`. El marco
  nativo de Windows se conserva: minimizar, maximizar/restaurar, cerrar,
  arrastrar y redimensionar siguen siendo reales.
- Toda acción de la barra converge con `app_tecla()`/`app_ir()`; no se duplica
  lógica de negocio. Se añade `ZC_ACCION` para Guardar/Ayuda/Salir/Buscar y
  acciones rápidas.
- Se añade una capa ligera de **decoraciones redondeadas** a `Pantalla`:
  `pan_deco_redonda()`, sin memoria dinámica, con pintura GDI `RoundRect` y
  fallback Unicode para terminal.
- Tarjetas, pestañas, chips, botones, campos, paneles, modales y avisos pasan a
  tener esquinas redondeadas y relleno pastel.
- Se limpian restos `IDM_*`, `WM_COMMAND` y `WM_INITMENUPOPUP` de menú nativo.
- Se actualiza documentación, specs y la carpeta de exposición
  `Video estructura y funcioanmiento/` con el resumen simple y `src/` copiado.

## Scope

### In scope

- `src/tui/app_vista.c`, `widgets.c`, `pantalla.*`, `estilo.*`, `zonas.*`, `app.c`.
- `src/gui/main_win.c`, `src/gui/pintor.c`.
- `src/main.c` para conservar fallback terminal sin redondeo GDI.
- Pruebas headless de zonas `ZC_ACCION` y de decoraciones redondeadas.
- Docs/specs español + `ESTRUCTURA_Y_FUNCIONAMIENTO.c` + copia `src/`.

### Out of scope

- No se cambian reglas de dominio, persistencia JSON, ids, reportes ni teclado.
- No se añade toolkit externo; sigue siendo Win32 + GDI puro C11.
- No se reintroduce menú nativo `Archivo/Editar/Ver/Ayuda`.
- No se reemplaza el marco real de Windows por uno propio en este cambio.

## Impact

- **Preservado**: `app_render`, `app_tecla`, `app_clic`, `core`, `persist`,
  paleta pastel, datos `data/biblioteca`, `.exe` sin consola, `mem_vivas()==0`.
- **Ajustado**: alto reservado para la barra; contenido empieza una fila más
  abajo; mínimo de ventana un poco mayor.
