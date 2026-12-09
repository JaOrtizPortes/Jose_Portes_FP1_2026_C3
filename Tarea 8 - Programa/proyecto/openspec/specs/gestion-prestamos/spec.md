# gestion-prestamos Specification

## Purpose

Define el ciclo completo del préstamo de un ejemplar: autorización, fecha límite, devolución,
detección de vencimiento y multa por retraso, junto con el historial consultable.

## Requirements

### Requirement: Registro de préstamos

El sistema SHALL registrar un préstamo indicando libro, estudiante y empleado responsable, generando
un identificador único con formato `PRE-0001` y guardando la fecha de préstamo y la fecha límite.

#### Scenario: Préstamo exitoso

- **WHEN** el operador elige un libro con ejemplares disponibles y un estudiante activo
- **THEN** el sistema crea el préstamo activo y reduce en uno los ejemplares disponibles del libro

#### Scenario: Sin ejemplares disponibles

- **WHEN** el operador intenta prestar un libro con cero ejemplares disponibles
- **THEN** el sistema rechaza la operación e indica que no hay ejemplares disponibles

#### Scenario: Estudiante inactivo

- **WHEN** el operador intenta prestar a un estudiante inactivo
- **THEN** el sistema rechaza la operación e indica que el estudiante no está activo

### Requirement: Fecha límite de devolución

El sistema SHALL calcular la fecha límite como la fecha de préstamo más la cantidad de días
configurada, con 7 días por defecto, y MUST rechazar fechas de préstamo futuras.

#### Scenario: Cálculo con configuración por defecto

- **WHEN** se registra un préstamo el 2026-11-29 con 7 días configurados
- **THEN** la fecha límite del préstamo es 2026-11-29 más 7 días

#### Scenario: Fecha futura rechazada

- **WHEN** el operador intenta registrar un préstamo con fecha posterior a hoy
- **THEN** el sistema rechaza la operación y señala la fecha

### Requirement: Límite de préstamos simultáneos

El sistema SHALL impedir que un estudiante supere la cantidad máxima de préstamos activos
configurada, con 3 por defecto.

#### Scenario: Límite alcanzado

- **WHEN** el estudiante ya tiene 3 préstamos activos e intenta uno nuevo
- **THEN** el sistema rechaza la operación e indica el límite alcanzado

### Requirement: No duplicidad de préstamo

El sistema SHALL impedir que un mismo estudiante tenga dos préstamos activos del mismo libro.

#### Scenario: Préstamo repetido

- **WHEN** el estudiante ya tiene activo el mismo libro
- **THEN** el sistema rechaza la operación e indica que ya posee ese libro

### Requirement: Devolución de préstamos

El sistema SHALL registrar la devolución con su fecha, marcar el préstamo como devuelto, reponer el
ejemplar y MUST rechazar fechas anteriores a la fecha de préstamo.

#### Scenario: Devolución exitosa

- **WHEN** el operador devuelve un préstamo activo con la fecha de hoy
- **THEN** el préstamo queda como devuelto y los ejemplares disponibles aumentan en uno

#### Scenario: Devolución duplicada

- **WHEN** el operador intenta devolver un préstamo ya devuelto
- **THEN** el sistema rechaza la operación e indica que ya fue devuelto

#### Scenario: Fecha anterior al préstamo

- **WHEN** la fecha de devolución es anterior a la fecha de préstamo
- **THEN** el sistema rechaza la operación y señala la fecha

### Requirement: Vencimiento derivado

El sistema SHALL considerar vencido un préstamo cuando siga activo y la fecha actual sea posterior a
su fecha límite, sin almacenar ese estado en el archivo de datos.

#### Scenario: Préstamo vencido

- **WHEN** un préstamo activo tiene fecha límite 2026-11-20 y hoy es 2026-11-29
- **THEN** el sistema lo muestra como vencido con 9 días de retraso

#### Scenario: Préstamo en plazo

- **WHEN** un préstamo activo tiene fecha límite igual a hoy
- **THEN** el sistema lo muestra como activo y no genera multa

### Requirement: Multa por retraso

El sistema SHALL calcular la multa de un préstamo como los días de retraso multiplicados por la
tarifa diaria configurada, mostrando el monto con la moneda configurada.

#### Scenario: Multa calculada al devolver

- **WHEN** se devuelve un préstamo con 9 días de retraso y tarifa de 25.00
- **THEN** el sistema registra una multa de 225.00 y la muestra en el resumen de la devolución

#### Scenario: Devolución sin retraso

- **WHEN** se devuelve un préstamo dentro del plazo
- **THEN** la multa registrada es cero

### Requirement: Historial de préstamos

El sistema SHALL conservar todos los préstamos, activos y devueltos, y permitir filtrarlos por
estado, estudiante y libro.

#### Scenario: Consulta de historial de un libro

- **WHEN** el operador selecciona un libro en el catálogo
- **THEN** el panel de detalle lista sus préstamos activos y devueltos con fechas y estado
