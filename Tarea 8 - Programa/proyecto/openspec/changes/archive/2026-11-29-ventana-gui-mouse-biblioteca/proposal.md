# Change: Ventana GUI Windows con mouse y menús

## Why

La aplicación actual es una TUI que se abre dentro de CMD/PowerShell. Los botones
`─ □ ✕` de la cabecera son solo decoración (`app_vista.c`, controles
decorativos), no hay soporte de ratón (`app_tecla` solo recibe `Tecla`), y las
pestañas/tarjetas no son clicables. El usuario quiere un `.exe` propio, sin
consola, usable **con mouse y teclado**, con controles de ventana reales y
menús accesibles.

## What changes

- Se añade un host **Win32 GUI nativo** en C (`WinMain`, `-mwindows`) que pinta
  el búfer `Pantalla` con GDI y **no abre consola**.
- Se conserva la **arquitectura por capas** y la interfaz `app_*`; `core` y
  `persist` no cambian. La `Pantalla` sigue siendo la fuente de verdad visual;
  se añade un puente a píxeles en lugar de ANSI.
- Se introducen **zonas clicables**: `app_clic()` reutiliza la lógica existente
  sin duplicar reglas; teclado y mouse convergen en la misma acción.
- Se eliminan los `─ □ ✕` dibujados y se usan los **controles reales** de la
  barra de título de Windows (minimizar / maximizar-restaurar / cerrar); cerrar
  con X pide la confirmación ya existente y guarda antes de salir.
- Se añade **barra de menú real**: Archivo · Editar · Ver · Ayuda con items
  funcionales, redirige a `app_tecla()` / `app_ir()`.
- Se añade **redimensionado** real (`WM_SIZE`, mínimo ~100×26 celdas, modo
  compacto ya soportado).
- Un **único `.exe`** sin dependencias; los datos JSON siguen en
  `data/biblioteca` al lado del ejecutable; guardado atómico sin cambios.
- Se actualiza el build (`CMakeLists.txt`, `Makefile`) para subsistema Windows
  y, en plataformas no Windows, se conserva el `main.c` de consola.

## Scope

### In scope

- Capa GUI Windows (`src/gui/`), mapeo de teclado compartido, zonas clicables,
  menú nativo, pintura GDI, doble buffer, DPI awareness.
- `app_clic` + registro de zonas + pruebas headless.
- Build `.exe` sin consola; documentación y specs en español.

### Out of scope

- No se cambian las reglas de dominio, el esquema JSON ni los reportes.
- No se añaden dependencias externas ni toolkits GUI (puro Win32 + GDI).
- No se reescribe la capa `tui` existente; solo se extiende.

## Impact

- **Nuevo**: `src/gui/*`, `src/tui/zonas.*`, `src/tui/teclas.*`, API `app_clic`.
- **Modificado**: `app_vista.c`, `app_interno.h`, `app.h`, `app.c`, `main.c`,
  `CMakeLists.txt`, `Makefile`, docs, `openspec/specs/tui`, nueva capability
  `gui-windows`.
- **Preservado**: `core`, `persist`, `Pantalla`, `app_render`, `app_tecla`,
  paleta pastel, todas las teclas, suite de pruebas (se amplía).
