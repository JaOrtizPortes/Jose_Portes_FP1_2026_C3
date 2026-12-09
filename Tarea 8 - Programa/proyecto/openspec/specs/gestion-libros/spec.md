# gestion-libros Specification

## Purpose

Define el catálogo de libros de la biblioteca: qué datos se registran, cómo se controla la
disponibilidad de ejemplares y qué condiciones protegen la integridad del inventario.

## Requirements

### Requirement: Registro de libros

El sistema SHALL permitir registrar un libro con título, autor, ISBN, editorial, año, categoría,
ubicación y cantidad total de ejemplares, asignando un identificador interno único con formato
`LIB-0001`.

#### Scenario: Alta exitosa

- **WHEN** el operador completa los campos obligatorios y confirma el alta
- **THEN** el sistema crea el libro con ejemplares disponibles iguales al total y lo muestra en la lista

#### Scenario: Campos obligatorios vacíos

- **WHEN** el operador intenta guardar sin título o sin autor
- **THEN** el sistema rechaza el alta, marca los campos faltantes y conserva lo ya escrito

### Requirement: Unicidad de ISBN

El sistema SHALL rechazar el registro o la edición de un libro cuyo ISBN coincida con el de otro
libro, comparando sin distinguir guiones, espacios ni mayúsculas.

#### Scenario: ISBN duplicado

- **WHEN** el operador guarda un ISBN que ya pertenece a otro libro
- **THEN** el sistema muestra el error "ISBN ya registrado" y no modifica el catálogo

#### Scenario: Mismo libro editado

- **WHEN** el operador edita un libro sin cambiar su propio ISBN
- **THEN** el sistema acepta el cambio sin reportar duplicidad

### Requirement: Control de ejemplares

El sistema SHALL mantener por libro la cantidad total de ejemplares y la cantidad disponible, y MUST
impedir que el total quede por debajo de los ejemplares actualmente prestados.

#### Scenario: Reducción por debajo de lo prestado

- **WHEN** el operador reduce el total a un número menor que los ejemplares prestados
- **THEN** el sistema rechaza el cambio e indica cuántos ejemplares están prestados

#### Scenario: Ajuste válido

- **WHEN** el operador aumenta el total de ejemplares de un libro
- **THEN** los ejemplares disponibles aumentan en la misma cantidad

### Requirement: Baja de libros

El sistema SHALL eliminar un libro del catálogo únicamente cuando no tenga préstamos activos.

#### Scenario: Baja bloqueada

- **WHEN** el operador intenta eliminar un libro con al menos un préstamo activo
- **THEN** el sistema cancela la operación e informa la cantidad de préstamos activos

#### Scenario: Baja permitida

- **WHEN** el libro no tiene préstamos activos y el operador confirma la eliminación
- **THEN** el libro desaparece del catálogo y deja de aparecer en las búsquedas

### Requirement: Búsqueda de libros

El sistema SHALL filtrar el catálogo por texto libre sobre título, autor, ISBN y categoría, sin
distinguir mayúsculas ni minúsculas.

#### Scenario: Filtro por autor

- **WHEN** el operador escribe "borges" en el buscador
- **THEN** la lista muestra solo los libros cuyo autor contiene ese texto

#### Scenario: Filtro sin resultados

- **WHEN** el texto buscado no coincide con ningún libro
- **THEN** la lista muestra el estado vacío con la indicación de limpiar el filtro
