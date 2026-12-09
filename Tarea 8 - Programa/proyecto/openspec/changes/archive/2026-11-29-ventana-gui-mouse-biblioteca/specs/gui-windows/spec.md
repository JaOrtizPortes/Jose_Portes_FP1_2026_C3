# gui-windows Specification

## Purpose

Define el host de ventana Windows nativa sin consola que presenta la interfaz
pastel y entrega teclado/mouse a la misma aplicación probada sin terminal.

## ADDED Requirements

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

### Requirement: Barra de menú funcional

La aplicación SHALL mostrar una barra de menú nativa con items accionables que
conduzcan a la misma lógica que sus equivalentes de teclado.

#### Scenario: Entrar a un menú con el mouse

- **WHEN** el usuario hace clic en Archivo / Editar / Ver / Ayuda y elige un item
- **THEN** se ejecuta la acción (nuevo, editar, eliminar, buscar, guardar, salir, sección, ayuda) sin salir de la app

#### Scenario: Sección activa

- **WHEN** se abre el menú Ver
- **THEN** la sección actual aparece marcada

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
