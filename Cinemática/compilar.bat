@echo off
rem Laboratorio de Cinematica 3D
rem Uso:  compilar.bat             compila
rem       compilar.bat ejecutar    compila y abre el programa
rem       compilar.bat pruebas     compila y ejecuta las pruebas matematicas
setlocal
cd /d "%~dp0"
set "UCRT=C:\msys64\ucrt64"

if not exist "%UCRT%\bin\g++.exe" goto sin_gpp
if not exist "%UCRT%\include\raylib.h" goto sin_raylib

rem El cambio de PATH solo dura mientras se ejecuta este archivo
set "PATH=%UCRT%\bin;%PATH%"

if exist cinematica.exe del cinematica.exe
if exist cinematica.exe goto en_uso

echo Compilando main.cpp ...
g++ main.cpp -o cinematica.exe -std=c++17 -Wall -Wextra -lraylib -lopengl32 -lgdi32 -lwinmm
if errorlevel 1 goto fallo
echo Compilacion correcta: cinematica.exe

if /i "%~1"=="ejecutar" goto ejecutar
if /i "%~1"=="pruebas" goto pruebas
if "%~1"=="" pause
exit /b 0

:ejecutar
cinematica.exe
exit /b %errorlevel%

:pruebas
cinematica.exe --pruebas
exit /b %errorlevel%

:sin_gpp
echo ERROR: no existe %UCRT%\bin\g++.exe
goto error

:sin_raylib
echo ERROR: no existe %UCRT%\include\raylib.h
goto error

:en_uso
echo ERROR: no se pudo borrar cinematica.exe. Cierra el programa y vuelve a intentar.
goto error

:fallo
echo ERROR: fallo la compilacion. Revisa los mensajes anteriores.

:error
if "%~1"=="" pause
exit /b 1
