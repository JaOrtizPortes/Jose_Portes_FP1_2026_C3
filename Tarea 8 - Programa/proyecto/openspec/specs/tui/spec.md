# tui Specification

## Purpose

Define la interfaz de texto de la aplicación: disposición de paneles, paleta pastel, navegación por
teclado, estados de la pantalla y modos de compatibilidad con terminales limitadas.

## Requirements

### Requirement: Tema pastel

La interfaz SHALL usar fondo lavanda claro `#EFE7FA`, paneles `#F8F4FE`, bordes `#CDBBE6`, texto
`#3B2F4C` y acento rojo pastel `#E28C8C`, pintando el fondo de cada celda.

#### Scenario: Fondo uniforme

- **WHEN** se dibuja cualquier pantalla
- **THEN** todas las celdas tienen asignado un color de fondo de la paleta, sin depender del fondo del terminal

### Requirement: Disposición maestro-detalle

La interfaz SHALL mostrar en la zona superior el título con las secciones y tres indicadores
(LIBROS, PRÉSTAMOS, VENCIDOS), dos paneles lado a lado con lista y detalle, botones de acción al pie
de cada panel y una barra de estado inferior.

#### Scenario: Pantalla de libros

- **WHEN** el operador abre la sección Libros
- **THEN** ve el catálogo a la izquierda, los préstamos del libro seleccionado a la derecha y las acciones disponibles abajo

#### Scenario: Terminal demasiado pequeña

- **WHEN** el terminal mide menos de 100 columnas
- **THEN** la interfaz pasa a modo compacto de un solo panel con aviso de tamaño recomendado

### Requirement: Navegación por teclado

La interfaz SHALL permitir operar toda la aplicación solo con teclado: flechas para moverse, Enter
para abrir o confirmar, Tab para cambiar de panel o sección, Esc para volver o cancelar, y teclas
directas para las acciones principales.

#### Scenario: Cambio de sección

- **WHEN** el operador presiona Alt+3
- **THEN** la aplicación muestra la sección Estudiantes manteniendo el foco en la lista

#### Scenario: Cancelar formulario

- **WHEN** el operador presiona Esc dentro de un formulario
- **THEN** el formulario se cierra sin guardar y la pantalla anterior queda intacta

### Requirement: Estados vacíos y de error

La interfaz SHALL mostrar un mensaje explicativo con la acción sugerida cuando una lista no tenga
elementos, y MUST mostrar los errores de validación junto al campo que los origina.

#### Scenario: Lista vacía

- **WHEN** un libro no tiene préstamos registrados
- **THEN** el panel derecho muestra el recuadro punteado con el mensaje "Sin préstamos registrados" y la sugerencia de crear uno

#### Scenario: Error de validación

- **WHEN** el operador envía un formulario con el correo mal formado
- **THEN** el formulario permanece abierto, resalta el campo correo y muestra el motivo del rechazo

### Requirement: Confirmación de acciones destructivas

La interfaz SHALL pedir confirmación explícita antes de eliminar un registro, devolver un préstamo o
salir de la aplicación.

#### Scenario: Eliminar un libro

- **WHEN** el operador presiona la acción Eliminar sobre un libro
- **THEN** aparece un modal con el nombre del libro y las opciones Cancelar y Eliminar

#### Scenario: Salir con el atajo de cierre

- **WHEN** el operador presiona F10 o Ctrl+C
- **THEN** la aplicación pide confirmación y guarda los cambios pendientes antes de cerrar

### Requirement: Avisos de estado

La interfaz SHALL mostrar en la barra inferior el registro enfocado, el archivo de datos y la hora
del último guardado, y MUST informar el resultado de cada operación mediante un aviso temporal.

#### Scenario: Guardado automático

- **WHEN** el operador guarda un cambio
- **THEN** la barra inferior muestra `biblioteca.json · guardado HH:MM`

#### Scenario: Aviso de error

- **WHEN** una operación falla por una regla de negocio
- **THEN** aparece un aviso rojo pastel con el motivo y desaparece al continuar

### Requirement: Modos de compatibilidad

La interfaz SHALL admitir la opción `--ascii` para sustituir los caracteres de dibujo por ASCII y la
opción `--no-color` para desactivar los colores, manteniendo la disposición y la legibilidad.

#### Scenario: Terminal sin soporte UTF-8

- **WHEN** la aplicación se inicia con `--ascii`
- **THEN** los marcos se dibujan con `+`, `-` y `|` y el contenido conserva su alineación

#### Scenario: Modo sin color

- **WHEN** la aplicación se inicia con `--no-color`
- **THEN** no se emiten secuencias de color y la selección se distingue por el marcador `>`

### Requirement: Interacción con ratón

La interfaz SHALL permitir usar ratón en la ventana GUI sin duplicar reglas, convirtiendo clics en
la misma acción que los equivalentes de teclado. Todo lo operable por teclado SHALL tener zona
clicable, y los clics bajo un modal no afectan a la pantalla de fondo.

#### Scenario: Pestaña con ratón

- **WHEN** el usuario hace clic en una pestaña o tarjeta
- **THEN** cambia de sección como con `Alt+n` o `Enter`

#### Scenario: Fila con ratón

- **WHEN** el usuario hace clic en una fila de la lista
- **THEN** se selecciona la fila; un doble clic abre el editor

#### Scenario: Botones y campos con ratón

- **WHEN** el usuario hace clic en `N Nuevo`, `E`, `D`, `P`, `R`, `F`, `Guardar`, `Cancelar`, un campo o `Buscar`
- **THEN** se ejecuta la acción o se pone foco, igual que con teclado

#### Scenario: Modal con ratón

- **WHEN** hay un modal abierto
- **THEN** solo sus botones son clicables; no se hace clic a través del fondo
