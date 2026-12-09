## 1. Ventana nativa Windows sin consola

- [x] 1.1 Crear `src/gui/main_win.c` con `WinMain`, clase de ventana y bucle de mensajes.
- [x] 1.2 Compilar Windows con subsistema GUI (`-mwindows` / `WIN32_EXECUTABLE TRUE`), sin `main()`; conservar `main.c` en no-Windows.
- [x] 1.3 Enlazar `user32`, `gdi32`, `shell32`, `comctl32`. Sin dependencias externas nuevas.
- [x] 1.4 Parsear `--data`, `--ascii`, `--no-color`, `--help` (`CommandLineToArgvW`); `--help` en `MessageBox`, no en consola.
- [x] 1.5 `app_nueva`, `estilo_config`, persistencia y `app_free` intactos.

## 2. Pintura GDI desde `Pantalla`

- [x] 2.1 `src/gui/pintor.c/.h`: pintar `Pantalla` con `estilo_rgb`, fondo `COL_FONDO`, UTF-8→UTF-16, fuente monoespacio, `attr` negrita.
- [x] 2.2 Tamaño de celda por `GetTextMetricsW`; `WM_SIZE` recalcula `Pantalla` y `app_render`.
- [x] 2.3 `WM_PAINT` con doble buffer (`CreateCompatibleDC`/`CreateCompatibleBitmap`/`BitBlt`); `WM_ERASEBKGND`→1.
- [x] 2.4 `WM_GETMINMAXINFO` mínimo ~100×26; inicial 120×35; compacto conservado.
- [x] 2.5 DPI awareness; recrear fuente en `WM_DPICHANGED`.
- [x] 2.6 `pan_render` (ANSI) intacto para `term.c`/consola/pruebas.

## 3. Teclado en la ventana

- [x] 3.1 `src/tui/teclas.c/.h` tabla compartida VK→`Tecla`.
- [x] 3.2 `WM_KEYDOWN`/`WM_SYSKEYDOWN`: flechas, F1..F12, `Alt+1..7`, `Tab`/`Shift+Tab`, `Enter`, `Esc`, `Backspace`, `Supr`, `Home`, `End`, `PgUp`, `PgDn`, `Ctrl+C`, `F10`.
- [x] 3.3 `WM_CHAR`: `T_CHAR` UTF-8 (acentos); sin duplicar con `WM_KEYDOWN`.
- [x] 3.4 `term.c` reutiliza `teclas.c`; sin regresión de 362 pruebas.
- [x] 3.5 `T_RESIZE` no se pasa a `app_tecla`.

## 4. Zonas clicables + `app_clic`

- [x] 4.1 `src/tui/zonas.c/.h`: `Zona`, `ZC_*`, `app_zona_anadir`, contención de punto.
- [x] 4.2 `App`: `Zona zonas[256]; int n_zonas;` sin asignaciones (`mem_vivas`).
- [x] 4.3 `app_render` limpia zonas al inicio; `app_vista.c` registra en las coords ya usadas.
- [x] 4.4 Limpiar zonas antes de `app_vista_modal`; solo modal registra; no clic a través.
- [x] 4.5 `void app_clic(App *a, int x, int y, int doble);` en `app.h`.
- [x] 4.6 `app_clic` reusa `app_ir`, `mover/sel`, `accion_*`, `app_tecla(T_CHAR/F5/ESC)`, `confirmar_accion`, `foco`, `modal_sel`, `buscando`, `rep_tab`; limpia aviso.
- [x] 4.7 Pestañas, tarjetas, filas, botones `N/E/D/P/R/F`, campos, `Guardar/Cancelar`, modal `Cancelar`/acción, `Buscar`, pestañas Reportes.
- [x] 4.8 Clic simple selecciona; doble clic edita. Clic fuera de zonas no cambia estado.

## 5. Eliminar controles decorativos

- [x] 5.1 Quitar `pan_texto_der(..., "─ □ ✕")` de `app_vista.c`.
- [x] 5.2 Confirmar que el `─`/`□`/`✕` nativo de Windows responde; no mantener duplicados dibujados.

## 6. Barra de menú nativa

- [x] 6.1 `CreateMenu`/`CreatePopupMenu`: **Archivo** (Nuevo libro, Nuevo préstamo, Guardar F5, Salir F10).
- [x] 6.2 **Editar** (Editar E, Eliminar D, Buscar /).
- [x] 6.3 **Ver** (7 secciones, ✔ activa en `WM_INITMENUPOPUP`).
- [x] 6.4 **Ayuda** (F1, Acerca de `MessageBox`).
- [x] 6.5 `WM_COMMAND` `IDM_*` → `app_tecla`/`app_ir`/`app_guardar`; re-render.
- [x] 6.6 `AdjustWindowRectEx` considerando menú; menú fuera del área de cliente.

## 7. Controles de ventana reales

- [x] 7.1 Minimizar / maximizar-restaurar / cerrar por barra de título (Windows).
- [x] 7.2 `WM_CLOSE` no cierra directo: sintetiza `F10`/`accion_salir`; modal ya existente; `Cancelar` vuelve; `Salir` guarda y cierra; opción segura por defecto.
- [x] 7.3 `WM_QUERYENDSESSION` mismo camino.
- [x] 7.4 `WM_GETMINMAXINFO`, `WM_SIZE`, maximizar/restaurar sin romper `Pantalla`.

## 8. Pruebas

- [x] 8.1 `tests/test_zonas.c` (o `test_render.c`): clic pestaña, tarjeta, fila, botón `N`, campo, `Guardar`, `Cancelar`, modal `Cancelar`/acción, clic fuera, doble clic edita.
- [x] 8.2 Zonas dentro de límites en 120×35, 100×26, 80×24; modal limpia zonas.
- [x] 8.3 `teclas.c` mapping con VK sintéticos (mismo para term y GUI).
- [x] 8.4 `mem_vivas()==0`; `app_render` sin zonas sigue igual; `app_tecla` sin regresión.
- [x] 8.5 Build: subsistema `windows` (`objdump -p`/`dumpbin`); sin consola.
- [x] 8.6 Suite ≥362, 0 fallos; `-Wall -Wextra -Werror -fanalyzer` sin avisos; CMake+Makefile; `mingw32-make`, `ctest`.

## 9. Documentación

- [x] 9.1 `README.md`: `.exe`, sin consola, datos al lado, mouse+teclado, menú, controles.
- [x] 9.2 `docs/01-planificacion-interfaz.md`: ventana nativa, menú, zonas, quitar decorativos.
- [x] 9.3 `docs/03-estrategia-pruebas.md`: nivel GUI/hit-testing + checklist manual.
- [x] 9.4 `docs/04-manual-usuario.md`: ratón + teclado.
- [x] 9.5 `docs/02-modelo-datos.md` sin cambios.

## 10. OpenSpec

- [x] 10.1 `openspec validate ventana-gui-mouse-biblioteca --strict`.
- [x] 10.2 `openspec archive ventana-gui-mouse-biblioteca -y`; `openspec validate --specs --strict`.
