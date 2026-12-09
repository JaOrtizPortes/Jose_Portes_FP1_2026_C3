# gestion-empleados Specification

## Purpose

Define el registro del personal de la biblioteca, responsable de autorizar y registrar los
préstamos, con identificación única y datos de contacto validados.

## Requirements

### Requirement: Registro de empleados

El sistema SHALL permitir registrar un empleado con código, nombres, apellidos, cargo, área, correo,
teléfono y estado, asignando un identificador interno único con formato `EMP-0001`.

#### Scenario: Alta exitosa

- **WHEN** el operador completa los datos y confirma el alta
- **THEN** el sistema crea el empleado en estado activo y lo muestra en la lista

#### Scenario: Cargo vacío

- **WHEN** el operador intenta guardar sin cargo
- **THEN** el sistema rechaza el alta y señala el campo cargo

### Requirement: Unicidad de código de empleado

El sistema SHALL rechazar el registro o la edición de un empleado cuyo código ya pertenezca a otro
empleado, comparando sin distinguir mayúsculas.

#### Scenario: Código duplicado

- **WHEN** el operador guarda un código ya existente
- **THEN** el sistema muestra el error "Código ya registrado" y no modifica el registro

### Requirement: Validación de contacto del empleado

El sistema SHALL validar que el correo tenga forma `usuario@dominio` y que el teléfono contenga entre
7 y 15 dígitos.

#### Scenario: Correo inválido

- **WHEN** el operador escribe un correo mal formado
- **THEN** el sistema rechaza el alta y señala el campo correo

### Requirement: Estado del empleado

El sistema SHALL permitir marcar a un empleado como inactivo y MUST impedir su uso como responsable
de nuevos préstamos mientras esté inactivo.

#### Scenario: Empleado inactivo en préstamo

- **WHEN** el operador intenta registrar un préstamo con un empleado inactivo
- **THEN** el sistema rechaza la operación e indica que el empleado no está activo

### Requirement: Baja de empleados

El sistema SHALL eliminar un empleado únicamente cuando no tenga préstamos registrados a su nombre.

#### Scenario: Baja con préstamos

- **WHEN** el operador intenta eliminar un empleado que registró préstamos
- **THEN** el sistema rechaza la baja y sugiere inactivarlo

### Requirement: Búsqueda de empleados

El sistema SHALL filtrar el personal por código, nombres, apellidos, cargo o área, sin distinguir
mayúsculas ni minúsculas.

#### Scenario: Filtro por área

- **WHEN** el operador escribe "circulación" en el buscador
- **THEN** la lista muestra solo los empleados cuya área contiene ese texto
