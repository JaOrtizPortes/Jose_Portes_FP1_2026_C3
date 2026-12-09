## 1. Barra de aplicación propia

- [x] 1.1 `dibujar_cabecera` -> `dibujar_barra_app`; fila 0 título+chips, fila 1 pestañas, fila 2 acciones.
- [x] 1.2 `ZC_ACCION` + `ACC_*`; `app_clic` converge con `app_tecla`/`app_ir`.
- [x] 1.3 Contenido `y=4`, `h=p->h-7`; modo compacto; mínimo ~100×28.
- [x] 1.4 Sin `HMENU`, `CreateMenu`, `SetMenu`, `WM_COMMAND`, `WM_INITMENUPOPUP`, `IDM_*`.
- [x] 1.5 Conservar marco real Windows + X `F10` + guardado.

## 2. Esquinas redondeadas reales

- [x] 2.1 `Pantalla.decos[DECOS_MAX]`, `Deco`, `n_decos`, `pan_deco_redonda`.
- [x] 2.2 `pintor_pintar` 3 pasadas; `RoundRect`; borde; texto último; `RoundRect` `HPEN`.
- [x] 2.3 `estilo_redondo(1)` GUI; `estilo_redondo(0)` terminal.
- [x] 2.4 `pan_marco` no emite borde recto en modo GDI; fallback Unicode/ASCII conservado.
- [x] 2.5 Widgets redondeados: chips, pestañas, botones, campos, paneles, modales, avisos, tarjetas, filas seleccionadas, vacío.

## 3. Pruebas

- [x] 3.1 `test_zonas.c`: barra presente, `ZC_ACCION`, acciones sintéticas, zonas dentro de límites.
- [x] 3.2 `test_zonas.c`: `pan_deco_redonda` cuenta, recorta, `n_decos=0` en `pan_limpiar`, `mem_vivas()==0`.
- [x] 3.3 `mingw32-make test`, `cmake --build build`, `ctest`.
- [x] 3.4 `-Wall -Wextra -Werror -fanalyzer`; `objdump` subsistema GUI.

## 4. Documentación + exposición

- [x] 4.1 README/manual/docs/specs: barra propia sin menú nativo + esquinas redondeadas.
- [x] 4.2 `Video estructura y funcioanmiento/ESTRUCTURA_Y_FUNCIONAMIENTO.c` versión simple actualizada.
- [x] 4.3 Refrescar `Video estructura y funcioanmiento/src/` con `src/` final comentado.

## 5. OpenSpec

- [x] 5.1 `openspec validate 2026-11-30-barra-app-burbuja --strict`.
- [x] 5.2 `openspec archive 2026-11-30-barra-app-burbuja -y`.
- [x] 5.3 `openspec validate --specs --strict`.
