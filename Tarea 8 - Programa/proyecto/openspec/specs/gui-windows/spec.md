# gui-windows Specification

## Purpose

Define el host de ventana Windows nativa sin consola que presenta la interfaz
pastel y entrega teclado/mouse a la misma aplicación probada sin terminal.

## Requirements

### Requirement: Ejecutable propio sin consola

La aplicación SHALL compilarse como un único `.exe` de subsistema Windows que
no abra ni dependa de CMD/PowerShell, sin dependencias externas, manteniendo
`data/biblioteca` al lado del ejecutable para la persistencia JSON.

#### Scenario: Doble clic desde el Explorador

- **WHEN** el usuario abre `biblioteca.exe` desde el Explorador
- **THEN** aparece una ventana pastel propia y no aparece ninguna ventana de consola

#### Scenario: Un solo artefacto

- **WHEN** se copia `biblioteca.exe` con la carpeta `data/`
- **THEN** la app funciona sin instalar nada ni librerías adicionales

### Requirement: Ventana Win32 propia con GDI

La aplicación SHALL usar `WinMain`, registrar una clase de ventana y pintar el
búfer `Pantalla` con GDI, conservando la paleta pastel y el dibujo existente,
con doble buffer para evitar parpadeo y sin depender del fondo del sistema.

#### Scenario: Pintura desde Pantalla

- **WHEN** la app re-dibuja un fotograma
- **THEN** se pintan `Celda.ch/fg/bg/attr` usando `estilo_rgb` en un DC offscreen y `BitBlt`

#### Scenario: Redimensionado

- **WHEN** el usuario cambia el tamaño o maximiza/restaura la ventana
- **THEN** el búfer `Pantalla` se recalcula en celdas, se re-renderiza y se re-pinta sin perder estado

### Requirement: Controles de ventana reales

La ventana SHALL usar los controles nativos de Windows y no dibujar controles
decorativos, y el cierre SHALL pedir la confirmación ya existente y guardar
antes de salir.

#### Scenario: Minimizar, maximizar, restaurar, cerrar

- **WHEN** el usuario usa la barrita, el cuadrado o la X de la barra de título
- **THEN** la ventana minimiza, maximiza/restaura o pide confirmación para cerrar

#### Scenario: Cerrar con X

- **WHEN** el usuario pulsa X
- **THEN** aparece el modal de salida; Cancelar vuelve; Salir guarda los cinco JSON y cierra; la opción segura es Cancelar

### Requirement: Sin barra de menú superior

La aplicación SHALL mostrar toda la interfaz sin barra de menú superior
`Archivo · Editar · Ver · Ayuda`, usando pestañas, tarjetas, zonas clicables y
teclado; MUST NOT reservar espacio para un `HMENU` nativo.

#### Scenario: Ventana completa sin menú

- **WHEN** se abre la aplicación
- **THEN** no aparece barra de menú superior `Archivo/Editar/Ver/Ayuda`; toda la ventana es interfaz

#### Scenario: Navegación sin menú

- **WHEN** el usuario usa ratón o teclado
- **THEN** cambia de sección con pestañas/tarjetas o `Alt+n` sin depender de un menú

### Requirement: Ratón equivalente a teclado

La aplicación SHALL aceptar ratón en todo lo operable por teclado sin duplicar
reglas: las zonas clicables reutilizan `app_tecla`/`app_ir`/acciones existentes.

#### Scenario: Pestaña con ratón

- **WHEN** el usuario hace clic en una pestaña
- **THEN** se cambia de sección como con `Alt+n`

### Requirement: Opciones de línea de comandos

En la ventana GUI SHALL conservarse `--data`, `--ascii`, `--no-color` y
`--help`, con `--help` mostrado sin consola.

#### Scenario: Sin consola con opciones

- **WHEN** se lanza `biblioteca.exe --ascii --no-color --data DIR`
- **THEN** funciona sin abrir consola con esos modos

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
