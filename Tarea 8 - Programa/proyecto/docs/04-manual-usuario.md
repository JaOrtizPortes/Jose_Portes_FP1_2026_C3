# 04. Manual de usuario

## 1. Iniciar

En Windows **doble clic en `biblioteca.exe`**: abre **ventana propia, no CMD ni
PowerShell**. Opcional:

```sh
biblioteca.exe                 # usa data\biblioteca junto al exe
biblioteca.exe --data mis-datos
biblioteca.exe --ascii         # sin Unicode
biblioteca.exe --no-color      # sin colores
biblioteca.exe --help          # ayuda en ventana
```

Recomendado **120×35 celdas**. Por debajo de **100 columnas** → **modo compacto**
(un panel). La ventana se **redimensiona**, maximiza y restaura. Si no hay datos,
se crea una semilla de ejemplo. Todo se **guarda automáticamente**; `F5` guarda
manual; `F10`, `Ctrl+C` o **X** salen guardando tras confirmar.

## 2. Pantalla

Barra de título real de Windows. Cabecera: título, secciones (`Alt+1..7` o clic), chips **LIBROS / PRÉSTAMOS /
VENCIDOS**. Dos paneles: **lista** + **ficha**. Pie: aviso, pista, `guardado
HH:MM`. Selección resaltada + `>`. Paleta pastel. **Minimizar, maximizar/restaurar
y cerrar** funcionan de verdad; **X** confirma y guarda.

## 3. Navegar

`Alt+1` Inicio · `Alt+2` Libros · `Alt+3` Estudiantes · `Alt+4` Empleados ·
`Alt+5` Prestamos · `Alt+6` Reportes · `Alt+7` Ayuda · `F1` Ayuda.

Flechas mover; `Tab` cambiar panel/campo; `Enter` abrir/confirmar; `Esc` cancelar;
`/` buscar; `N/E/D`; `P/R`; `F`; `F5`; `F10`/`Ctrl+C`. **Barra propia** y **mouse**:
arriba título + pestañas + acciones; clic `Buscar/Guardar/Ayuda/Salir`, pestaña,
tarjeta, fila, botón, campo, modal; doble clic edita; sin menú `Archivo/...`.

## 4. Inicio

Tarjetas a la sección (flechas + `Enter`, **clic**, `1..6`, o `Alt+n`).

## 5. Libros

Maestro-detalle. Ficha: ID, ISBN, título, autor, editorial, año, categoría,
ubicación, ejemplares total/disponibles, préstamos del libro.

- **Nuevo `N`** o clic `N Nuevo` en lista / `Nuevo` en barra propia: ISBN (opcional
  válido), título, autor, editorial, año, categoría, ubicación, ejemplares.
  `Tab`, `Enter`, `F5`, `Esc`; clic campo, `Guardar`, `Cancelar`.
- **Editar `E`** o doble clic: modificar; no cambia id; stock recalculado.
- **Eliminar `D`**: confirmar; si tiene préstamos no se elimina.
- **Prestar `P`**: abre formulario de préstamo con el libro precargado.

**Crear préstamo de un libro**: pon `disponibles >= 1`.

## 6. Estudiantes

Ficha + préstamos. `N/E/D`. Matrícula única; semestre 1..12; `activo`.
`P` presta al estudiante. Con historial no se elimina; se inactiva.
Inactivo no puede pedir préstamos.

## 7. Empleados

Ficha + permisos. `N/E/D`. Código único; cargo; área; `activo`.
Un empleado **activo autoriza** préstamos; `P` presta con él.
Con historial no se elimina; se inactiva.

## 8. Préstamos

Lista + detalle. Estado `ACTIVO`/`VENCIDO`/`DEVUELTO`. Filtro `F`:
**activos / todos / devueltos**. `/buscar`.

- **Nuevo `N`**: Libro(ID), Estudiante(ID), Empleado(ID), Fecha `AAAA-MM-DD`
  (hoy por defecto), Observaciones. El empleado viene precargado.
  Reglas: disponible, activo, no duplicado, `<3`, no fecha futura.
- **Devolver `R`**: confirmar. Repone stock. **Multa** = días retraso × 25
  (`RD$`). Se marca `devuelto` + `f_devolucion`.
- El **límite** = fecha + 7 días; **vencido** se calcula con hoy.
- Historial inmutable; no se edita ni se borra.

## 9. Reportes (`Alt+6`)

`←→`, `1..5`, `Tab`, o **clic** en pestaña. `↑↓` desplaza.

1. **Resumen**: totales y multas.
2. **Vencidos**: retraso + multa.
3. **Disponibles**: ejemplares libres.
4. **Historial**: todos los préstamos.
5. **Multas**: pendientes y cobradas.

## 10. Ayuda (`F1`/`Alt+7`/menú Ayuda)

Teclas + ratón + reglas + persistencia.

## 11. Persistencia

En la carpeta de datos: `libros.json`, `estudiantes.json`, `empleados.json`,
`prestamos.json`, `config.json` (texto plano UTF-8, `esquema:1`). Guardado
atómico; `.bak` respaldo. `config.json` permite `nombre`, `moneda`,
`dias_prestamo`, `max_prestamos`, `multa_por_dia`.

## 12. Solución de problemas

| Problema | Solución |
|---|---|
| No abre ventana | ejecutar `biblioteca.exe` directamente; subsistema Windows, no CMD/PowerShell |
| Sin colores | `--no-color` |
| Sin Unicode | `--ascii`; fuente monoespacio + UTF-8→UTF-16 |
| Pantalla apretada | agrandar a 120×35; modo compacto si <100 cols; restaurar/maximizar |
| Datos no guardados | `F5`; revisar carpeta `--data` y permisos; `.tmp/.bak` |
| JSON corrupto | se usa `.bak`; sin respaldo se descarta ese archivo |
| Empleado no autoriza | debe estar `activo` |
| No puedo prestar | `disponibles>=1`, estudiante/empleado activos, sin duplicado, `<3`, no futuro |
| Multa | días retraso × `multa_por_dia` |
| No puedo eliminar | tiene historial → se inactiva |

## 13. Ejemplo rápido

1. `Alt+2`, `N`: libro "…", autor "…", ejemplares `1`, `Enter/F5`.
2. `Alt+5`, `N`: Libro(ID), Estudiante(ID) `EST-0001`, empleado precargado, hoy, `F5`.
3. `R` → confirmar. Multa si vencido. Stock repuesto.
4. `F5`; reiniciar; `Alt+2`/`Alt+5`: datos persistidos.
