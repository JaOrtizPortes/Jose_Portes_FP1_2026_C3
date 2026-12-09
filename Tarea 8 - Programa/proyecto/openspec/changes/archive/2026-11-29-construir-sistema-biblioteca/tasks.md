# Tasks

## 1. Andamiaje del proyecto

- [x] 1.1 Crear `CMakeLists.txt` con objetivos `biblioteca`, `biblioteca_tests` y `ctest`
- [x] 1.2 Crear `Makefile` con `make`, `make test`, `make clean` y `make run`
- [x] 1.3 Crear la estructura de carpetas `src/{util,core,persist,tui}`, `tests`, `docs`, `data/biblioteca`
- [x] 1.4 Escribir `README.md` con compilación, ejecución, teclas y estructura

## 2. Utilidades y memoria dinámica

- [x] 2.1 Implementar `util/mem` con contadores de asignaciones vivas y bytes
- [x] 2.2 Implementar `util/str` (duplicado, recorte, comparación sin mayúsculas, subcadena, formato)
- [x] 2.3 Implementar `util/vec` (vector dinámico de punteros con crecimiento geométrico)
- [x] 2.4 Implementar `util/fecha` (validación, día juliano, suma, diferencia, hoy, nombre del día)
- [x] 2.5 Pruebas unitarias de fechas: bisiesto, fin de mes, cambio de año, fechas inválidas

## 3. Modelo y reglas de dominio

- [x] 3.1 Definir `core/modelo.h` con `Libro`, `Estudiante`, `Empleado`, `Prestamo` y `Config`
- [x] 3.2 Implementar constructores, copias y liberación de cada entidad
- [x] 3.3 Implementar `core/validacion` (texto, correo, teléfono, año, semestre, ISBN, matrícula)
- [x] 3.4 Implementar `core/biblioteca` con altas, ediciones y bajas de las tres entidades
- [x] 3.5 Implementar reglas de préstamo: disponibilidad, límite, duplicidad, fecha futura
- [x] 3.6 Implementar devolución, reposición de stock, vencimiento derivado y cálculo de multa
- [x] 3.7 Implementar búsquedas y estadísticas para reportes
- [x] 3.8 Pruebas de reglas: cada escenario de los deltas de libros, estudiantes, empleados y préstamos

## 4. Persistencia JSON

- [x] 4.1 Implementar el árbol `JVal` con constructores y liberación recursiva
- [x] 4.2 Implementar el analizador JSON con mensaje y posición de error
- [x] 4.3 Implementar el escritor JSON con indentación y escape de caracteres
- [x] 4.4 Implementar `persist/almacen` con carga, guardado atómico, respaldo y versión de esquema
- [x] 4.5 Implementar recuperación ante archivo corrupto y descarte de préstamos huérfanos
- [x] 4.6 Crear los datos semilla en `data/biblioteca`
- [x] 4.7 Pruebas de ida y vuelta, archivo ausente, JSON truncado, respaldo y esquema superior

## 5. Interfaz TUI

- [x] 5.1 Implementar `tui/estilo` con la paleta pastel y los modos color/mono
- [x] 5.2 Implementar `tui/pantalla` con búfer de celdas, marcos redondeados y volcado por tramos
- [x] 5.3 Implementar `tui/term` para Windows (`ReadConsoleInputW`) y POSIX (`termios`)
- [x] 5.4 Implementar `tui/widgets`: caja, tabla, chip, botón, modal, aviso y campo de texto
- [x] 5.5 Implementar la cabecera, la barra de estado y la pantalla de inicio con tarjetas
- [x] 5.6 Implementar la pantalla de libros con panel de préstamos del libro
- [x] 5.7 Implementar las pantallas de estudiantes y empleados
- [x] 5.8 Implementar la pantalla de préstamos con alta, devolución e historial
- [x] 5.9 Implementar la pantalla de reportes con cinco sub-pestañas
- [x] 5.10 Implementar formularios, buscador, confirmaciones y ayuda contextual
- [x] 5.11 Implementar el modo compacto y las opciones `--ascii` y `--no-color`
- [x] 5.12 Pruebas de render: contenido y colores de celdas en 120×35, modo compacto y `--ascii`

## 6. Documentación de la asignación

- [x] 6.1 `docs/01-planificacion-interfaz.md` con bocetos, paleta, teclas y plantilla de papel
- [x] 6.2 `docs/02-modelo-datos.md` con entidades, campos, tipos y archivos JSON
- [x] 6.3 `docs/03-estrategia-pruebas.md` con niveles, casos, matriz de trazabilidad y checklist manual
- [x] 6.4 `docs/04-manual-usuario.md` con flujos paso a paso y solución de problemas

## 7. Cierre

- [x] 7.1 Compilar sin advertencias con `-Wall -Wextra -Werror -fanalyzer`
- [x] 7.2 Ejecutar la suite completa y verificar cero fugas de memoria
- [x] 7.3 Prueba de extremo a extremo: alta de libro, préstamo, devolución y persistencia
- [x] 7.4 `openspec validate --strict` sin errores y archivar el cambio
