# 03. Estrategia de pruebas

## 1. Objetivo

Verificar **dominio, persistencia, TUI y ratón** sin terminal real, con **cero
fugas de memoria**, compilando con `-Wall -Wextra -Werror -fanalyzer`. Todo caso
debe poder fallar (una verificación que nunca falla no prueba nada). Comando:

```sh
cmake --build build && ctest --test-dir build   # o: make test / mingw32-make test
```

La suite actual: **627 pruebas, 0 fallos, 0 asignaciones vivas**.

## 2. Niveles

| Nivel | Qué se prueba | Archivo |
|---|---|---|
| **Unidad** | fechas (día juliano, bisiesto, fin de mes, año, inválidas, hoy), JSON (lectura, errores, escapes, ida y vuelta, UTF-8, `j_obj_set`), validación (correo, teléfono, entero, ISBN, matrícula, requerido), memoria (`mem_vivas`) | `test_fecha.c`, `test_json.c`, `test_validacion.c`, `tests/runner.c` |
| **Dominio** | altas/ids, unicidad, edición, baja/inactivar, reglas de préstamo, devolución, stock, vencido, multa, reportes, recálculo | `test_biblioteca.c` |
| **Persistencia** | ida y vuelta, archivo ausente + semilla, JSON truncado, `.bak`, esquema superior, huérfanos, correlativos, acentos/comillas, limpieza de temporales | `test_persistencia.c` |
| **Render (TUI sin terminal)** | `app_render` a `Pantalla`; contenido y colores; paleta; selección `COL_SEL`; `COL_FONDO`; 120×35; compacto; `--ascii`; `--no-color`; estados vacíos; errores por campo; modales; filtros; teclado | `test_render.c` |
| **Ratón / zonas** | `app_clic` clic pestaña, tarjeta, fila, botón, acción de barra (`ZC_ACCION`), campo, Guardar/Cancelar, modal, Buscar, pestaña Reportes; doble clic edita; clic fuera no cambia; modal limpia zonas; zonas dentro de límites 120×35/100×28/80×24; `zona_contiene`; `mem_vivas==0` | `test_zonas.c` |
| **Teclado compartido** | `teclas_desde_vk` flechas/F1..F12/`Alt+1..7`/`Tab`/`Shift+Tab`/`Enter`/`Esc`/`Backspace`/`Supr`/`Ctrl+C`/UTF-8; usado por `term.c` y GUI | `test_zonas.c` |
| **Extremo a extremo** | alta libro → alta préstamo → devolución → cerrar/reabrir → JSON en disco | `test_render.c::prueba_e2e` |

## 3. Cómo se prueba la TUI sin terminal

```c
Pantalla p; pan_init(&p, 120, 35);
App *a = app_nueva(dir_tmp);
app_ir(a, SEC_LIBROS);
app_render(a, &p);
/* revisar celdas: texto por fila, p->c[i].fg/.bg, COL_SEL... */
app_tecla(a, (Tecla){ .codigo = T_DOWN });
app_render(a, &p);
/* raton: las zonas se registran durante app_render */
app_clic(a, x, y, /*doble=*/0);
app_render(a, &p);
app_free(a); pan_free(&p);   /* mem_vivas()==0 */
```

## 4. Casos por capacidad (matriz de trazabilidad)

### gestion-libros
- Alta libro; ISBN opcional pero válido; título/autor obligatorios; `LIB-####`.
- Editar conservando `id`; disponibles recalculados; `ejemplares >= 1`.
- Baja sin historial; con historial → inactivar/rechazar; no dejar préstamos huérfanos.
- Buscar por id/ISBN/título/autor/categoría.

### gestion-estudiantes
- Alta; matrícula obligatoria y única (normalizada); nombres/apellidos; semestre 1..12.
- Correo/teléfono válidos si se indican; `activo`.
- Con préstamos no se elimina; se inactiva; un inactivo no puede prestar.

### gestion-empleados
- Alta; código obligatorio y único; nombres/apellidos; cargo; área; `activo`.
- `EMP-####`; sin préstamos se elimina; con historial se inactiva; inactivo no autoriza.

### gestion-prestamos
- Alta: libro disponible, estudiante/empleado activos, sin duplicado, `max<3`,
  `f_prestamo <= hoy`; `PRE-####`.
- `f_limite = f_prestamo + dias_prestamo`; `vencido` derivado con hoy.
- Devolución: `f_devolucion >= f_prestamo`; no re-devolver; repone stock.
- Multa `retraso * multa_por_dia` (25); `f_devolucion - f_limite`.
- Historial inmutable.

### persistencia-json
- Cinco archivos; `esquema:1`; correlativos `sig_*`.
- Guardado atómico `.tmp`→`.bak`→definitivo; `.bak`.
- Corrupto→`.bak`→descartar; esquema superior; huérfanos; recalcular stock.
- Primer arranque sin archivos→semilla.
- Round-trip UTF-8/acentos/comillas; **Fecha↔`AAAA-MM-DD`**.

### tui
- Paleta pastel por celda; `bg #EFE7FA`; acento `#E28C8C`; `panel`,`borde`,...
- Maestro-detalle; cabecera + 3 chips; pestañas; barra inferior; estado.
- Inicio con tarjetas; Libros; Estudiantes; Empleados; Préstamos; 5 Reportes; Ayuda.
- Teclado: `Alt+1..7`, flechas, `Tab`, `Enter`, `Esc`, `N/E/D/P/R/F`, `/`, `F5`, `F1`, `F10`.
- Ratón equivalente; zonas; modal no clicable por detrás.
- Estados vacíos; errores por campo; confirmación; avisos temporales + `guardado HH:MM`.
- `--ascii`, `--no-color`, compacto (<100 cols); Windows `--ascii`+`--no-color`.

### gui-windows
- `.exe` sin consola; `WinMain`; subsistema Windows; GDI + doble buffer; sin toolkit.
- Controles nativos minimizar/maximizar-restaurar/cerrar; X→confirmación+guardado.
- Barra propia dibujada + esquinas redondeadas; sin `HMENU`/`Archivo/Editar/Ver/Ayuda`; controles nativos.
- `ZC_TAB`, `ZC_TARJETA`, `ZC_FILA`, `ZC_BOTON`, `ZC_ACCION`, `ZC_CAMPO`, modales, `ZC_BUSCAR`, `ZC_REP_TAB`.
- Mouse `WM_LBUTTONDOWN`/`WM_LBUTTONDBLCLK` → `app_clic`; teclado `WM_KEYDOWN`/`WM_SYSKEYDOWN`/`WM_CHAR`.
- `WM_SIZE`, `WM_GETMINMAXINFO`, `WM_DPICHANGED`, modo compacto; `--data/--ascii/--no-color/--help`.

## 5. Checklist manual (ventana real 120×35, `mingw32-make run`)

1. `mingw32-make run`; **sin consola**; fondo lavanda; pestañas; 3 chips; **barra propia** arriba; **esquinas redondeadas**.
2. Barra de título: **minimizar**, **maximizar/restaurar**, **X** funcionan; X confirma y guarda.
3. `Alt+1..7`; flechas; `Tab`; `Enter`; `Esc`.
4. **Sin menú nativo** `Archivo/Editar/Ver/Ayuda`; barra propia `Buscar/Guardar/Ayuda/Salir`.
5. **Ratón**: clic pestaña, tarjeta, fila (doble→editar), `N/E/D/P/R/F`, campo, Guardar/Cancelar, modal, Buscar, pestaña Reportes.
6. Inicio → tarjetas; cada sección maestro-detalle + botones.
7. Libros `N/E/D/P`; `/buscar`; error por campo; confirmación; guardado HH:MM.
8. Estudiantes `N/E/D`; validación matrícula/correo.
9. Empleados `N/E/D`; inactivo no autoriza.
10. Préstamos `N/R/F`; multa; `PRE-####`; vencido; historial.
11. Reportes `←→/1..5`; 5 sub-pestañas.
12. `F5`; reiniciar app; datos persistidos; `.bak`.
13. `--ascii`, `--no-color`, `--data`, `--help` (sin consola); ventana 80×24 compacto; redimensionar/maximizar; `F10`/X confirma y guarda.
14. Subsistema `windows`: `objdump -p biblioteca.exe`.

## 6. Calidad

- `-Wall -Wextra -Werror -fanalyzer`.
- `mem_vivas() == 0` al final (`CHECK_EQ`).
- Carpeta temporal aislada en persistencia/e2e; se limpian archivos.
- Sin `sleep`, sin red, sin terminal ni ventana en la suite; hit-testing puro.
- Datos de prueba se restauran; JSON verificado como **texto plano**.

## 7. Solución si una prueba falla

- `FALLO archivo:linea cond` → ver condición y datos.
- `Asignaciones vivas != 0` → revisar `mem_*`, copias `str_dup`, `j_free`, `*_free`.
- Render → comparar filas; confirmar `app_ir` + `app_render`.
