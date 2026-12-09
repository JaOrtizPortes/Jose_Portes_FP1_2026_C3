# CMakeLists.txt - Sistema de biblioteca en C.
#
# Objetivos:
#   biblioteca         - ejecutable GUI Windows sin consola (fallback consola no-Windows)
#   biblioteca_tests   - suite de pruebas sin terminal
#   ctest              - ejecuta la suite
#
# Los modulos se agrupan asi:
#   bib_core   util + core + persist (sin nada de terminal)
#   bib_tui    interfaz pastel sobre bib_core
cmake_minimum_required(VERSION 3.16)
project(biblioteca C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Advertencias estrictas; se tratan como error cuando es posible.
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

set(FUENTES_CORE
    src/util/mem.c
    src/util/str.c
    src/util/vec.c
    src/util/fecha.c
    src/core/entidades.c
    src/core/validacion.c
    src/core/biblioteca.c
    src/persist/json.c
    src/persist/almacen.c
)

set(FUENTES_TUI
    src/tui/estilo.c
    src/tui/pantalla.c
    src/tui/term.c
    src/tui/teclas.c
    src/tui/zonas.c
    src/tui/widgets.c
    src/tui/app.c
    src/tui/app_vista.c
)

add_library(bib_core STATIC ${FUENTES_CORE})
target_include_directories(bib_core PUBLIC src)

add_library(bib_tui STATIC ${FUENTES_TUI})
target_include_directories(bib_tui PUBLIC src)
target_link_libraries(bib_tui PUBLIC bib_core)

if(WIN32)
    add_executable(biblioteca WIN32
        src/gui/main_win.c
        src/gui/pintor.c
    )
    target_link_libraries(biblioteca PRIVATE bib_tui user32 gdi32 shell32 comctl32)
    set_target_properties(biblioteca PROPERTIES WIN32_EXECUTABLE TRUE)
else()
    add_executable(biblioteca src/main.c)
    target_link_libraries(biblioteca PRIVATE bib_tui)
endif()

enable_testing()
add_executable(biblioteca_tests
    tests/runner.c
    tests/test_main.c
    tests/test_fecha.c
    tests/test_json.c
    tests/test_validacion.c
    tests/test_biblioteca.c
    tests/test_persistencia.c
    tests/test_render.c
    tests/test_zonas.c
)
target_include_directories(biblioteca_tests PRIVATE src tests)
target_link_libraries(biblioteca_tests PRIVATE bib_tui)
add_test(NAME suite COMMAND biblioteca_tests)
