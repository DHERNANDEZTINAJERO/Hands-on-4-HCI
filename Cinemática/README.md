# Laboratorio de Cinemática 3D

Tutorial 2 del Hands-on 4 (Interacción Humano Computadora). Programa en C++17 y raylib que muestra movimiento lineal, oscilatorio y orbital, usando `fmodf` y easing.

## Requisitos
- Windows x64 y Visual Studio Code
- MSYS2 UCRT64 en `C:\msys64\ucrt64`
- GCC 16.2.0 y raylib 6.0.0

## Compilar y ejecutar
En una terminal abierta en esta carpeta:

```
.\compilar.bat            solo compila
.\compilar.bat ejecutar   compila y abre el programa
.\compilar.bat pruebas    compila y ejecuta las pruebas
```

Si ya está compilado: `.\cinematica.exe` o `.\cinematica.exe --pruebas`. El ejecutable necesita las DLL de `C:\msys64\ucrt64\bin` en el PATH.

## Controles
| Tecla | Acción |
|---|---|
| 1, 2, 3 | Escena (reinicia el tiempo) |
| Espacio | Pausar o continuar |
| R | Volver a t = 0 y pausar |
| N | Avanzar 0.25 s (solo en pausa) |
| E | Comparación con easing (escenas 2 y 3) |
| Izquierda / Derecha | Girar la cámara |
| Arriba / Abajo | Acercar / alejar |
| W / S | Subir / bajar la cámara |
| C | Restablecer la cámara |
| ESC | Salir |

## Modelo matemático
Las tres escenas usan `u = fmodf(t, T) / T` y un parámetro `s = u` u `s = u²(3 − 2u)`.

| Escena | Posición | Parámetros |
|---|---|---|
| Lineal | `P = P0 + (P1 − P0)·s` | P0(−4,1,−3), P1(4,3,3) |
| Oscilatoria | `x = A·sin(2πs)` | A = 4 |
| Orbital | `x = R·cos(2πs)`, `z = R·sin(2πs)` | R = 4.5 |

T = 4 s, f = 0.25 Hz, ω = 2πf ≈ 1.571 rad/s.

## Decisiones técnicas
- La posición se calcula directamente desde el tiempo (solución analítica). El tiempo se acumula con `GetFrameTime()`.
- En el lineal, el salto de P1 a P0 es el reinicio de la animación, no un movimiento físico.
- Con easing, las escenas 2 y 3 dejan de ser movimiento armónico simple y circular uniforme.
- La variante suavizada se dibuja elevada solo para distinguirla; sus coordenadas horizontales son las del modelo.
- Los carriles se separan ±1.25·(−0.6, 0, 0.8), perpendicular al recorrido.
- La escena 3D se dibuja en una textura propia para que el panel no la tape.
- La cámara usa límites: distancia 7 a 35, altura 1.5 a 25.
- La escena orbital es cinemática; no simula gravedad.

## Créditos
Referencia académica: repositorio `hci-2026B` del Dr. José Antonio Aviña Méndez (`raylib/src/3D/animation`). Biblioteca gráfica: raylib.

## Infografías
- [04. Movimiento lineal](lectures/04-Movimiento-Lineal.pdf)
- [05. Movimiento oscilatorio](lectures/05-Movimiento-Oscilatorio.pdf)
- [06. Movimiento orbital](lectures/06-Movimiento-Orbital.pdf)
