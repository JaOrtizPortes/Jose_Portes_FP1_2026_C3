# Proposal

## Why

La biblioteca escolar registra sus préstamos en cuadernos y hojas de cálculo sueltas, lo que provoca
errores de stock, préstamos duplicados y devoluciones vencidas que nadie detecta. Se necesita un
sistema único, de bajo costo y ejecutable en la propia computadora de la biblioteca, que conserve los
datos en texto plano legible y auditable.

## What Changes

- Se incorpora una aplicación de consola con interfaz de texto (TUI) de dos paneles, con tema pastel
  lavanda y acentos rojo pastel, navegable por teclado.
- Se agrega el catálogo de **libros** con control de ejemplares totales y disponibles, búsqueda y
  bloqueo de baja cuando existen préstamos activos.
- Se agrega la gestión de **estudiantes** y **empleados** con identificadores únicos, estado
  activo/inactivo y validación de datos de contacto.
- Se agrega el registro de **préstamos** y **devoluciones** con fecha límite calculada, detección de
  vencimiento, multa por día de retraso y límite de préstamos simultáneos por estudiante.
- Se agrega **persistencia en archivos JSON de texto plano** con escritura atómica, respaldo y
  recuperación ante archivo corrupto.
- Se agregan **reportes** de vencidos, disponibilidad, libros más prestados, préstamos por estudiante
  y multas acumuladas.
- Se agrega una **estrategia de validación en cuatro capas** y una suite de pruebas automatizadas con
  casos unitarios, de integración, de render y de extremo a extremo.
- Se documenta la **planificación de la interfaz** mediante bocetos en rejilla 80 columnas, paleta de
  colores y plantilla para dibujos en papel.

No hay cambios disruptivos: es un sistema nuevo, sin usuarios ni datos previos que migrar.

## Capabilities

### New Capabilities

- `gestion-libros`: alta, edición, baja y consulta del catálogo, con unicidad de ISBN, control de
  ejemplares disponibles y protección de la integridad referencial frente a préstamos activos.
- `gestion-estudiantes`: registro, edición, baja lógica y consulta de estudiantes, con unicidad de
  matrícula, validación de contacto y bloqueo de inactivación con préstamos activos.
- `gestion-empleados`: registro, edición, baja lógica y consulta del personal de biblioteca, con
  unicidad de código y validación de contacto.
- `gestion-prestamos`: préstamo, devolución, cálculo de fecha límite, detección de vencimiento,
  multa por retraso, límite de préstamos simultáneos y reglas de no duplicidad.
- `persistencia-json`: carga, guardado atómico, respaldo y recuperación de los datos en archivos JSON
  de texto plano, con versión de esquema e integridad referencial verificada al cargar.
- `tui`: interfaz de texto con paleta pastel, paneles maestro-detalle, navegación por teclado, estados
  vacío y error, modo compacto y modos sin color o sin caracteres de dibujo.

### Modified Capabilities

Ninguna: el proyecto no tiene especificaciones previas.

## Impact

- Código nuevo en `src/` (utilidades, núcleo de dominio, persistencia, TUI) y `tests/`.
- Nuevos artefactos de documentación en `docs/` (interfaz, modelo de datos, pruebas, manual).
- Nuevos datos semilla en `data/biblioteca/` (`libros.json`, `estudiantes.json`, `empleados.json`,
  `prestamos.json`, `config.json`).
- Nuevos archivos de construcción `CMakeLists.txt` y `Makefile`, más `README.md`.
- Sin dependencias externas: solo C11 y la biblioteca estándar. Compatible con MinGW-w64 en Windows y
  con gcc en Linux.
