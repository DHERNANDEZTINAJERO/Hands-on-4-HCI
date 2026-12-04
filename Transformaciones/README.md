# Tutorial 1 — Transformaciones 3D

Aplicación en C++ con raylib y rlgl que representa tres transformaciones en una escena tridimensional.

## Compilación

Con MSYS2 UCRT64 instalado en `C:\msys64\ucrt64`, desde la terminal de VS Code abierta en esta carpeta:

```powershell
.\compilar.bat ejecutar
```

Alternativamente, con UCRT64 disponible en el PATH:

```powershell
g++ main.cpp -o transformaciones.exe -std=c++17 -Wall -Wextra -lraylib -lopengl32 -lgdi32 -lwinmm
.\transformaciones.exe
```

## Controles

| Control | Acción |
|---|---|
| Flechas izquierda/derecha | Desplazar el cubo rojo en X |
| Q / E | Disminuir / aumentar la escala de la figura verde |
| WASD y ratón | Explorar la escena con la cámara libre |
| ESC | Salir |

El cubo azul gira automáticamente sobre su eje Y local.

## Modelos

- Traslación: centro inicial (-4, 1, 0), desplazamiento relativo entre -3 y +3 unidades, rapidez de 2 u/s antes de alcanzar los límites.
- Rotación: centro (0, 1, 0), 60 grados por segundo sobre Y, una vuelta cada 6 segundos.
- Escalamiento no uniforme: factor s en X y Z, factor 1 en Y; s entre 0.4 y 2.0. La esfera original tiene radio 0.8 u.

## Infografías

- [01. Traslación](lectures/01-Traslacion.pdf)
- [02. Rotación](lectures/02-Rotacion.pdf)
- [03. Escalamiento](lectures/03-Escalamiento.pdf)
