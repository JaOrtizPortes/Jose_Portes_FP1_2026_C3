# Design

## Context

Proyecto nuevo, sin código previo. La máquina de la biblioteca tiene Windows con MinGW-w64 (gcc 16) y
CMake 4.4; no se garantiza conexión a internet ni permisos de administrador para instalar
dependencias. Los usuarios finales son personal administrativo sin formación técnica: la aplicación
debe abrirse con doble clic, funcionar sin instalador y no requerir base de datos.

Restricciones de la asignación: lenguaje C, memoria dinámica, persistencia en JSON de texto plano,
interfaz TUI, y planificación de la interfaz entregada como bocetos.

## Goals / Non-Goals

**Goals:**

- Cero dependencias externas: solo C11 y biblioteca estándar, compilable con `gcc` y `cmake`.
- Dominio separado de la interfaz para poder probar las reglas sin terminal.
- Persistencia legible a mano y a prueba de interrupciones.
- Interfaz de dos paneles, tema pastel, operable solo con teclado, en 120×35.
- Suite de pruebas ejecutable con `make test` y sin frameworks externos.

**Non-Goals:**

- Multiusuario, concurrencia o acceso por red.
- Base de datos relacional, ORM o migraciones complejas.
- Impresión de reportes a PDF o exportación a otros formatos distintos de JSON/CSV simple.
- Ratón, ventanas reales o gráficos de alta resolución.

## Decisions

### D1. Tres capas con dependencias en un solo sentido

`core` (modelo y reglas) no conoce `persist` ni `tui`; `persist` solo conoce `core`; `tui` conoce
`core` y `persist` a través de una estructura de aplicación. Esto permite probar todo el dominio con
pruebas unitarias sin abrir un terminal.

Alternativa descartada: un único archivo `main.c` monolítico, más rápido de escribir pero imposible
de probar y de mantener.

### D2. Memoria dinámica centralizada en `util/mem`

Todas las reservas pasan por `mem_alloc/mem_realloc/mem_free`, que contabilizan asignaciones vivas y
bytes. El dominio usa vectores dinámicos de punteros (`Vec`) con crecimiento geométrico, y cadenas
`char *` propias de cada entidad, liberadas por su función `_free`.

Beneficio: las pruebas pueden afirmar `mem_vivas() == 0` al final, convirtiendo las fugas en fallos
de prueba. Alternativa descartada: arreglos de tamaño fijo, que incumplen el requisito de memoria
dinámica.

### D3. JSON propio: árbol de valores + analizador recursivo descendente

Se implementa un árbol (`JVal`) con objetos, arreglos, cadenas, números, booleanos y nulo, más un
analizador que informa error y posición, y un escritor con indentación de dos espacios. Evita
dependencias (cJSON, jansson) y demuestra el uso de memoria dinámica anidada.

Alternativa descartada: formato propio tipo INI, que no cumple el requisito de JSON.

### D4. Un archivo por entidad con escritura atómica

`libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `config.json`. Guardar solo lo
que cambió reduce el daño ante un fallo. La escritura va a `<archivo>.tmp`, se fuerza el cierre y
luego se reemplaza el original (`MoveFileExA` en Windows, `rename` en POSIX), conservando antes el
contenido previo en `.bak`.

Alternativa descartada: un único archivo con todo, más simple pero con mayor riesgo de pérdida total
y sin granularidad de respaldo.

### D5. Pantalla como búfer de celdas con color por celda

Cada celda guarda hasta 4 bytes UTF-8, índice de color de primer plano y de fondo. El render recorre
la matriz, agrupa celdas con el mismo par de colores y emite una sola secuencia SGR por tramo. Esto
permite el fondo lavanda uniforme, las filas resaltadas y los marcos redondeados, y además hace la
interfaz verificable: una prueba puede comparar el contenido y el color de cualquier celda.

Alternativa descartada: `printf` directo, imposible de alinear con acentos y sin control de fondo.

### D6. Entrada de teclado abstraída e inyectable

La TUI lee teclas mediante una función que devuelve una `Tecla` (código + carácter). En Windows se usa
`ReadConsoleInputW` (maneja flechas, F1–F12 y redimensionado sin analizar secuencias); en POSIX,
`termios` en modo crudo con análisis de secuencias CSI. En pruebas se inyecta una cola de teclas
guionizada, lo que permite probar flujos completos de extremo a extremo sin terminal real.

### D7. Fechas como estructura propia con número de día juliano

`Fecha {a, m, d}` con conversión a día juliano para sumar y restar días. Evita `time.h` en la lógica
(mala fama de portabilidad y husos horarios) y hace triviales los casos límite: 29 de febrero, fin de
mes y cambio de año.

### D8. Identificadores legibles y correlativos persistidos

`LIB-0001`, `EST-0001`, `EMP-0001`, `PRE-0001`. El correlativo se guarda en `config.json` para no
reutilizar identificadores tras una eliminación, lo que mantiene estable el historial.

### D9. Estado de vencimiento derivado, no almacenado

Solo se persiste si el préstamo está devuelto y su fecha. "Vencido" se calcula comparando la fecha
límite con la fecha actual, de modo que abrir la aplicación un día después muestra el estado correcto
sin tareas de mantenimiento.

### D10. Pruebas sin framework, con `tests/runner.h`

Macros `CHECK`, `CHECK_STR`, `CHECK_EQ` que acumulan fallos por suite. Seis suites: fechas, JSON,
validación, reglas de biblioteca, persistencia y render. El binario de pruebas se compila con
`-fsanitize=address,undefined` cuando el compilador lo soporta y siempre con `-Wall -Wextra -Werror`.

## Risks / Trade-offs

- **JSON propio**: un analizador escrito a mano puede tener errores en casos límite (escapes
  Unicode, números muy grandes). Mitigación: pruebas de ida y vuelta y de archivos malformados.
- **Color truecolor**: terminales antiguas no lo soportan. Mitigación: `--no-color` y detección de
  `TERM`/`WT_SESSION`.
- **Fondo claro**: algunos terminales con tema oscuro fuerzan contraste; se pinta cada celda, así que
  el resultado es predecible, pero el cursor debe ocultarse para evitar parpadeos.
- **120×35 mínimo**: pantallas pequeñas obligan al modo compacto, que muestra menos columnas.
- **Un archivo por entidad**: un fallo entre dos guardados puede dejar `prestamos.json` y
  `libros.json` desincronizados en el stock. Mitigación: la carga recalcula los disponibles a partir
  de los préstamos activos y avisa si hubo corrección.
- **Bloqueo de archivos**: no se implementa; se asume un solo usuario por equipo, condición declarada
  en el manual.
