@echo off
REM Script para compilar el programa en Windows.
setlocal
call mingw32-make.exe %*
endlocal
