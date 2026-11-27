# Gestor de Préstamos de Vehículos (Tarea 7)

Programa de escritorio en **C** (WinAPI) para administrar clientes y préstamos de
vehículos, con plan de pagos y reportes.

## Requisitos

- Windows.
- Compilador **MinGW-w64** (gcc) y `mingw32-make`.
  - En este equipo se instaló con:
    `winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT`

## Compilar

Desde esta carpeta, en una terminal con `gcc` y `mingw32-make` disponibles:

```
compilar.bat
```

O directamente:

```
mingw32-make
```

Para limpiar los archivos generados:

```
compilar.bat clean
```

El resultado es `GestorPrestamos.exe`.

## Ejecutar

Doble clic en `GestorPrestamos.exe`, o desde la terminal:

```
.\GestorPrestamos.exe
```

Los datos se guardan automáticamente en `datos\datos.json`, dentro de la carpeta
`datos` junto al ejecutable, después de cada operación. La carpeta se crea
automáticamente si no existe.

La interfaz usa un tema oscuro monocroma con negro absoluto, bordes redondeados,
una barra de título propia, fuente Consolas y botones que responden al primer
clic. El panel de préstamos muestra una tabla de 6 columnas y una tarjeta de
detalle del préstamo seleccionado. Todos los botones permanecen disponibles: si
una acción necesita un cliente o préstamo seleccionado, la barra de estado lo
indica en lugar de dejar el botón desactivado.

Atajos: `Ctrl+N` nuevo cliente, `Ctrl+Shift+N` nuevo préstamo, `F2` editar,
`Ctrl+R` reporte de pagos, `Enter` abrir el préstamo seleccionado, `Tab` navegar.

## Funcionalidad

### Clientes
- **Agregar**, **Modificar** y **Eliminar** clientes.
- Campos: nombre completo, identificación (única) y teléfono.
- No se puede eliminar un cliente que tenga préstamos.

### Préstamos
- Se crean para el cliente seleccionado.
- Datos: vehículo, valor del vehículo (informativo), precio, avance del cliente,
  meses a pagar, porcentaje de interés anual y fecha de inicio (`DD/MM/AAAA`).
- Los montos aceptan formatos como `520000`, `520,000`, `520.000`,
  `520,000.50` o `520.000,50`; se muestran con separador de miles.
- El monto financiado es `precio - avance`.

### Cálculo del plan de pagos (cuota fija con amortización)

```
montoFinanciado = precio - avance
tasaMensual      = tasaAnual / 12 / 100
cuota            = montoFinanciado * tasaMensual / (1 - (1 + tasaMensual)^( -meses))
```

Cada mes: `interés = saldo * tasaMensual`, `capital = cuota - interés`,
`saldo = saldo - capital`. La última cuota ajusta el residuo de redondeo.
Si la tasa es 0, la cuota es `montoFinanciado / meses`.
Moneda: pesos dominicanos (RD$); fechas en formato `DD/MM/AAAA`.

### Reportes
- **Reporte del cliente**: lista los préstamos del cliente seleccionado (o de todos
  los clientes si no hay selección), con el detalle y la tabla de pagos mensuales
  (cuota, capital, interés y saldo).
- **Reporte de pagos**: muestra el plan completo de un préstamo seleccionado.

## Estructura

```
Tarea 7/
├── GestorPrestamos.exe
├── datos/datos.json
├── compilar.bat, Makefile, README.md
├── src/        Código fuente (.c)
├── include/    Cabeceras (.h)
├── recursos/   app.rc, app.manifest, no-default-manifest.spec
├── legacy/     Fragmentos antiguos de la interfaz (no se compilan)
└── build/      Objetos (.o) y app.res, generados al compilar
```

## Archivos

| Archivo | Descripción |
|---|---|
| `src/main.c` | Punto de entrada. |
| `include/modelo.h` | Estructuras de datos. |
| `src/util.c`, `include/util.h` | Utilidades de texto, números, fechas y buffer de reportes. |
| `src/cliente.c`, `include/cliente.h` | Alta, modificación y baja de clientes. |
| `src/prestamo.c`, `include/prestamo.h` | Creación de préstamos y cálculo del plan. |
| `src/almacenamiento.c`, `include/almacenamiento.h` | Carga y guardado en `datos\datos.json`. |
| `src/interfaz.c`, `include/interfaz.h` | Ventanas y diálogos (WinAPI). |
| `src/cJSON.c`, `include/cJSON.h` | Librería JSON de un solo archivo. |
| `recursos/app.manifest`, `recursos/app.rc`, `recursos/no-default-manifest.spec` | UTF-8, controles v6 y tema oscuro del sistema. |
| `Makefile`, `compilar.bat` | Compilación. |
