# Design: Ventana GUI Windows con mouse y menús

## Context

El proyecto es C11 sin dependencias. Hoy `src/main.c` es `main()` de consola y
`src/tui/term.c` usa `ReadConsoleInputW` + secuencias ANSI. La vista dibuja en
`Pantalla` (búfer de `Celda` con `fg/bg` de `Color`, glifo UTF-8 `ch[5]`). La
app expone `app_render` + `app_tecla` y es probada sin terminal real. El tema
pastel viene de `estilo.c` (`estilo_rgb`). OpenSpec exige español.

El entorno compila con MinGW-w64 gcc 16.2.0 (`mingw32-make`). Windows es el
objetivo; se conserva un `main.c` de consola para no-Windows.

## Goals / Non-Goals

### Goals

- `.exe` con ventana propia; **sin consola**; **sin dependencias**.
- Mouse + teclado equivalentes para todo lo que se puede hacer.
- Controles de ventana reales; menú nativo; redimensionado.
- Reusar `app_*`, `Pantalla`, `estilo`, `core`, `persist` sin duplicar reglas.
- Hit-testing puro y testeable sin ventana.

### Non-Goals

- No GUI toolkit (no GTK/Qt/WinForms). Puro Win32 + GDI.
- No cambiar JSON, ids, multas, fechas.
- No editor de texto multilínea; formularios siguen de una línea por campo.

## Architecture

```
win32 host (gui/*)
   → Pantalla (tui/pantalla) ← app_render(app,p)
   → app_tecla(app, Tecla)   (teclado)
   → app_clic(app, x,y,doble)(mouse; usa zonas de último render)
   → native menu (WM_COMMAND) → app_tecla/app_ir
   → app_salir(app) → WM_CLOSE confirmado → DestroyWindow
```

Capas intactas: `core` ← `persist` ← `tui`; `gui` solo alimenta `tui`.

### Rendering bridge (GDI)

- `pintor_*`: fuente monoespacio (`Cascadia Mono`, `Consolas`, `Courier New`).
- `GetTextMetricsW` → `cell_w`, `cell_h`. Tamaño inicial 120×35 celdas; mínimo
  ~100×26; `WM_GETMINMAXINFO`.
- `WM_SIZE`: `Pantalla` = `cliente_px / celda`; `pan_init`; `app_render`;
  `InvalidateRect`.
- `WM_PAINT`: `BeginPaint`, pintar a **DC offscreen** + `CreateCompatibleBitmap`,
  `BitBlt`, `EndPaint`. `WM_ERASEBKGND` → 1. Fondo `COL_FONDO` (#EFE7FA).
- Cada `Celda`: `FillRect` con `estilo_rgb(bg)`, texto `COL_TEXTO`/fg con
  `ExtTextOutW`/`TextOutW`. UTF-8 `ch[5]` → UTF-16. **Atributo negrita** → fuente
  bold si `attr`.
- `SetProcessDPIAware`/`SetProcessDpiAwarenessContext`; recrear fuente en
  `WM_DPICHANGED`. (Mínimo viable: DPI aware + recálculo de celda.)
- `pan_render` (ANSI) se conserva para `term.c`/consola y pruebas; no se usa en GUI.

### Input: shared mapping

`src/tui/teclas.c` tabla neutral; `term.c` y `gui` la usan. Windows:
`WM_KEYDOWN/WM_SYSKEYDOWN` (VK, estado) + `WM_CHAR` (texto UTF-16→UTF-8). No
se emite `T_CHAR` desde `WM_KEYDOWN`, solo desde `WM_CHAR`. Ctrl+C,
Alt+1..7, F1..F12, flechas, Tab/Shift+Tab, Backspace, Supr, Home/End, PgUp/PgDn,
Enter, Esc. `T_RESIZE` no llega a `app_tecla`.

### Hit-testing zones

`Zona {int x,y,w,h; int tipo; int dato;}`. `app_render` limpia zonas al inicio;
`app_vista.c` llama `app_zona_anadir` en las mismas coords que dibuja.
Cuando hay modal, se limpian zonas antes de `app_vista_modal`, solo modal
registra. Sin asignaciones dinámicas: array fijo en `App`.

Tipos: `ZC_TAB`, `ZC_TARJETA`, `ZC_FILA`, `ZC_BOTON`, `ZC_CAMPO`, `ZC_FORM_OK`,
`ZC_FORM_CANCEL`, `ZC_MODAL_CANCEL`, `ZC_MODAL_OK`, `ZC_BUSCAR`, `ZC_REP_TAB`.
No se registran chips informativos.

`app_clic(a,x,y,doble)`:
- busca zona que contiene punto (la última dibujada gana).
- `ZC_TAB`→`app_ir`; `ZC_TARJETA`→`app_ir`; `ZC_FILA`→`sel`, `foco=0`, `doble`→`accion_editar`;
- `ZC_BOTON`→`app_tecla(T_CHAR ...)` con la tecla asociada; `ZC_CAMPO`→`foco`;
- `ZC_FORM_OK`→`T_F5`; `ZC_FORM_CANCEL`→`T_ESC`; modales→`modal_sel`+`confirmar`;
- `ZC_BUSCAR`→`buscando=1`; `ZC_REP_TAB`→`rep_tab`.
- limpia aviso igual que `app_tecla`. Re-render lo hace el host.

### Native menu bar

`CreateMenu` + `CreatePopupMenu`; `WM_COMMAND` → `app_tecla`/`app_ir`. Ver →
`CheckMenuItem` en `WM_INITMENUPOPUP`. `AdjustWindowRectEx` con
`WS_EX...`/menu. Items deshabilitados si no aplica (ej. Editar en Préstamos
históricos) — mínimo viable: mantener habilitado si el handler ya responde con
aviso.

### Window lifecycle

- `WM_CREATE`: `app_nueva(dir)`, `estilo_config`, menú, primer `app_render`.
- `WM_CLOSE`: no `DestroyWindow` directo; `accion_salir` (vía `T_F10`);
  si `app_salir` → `app_guardar`+`app_free`+`DestroyWindow`; si no, re-render
  modal. `Cancelar` cierra modal; `Salir` cierra app. `WM_QUERYENDSESSION`.
- `app_free` en `WM_DESTROY`; `PostQuitMessage(0)`. Guardar pendiente antes.
- `WM_COMMAND` IDs `#define IDM_*`.

### Build

CMake: `if(WIN32) add_executable(... WIN32 ...) set_target_properties(... WIN32_EXECUTABLE TRUE)` +
`target_link_libraries(... user32 gdi32 shell32 comctl32)`; tests sin WIN32.
Makefile Windows: `-mwindows` + `-luser32 -lgdi32 -lshell32 -lcomctl32`.
POSIX: `main.c` console intacto.

### OpenSpec mapping

- `gui-windows` (nuevo): sin consola; controles nativos; menú; GDI; resize.
- `tui`: + interacción con ratón; quitar controles decorativos; equivalencia.
```

## Decisions

1. **Reutilizar `Pantalla` + `app_render`**; no tocar layouts. Mouse se añade
   *encima* con zonas, no reescribiendo `app_vista`. Menor riesgo, pruebas iguales.
2. **Convergencia** `app_tecla` ≡ `app_clic`: una sola semántica.
3. **Win32 puro** (`WinMain`, `WNDCLASSEX`, `WndProc`, `HMENU`), sin COM.
4. **Sin consola** `-mwindows` / `WIN32_EXECUTABLE`.
5. **X → confirmación + guardado** (spec existente `F10/Ctrl+C`); no cerrar directo.
6. **Zonas fijas** `App`, sin `mem_alloc`, `mem_vivas==0`.
7. **`main.c` conservado** bajo `#ifndef _WIN32`.

## Risks / Trade-offs

- Duplicar mapeo VK↔Tecla entre `term.c` y GUI → **mitigado** `teclas.c`.
- Zonas stale si llega clic antes de re-render → host re-render tras eventos;
  `app_clic` usa último render; tamaños recalculados en `WM_SIZE`.
- Modal bajo ratón → **limpiar zonas** antes de modal.
- Fuente Unicode (`→`,`·`,`·`, acentos) → UTF-8→UTF-16; fuente con esos glifos;
  `--ascii` sigue disponible.
- `WM_CHAR` duplicado con `WM_KEYDOWN` → no emitir `T_CHAR` desde KEYDOWN.
- GDI no trivial de testear → `pintor` fino; hit-testing puro testeado headless.

## Migration / Rollback

Aditivo: sin cambios a `core/persist`; `app_render/app_tecla` intactos;
nuevas funciones añadidas. `biblioteca_tests` sigue console. Rollback =
no compilar `src/gui`, usar `main.c`, quitar `app_clic`. Datos no se tocan.
