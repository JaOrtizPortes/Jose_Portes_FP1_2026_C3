# 02. Modelo de datos

## 1. Visión general

Cinco entidades en memoria con **memoria dinámica** (`mem_alloc`, `mem_free`,
`Vec` con crecimiento geométrico), persistidas como **JSON de texto plano UTF-8**.
Arquitectura `core` ← `persist` ← `tui`. `core` no conoce JSON ni terminal.

```c
typedef struct { int a, m, d; } Fecha;   /* año, mes, día; validado contra calendario */
```

Todo `char *` de las entidades es una copia reservada; se libera en `*_free`.
`bib_free` libera todo el grafo; `mem_vivas() == 0` al terminar.

## 2. Libro

```c
typedef struct {
    char *id;          /* LIB-0001, correlativo persistido */
    char *isbn;        /* opcional; si hay, ISBN válido (10/13, checksum) */
    char *titulo;      /* obligatorio */
    char *autor;       /* obligatorio */
    char *editorial;   /* opcional */
    int   anio;        /* 0..2100 */
    char *categoria;   /* opcional */
    char *ubicacion;   /* opcional */
    int   ejemplares;  /* total >= 1 */
    int   disponibles; /* DERIVADO; se recalcula desde préstamos */
} Libro;
```

**disponibles** no es verdad persistida: se recalcula `ejemplares - préstamos
activos` (`bib_recalcular_disponibles`); tampoco se persiste como fuente.

## 3. Estudiante

```c
typedef struct {
    char *id;          /* EST-0001 */
    char *matricula;   /* obligatoria, única (normalizada) */
    char *nombres;     /* obligatorio */
    char *apellidos;   /* obligatorio */
    char *carrera;     /* opcional */
    int   semestre;    /* 1..12 */
    char *email;       /* opcional; formato básico + dominio */
    char *telefono;    /* opcional; 7..15 dígitos */
    int   activo;      /* 1/0; con historial no se elimina, se inactiva */
} Estudiante;
```

## 4. Empleado

```c
typedef struct {
    char *id;          /* EMP-0001 */
    char *codigo;      /* obligatorio, único */
    char *nombres;     /* obligatorio */
    char *apellidos;   /* obligatorio */
    char *cargo;       /* obligatorio */
    char *area;        /* opcional */
    char *email;       /* opcional */
    char *telefono;    /* opcional */
    int   activo;      /* 1/0; con historial no se elimina, se inactiva */
} Empleado;
```

## 5. Préstamo

```c
typedef struct {
    char *id;             /* PRE-0001 */
    char *libro_id;       /* -> Libro.id */
    char *estudiante_id;  /* -> Estudiante.id */
    char *empleado_id;    /* -> Empleado.id (autoriza) */
    Fecha f_prestamo;     /* no futura */
    Fecha f_limite;       /* DERIVADO = f_prestamo + dias_prestamo; no se persiste como verdad */
    int   devuelto;       /* 0/1 */
    Fecha f_devolucion;   /* válido solo si devuelto; {0,0,0} si no */
    double multa;         /* snapshot al devolver; lo pendiente se calcula con hoy */
    char *obs;            /* opcional */
} Prestamo;
```

**Fechas con día juliano** (`fecha_a_juliano` / `fecha_de_juliano`) para
aritmética exacta; `f_limite` y `vencido` son **derivados**, no se persisten como
verdad.

- `prest_estado(p, hoy)` → `ACTIVO` / `VENCIDO` / `DEVUELTO`.
- `prest_dias_retraso(p, hoy)` → `max(0, hoy - f_limite)` (activos y devueltos).
- `prest_multa(p, hoy, tarifa)` → `retraso * tarifa`; si devuelto usa
  `max(f_devolucion - f_limite, multa almacenada)`.

## 6. Config

```c
typedef struct {
    char *nombre;        /* título de la biblioteca */
    char *moneda;        /* por defecto "RD$" */
    int   dias_prestamo; /* por defecto 7 */
    int   max_prestamos; /* por defecto 3 */
    double multa_por_dia;/* por defecto 25.0 */
} Config;
```

## 7. Biblioteca (agregado raíz)

```c
typedef struct {
    Vec libros;      /* Libro* */
    Vec estudiantes; /* Estudiante* */
    Vec empleados;   /* Empleado* */
    Vec prestamos;   /* Prestamo* */
    Config cfg;
    int sig_libro, sig_est, sig_emp, sig_pre;  /* correlativos, persistidos */
} Biblioteca;
```

## 8. Reglas de dominio (`core/biblioteca`)

- **Alta/edición/baja** con validación; `id_editar == NULL` → asigna correlativo.
- Unicidad: matrícula normalizada (estudiante), código (empleado), ISBN si presente.
- **Préstamo** (`bib_prestar`):
  - libro existe y `disponibles >= 1`;
  - estudiante existe y `activo`;
  - empleado existe y `activo`;
  - sin préstamo activo duplicado (mismo libro + estudiante);
  - `activos_estudiante < max_prestamos`;
  - `f_prestamo <= hoy`; `f_limite = f_prestamo + dias_prestamo`;
  - descuenta un ejemplar; asigna `PRE-####`.
- **Devolución** (`bib_devolver`): no devuelto; `f_devolucion >= f_prestamo`;
  repone stock; calcula y guarda `multa`.
- **Baja**: si hay préstamos → inactivar (`activo=0`); sin historial → eliminar
  (`bib_*_eliminar` rechaza con historial).
- **Reportes** (`bib_resumen`): libros, ejemplares, disponibles, estudiantes,
  empleados, prestamos_activos, vencidos, devueltos, multa_pendiente, multa_cobrada.

## 9. Validación (`core/validacion`)

`val_requerido`, `val_email`, `val_telefono`, `val_entero` (rango),
`val_isbn`, `val_matricula`, normalización de texto. Mensajes en español.

## 10. Persistencia (`persist/almacen`, `persist/json`)

### Árbol `JVal`

```c
typedef enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } JTipo;
```

Constructores `j_null/j_bool/j_num/j_str/j_arr/j_obj`, `j_arr_add`, `j_obj_set`
(reemplaza clave), `j_obj_get`, `j_*_val`, `j_free` recursivo; **analizador JSON**
con mensaje + posición; **escritor** con indentación + escapes + UTF-8.

### Archivos (carpeta `data/biblioteca`, **esquema: 1**)

`libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`,
`config.json`.

```json
/* libros.json */        { "esquema":1, "items":[ { "id":"LIB-0001", ... } ] }
/* estudiantes.json */   { "esquema":1, "items":[ { "id":"EST-0001", ... } ] }
/* empleados.json */     { "esquema":1, "items":[ { "id":"EMP-0001", ... } ] }
/* prestamos.json */     { "esquema":1, "items":[ { "id":"PRE-0001", ... } ] }
/* config.json */
{ "esquema":1, "nombre":"Biblioteca Escolar", "moneda":"RD$",
  "dias_prestamo":7, "max_prestamos":3, "multa_por_dia":25,
  "sig_libro":11, "sig_est":7, "sig_emp":4, "sig_pre":6 }
```

Formato `Fecha` en JSON: `"AAAA-MM-DD"` o `null`.

### Guardado atómico

`.tmp` → `fsync`/`_commit` → renombrar original a `.bak` → renombrar `.tmp`.
Guardado automático tras cada cambio + `F5`. `.bak` como respaldo.

### Carga

`almacen_cargar(dir, b, aviso, n) -> nº leídos`. Si **ningún** archivo existe →
`almacen_semilla`. Por archivo: JSON corrupto → `.bak`; sin respaldo → descartar
ese archivo; `esquema` mayor → no soportado; préstamos huérfanos omitidos;
disponibles recalculados; correlativos restaurados.

### Semilla

10 libros, 6 estudiantes, 3 empleados, 5 préstamos (ver `data/biblioteca`).
