# Hands-on 4: 3D Transformations & Cinematic

**Materia:** Interacción Humano Computadora

## Integrantes

- Alexis Misael Arellano Nuño
- Juan Pablo Lopez Macias
- Diego Hernandez Tinajero

## Objetivo

Mostrar de forma didáctica las transformaciones geométricas y los movimientos en 3D, relacionando los modelos matemáticos con su implementación en C++ y raylib. Ambos tutoriales permiten explorar la escena con una cámara interactiva.

## Tutoriales e infografías

| Tutorial | Programa | Infografías |
|---|---|---|
| 1. Transformaciones | [Código fuente](Transformaciones/main.cpp) · [Guía](Transformaciones/README.md) | [Traslación](Transformaciones/lectures/01-Traslacion.pdf) · [Rotación](Transformaciones/lectures/02-Rotacion.pdf) · [Escalamiento](Transformaciones/lectures/03-Escalamiento.pdf) |
| 2. Cinemática | [Código fuente](Cinem%C3%A1tica/main.cpp) · [Guía](Cinem%C3%A1tica/README.md) | [Lineal](Cinem%C3%A1tica/lectures/04-Movimiento-Lineal.pdf) · [Oscilatorio](Cinem%C3%A1tica/lectures/05-Movimiento-Oscilatorio.pdf) · [Orbital](Cinem%C3%A1tica/lectures/06-Movimiento-Orbital.pdf) |

## Ejecución en Windows

Entorno del equipo: MSYS2 UCRT64 (`C:\msys64\ucrt64`), GCC, raylib y Visual Studio Code. Cada tutorial cuenta con su propio `compilar.bat`.

Desde PowerShell, abre la carpeta del repositorio y ejecuta el tutorial que desees:

```powershell
cd Transformaciones
.\compilar.bat ejecutar
```

Para Cinemática, desde la raíz del repositorio:

```powershell
cd "Cinemática"
.\compilar.bat ejecutar
```

Consulta las guías de cada tutorial para conocer los controles. Los ejecutables se generan localmente y no se incluyen en el repositorio.

## Video explicativo

https://drive.google.com/file/d/11FqH-J6JJdNpMOPBAl55eJ4f3Qh4wp6X/view?usp=sharing

## Referencias

Elaboración propia a partir del código fuente del equipo y los conceptos estudiados en clase.

- J. A. Aviña Méndez, *hci-2026B*, [repositorio de referencia de la materia](https://github.com/joseavinatecmm/hci-2026B).
- [raylib](https://www.raylib.com/), biblioteca gráfica utilizada en los programas.
