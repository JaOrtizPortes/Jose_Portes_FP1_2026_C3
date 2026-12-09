# 01. Planificación de la interfaz

## 1. Objetivo y público

Interfaz de **ventana Windows nativa** en C (Win32 + GDI, sin consola) para
operar una biblioteca escolar con **ratón y teclado**, con un tema **pastel**.
Público: bibliotecarios y estudiantes-auxiliares. Tamaño recomendado **120×35
celdas**; ventana redimensionable, **sin menú nativo**, con controles reales de
barra de título (minimizar / maximizar-restaurar / cerrar). Arriba dentro del
cliente hay una **barra de aplicación dibujada** pastel con título, pestañas y
acciones; **esquinas redondeadas “bubbly”** en controles/tarjetas. Referencia
visual: captura pastel de dos paneles con cabecera de pestañas, barra inferior y
sin barra `Archivo/Editar/Ver/Ayuda`.

## 2. Principios de diseño

1. **Maestro-detalle**: lista a la izquierda, ficha a la derecha, ambas visibles.
2. **Paleta pastel** uniforme por celda; nada depende del fondo del terminal.
3. **Operación con teclado y ratón equivalentes**; todo lo operable por teclado es clicable.
4. **Estados explícitos**: vacío, error, aviso, modal, foco, selección, hover.
5. **Compatibilidad**: `--ascii`, `--no-color`, modo compacto (<100 cols).
6. **Sin dependencias**: `Pantalla` propia; **GDI** en Windows + **ANSI** fallback; sin toolkit.

## 3. Paleta

| Nombre | Hex | Uso |
|---|---|---|
| `bg` | `#EFE7FA` | fondo lavanda |
| `panel` | `#F8F4FE` | paneles internos |
| `borde` | `#CDBBE6` | marcos |
| `texto` | `#3B2F4C` | texto principal |
| `tenue` | `#7C6B91` | etiquetas, ayuda |
| `acento` | `#E28C8C` | rojo pastel (marco activo, pestaña activa) |
| `acento_txt` | `#B85C5C` | títulos, errores |
| `btn` | `#F6C9C9` | botones |
| `sel` | `#E6D8F7` | selección |
| `ok` | `#A9D8B8` | éxito / disponible |
| `aviso` | `#F2DCA8` | avisos |

En `--no-color` se distingue la selección con el marcador `>` y texto en blanco.

## 4. Disposición (120×35)

```
fila 0     >_ Biblioteca Escolar            [LIBROS 10][PRÉSTAMOS 3][VENCIDOS 1]  (barra de título real de Windows)
fila 1     Inicio Libros Estudiantes Empleados Prestamos Reportes Ayuda
fila 2     ──────────────────────────────────────────────────────────────────────
filas 3-31 contenido  (lista + detalle / inicio / reportes / ayuda)
fila 32    aviso temporal o pista de teclas
fila 33    ──────────────────────────────────────────────────────────────────────
fila 34    > registro enfocado           biblioteca.json · guardado HH:MM
```

Listas: ~55 % ancho para la lista, ~45 % para el detalle. Botones al pie de cada
panel. En **modo compacto** (<100 columnas o <26 filas): un solo panel + aviso de
tamaño recomendado; `Alt+1..7` sigue activo.

## 5. Bocetos

### 5.1 Menú inicial (rejilla 3×2 de tarjetas)

```
 >_ Biblioteca Escolar            [LIBROS 10][PRÉSTAMOS 3][VENCIDOS 1]  (barra de título real de Windows)
 Inicio   Libros   Estudiantes   Empleados   Prestamos   Reportes   Ayuda
──────────────────────────────────────────────────────────────────────────────
  Bienvenido a la biblioteca
  Seleccione una sección con las flechas y Enter.
 ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐
 │▌Libros           │  │ Estudiantes      │  │ Empleados        │
 │ Catalogo, stock  │  │ Padron y         │  │ Personal que     │
 │ y ejemplares     │  │ prestamos activos│  │ autoriza         │
 │ 10 titulos  Alt+2│  │ 6 estudiantes A+3│  │ 3 empleados  A+4 │
 └──────────────────┘  └──────────────────┘  └──────────────────┘
 ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐
 │ Prestamos        │  │ Reportes         │  │ Ayuda            │
 │ Salidas,         │  │ Vencidos,        │  │ Teclas y reglas  │
 │ devoluciones     │  │ disponibles...   │  │ del sistema      │
 │ 3 activos   Alt+5│  │ 5 reportes  Alt+6│  │ F1 en cualquier..│
 └──────────────────┘  └──────────────────┘  └──────────────────┘
  flechas mover · Enter abrir · Alt+1..7 · F1 · F10
 ─────────────────────────────────────────────────────────────────────────────
 > Inicio · 6 secciones          biblioteca.json · guardado HH:MM
```

### 5.2 Libros (maestro-detalle)

```
 Libros (55%)                                   Ficha del libro
 ┌──────────────────────────┐   ┌──────────────────────────────┐
 │ Libros 10 libros         │   │ Ficha del libro              │
 │ ID        TITULO      DIS│   │ Cien anos de soledad         │
 │ LIB-0001  Cien anos..   1│   │ ID        LIB-0001           │
 │▌LIB-0002  Rayuela       2│   │ ISBN      978-84-376-0494-7  │
 │ LIB-0003  Ficciones     2│   │ Autor     Gabriel Garcia...  │
 │ ...                      │   │ Anio      1967               │
 │ Buscar: ___              │   │ Ejemplares 3 total · 1 disp. │
 │ [N Nuevo][E][D][P Prest.]│   │ PRESTAMOS DEL LIBRO          │
 └──────────────────────────┘   │ PRE-0001 Ana ... VENCIDO     │
                                │ [ sin prestamos → N ]        │
                                └──────────────────────────────┘
```

### 5.3 Estudiantes

```
 Estudiantes                                   Ficha del estudiante
 MATRICULA   NOMBRE              ACT  │ Ana Maria Pena Jimenez
 2023-0451   Ana Maria Pena...    SI  │ Matricula 2023-0451
 ...                                 │ Carrera   Ingenieria de Software
▌2024-0032   Carla ...           SI  │ Semestre  2
                                    │ Cartera   Prestamos activos: 0
                                    │ PRESTAMOS
                                    │ [N][E][D][P Prestar]
```

### 5.4 Empleados

```
 Empleados                                     Ficha del empleado
 CODIGO   NOMBRE              ACT  │ Rosa Elena Martinez Cruz
 BIB-001  Rosa Elena...        SI  │ Codigo BIB-001 · Bibliotecaria
▌BIB-002  Miguel Angel...      SI  │ Area   Circulacion
                                    │ PERMISOS  Puede autorizar prestamos.
                                   │ [N][E][D][P]
```

### 5.5 Préstamos

```
 Prestamos                                     Detalle del prestamo
 ID        LIBRO     ESTUDIANTE   ESTADO  │ Prestamo PRE-0001     VENCIDO
▌PRE-0001  Cien..    Ana Maria    VENCIDO │ Libro / Estudiante / Empleado
 PRE-0003  Rayuela   Carla        ACTIVO  │ Prestamo 2026-11-09 (jueves)
                                         │ Limite   2026-11-16 (lunes)
 Filtro: activos|todos|devueltos (F)     │ Multa    RD$ 75.00
 [N Nuevo][R Devolver][F Filtro]         │ [R Devolver]
```

### 5.6 Formulario (modal)

```
       ┌──────────── Nuevo libro ────────────┐
       │ ISBN (opcional)      [             ]│
       │ Titulo               [Libro E2E    ]│
       │ Autor                [Autor E2E    ]│
       │ Anio                 [2026          ]│
       │ ...                                 │
       │ Tab cambia de campo · Enter guarda  │
       │ [Enter Guardar]  [Esc Cancelar]     │
       └─────────────────────────────────────┘
```

Los errores de validación aparecen **junto al campo**; el formulario **no se
cierra** al rechazar; `Esc` cancela sin guardar.

### 5.7 Confirmación (modal)

```
 ┌──────── Eliminar libro ────────┐
 │ Se eliminara "X". Esta accion  │
 │ no se puede deshacer.          │
 │ ← → elegir · Enter · Esc       │
 │   [Cancelar]   [Eliminar]      │
 └────────────────────────────────┘
```

Confirmación obligatoria: **eliminar**, **devolver**, **salir**. La opción segura
(Cancelar) es la predeterminada.

### 5.8 Modo compacto (<100 columnas)

```
 >_ Biblioteca Escolar                 MODO COMPACTO
 Alt+1 Inicio · Alt+2 Libros · ...
 Terminal pequeno: se recomienda 120x35. Un solo panel.
 ┌──────────── Libros (1 panel) ───────────┐
 │ ...                                     │
 └─────────────────────────────────────────┘
```

### 5.9 Estados vacíos

Recuadro **redondeado** con sugerencia. Ej. `Sin prestamos registrados` +
`Pulse P para crear uno`. `Sin libros` + `Pulse N para agregar el primero`.

### 5.10 Barra de aplicación propia + controles de ventana

- **Barra propia** dentro del cliente (no `HMENU`): título + chips + pestañas +
  acciones (`ZC_TAB`, `ZC_ACCION`); sin `Archivo/Editar/Ver/Ayuda`. Contenido baja
  una fila; mínimo ~100×28.
- **Esquinas redondeadas reales** en GDI (`RoundRect`) para pestañas, chips,
  botones, tarjetas, paneles, campos, modales, avisos; fallback Unicode/ASCII.
- Sin menú nativo reservado; `WM_COMMAND`/`IDM_*` eliminados. Navegación por
  pestañas + acciones + teclado + ratón.
- Los `─ □ ✕` **no se dibujan** en el área de cliente; Windows pinta los botones
  reales y responde; X → confirmación + guardado. Los `─ □ ✕` dibujados antiguos
  no son zonas clicables.
- Zonas registradas (`app_zona_anadir`) en las mismas coordenadas que el dibujo;
  con modal abierto solo sus botones son clicables.

## 6. Navegación por teclado

| Tecla | Acción |
|---|---|
| `Alt+1..7` | sección (Inicio, Libros, Estudiantes, Empleados, Prestamos, Reportes, Ayuda) |
| `↑ ↓ ← →` | mover selección / panel / pestaña |
| `Tab` / `Shift+Tab` | siguiente/anterior (panel, campo, pestaña, botón) |
| `Enter` | abrir/confirmar; en formulario avanza campo y guarda al final |
| `Esc` | cancelar / volver |
| `N`/`E`/`D` | nuevo/editar/eliminar |
| `P`/`R` | prestar/devolver |
| `F` | filtro de préstamos |
| `/` | buscar |
| `1..5` | pestaña de reporte |
| `F5` | guardar |
| `F1` | ayuda |
| `F10`/`Ctrl+C`/X | salir con confirmación y guardado |

### 6.1 Navegación con ratón (equivalente a teclado)

| Ratón | Acción |
|---|---|
| Clic pestaña / tarjeta | `app_ir` (= `Alt+n`) |
| Clic fila | seleccionar; **doble clic** editar (= `Enter` en detalle / `E`) |
| Clic botón `N/E/D/P/R/F` | tecla equivalente vía `app_tecla(T_CHAR)` |
| Clic campo | foco; `Guardar`→`F5`, `Cancelar`→`Esc` |
| Clic `Cancelar`/`Eliminar`/`Devolver`/`Salir` | modal (`confirmar_accion`) |
| Clic `Buscar` | activar búsqueda |
| Clic pestaña Reportes | `rep_tab` |
| Clic fuera de zona / bajo modal | no cambia estado |

## 7. Accesibilidad y compatibilidad

- **100 % teclado + ratón**; foco siempre visible; marcador `>`; aviso + motivo en rojo
  pastel (no solo color).
- `--ascii` (fallback `+ - |`, sin símbolos Unicode; GUI sigue con RoundRect), `--no-color`, `NO_COLOR`.
- UTF-8; **ancho medido por carácter Unicode** (acentos no rompen alineación).
- Confirmación antes de acciones destructivas; aviso de tamaño recomendado.

## 8. Plantilla de papel (boceto en papel)

```
 _______________________________________________________________
| >_ [biblioteca]            LIBROS PRÉSTAMOS VENCIDOS          |
| sección activa: __________   foco: [lista] [detalle] [botón] |
|------------------------------+--------------------------------|
| LISTA (55%)                  | DETALLE (45%)                  |
| ______________________       | ______________________         |
| ______________________       | campo: valor                   |
| ______________________       | campo: valor                   |
| ______________________       | ______________________         |
|                              |                                |
| [Nuevo][Editar][Borrar][...] | [acción]                       |
|------------------------------+--------------------------------|
| aviso/error ________________________________________________  |
| > enfocado ________________    guardado HH:MM _____________  |
|_______________________________________________________________|
```

Llenar en papel antes de codear: título, sección, foco, columnas, acciones,
estados vacíos/error, modal y qué guarda el pie.

## 9. Plan de implementación y pruebas de interfaz

Ver `docs/03-estrategia-pruebas.md`. La interfaz se prueba **sin terminal real**:
`app_nueva` → `app_render` a una `Pantalla` → revisar celdas/colores → `app_tecla`.
