# Sistema de Biblioteca

Aplicación en **C11** para gestionar **libros, estudiantes, empleados y
préstamos**, con **persistencia en archivos JSON de texto plano**, sin
dependencias externas. En Windows es un **`.exe` propio de ventana nativa**:
no abre CMD/PowerShell. Conserva la interfaz pastel de dos paneles tipo
*maestro-detalle* (fondo lavanda `#EFE7FA`, acento rojo pastel `#E28C8C`) con
**teclado y mouse**.

Proyecto organizado con **OpenSpec** y documentado en español. Cambio GUI archivado:
`2026-11-29-ventana-gui-mouse-biblioteca`.

## Requisitos

- Compilador C11 (gcc 16.x / MinGW-w64, clang, MSVC) — **sin dependencias externas**.
- **Windows** para el `.exe` GUI (`WinMain`, `-mwindows`, GDI); **no necesita
  consola**. En sistemas no Windows se conserva un `main.c` de terminal.
- Opcional para el build con CMake: `cmake >= 3.16`.
- Tamaño recomendado **120×35 celdas**; por debajo de **100 columnas** → **modo
  compacto**. La ventana se puede redimensionar, maximizar y restaurar.
- **Memoria dinámica** usada para todas las entidades (`mem_alloc`, `mem_calloc`,
  `mem_realloc`, `mem_free`) y para el vector dinámico `Vec`, verificada sin fugas
  por la suite (`mem_vivas() == 0`).

## Compilar

### Con CMake (objetivos `biblioteca`, `biblioteca_tests`, `ctest`)

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

En Windows `biblioteca` se genera con subsistema **Windows GUI** (no consola).

### Con Make (Windows: `mingw32-make`)

```sh
mingw32-make            # -> biblioteca.exe (ventana, sin consola)
mingw32-make test       # compila y ejecuta la suite
mingw32-make run        # abre la app con datos en data/biblioteca
mingw32-make clean
```

En sistemas con `make` estándar, usar `make`, `make test`, etc.

### A mano (Windows, `biblioteca.exe` sin consola)

```sh
gcc -std=c11 -Wall -Wextra -Werror -Isrc -mwindows -o biblioteca.exe \
    src/gui/main_win.c src/gui/pintor.c \
    src/util/*.c src/core/*.c src/persist/*.c src/tui/*.c \
    -luser32 -lgdi32 -lshell32 -lcomctl32
```

Fallback de terminal (no Windows): `src/main.c` + `src/tui/term.c`, sin `-mwindows`.
Flags estrictos: `-Wall -Wextra -Werror -fanalyzer`.

## Ejecutar

> **Entrega:** el ejecutable final está en la carpeta superior
> (`Tarea 8\biblioteca.exe`). El código y la documentación viven en esta
> carpeta `proyecto\`; aquí `make` genera `proyecto\biblioteca.exe`.

**Doble clic** en `biblioteca.exe` o desde una consola (no abre una nueva):

```sh
biblioteca.exe                 # datos en <exe>/data/biblioteca
biblioteca.exe --data mis-datos
biblioteca.exe --ascii         # fallback ASCII + - |; GUI sigue redondeada
biblioteca.exe --no-color      # sin colores; selección con marcador '>'
biblioteca.exe --help          # ayuda en ventana, no en consola
```

Si la carpeta de datos no existe o está vacía, se crea la **semilla** de ejemplo
(10 libros, 6 estudiantes, 3 empleados, 5 préstamos) y se guarda. Por defecto los
datos viven **al lado del ejecutable**; `--data` permite otra carpeta.

## Ventana, teclado y mouse

**Ventana real de Windows**: la barra de título dibuja los controles nativos
**minimizar** (barrita), **maximizar/restaurar** (cuadrado) y **cerrar** (X); no
son decorativos. Cerrar con X (o `F10`/`Ctrl+C`) pide **confirmación** y guarda
antes de salir. La ventana tiene **mínimo ~100×28**, redimensionado y **toda la
interfaz visible**: barra superior **dibujada por nosotros** (título + pestañas +
acciones `Buscar/Guardar/Ayuda/Salir`, etc.), **esquinas redondeadas “bubbly”** y
sin menú nativo `Archivo/Editar/Ver/Ayuda`.

**Mouse** (zonas registradas durante el dibujo, sin duplicar reglas):

| Acción | Ratón | Teclado |
|---|---|---|
| Sección | clic en pestaña / tarjeta | `Alt+1..7` |
| Barra propia | clic `Buscar`/`Guardar`/`Ayuda`/`Salir`/`Nuevo`/`Editar`/`Borrar`/`Prestar`/`Devolver`/`Filtro` | `/`/`F5`/`F1`/`F10`/`N`/`E`/`D`/`P`/`R`/`F` |
| Fila | clic selecciona; doble clic edita | `↑↓`, `Enter` |
| Nuevo/Editar/Borrar/Prestar/Devolver/Filtro | clic en botón | `N` `E` `D` `P` `R` `F` |
| Campo | clic pone foco | `Tab` / `Shift+Tab` |
| Guardar / Cancelar | clic | `F5` / `Esc` (form), `Enter`/`Esc` (modal) |
| Modal `Cancelar` / `Eliminar`/`Devolver`/`Salir` | clic | `←→`, `Enter`, `Esc`, `S`/`N` |
| Buscar | clic en `Buscar` | `/` |
| Pestaña Reportes | clic | `←→`, `1..5`, `Tab` |
| Cerrar | X de Windows | `F10` / `Ctrl+C` |

Teclado completo: `Alt+1..7`, flechas, `Tab`, `Enter`, `Esc`, `N/E/D`, `P/R`, `F`,
`/`, `F5`, `F1`, `F10`. En Reportes `←→`/`1..5` y `↑↓`. Todo sigue disponible.

## Persistencia

Cinco archivos JSON de texto plano (UTF-8) en la carpeta de datos:

- `libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `config.json`

**Guardado atómico por archivo**: se escribe `.tmp`, se sincroniza, se renombra el
original a `.bak` y se renombra `.tmp` a definitivo. **Guardado automático** tras
cada cambio (y `F5` manual). **Recuperación**: si un JSON está corrupto se usa su
`.bak`; si no hay respaldo se descarta ese archivo; los préstamos huérfanos se
omiten; las disponibilidades se **recalculan**; **esquema versionado** (`esquema: 1`).

## Reglas de negocio

- Identificadores correlativos persistidos: `LIB-0001`, `EST-0001`, `EMP-0001`, `PRE-0001`.
- **Fechas con día juliano**; `f_limite = f_prestamo + dias_prestamo` y `vencido`
  son **derivados**, no se almacenan como verdad.
- Préstamo exige **ejemplar disponible**, **estudiante activo**, **empleado activo**,
  **sin duplicado** (mismo libro + estudiante activo) y **no más de `max_prestamos`**
  (3) activos por estudiante; **fecha no futura**.
- Devolución **repone stock**; **multa** = `días de retraso × multa_por_dia`
  (por defecto **25.0**; `dias_prestamo` 7).
- No se elimina un libro/estudiante/empleado con **historial**; se **inactiva**.
- **Préstamos**: historial inmutable; no se editan ni se eliminan.

## Estructura

```
src/
  util/      mem (asignaciones vivas/bytes) · str (UTF-8) · vec (vector dinámico) · fecha (día juliano)
  core/      modelo.h · entidades · validacion · biblioteca (reglas de dominio)
  persist/   json (JVal + parser + escritor) · almacen (carga/guardado atómico + semilla)
  tui/       estilo (paleta pastel) · pantalla (búfer de celdas) · term (Windows/POSIX)
             teclas (mapa compartido) · zonas (ratón) · widgets · app + app_vista
  gui/       main_win (WinMain, WndProc, WM_*) · pintor (GDI)         [Windows]
  main.c     fallback de terminal + opciones                          [no Windows]
tests/       suite sin terminal (fechas, JSON, validación, dominio, persistencia, render + e2e + zonas)
docs/        01 planificación · 02 modelo · 03 pruebas · 04 manual
data/        semilla JSON
openspec/    OpenSpec
```

Arquitectura en capas: `core` ← `persist` ← `tui` ← `gui`. La **interfaz se prueba
sin terminal real** dibujando en una `Pantalla` de celdas y revisando contenido,
colores y **zonas clicables**. **Todo el código tiene comentarios explicativos**.

## Renderizado propio (sin toolkit)

Sin ncurses, PDCurses, GTK ni Qt. Un búfer de celdas `Pantalla` con color por
celda; **ANSI** (`pan_render`) para `term.c`/consola y **GDI** (`gui/pintor.c`)
para la ventana Windows: fuente monoespacio, doble buffer, `BitBlt`, UTF-8→UTF-16.
Paleta: `bg #EFE7FA` · `panel #F8F4FE` · `borde #CDBBE6` · `texto #3B2F4C` ·
`tenue #7C6B91` · `acento #E28C8C` · `acento_txt #B85C5C` · `btn #F6C9C9` ·
`sel #E6D8F7` · `ok #A9D8B8` · `aviso #F2DCA8`.

## Documentación

- `docs/01-planificacion-interfaz.md` — ventana, menú, zonas, paleta, teclas, bocetos.
- `docs/02-modelo-datos.md` — entidades, campos, tipos, archivos JSON.
- `docs/03-estrategia-pruebas.md` — niveles, casos, matriz de trazabilidad, checklist.
- `docs/04-manual-usuario.md` — mouse + teclado paso a paso, solución de problemas.

## OpenSpec

```sh
openspec validate --specs --strict
openspec list
```
