# gestion-estudiantes Specification

## Purpose

Define el padrón de estudiantes de la biblioteca: identificación única, datos de contacto
validados y control del estado que habilita o bloquea el préstamo.

## Requirements

### Requirement: Registro de estudiantes

El sistema SHALL permitir registrar un estudiante con matrícula, nombres, apellidos, carrera,
semestre, correo, teléfono y estado, asignando un identificador interno único con formato
`EST-0001`.

#### Scenario: Alta exitosa

- **WHEN** el operador completa los datos y confirma el alta
- **THEN** el sistema crea el estudiante en estado activo y lo muestra en la lista

#### Scenario: Semestre fuera de rango

- **WHEN** el operador indica un semestre menor que 1 o mayor que 12
- **THEN** el sistema rechaza el alta y señala el campo semestre

### Requirement: Unicidad de matrícula

El sistema SHALL rechazar el registro o la edición de un estudiante cuya matrícula ya pertenezca a
otro estudiante, comparando sin distinguir mayúsculas.

#### Scenario: Matrícula duplicada

- **WHEN** el operador guarda una matrícula ya existente
- **THEN** el sistema muestra el error "Matrícula ya registrada" y no modifica el padrón

### Requirement: Validación de contacto

El sistema SHALL validar que el correo tenga forma `usuario@dominio` y que el teléfono contenga entre
7 y 15 dígitos, permitiendo guiones y espacios como separadores.

#### Scenario: Correo inválido

- **WHEN** el operador escribe un correo sin arroba o sin dominio
- **THEN** el sistema rechaza el alta y señala el campo correo

#### Scenario: Teléfono inválido

- **WHEN** el operador escribe un teléfono con menos de 7 dígitos
- **THEN** el sistema rechaza el alta y señala el campo teléfono

### Requirement: Estado del estudiante

El sistema SHALL permitir marcar a un estudiante como inactivo, y MUST impedir la inactivación
mientras tenga préstamos activos.

#### Scenario: Inactivación bloqueada

- **WHEN** el operador intenta inactivar un estudiante con préstamos activos
- **THEN** el sistema cancela la operación e informa cuántos préstamos debe devolver primero

#### Scenario: Reactivación

- **WHEN** el operador reactiva un estudiante inactivo
- **THEN** el estudiante vuelve a estar disponible para nuevos préstamos

### Requirement: Baja de estudiantes

El sistema SHALL eliminar un estudiante únicamente cuando no tenga préstamos activos ni historial de
préstamos registrado.

#### Scenario: Baja con historial

- **WHEN** el operador intenta eliminar un estudiante que ya tuvo préstamos
- **THEN** el sistema rechaza la baja y sugiere inactivarlo en su lugar

### Requirement: Búsqueda de estudiantes

El sistema SHALL filtrar el padrón por matrícula, nombres, apellidos o carrera, sin distinguir
mayúsculas ni minúsculas.

#### Scenario: Filtro por apellido

- **WHEN** el operador escribe "peña" en el buscador
- **THEN** la lista muestra solo los estudiantes cuyo apellido contiene ese texto
