# gui-windows Specification

## ADDED Requirements

### Requirement: Barra de aplicación dibujada

La aplicación SHALL mostrar una barra de aplicación propia dentro del área de
cliente, arriba del contenido, dibujada con `Pantalla`/GDI en estilo pastel; no
SHALL ser la barra de menú predeterminada de Windows ni `HMENU`. La barra SHALL
incluir título, chips, pestañas redondeadas y acciones rápidas clicables, y el
marco real de Windows SHALL seguir siendo nativo.

#### Scenario: Barra propia visible

- **WHEN** se abre la aplicación
- **THEN** aparece una barra superior propia con título + pestañas + acciones, sin menú `Archivo/Editar/Ver/Ayuda`

#### Scenario: Acción de barra equivalente a teclado

- **WHEN** el usuario hace clic en Guardar / Ayuda / Salir / Buscar / Nuevo / Editar / Borrar / Prestar / Devolver / Filtro
- **THEN** se ejecuta la misma acción que la tecla equivalente (`F5`/`F1`/`F10`/`/`/`n`/`e`/`d`/`p`/`r`/`f`) sin duplicar reglas

#### Scenario: Marco real conservado

- **WHEN** el usuario usa minimizar, maximizar/restaurar o cerrar en la barra de título de Windows
- **THEN** funciona como ventana nativa; cerrar sigue pidiendo confirmación y guardando

### Requirement: Esquinas redondeadas “bubbly”

La interfaz SHALL dibujar esquinas redondeadas reales en Windows GDI para
tarjetas, pestañas, chips, botones, campos, paneles, modales, avisos y filas
seleccionadas, con paleta pastel; la versión terminal SHALL conservar esquinas
Unicode/ASCII.

#### Scenario: Pintura redondeada

- **WHEN** se pinta un fotograma
- **THEN** los fondos/bordes de controles se pintan con `RoundRect` antes del texto, sin tapar glifos

#### Scenario: Fallback terminal

- **WHEN** se usa la app no-Windows o `--ascii`
- **THEN** `pan_render` sigue funcionando con `╭╮╰╯` o `+ - |`, sin depender de GDI

### Requirement: Sin menú nativo y limpieza

La aplicación SHALL no reservar espacio para `HMENU`, no llamar `SetMenu`, no
emitir `WM_COMMAND` de menú y no conservar `IDM_*`/`WM_INITMENUPOPUP` de menú.
La barra propia no SHALL ocultar la interfaz ni desactivar el teclado/mouse.

#### Scenario: Área cliente completa

- **WHEN** se calcula el tamaño de ventana y el área de contenido
- **THEN** no se reserva espacio para `HMENU`; la barra propia cuenta dentro del área cliente y el teclado/mouse siguen funcionando
