# tui Specification

## ADDED Requirements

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
