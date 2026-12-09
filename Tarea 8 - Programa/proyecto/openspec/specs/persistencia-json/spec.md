# persistencia-json Specification

## Purpose

Define cómo se conservan los datos entre ejecuciones: archivos JSON de texto plano legibles,
guardado atómico que no deja el sistema a medias y recuperación ante archivos corruptos o ausentes.

## Requirements

### Requirement: Archivos JSON de texto plano

El sistema SHALL guardar los datos en archivos JSON codificados en UTF-8 dentro de un directorio de
datos, separados por entidad: `libros.json`, `estudiantes.json`, `empleados.json`,
`prestamos.json` y `config.json`.

#### Scenario: Estructura legible

- **WHEN** el operador abre `libros.json` con un editor de texto
- **THEN** encuentra un objeto con la versión de esquema y la lista de libros indentada y legible

#### Scenario: Caracteres especiales

- **WHEN** un título contiene acentos, eñes o comillas
- **THEN** el archivo se guarda en UTF-8 y el texto se recupera idéntico al cargar

### Requirement: Guardado atómico

El sistema SHALL escribir cada archivo en un temporal y reemplazar el original solo cuando la
escritura haya terminado correctamente, de modo que una interrupción nunca deje un archivo parcial.

#### Scenario: Escritura interrumpida

- **WHEN** el proceso termina durante el guardado
- **THEN** el archivo anterior permanece intacto y legible

#### Scenario: Guardado correcto

- **WHEN** el operador confirma un cambio
- **THEN** el sistema guarda los archivos afectados y actualiza el indicador de última hora de guardado

### Requirement: Respaldo previo

El sistema SHALL conservar una copia del archivo anterior con extensión `.bak` antes de reemplazarlo.

#### Scenario: Respaldo generado

- **WHEN** el sistema sobrescribe `libros.json`
- **THEN** existe `libros.json.bak` con el contenido previo

### Requirement: Carga con archivo ausente

El sistema SHALL iniciar con datos semilla cuando el directorio de datos o alguno de sus archivos no
exista, y MUST crear los archivos en el primer guardado.

#### Scenario: Primer arranque

- **WHEN** el sistema arranca sin archivos de datos
- **THEN** carga el conjunto semilla, avisa que se creó el directorio y permite operar con normalidad

### Requirement: Recuperación ante archivo corrupto

El sistema SHALL detectar JSON inválido o con esquema desconocido y MUST intentar cargar el respaldo
`.bak` antes de continuar, informando al operador qué archivo falló.

#### Scenario: JSON truncado

- **WHEN** `prestamos.json` está truncado y existe `prestamos.json.bak` válido
- **THEN** el sistema carga el respaldo y muestra un aviso con el archivo afectado

#### Scenario: Sin respaldo disponible

- **WHEN** el archivo está corrupto y no hay respaldo válido
- **THEN** el sistema inicia esa entidad vacía y muestra un aviso destacado sin sobrescribir el archivo dañado

### Requirement: Integridad referencial al cargar

El sistema SHALL descartar los préstamos que referencien libros, estudiantes o empleados
inexistentes, y MUST informar cuántos registros descartó.

#### Scenario: Préstamo huérfano

- **WHEN** un préstamo apunta a un libro que no está en el catálogo
- **THEN** el préstamo se descarta, se informa la cantidad y el resto de los datos se carga normalmente

### Requirement: Versión de esquema

El sistema SHALL incluir un campo `esquema` en cada archivo y MUST rechazar versiones superiores a la
soportada sin sobrescribir el archivo.

#### Scenario: Esquema más nuevo

- **WHEN** un archivo declara `esquema: 99`
- **THEN** el sistema se niega a cargarlo, avisa que la versión no es compatible y no lo modifica
